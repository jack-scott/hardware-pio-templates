# hardware-pio-templates

PlatformIO board configuration reference for ESP32 projects.

`platformio.ini` contains a tested, working config for each supported board.
Clone this repo, pick the section you need, and paste it into your project.
The repo also ships a diagnostic sketch you can flash to verify a board is alive
and correctly targeted.

## Setup

```
pixi install
```

PlatformIO is managed via pixi — no global install needed.

## Tasks

| Command | What it does |
|---|---|
| `pixi run build` | Compile all board environments (validates every config) |
| `pixi run build-<board>` | Compile one environment (see board names below) |
| `pixi run test` | Run native unit tests |
| `pixi run flash` | Upload diagnostic sketch to TTGO T-Camera Plus |
| `pixi run monitor` | Open serial monitor for TTGO T-Camera Plus |

For other boards, run directly:
```
pixi run pio run -e seeed-xiao-esp32s3 --target upload
pixi run pio device monitor -e seeed-xiao-esp32s3
```

## Supported boards

| Environment | Board | Chip | Notes |
|---|---|---|---|
| `ttgo-t-camera-plus` | `esp32dev` | ESP32 | PSRAM, 0.96" SSD1306 OLED |
| `dfrobot-beetle-esp32c3` | `dfrobot_beetle_esp32c3` | ESP32-C3 | Also works for similar Aliexpress C3 boards |
| `ttgo-t-energy-esp32s3` | `esp-wrover-kit` | ESP32-S3 | PSRAM |
| `seeed-xiao-esp32s3` | `seeed_xiao_esp32s3` | ESP32-S3 | PSRAM |
| `seeed-xiao-esp32c3` | `seeed_xiao_esp32c3` | ESP32-C3 | PSRAM, external wake |
| `esp32dev-epaper-2in13` | `esp32dev` | ESP32 | 30-pin NodeMCU + 2.13" BW e-paper (GxEPD2_213_BN, ELINK wiring: SS=5 DC=17 RST=16 BUSY=4) |
| `lilygo-t5-epaper-2in13-gray` | `esp32dev` | ESP32 | LilyGo T5 v2.13 + 2.13" 4-gray e-paper (GDEW0213T5, ePaperDriverLib, SPI MOSI=23 CLK=18) |

## Adding a new board

1. Find the PlatformIO board ID: `pixi run pio boards | grep <keyword>`
2. Add a base section to `platformio.ini`:
   ```ini
   [my-new-board]
   board = <pio-board-id>
   build_flags =
       ${env.build_flags}
       -DMY_BOARD_DEFINE
   ```
3. Add an `[env:my-new-board]` section that `extends = my-new-board` and sets `platform`/`framework`.
4. Flash the diagnostic sketch: `pixi run pio run -e my-new-board --target upload`
5. Check serial output confirms the chip model and your board define.

## Display flags

The diagnostic sketch supports optional display output via a compile-time flag.
Already set per-board in `platformio.ini` — copy the relevant `build_flags` and
`lib_deps` lines into your project if you need display support.

| Flag | Display type | Default pins |
|---|---|---|
| `-DHAS_DISPLAY=OLED_SSD1306` | I2C OLED (SSD1306) | SDA=21, SCL=22 — override with `-DOLED_SDA=x -DOLED_SCL=y` |
| `-DHAS_DISPLAY=EPAPER_GxEPD2` | SPI e-paper (GxEPD2 2.13" BN) | SS=5, DC=17, RESET=16, BUSY=4 |
