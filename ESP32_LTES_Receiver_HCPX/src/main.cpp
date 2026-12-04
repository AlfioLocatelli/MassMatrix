#include <Arduino.h>
#include <WiFi.h>
#include <esp_now.h>
#include <Arduino_GFX_Library.h>
#include <lvgl.h>
#include <freertos/FreeRTOS.h>
#include <freertos/queue.h>

#include "touch.h"
#include "ui.h"
#include "images.h"

#define GFX_BL 2

Arduino_ESP32RGBPanel *rgbpanel = nullptr;
Arduino_RGB_Display *gfx = nullptr;

static lv_draw_buf_t draw_buf;
static uint8_t draw_buffer[800 * 40 * 2];

struct struct_message {
  int id;
  int mV;
  int Load1;
  int Load2;
  int Load3;
  int Load4;
};

static struct_message boardsStruct[4]{};
static QueueHandle_t loadUpdateQueue = nullptr;

static uint32_t my_tick_cb() {
  return millis();
}

static void my_disp_flush(lv_display_t *disp,
                          const lv_area_t *area,
                          uint8_t *px_map) {
  const uint32_t width = area->x2 - area->x1 + 1;
  const uint32_t height = area->y2 - area->y1 + 1;
  gfx->draw16bitRGBBitmap(area->x1, area->y1,
                          reinterpret_cast<uint16_t *>(px_map),
                          width, height);
  lv_display_flush_ready(disp);
}

#if ESP_ARDUINO_VERSION_MAJOR >= 3
static void OnDataRecv(const esp_now_recv_info_t *info,
                       const uint8_t *incomingData,
                       int len) {
  const uint8_t *mac_addr = info->src_addr;
#else
static void OnDataRecv(const uint8_t *mac_addr,
                       const uint8_t *incomingData,
                       int len) {
#endif
  char macStr[18];
  snprintf(macStr, sizeof(macStr), "%02x:%02x:%02x:%02x:%02x:%02x",
           mac_addr[0], mac_addr[1], mac_addr[2],
           mac_addr[3], mac_addr[4], mac_addr[5]);
  Serial0.printf("Packet received from: %s\n", macStr);

  if (len != sizeof(struct_message)) {
    Serial0.printf("Invalid ESP-NOW packet size: %d (expected %u)\n",
                   len, static_cast<unsigned>(sizeof(struct_message)));
    return;
  }

  struct_message receivedData;
  memcpy(&receivedData, incomingData, sizeof(receivedData));
  if (receivedData.id < 1 || receivedData.id > 4) {
    Serial0.printf("Invalid board ID: %d\n", receivedData.id);
    return;
  }

  struct_message &board = boardsStruct[receivedData.id - 1];
  board = receivedData;
  xQueueOverwrite(loadUpdateQueue, &board);

  Serial0.printf("Board ID %d: %d bytes\n", receivedData.id, len);
  Serial0.printf("Load1 value: %d\n", board.Load1);
  Serial0.printf("Load2 value: %d\n", board.Load2);
  Serial0.printf("Load3 value: %d\n", board.Load3);
  Serial0.printf("Load4 value: %d\n", board.Load4);
  Serial0.printf("mV value: %d\n\n", board.mV);
}

void setup() {
  Serial0.begin(115200, SERIAL_8N1, 44, 43);
  Serial0.println("Sketch entered setup");
  Serial0.flush();

  pinMode(GFX_BL, OUTPUT);
  digitalWrite(GFX_BL, HIGH);
  rgbpanel = new Arduino_ESP32RGBPanel(
    41, 40, 39, 42,
    14, 21, 47, 48, 45,
    9, 46, 3, 8, 16, 1,
    15, 7, 6, 5, 4,
    0, 180, 30, 16,
    0, 12, 13, 10);
  gfx = new Arduino_RGB_Display(800, 480, rgbpanel, 0, true);

  if (!rgbpanel || !gfx) {
    Serial0.println("Display allocation failed; stopping.");
    while (true) {
      delay(1000);
    }
  }

  Serial0.println("Initializing RGB display...");
  const bool displayReady = gfx->begin();
  Serial0.printf("RGB display initialization: %s\n",
                 displayReady ? "OK" : "FAILED");
  if (!displayReady) {
    Serial0.println("Display initialization failed; stopping.");
    while (true) {
      delay(1000);
    }
  }
  gfx->fillScreen(0x001F);
  delay(500);

  touch_init();

  lv_init();
  lv_tick_set_cb(my_tick_cb);

  lv_display_t *disp = lv_display_create(800, 480);
  lv_draw_buf_init(&draw_buf,
                   800,
                   40,
                   LV_COLOR_FORMAT_RGB565,
                   800 * 2,
                   draw_buffer,
                   sizeof(draw_buffer));
  lv_display_set_draw_buffers(disp, &draw_buf, nullptr);
  lv_display_set_flush_cb(disp, my_disp_flush);
  ui_init();

  loadUpdateQueue = xQueueCreate(1, sizeof(struct_message));
  if (loadUpdateQueue == nullptr) {
    Serial0.println("Error creating load update queue");
    while (true) {
      delay(1000);
    }
  }

  WiFi.mode(WIFI_STA);
  Serial0.print("Receiver MAC: ");
  Serial0.println(WiFi.macAddress());

  if (esp_now_init() != ESP_OK) {
    Serial0.println("Error initializing ESP-NOW");
    return;
  }

  if (esp_now_register_recv_cb(OnDataRecv) != ESP_OK) {
    Serial0.println("Error registering ESP-NOW receive callback");
    return;
  }

  Serial0.println("ESP-NOW receiver ready");
}

void loop() {
  struct_message updatedData;
  if (xQueueReceive(loadUpdateQueue, &updatedData, 0) == pdTRUE) {
    ui_set_load_values(updatedData.Load1, updatedData.Load2,
                       updatedData.Load3, updatedData.Load4);
  }

  if (touch_has_signal() && touch_touched()) {
    Serial0.printf("Touch X: %d  Y: %d\n", touch_last_x, touch_last_y);
  }

  ui_tick();
  lv_timer_handler();
  delay(5);
}
