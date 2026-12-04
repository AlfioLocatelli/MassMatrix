#include <Arduino_GFX_Library.h>
#include "touch.h"
#include <lvgl.h>
#include "ui.h"
#include "images.h"

// ===== PIN BACKLIGHT =====
#define GFX_BL 2

// ===== CONFIGURAZIONE RGB PANEL =====
Arduino_ESP32RGBPanel *rgbpanel = new Arduino_ESP32RGBPanel(
  41 /* DE */, 40 /* VSYNC */, 39 /* HSYNC */, 42 /* PCLK */,
  14 /* R0 */, 21 /* R1 */, 47 /* R2 */, 48 /* R3 */, 45 /* R4 */,
  9 /* G0 */, 46 /* G1 */, 3 /* G2 */, 8 /* G3 */, 16 /* G4 */, 1 /* G5 */,
  15 /* B0 */, 7 /* B1 */, 6 /* B2 */, 5 /* B3 */, 4 /* B4 */,
  0 /* hsync_polarity */, 180 /* hsync_front_porch */, 30 /* hsync_pulse_width */, 16 /* hsync_back_porch */,
  0 /* vsync_polarity */, 12 /* vsync_front_porch */, 13 /* vsync_pulse_width */, 10 /* vsync_back_porch */
);

// ===== DISPLAY OBJECT =====
// auto_flush DISABILITATO → LVGL gestisce il rendering
Arduino_RGB_Display *gfx = new Arduino_RGB_Display(
  800 /* width */, 480 /* height */, rgbpanel, 0 /* rotation */, false /* auto_flush */
);

// ===== BUFFER LVGL =====
// buffer per ~40 righe (compromesso RAM/prestazioni)
static lv_draw_buf_t draw_buf;
static uint8_t buf[800 * 40 * 2]; // RGB565 = 2 byte per pixel

// ===== TICK LVGL =====
// LVGL usa questa funzione per sapere il tempo (millisecondi)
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

void setup(void)
{
  Serial.begin(115200);
  Serial.println("LVGL + Arduino_GFX START");

  // ===== INIT DISPLAY =====
  if (!gfx->begin())
  {
    Serial.println("gfx->begin() failed!");
  }

  // ===== BACKLIGHT ON =====
  pinMode(GFX_BL, OUTPUT);
  digitalWrite(GFX_BL, HIGH);

  // ===== INIT TOUCH (NON ANCORA COLLEGATO A LVGL) =====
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
}

void loop()
{
  // ===== EVENTUALE DEBUG TOUCH (DISABILITATO) =====
  // if (touch_has_signal()) {
  //   if (touch_touched()) {
  //     Serial.printf("TS X : %-3s  TS Y : %-3s\n",
  //                   String(touch_last_x),
  //                   String(touch_last_y));
  //   }
  // }

  // ===== DEBUG GRAFICO (DISABILITATO) =====
  // gfx->setCursor(random(gfx->width()), random(gfx->height()));
  // gfx->setTextColor(random(0xffff), random(0xffff));
  // gfx->setTextSize(random(6), random(6), random(2));
  // gfx->println("Hello World!");

  // ===== LVGL TASK HANDLER =====
  // gestisce:
  // - rendering UI
  // - animazioni
  // - eventi
  // - input (quando lo collegherai)
  lv_timer_handler();

  // ===== PICCOLO DELAY =====
  // evita saturazione CPU e rende stabile il loop
  delay(5);
}
