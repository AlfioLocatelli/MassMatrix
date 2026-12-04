/*********
  Rui Santos & Sara Santos - Random Nerd Tutorials
  Complete project details at https://RandomNerdTutorials.com/esp-now-many-to-one-esp32/
  Permission is hereby granted, free of charge, to any person obtaining a copy of this software and associated documentation files.
  The above copyright notice and this permission notice shall be included in all copies or substantial portions of the Software.
*********/
#define PROJECT_DEF 1  // If you have imported a generated EZZ studio project enable this

#include <esp_now.h>
#include <WiFi.h>
#include <Arduino_GFX_Library.h>
#include "touch.h"
#include <lvgl.h>
#if PROJECT_DEF
#include "ui.h"
#include "images.h"
#endif

//void my_print(lv_log_level level, const char *buf);

#define GFX_BL 2
Arduino_ESP32RGBPanel *rgbpanel = new Arduino_ESP32RGBPanel(
  41 /* DE */, 40 /* VSYNC */, 39 /* HSYNC */, 42 /* PCLK */,
  14 /* R0 */, 21 /* R1 */, 47 /* R2 */, 48 /* R3 */, 45 /* R4 */,
  9 /* G0 */, 46 /* G1 */, 3 /* G2 */, 8 /* G3 */, 16 /* G4 */, 1 /* G5 */,
  15 /* B0 */, 7 /* B1 */, 6 /* B2 */, 5 /* B3 */, 4 /* B4 */,
  0 /* hsync_polarity */, 180 /* hsync_front_porch */, 30 /* hsync_pulse_width */, 16 /* hsync_back_porch */,
  0 /* vsync_polarity */, 12 /* vsync_front_porch */, 13 /* vsync_pulse_width */, 10 /* vsync_back_porch */);
Arduino_RGB_Display *gfx = new Arduino_RGB_Display(
  800 /* width */, 480 /* height */, rgbpanel, 0 /* rotation */, true /* auto_flush */);

// ===== BUFFER LVGL =====
// buffer per ~40 righe (compromesso RAM/prestazioni)
static lv_draw_buf_t draw_buf;
static uint8_t buf[800 * 40 * 2]; // RGB565 = 2 byte per pixel

static uint32_t my_tick_cb(void)
{
  return millis();
}
// ===== FLUSH CALLBACK =====
// LVGL chiama questa funzione quando deve disegnare sul display
void my_disp_flush(lv_display_t *disp, const lv_area_t *area, uint8_t *px_map)
{
  // calcolo dimensioni area da aggiornare
  uint32_t w = area->x2 - area->x1 + 1;
  uint32_t h = area->y2 - area->y1 + 1;

  // invio dei pixel al display tramite Arduino_GFX
  gfx->draw16bitRGBBitmap(area->x1, area->y1, (uint16_t *)px_map, w, h);

  // NOTIFICA A LVGL CHE HA FINITO
  lv_display_flush_ready(disp);
}
// Structure example to receive data
// Must match the sender structure
typedef struct struct_message {
  int id; // must be unique for each sender board
  int mV;
  int Load1;
  int Load2;
  int Load3;
  int Load4;
} struct_message;

//void my_print(lv_log_level level, const char *buf)
//{
//  LV_UNUSED(level)
//Serial.println(buf);
//  Serial.flush();
//}

// Create a struct_message called myData
struct_message myData;

// Create a structure to hold the readings from each board
struct_message board1;
struct_message board2;
struct_message board3;
struct_message board4;

// Create an array with all the structures
struct_message boardsStruct[4] = {board1, board2, board3, board4};

// callback function that will be executed when data is received
void OnDataRecv(const uint8_t * mac_addr, const uint8_t *incomingData, int len) {
  char macStr[18];
  Serial.print("Packet received from: ");
  snprintf(macStr, sizeof(macStr), "%02x:%02x:%02x:%02x:%02x:%02x",
           mac_addr[0], mac_addr[1], mac_addr[2], mac_addr[3], mac_addr[4], mac_addr[5]);
  Serial.println(macStr);
  memcpy(&myData, incomingData, sizeof(myData));
  Serial.printf("Board ID %u: %u bytes\n", myData.id, len);
  // Update the structures with the new incoming data
  boardsStruct[myData.id - 1].Load1 = myData.Load1;
  boardsStruct[myData.id - 1].Load2 = myData.Load2;
  boardsStruct[myData.id - 1].Load3 = myData.Load3;
  boardsStruct[myData.id - 1].Load4 = myData.Load4;
  boardsStruct[myData.id - 1].mV = myData.mV;
  Serial.printf("Load1 value: %d \n", boardsStruct[myData.id - 1].Load1);
  Serial.printf("Load2 value: %d \n", boardsStruct[myData.id - 1].Load2);
  Serial.printf("Load3 value: %d \n", boardsStruct[myData.id - 1].Load3);
  Serial.printf("Load4 value: %d \n", boardsStruct[myData.id - 1].Load4);
  Serial.printf("mV value: %d \n", boardsStruct[myData.id - 1].mV);
  Serial.println();
}

void setup() {
  //Initialize Serial Monitor
  Serial.begin(115200);
  Serial.println("Arduino_GFX + LGVL Example");
  // Init Display
  if (!gfx->begin())
  {
    Serial.println("gfx->begin() failed!");
  }
  // Backlight
  pinMode(GFX_BL, OUTPUT);
  digitalWrite(GFX_BL, HIGH);
  // Init Touch
  touch_init();
  // ===== INIT LVGL =====
  lv_init();
  // collega il tempo a LVGL
  lv_tick_set_cb(my_tick_cb);

  // ===== CREA DISPLAY LVGL =====
  lv_display_t *disp = lv_display_create(800, 480);

  // ===== INIZIALIZZA BUFFER =====
  // width, height (righe), formato, stride, buffer, size
  lv_draw_buf_init(&draw_buf,
                   800,                      // larghezza display
                   40,                       // numero righe bufferizzate
                   LV_COLOR_FORMAT_RGB565,  // formato colore
                   800 * 2,                  // stride (byte per riga)
                   buf,                      // buffer
                   sizeof(buf));             // dimensione totale buffer

  // ===== COLLEGA BUFFER A LVGL =====
  lv_display_set_draw_buffers(disp, &draw_buf, NULL);

  // ===== COLLEGA FLUSH CALLBACK =====
  lv_display_set_flush_cb(disp, my_disp_flush);

  // ===== INIZIALIZZA UI (SquareLine) =====
  // DEVE essere DOPO init LVGL display
  ui_init();
  //delay(100);
  //gfx->fillScreen(RGB565_BLACK);
  //Set device as a Wi-Fi Station
  WiFi.mode(WIFI_STA);

  // DEMO display output
  //gfx->setCursor(10, 10);
  //gfx->setTextColor(RGB565_RED);
  //gfx->println("Hello World!");
  //delay(1000); // 5 seconds

  //Init ESP-NOW
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }
  // Once ESPNow is successfully Init, we will register for recv CB to
  // get recv packer info
  esp_now_register_recv_cb(esp_now_recv_cb_t(OnDataRecv));
}

void loop() {
  // Acess the variables for each board
  int board1X1 = boardsStruct[0].Load1;
  int board1X2 = boardsStruct[0].Load2;
  int board1X3 = boardsStruct[0].Load3;
  int board1X4 = boardsStruct[0].Load4;
  
  int board2X1 = boardsStruct[1].Load1;
  int board2X2 = boardsStruct[1].Load2;
  int board2X3 = boardsStruct[1].Load3;
  int board2X4 = boardsStruct[1].Load4;

  int board3X1 = boardsStruct[2].Load1;
  int board3X2 = boardsStruct[2].Load2;
  int board3X3 = boardsStruct[2].Load3;
  int board3X4 = boardsStruct[2].Load4;

  int board4X1 = boardsStruct[3].Load1;
  int board4X2 = boardsStruct[3].Load2;
  int board4X3 = boardsStruct[3].Load3;
  int board4X4 = boardsStruct[3].Load4;
  //delay(200);
  if (touch_has_signal()) {
    if (touch_touched()) {
      Serial.printf("TS X : %-3s  TS Y : %-3s\n", String(touch_last_x), String(touch_last_y));
      gfx->setCursor(gfx->width() / 2, gfx->height() / 2);
    }
  }
  //Serial.println(board1X1);
  lv_timer_handler();
  // evita saturazione CPU e rende stabile il loop
  delay(5);
}
