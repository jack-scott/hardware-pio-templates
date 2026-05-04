#include <Arduino.h>
#include <Wire.h>

// ─── Display type constants (used with -DHAS_DISPLAY=xxx) ─────────────────────
// These must not clash with names in included libraries, so prefix with DISP_
#define DISP_OLED_SSD1306       1
#define DISP_EPAPER_GxEPD2      2
#define DISP_EPAPER_GDEW0213T5  3
#define DISP_TFT_ST7789         4

// ─── Display includes & globals ───────────────────────────────────────────────
#if HAS_DISPLAY == DISP_OLED_SSD1306
  #include <Adafruit_GFX.h>
  #include <Adafruit_SSD1306.h>
  #define OLED_W 128
  #define OLED_H  64
  static Adafruit_SSD1306 display(OLED_W, OLED_H, &Wire, -1);
  static bool displayOk = false;

#elif HAS_DISPLAY == DISP_TFT_ST7789
  #include <SPI.h>
  #include <Adafruit_GFX.h>
  #include <Adafruit_ST7789.h>
  static SPIClass tft_spi(VSPI);
  static Adafruit_ST7789 display(&tft_spi, TFT_CS, TFT_DC, /*RST=*/-1);
  static bool displayOk = false;

#elif HAS_DISPLAY == DISP_EPAPER_GxEPD2
  #include <GxEPD2_BW.h>
  // 2.13" BN e-ink: SS=5, DC=17, RST=16, BUSY=4
  static GxEPD2_BW<GxEPD2_213_BN, GxEPD2_213_BN::HEIGHT> display(
      GxEPD2_213_BN(/*CS=*/5, /*DC=*/17, /*RST=*/16, /*BUSY=*/4));
  static bool displayOk = false;

#elif HAS_DISPLAY == DISP_EPAPER_GDEW0213T5
  #include <SPI.h>
  #include <ePaperDriver.h>
  // LilyGo T5: custom SPI (MOSI=23, CLK=18), display pins set via -DEPAPER_* flags
  static ePaperDisplay *epaperDisplay = nullptr;
  static bool displayOk = false;

#endif

// ─── LED pin ──────────────────────────────────────────────────────────────────
#if defined(CAMERA_MODEL_TTGO_T_CAMERA_PLUS)
  #define LED_PIN -1
#elif defined(ALIEXPRESS_ESP32C3)
  #define LED_PIN 8
#elif defined(SEEED_XIAO_ESP32S3) || defined(SEEED_XIAO_ESP32C3)
  #define LED_PIN 21
#else
  #define LED_PIN 2
#endif

// ─── Board name string ────────────────────────────────────────────────────────
#if defined(CAMERA_MODEL_TTGO_T_CAMERA_PLUS)
  #define BOARD_NAME "TTGO T-Camera Plus"
#elif defined(ALIEXPRESS_ESP32C3)
  #define BOARD_NAME "DFRobot Beetle ESP32-C3"
#elif defined(TENERGY_ESP32S3)
  #define BOARD_NAME "TTGO T-Energy ESP32-S3"
#elif defined(SEEED_XIAO_ESP32S3)
  #define BOARD_NAME "Seeed XIAO ESP32-S3"
#elif defined(SEEED_XIAO_ESP32C3)
  #define BOARD_NAME "Seeed XIAO ESP32-C3"
#elif defined(ESP32DEV_EPAPER_2IN13)
  #define BOARD_NAME "ESP32 Dev + 2.13in Epaper"
#elif defined(LILYGO_T5_EPAPER_2IN13_GRAY)
  #define BOARD_NAME "LilyGo T5 + 2.13in 4-gray Epaper"
#else
  #define BOARD_NAME "Unknown"
#endif

// ─── I2C scan ─────────────────────────────────────────────────────────────────
static const char* i2cDeviceName(uint8_t addr) {
    switch (addr) {
        case 0x3C: case 0x3D: return "OLED SSD1306/SH1106";
        case 0x48: case 0x49: case 0x4A: case 0x4B: return "ADS1x15/TMP1x7";
        case 0x57:             return "MAX3010x heart rate";
        case 0x68:             return "MPU6050/DS3231";
        case 0x69:             return "MPU6050 (AD0 high)";
        case 0x76:             return "BME/BMP280";
        case 0x77:             return "BME/BMP280 (SDO high) / BMP180";
        default:               return "unknown";
    }
}

static void scanI2C(uint8_t sda, uint8_t scl) {
    Wire.begin(sda, scl);
    delay(10);
    Serial.printf("I2C scan (SDA=%d SCL=%d):\n", sda, scl);
    int found = 0;
    for (uint8_t addr = 0x01; addr < 0x7F; addr++) {
        Wire.beginTransmission(addr);
        uint8_t err = Wire.endTransmission(true);
        if (err == 0) {
            Serial.printf("  0x%02X  %s\n", addr, i2cDeviceName(addr));
            found++;
        }
    }
    if (found == 0) {
        Serial.println("  (no devices found)");
    }
    Serial.printf("  %d device(s) found\n", found);
}

// ─── Diagnostic dump — also called when '?' received over serial ──────────────
static void printDiagnostics() {
    Serial.println("\n--- DIAG BEGIN ---");
    Serial.printf("board:      %s\n", BOARD_NAME);

#if defined(ESP32) || defined(ESP_PLATFORM)
    Serial.printf("chip:       %s rev%d\n", ESP.getChipModel(), ESP.getChipRevision());
    Serial.printf("cores:      %d\n", ESP.getChipCores());
    Serial.printf("cpu_mhz:    %d\n", ESP.getCpuFreqMHz());
    Serial.printf("flash_kb:   %d\n", ESP.getFlashChipSize() / 1024);
    Serial.printf("free_heap:  %d\n", ESP.getFreeHeap());
  #if defined(BOARD_HAS_PSRAM)
    Serial.printf("psram_kb:   %d\n", ESP.getPsramSize() / 1024);
    Serial.printf("free_psram: %d\n", ESP.getFreePsram());
  #else
    Serial.println("psram_kb:   0");
  #endif
#endif

    // I2C scan (only on boards that use I2C for their display or peripherals)
#if defined(OLED_SDA) && defined(OLED_SCL)
    scanI2C(OLED_SDA, OLED_SCL);
#elif !defined(LILYGO_T5_EPAPER_2IN13_GRAY)
    // Default ESP32 I2C pins — skip for boards that only use SPI
    scanI2C(21, 22);
#endif

#if HAS_DISPLAY == DISP_OLED_SSD1306
    Serial.printf("display:    SSD1306 OLED %s\n", displayOk ? "OK" : "FAILED");
#elif HAS_DISPLAY == DISP_TFT_ST7789
    Serial.printf("display:    ST7789 TFT %dx%d %s\n", TFT_W, TFT_H, displayOk ? "OK" : "FAILED");
#elif HAS_DISPLAY == DISP_EPAPER_GxEPD2
    Serial.printf("display:    GxEPD2 BW epaper %s\n", displayOk ? "OK" : "FAILED");
#elif HAS_DISPLAY == DISP_EPAPER_GDEW0213T5
    Serial.printf("display:    GDEW0213T5 4-gray epaper %s\n", displayOk ? "OK" : "FAILED");
#else
    Serial.println("display:    none configured");
#endif

    Serial.println("--- DIAG END ---\n");
}

// ─── Display init functions ───────────────────────────────────────────────────
#if HAS_DISPLAY == DISP_TFT_ST7789
static void initDisplay() {
    Serial.printf("Display: initialising ST7789 TFT %dx%d "
                  "(MOSI=%d SCLK=%d CS=%d DC=%d BL=%d)...\n",
                  TFT_W, TFT_H, TFT_MOSI, TFT_SCLK, TFT_CS, TFT_DC, TFT_BL);
    tft_spi.begin(TFT_SCLK, /*MISO=*/-1, TFT_MOSI, TFT_CS);
    display.init(TFT_W, TFT_H);
    display.setSPISpeed(40000000);
    display.setRotation(2);
    pinMode(TFT_BL, OUTPUT);
    digitalWrite(TFT_BL, HIGH);
    display.fillScreen(ST77XX_BLACK);
    display.setTextSize(2);
    display.setTextColor(ST77XX_WHITE);
    display.setCursor(10, 10);
    display.printf("Board:\n%s\n", BOARD_NAME);
#if defined(ESP32) || defined(ESP_PLATFORM)
    display.printf("Chip:\n%s\n", ESP.getChipModel());
  #if defined(BOARD_HAS_PSRAM)
    display.printf("PSRAM:\n%d KB\n", ESP.getPsramSize() / 1024);
  #endif
#endif
    display.println("Diag OK");
    displayOk = true;
    Serial.println("Display: ST7789 init OK");
}

#elif HAS_DISPLAY == DISP_OLED_SSD1306
static void initDisplay() {
    Serial.printf("Display: initialising SSD1306 OLED (SDA=%d SCL=%d)...\n",
                  OLED_SDA, OLED_SCL);
    Wire.begin(OLED_SDA, OLED_SCL);
    delay(10);
    displayOk = display.begin(SSD1306_SWITCHCAPVCC, 0x3C);
    if (!displayOk) {
        Serial.println("Display: SSD1306 init FAILED — check wiring/address");
        return;
    }
    Serial.println("Display: SSD1306 init OK");
    display.clearDisplay();
    display.setTextSize(1);
    display.setTextColor(SSD1306_WHITE);
    display.setCursor(0, 0);
    display.printf("Board: %s\n", BOARD_NAME);
#if defined(ESP32) || defined(ESP_PLATFORM)
    display.printf("Chip:  %s\n", ESP.getChipModel());
  #if defined(BOARD_HAS_PSRAM)
    display.printf("PSRAM: %d KB\n", ESP.getPsramSize() / 1024);
  #endif
#endif
    display.println("Diagnostic OK");
    display.display();
    Serial.println("Display: content rendered");
}

#elif HAS_DISPLAY == DISP_EPAPER_GxEPD2
static void initDisplay() {
    Serial.println("Display: initialising GxEPD2 BW e-paper...");
    display.init(115200);
    displayOk = true;
    Serial.println("Display: e-paper init OK");
    display.setRotation(1);
    display.setFullWindow();
    display.firstPage();
    do {
        display.fillScreen(GxEPD_WHITE);
        display.setTextColor(GxEPD_BLACK);
        display.setTextSize(1);
        display.setCursor(4, 4);
        display.printf("Board: %s\n", BOARD_NAME);
#if defined(ESP32) || defined(ESP_PLATFORM)
        display.printf("Chip:  %s\n", ESP.getChipModel());
#endif
        display.println("Diagnostic OK");
    } while (display.nextPage());
    Serial.println("Display: content rendered");
}

#elif HAS_DISPLAY == DISP_EPAPER_GDEW0213T5
static void initDisplay() {
    Serial.printf("Display: initialising GDEW0213T5 4-gray epaper "
                  "(SPI MOSI=%d CLK=%d, SS=%d BUSY=%d RST=%d DC=%d)...\n",
                  EPAPER_SPI_MOSI, EPAPER_SPI_CLK,
                  EPAPER_SS, EPAPER_BUSY, EPAPER_RST, EPAPER_DC);
    SPI.begin(EPAPER_SPI_CLK, /*MISO=*/-1, EPAPER_SPI_MOSI, EPAPER_SS);
    epaperDisplay = new ePaperDisplay(GDEW0213T5,
                                      EPAPER_BUSY, EPAPER_RST,
                                      EPAPER_DC,   EPAPER_SS);
    epaperDisplay->setRotation(1);
    epaperDisplay->fillScreen(ePaper_WHITE);
    epaperDisplay->setCursor(4, 4);
    epaperDisplay->setTextColor(ePaper_BLACK);
    epaperDisplay->setTextSize(1);
    epaperDisplay->printf("Board: %s\n", BOARD_NAME);
#if defined(ESP32) || defined(ESP_PLATFORM)
    epaperDisplay->printf("Chip:  %s\n", ESP.getChipModel());
#endif
    epaperDisplay->println("Diagnostic OK");
    epaperDisplay->refreshDisplay();
    displayOk = true;
    Serial.println("Display: GDEW0213T5 init OK");
}

#else
static void initDisplay() {
    Serial.println("Display: none configured (no HAS_DISPLAY flag)");
}
#endif

// ─── Arduino entry points ─────────────────────────────────────────────────────

void setup() {
    Serial.begin(115200);
    delay(500);
    Serial.println("\n\n=== hardware-pio-templates diagnostic sketch ===");
    Serial.println("Send '?' over serial at any time to re-print diagnostics.\n");

    initDisplay();

#if LED_PIN >= 0
    pinMode(LED_PIN, OUTPUT);
    Serial.printf("LED: pin %d\n", LED_PIN);
#else
    Serial.println("LED: no LED pin for this board");
#endif

    printDiagnostics();
    Serial.println("Setup complete. Entering loop.");
}

void loop() {
    if (Serial.available()) {
        char c = Serial.read();
        if (c == '?') {
            printDiagnostics();
        }
    }

#if LED_PIN >= 0
    Serial.printf("LED on  (pin %d)\n", LED_PIN);
    digitalWrite(LED_PIN, HIGH);
    delay(500);
    Serial.printf("LED off (pin %d)\n", LED_PIN);
    digitalWrite(LED_PIN, LOW);
    delay(500);
#else
    Serial.println("Heartbeat");
    delay(1000);
#endif
}
