#include <Arduino.h>
#include <esp_now.h>
#include <WiFi.h>
#include <HX711.h>

#define BOARD_ID 1
#define WIFI_SPEED 100
#define LOAD_CELL_RES 5

HX711 LC1;
HX711 LC2;
HX711 LC3;
HX711 LC4;

#define dataPin_LC1  19
#define clockPin_LC1 21
#define dataPin_LC2 5
#define clockPin_LC2 18
#define dataPin_LC3 16
#define clockPin_LC3 17
#define dataPin_LC4 15
#define clockPin_LC4 4

#define BUILT_IN_LED 2
#define Analog_IN 27

uint8_t broadcastAddress[] = {0x80, 0xb5, 0x4e, 0xd4, 0xda, 0x74};

typedef struct struct_message {
  int id;
  int mV;
  int Load1;
  int Load2;
  int Load3;
  int Load4;
} struct_message;

struct_message myData;
esp_now_peer_info_t peerInfo;

#if ESP_ARDUINO_VERSION_MAJOR >= 3
void OnDataSent(const wifi_tx_info_t *tx_info, esp_now_send_status_t status) {
#else
void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
#endif
  Serial.print("\r\nLast Packet Send Status:\t");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Delivery Success" : "Delivery Fail");
}

int Read_mV(int Input);

void setup() {
  Serial.begin(115200);
  pinMode(BUILT_IN_LED, OUTPUT);
  LC1.begin(dataPin_LC1, clockPin_LC1);
  LC1.set_scale(86.494698);
  LC1.set_offset(-79477);
  //LC2.begin(dataPin_LC2, clockPin_LC2);
  //LC2.set_scale(86.494698);
  //LC2.set_offset(-79477);
  //LC3.begin(dataPin_LC3, clockPin_LC3);
  //LC3.set_scale(86.494698);
  //LC3.set_offset(-79477);
  //LC4.begin(dataPin_LC4, clockPin_LC4);
  //LC4.set_scale(86.494698);
  //LC4.set_offset(-79477);
  LC1.tare();
  //LC2.tare();
  //LC3.tare();
  //LC4.tare();

  WiFi.mode(WIFI_STA);
  if (esp_now_init() != ESP_OK) {
    Serial.println("Error initializing ESP-NOW");
    return;
  }

  esp_now_register_send_cb(OnDataSent);

  memcpy(peerInfo.peer_addr, broadcastAddress, 6);
  peerInfo.channel = 0;
  peerInfo.encrypt = false;

  if (esp_now_add_peer(&peerInfo) != ESP_OK) {
    Serial.println("Failed to add peer");
    return;
  }
}

void loop() {
  myData.id = BOARD_ID;
  myData.mV = Read_mV(analogRead(Analog_IN));
  myData.Load1 = LC1.get_units(LOAD_CELL_RES);
  //myData.Load2 = LC2.get_units(LOAD_CELL_RES);
  //myData.Load3 = LC3.get_units(LOAD_CELL_RES);
  //myData.Load4 = LC4.get_units(LOAD_CELL_RES);

  esp_err_t result = esp_now_send(broadcastAddress, (uint8_t *)&myData, sizeof(myData));
  if (result == ESP_OK) {
    Serial.println("Sent with success");
  } else {
    Serial.println("Error sending the data");
  }
  delay(WIFI_SPEED);
}

int Read_mV(int Input) {
  float Voltage = Input * (3.3 / 4096);
  int out_mV = (int)(Voltage * 0.5 * 1000);
  return out_mV;
}
