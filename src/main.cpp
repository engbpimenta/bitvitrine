// BitVitrine - Top 10 cripto (sem stablecoins) - LilyGO T-Display S3 1.9" 170x320
// Fonte: CoinGecko /coins/markets ordenado por market cap, preços em BRL.
// Botão BOOT (GPIO0): destaca próximo. Botão GPIO14: alterna lista/detalhe.
#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ArduinoJson.h>
#ifdef BOARD_AMOLED
#include <Arduino_GFX_Library.h>
#else
#include <TFT_eSPI.h>
#endif
#include "config.h"

#define PIN_POWER_ON 15
#define PIN_BL 38
#define BTN_BOOT 0
#define BTN_USER 14

#ifdef BOARD_AMOLED
// T-Display S3 AMOLED 1.91" RM67162 240x536 QSPI
Arduino_DataBus *bus = new Arduino_ESP32QSPI(6 /*CS*/, 47 /*CLK*/, 18 /*D0*/, 7 /*D1*/, 48 /*D2*/, 5 /*D3*/);
Arduino_GFX *gfx = new Arduino_RM67162(bus, 17 /*RST*/, 0 /*rotation*/);
#define SCREEN_W 536
#define SCREEN_H 240
#else
TFT_eSPI tft = TFT_eSPI();
#define SCREEN_W 320
#define SCREEN_H 170
#endif

struct Coin {
  String symbol, name;
  float price = 0, change24h = 0;
  double marketCap = 0;
  int rank = 0;
};
Coin coins[10];
int nCoins = 0, selected = 0;
bool showDetail = false, wifiOk = false;
unsigned long lastRefresh = 0, lastBtn = 0;

// Stablecoins excluídas (símbolo minúsculo da CoinGecko)
const char* STABLES[] = {"usdt","usdc","dai","usds","fdusd","tusd","pyusd",
                         "usde","busd","gusd","frax","lusd","usdd","crvusd"};
bool isStable(const String& sym) {
  for (auto s : STABLES) if (sym == s) return true;
  return false;
}

String fmtPrice(float v) {
  char b[24];
  if (v >= 1000) snprintf(b, sizeof(b), "R$ %.0f", v);
  else if (v >= 1) snprintf(b, sizeof(b), "R$ %.2f", v);
  else snprintf(b, sizeof(b), "R$ %.4f", v);
  return String(b);
}


// ---- Desenho (comum às duas placas, escala por SCREEN_W/H) ----
#ifdef BOARD_AMOLED
#define C_BLACK RGB565_BLACK
#define C_WHITE RGB565_WHITE
#define C_ORANGE RGB565_ORANGE
#define C_GREEN RGB565_GREEN
#define C_RED RGB565_RED
#define C_NAVY RGB565_NAVY
#define C_GREY RGB565_DARKGREY
#define C_LGREY RGB565_LIGHTGREY
static void dFill(uint16_t c){ gfx->fillScreen(c); }
static void dRect(int x,int y,int w,int h,uint16_t c){ gfx->fillRect(x,y,w,h,c); }
static void dLine(int x,int y,int w,uint16_t c){ gfx->drawFastHLine(x,y,w,c); }
static void dText(const String& t,int x,int y,uint16_t c,int sz){
  gfx->setTextColor(c); gfx->setTextSize(sz); gfx->setCursor(x,y); gfx->print(t); }
static void dTextR(const String& t,int xr,int y,uint16_t c,int sz){
  gfx->setTextColor(c); gfx->setTextSize(sz);
  int w = t.length()*6*sz; gfx->setCursor(xr-w,y); gfx->print(t); }
#else
#define C_BLACK TFT_BLACK
#define C_WHITE TFT_WHITE
#define C_ORANGE TFT_ORANGE
#define C_GREEN TFT_GREEN
#define C_RED TFT_RED
#define C_NAVY TFT_NAVY
#define C_GREY TFT_DARKGREY
#define C_LGREY TFT_LIGHTGREY
static void dFill(uint16_t c){ tft.fillScreen(c); }
static void dRect(int x,int y,int w,int h,uint16_t c){ tft.fillRect(x,y,w,h,c); }
static void dLine(int x,int y,int w,uint16_t c){ tft.drawFastHLine(x,y,w,c); }
static void dText(const String& t,int x,int y,uint16_t c,int sz){
  tft.setTextColor(c,C_BLACK); tft.setTextFont(sz>=3?4:2); tft.drawString(t,x,y); }
static void dTextR(const String& t,int xr,int y,uint16_t c,int sz){
  tft.setTextColor(c,C_BLACK); tft.drawRightString(t,xr,y,sz>=3?4:2); }
#endif

void drawList() {
  const int rowH = (SCREEN_H - 26) / 10;
  const int fs = SCREEN_H > 200 ? 2 : 1;
  dFill(C_BLACK);
  dText("TOP 10 CRIPTO  BRL", 8, 4, C_ORANGE, fs+1);
  dLine(0, 24, SCREEN_W, C_GREY);
  if (!wifiOk) { dText("Conectando Wi-Fi...", 8, 60, C_WHITE, fs+1); return; }
  if (nCoins == 0) { dText("Buscando CoinGecko...", 8, 60, C_WHITE, fs+1); return; }
  for (int i = 0; i < nCoins; i++) {
    int y = 27 + i * rowH;
    if (i == selected) dRect(0, y - 2, SCREEN_W, rowH, C_NAVY);
    String sym = coins[i].symbol; sym.toUpperCase();
    dText(String(i + 1) + ". " + sym, 8, y, C_WHITE, fs+1);
    dTextR(fmtPrice(coins[i].price), SCREEN_W * 68 / 100, y, C_WHITE, fs+1);
    char pct[16]; snprintf(pct, sizeof(pct), "%+.2f%%", coins[i].change24h);
    dTextR(pct, SCREEN_W - 8, y, coins[i].change24h >= 0 ? C_GREEN : C_RED, fs+1);
  }
}

void drawDetail() {
  dFill(C_BLACK);
  if (nCoins == 0) { drawList(); return; }
  Coin& c = coins[selected];
  String sym = c.symbol; sym.toUpperCase();
  int big = SCREEN_H > 200 ? 5 : 3;
  dText(sym + "  " + c.name, 10, 10, C_ORANGE, big-1);
  dText(fmtPrice(c.price), 10, SCREEN_H/3, C_WHITE, big);
  char pct[32]; snprintf(pct, sizeof(pct), "24h: %+.2f%%", c.change24h);
  dText(pct, 10, SCREEN_H*58/100, c.change24h >= 0 ? C_GREEN : C_RED, big-2);
  char mc[56]; snprintf(mc, sizeof(mc), "Rank #%d   MktCap R$ %.1f bi", c.rank, c.marketCap / 1e9);
  dText(mc, 10, SCREEN_H*74/100, C_LGREY, big-2);
#ifdef BOARD_AMOLED
  dText("BOOT: proxima moeda (segure p/ lista)", 10, SCREEN_H-24, C_GREY, 2);
#else
  dText("BOOT: proxima   GPIO14: lista", 10, SCREEN_H-20, C_GREY, 1);
#endif
}

void draw() { showDetail ? drawDetail() : drawList(); }




bool fetchTop10() {
  WiFiClientSecure client; client.setInsecure();
  HTTPClient http;
  String url = "https://api.coingecko.com/api/v3/coins/markets"
               "?vs_currency=brl&order=market_cap_desc&per_page=25&page=1"
               "&price_change_percentage=24h";
  if (!http.begin(client, url)) return false;
  http.addHeader("Accept", "application/json");
  if (strlen(COINGECKO_API_KEY) > 0)
    http.addHeader("x-cg-demo-api-key", COINGECKO_API_KEY);
  int code = http.GET();
  Serial.printf("CoinGecko HTTP %d\n", code);
  if (code != 200) { http.end(); return false; }
  JsonDocument doc;
  DeserializationError err = deserializeJson(doc, http.getStream());
  http.end();
  if (err) { Serial.println(err.c_str()); return false; }
  int n = 0;
  for (JsonObject c : doc.as<JsonArray>()) {
    String sym = c["symbol"].as<String>();
    if (isStable(sym)) continue;
    coins[n].symbol = sym;
    coins[n].name = c["name"].as<String>();
    coins[n].price = c["current_price"].as<float>();
    coins[n].change24h = c["price_change_percentage_24h"].as<float>();
    coins[n].marketCap = c["market_cap"].as<double>();
    coins[n].rank = c["market_cap_rank"].as<int>();
    if (++n >= 10) break;
  }
  nCoins = n;
  Serial.printf("Top10 carregado: %d moedas\n", nCoins);
  return nCoins > 0;
}

void setup() {
  Serial.begin(115200);
#ifdef BOARD_AMOLED
  pinMode(38, OUTPUT); digitalWrite(38, HIGH);  // ENABLE do AMOLED
#else
  pinMode(PIN_POWER_ON, OUTPUT); digitalWrite(PIN_POWER_ON, HIGH);
  pinMode(PIN_BL, OUTPUT); digitalWrite(PIN_BL, HIGH);
#endif
  pinMode(BTN_BOOT, INPUT_PULLUP);
  pinMode(BTN_USER, INPUT_PULLUP);
#ifdef BOARD_AMOLED
  gfx->begin();
  gfx->setRotation(1);  // paisagem 536x240
#else
  tft.init();
  tft.setRotation(1);  // paisagem 320x170
#endif
  draw();
  WiFi.mode(WIFI_STA);
  WiFi.begin(WIFI_SSID, WIFI_PASS);
  unsigned long t0 = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - t0 < 20000) delay(250);
  wifiOk = WiFi.status() == WL_CONNECTED;
  Serial.println(wifiOk ? "Wi-Fi OK " + WiFi.localIP().toString() : "Wi-Fi falhou");
  if (wifiOk && fetchTop10()) lastRefresh = millis();
  draw();
}

void loop() {
  if (millis() - lastBtn > 300) {
    if (digitalRead(BTN_BOOT) == LOW) {
      lastBtn = millis();
#ifdef BOARD_AMOLED
      unsigned long t0 = millis();
      while (digitalRead(BTN_BOOT) == LOW && millis() - t0 < 800) delay(10);
      if (millis() - t0 >= 800) showDetail = !showDetail;
      else if (nCoins) selected = (selected + 1) % nCoins;
#else
      if (nCoins) selected = (selected + 1) % nCoins;
#endif
      draw();
    } else if (digitalRead(BTN_USER) == LOW) {
      lastBtn = millis();
      showDetail = !showDetail;
      draw();
    }
  }

  if (wifiOk && millis() - lastRefresh > REFRESH_MS) {
    if (fetchTop10()) lastRefresh = millis();
    else lastRefresh = millis() - REFRESH_MS + 15000;  // tenta de novo em 15 s
    draw();
  }
  if (WiFi.status() != WL_CONNECTED) { wifiOk = false; WiFi.reconnect(); delay(1000);
    wifiOk = WiFi.status() == WL_CONNECTED; draw(); }
  delay(20);
}
