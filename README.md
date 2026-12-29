# 🪟 BitVitrine

**As 10 maiores criptomoedas do mundo, sem stablecoins, na vitrine da sua mesa.**

Firmware para as **LilyGO T-Display S3** (ESP32-S3) que mostra o top 10 por valor de mercado com preços em **reais**,
variação de 24h e tela de detalhe por moeda. Dados da
[CoinGecko](https://www.coingecko.com/en/api), atualização a cada 60 s.

![Tela de lista](docs/tela-lista.png)

## ✨ Recursos

- 🏆 Top 10 por market cap, **stablecoins filtradas** (USDT, USDC, DAI…)
- 🇧🇷 Preços em BRL, variação de 24h verde/vermelha
- 🔘 Botões físicos: **BOOT** próxima moeda, **GPIO14** lista/detalhe
- 🔄 Atualização automática a cada 60 s, com nova tentativa em caso de falha
- 📶 Reconexão automática de Wi-Fi

## 🔌 Hardware

| Item | Detalhe |
|---|---|
| Placa | LilyGO T-Display S3 1.9" ou T-Display S3 AMOLED 1.91" |
| MCU | ESP32-S3R8, 16 MB flash, 8 MB PSRAM |
| Display | ST7789 170×320 paralelo 8 bits **ou** AMOLED RM67162 240×536 QSPI |
| Botões | BOOT (GPIO0) e GPIO14 na versão LCD; só BOOT na AMOLED |

A pinagem completa já está nas `build_flags` do `platformio.ini`
(backlight GPIO38, power-on GPIO15, D0–D7 nos GPIO39–48).

## 🚀 Como gravar

1. Copie `src/config.example.h` para `src/config.h` e preencha seu Wi-Fi
   2,4 GHz. A chave demo gratuita da CoinGecko é opcional, mas
   recomendada: sem ela o limite de requisições é baixo (HTTP 429).
2. Abra a pasta no VS Code com a extensão **PlatformIO**.
3. Escolha o ambiente da sua placa no PlatformIO:
   `lilygo-t-display-s3` (LCD ST7789) ou `lilygo-t-display-s3-amoled`
   (AMOLED RM67162). Na AMOLED, clique curto no BOOT troca a moeda e
   clique longo alterna lista/detalhe.
4. Conecte a placa por USB-C e clique em **Upload**.
5. Monitor serial a 115200 mostra IP e status da API.

## 🛠️ Personalizar

- Moeda de cotação: troque `vs_currency=brl` em `src/main.cpp`
  (ex.: `usd`, `eur`) e ajuste o prefixo em `fmtPrice()`.
- Intervalo de atualização: `REFRESH_MS` em `src/config.h`.
- Stablecoins excluídas: lista `STABLES` em `src/main.cpp`.

## 📁 Estrutura

```
src/main.cpp          firmware completo
src/config.example.h  modelo de configuração (Wi-Fi e chave da API)
platformio.ini        placa, bibliotecas e pinagem do display
docs/                 imagens e documentação
```

## 📄 Licença

MIT — veja [LICENSE](LICENSE). Feito por **Eng. Pimenta** 🇧🇷
