//----------------------------------------Including Libraries.
#include <LovyanGFX.hpp>
#include <lgfx/v1/platforms/esp32s3/Panel_RGB.hpp>
#include <lgfx/v1/platforms/esp32s3/Bus_RGB.hpp>
//----------------------------------------

// Change to your screen resolution.
#define SCREEN_WIDTH 800
#define SCREEN_HEIGHT 480

//----------------------------------------LovyanGFX library configuration.
class LGFX : public lgfx::LGFX_Device {
  public:

    lgfx::Bus_RGB _bus_instance;
    lgfx::Panel_RGB _panel_instance;

    LGFX(void) {


      {
        auto cfg = _bus_instance.config();
        cfg.panel = &_panel_instance;

        cfg.pin_d0 = GPIO_NUM_15;  // B0
        cfg.pin_d1 = GPIO_NUM_7;   // B1
        cfg.pin_d2 = GPIO_NUM_6;   // B2
        cfg.pin_d3 = GPIO_NUM_5;   // B3
        cfg.pin_d4 = GPIO_NUM_4;   // B4

        cfg.pin_d5 = GPIO_NUM_9;   // G0  
        cfg.pin_d6 = GPIO_NUM_46;  // G1  
        cfg.pin_d7 = GPIO_NUM_3;   // G2
        cfg.pin_d8 = GPIO_NUM_8;   // G3
        cfg.pin_d9 = GPIO_NUM_16;  // G4
        cfg.pin_d10 = GPIO_NUM_1;  // G5

        cfg.pin_d11 = GPIO_NUM_14;  // R0
        cfg.pin_d12 = GPIO_NUM_21;  // R1
        cfg.pin_d13 = GPIO_NUM_47;  // R2
        cfg.pin_d14 = GPIO_NUM_48;  // R3
        cfg.pin_d15 = GPIO_NUM_45;  // R4

        cfg.pin_henable = GPIO_NUM_41;
        cfg.pin_vsync = GPIO_NUM_40;
        cfg.pin_hsync = GPIO_NUM_39;
        cfg.pin_pclk = GPIO_NUM_42;
        cfg.freq_write = 15000000;

        cfg.hsync_polarity = 0;
        cfg.hsync_front_porch = 180;
        cfg.hsync_pulse_width = 30;
        cfg.hsync_back_porch  = 16;

        cfg.vsync_polarity = 0;
        cfg.vsync_front_porch = 12;
        cfg.vsync_pulse_width = 13;
        cfg.vsync_back_porch  = 10;

        cfg.pclk_active_neg = 0;
        cfg.de_idle_high = 0;
        cfg.pclk_idle_high = 0;

        _bus_instance.config(cfg);
      }
      {
        auto cfg = _panel_instance.config();
        cfg.memory_width = SCREEN_WIDTH;
        cfg.memory_height = SCREEN_HEIGHT;
        cfg.panel_width = SCREEN_WIDTH;
        cfg.panel_height = SCREEN_HEIGHT;
        cfg.offset_x = 0;
        cfg.offset_y = 0;
        _panel_instance.config(cfg);
      }
      _panel_instance.setBus(&_bus_instance);
      setPanel(&_panel_instance);
    }
};

// Declaring the "LGFX" object as "lcd".
LGFX lcd;
//----------------------------------------

// Library to access the touch screen.
#include "touch.h"

// Defines the Backlight PIN.
#define TFT_BL_PIN 2

//________________________________________________________________________________ Screen_Display_Test()
void Screen_Display_Test() {
  lcd.fillScreen(0xFFFFFFU);

  lcd.setRotation(0);
  lcd.setTextSize(2);
  lcd.setTextColor(0x000000U);
  lcd.setTextDatum(textdatum_t::middle_center);
  lcd.drawString("Screen Display Test", lcd.width() / 2, lcd.height() / 2);
  delay(2000);

  for (int i = 0; i < 4; i++) {
    lcd.setRotation(i);

    lcd.fillScreen(0xFFFFFFU);

    lcd.setTextSize(4);
    lcd.setTextColor(0x0000FFU);
    lcd.setTextDatum(textdatum_t::top_center);
    lcd.drawString("CrowPanel 7.0 Inch", lcd.width() / 2, 20);

    lcd.setTextSize(2);
    lcd.setTextColor(0x008000U);
    lcd.setTextDatum(textdatum_t::top_left);
    lcd.drawString("HMI ESP32 Display 800x480", 10, 60);
    lcd.drawString("RGB TFT LCD Touch Screen", 10, 80);

    // Draw a filled rectangle.
    // fillRect(x, y, w, h, color);
    lcd.fillRect(10, 110, 20, 20, 0xFF0000U);

    // Draw a filled circle.
    // fillCircle(x, y, radius, color);
    lcd.fillCircle(45, 120, 10, 0x800080U);

    delay(2000);
  }
}
//________________________________________________________________________________



//________________________________________________________________________________ VOID SETUP()
void setup() {
  // put your setup code here, to run once:

  Serial.begin(115200);
  Serial.println();
  delay(1000);
  if (psramFound()) {
    Serial.println("PSRAM OK");
  } else {
    Serial.println("PSRAM NOT FOUND");
  }
  pinMode(TFT_BL_PIN, OUTPUT);

  digitalWrite(TFT_BL_PIN, HIGH);
  delay(500);

  lcd.begin();
  lcd.setColorDepth(16);
  lcd.startWrite();
  lcd.fillScreen(0xF800);
  delay(1000);
  lcd.fillScreen(0x07E0);
  delay(1000);
  lcd.fillScreen(0x001F);
  delay(1000);

  lcd.setRotation(0);
  lcd.fillScreen(0xFFFFFFU);
  delay(2000);

  touch_init();
  delay(100);

  Screen_Display_Test();

  lcd.fillScreen(0xFFFFFFU);
  delay(1000);

  lcd.setRotation(0);
  lcd.setTextSize(2);
  lcd.setTextColor(0x000000U);
  lcd.setTextDatum(textdatum_t::middle_center);
  lcd.drawString("Touchscreen Test.", lcd.width() / 2, (lcd.height() / 2) - 10);
  lcd.drawString("Please touch the screen !", lcd.width() / 2, (lcd.height() / 2) + 10);
  delay(2000);
}
//________________________________________________________________________________



//________________________________________________________________________________ VOID LOOP
void loop() {
  // put your main code here, to run repeatedly:

  if (touch_has_signal()) {
    if (touch_touched()) {
      Serial.printf("TS X : %-3s  TS Y : %-3s\n", String(touch_last_x), String(touch_last_y));

      lcd.fillScreen(0xFFFFFFU);

      char str_TS_Points[15] { '\0' };

      sprintf(str_TS_Points, "TS X : %-3s", String(touch_last_x));
      lcd.setTextDatum(textdatum_t::middle_center);
      lcd.drawString(str_TS_Points, lcd.width() / 2, (lcd.height() / 2) - 10);

      sprintf(str_TS_Points, "TS Y : %-3s", String(touch_last_y));
      lcd.setTextDatum(textdatum_t::middle_center);
      lcd.drawString(str_TS_Points, lcd.width() / 2, (lcd.height() / 2) + 10);
    }
  }

  delay(15);
}
