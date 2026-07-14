#include <WiFi.h>
#include <esp_now.h>
#include <Wire.h>
#include <Adafruit_Sensor.h>
#include <Adafruit_BME280.h>

// Zdefiniuj strukturę danych do wysyłki
typedef struct struct_message {
  float temperature;
  float humidity;
  float pressure;
  int instance;
} struct_message;

struct_message myData;

// --- ZMIEŃ NA MAC ADRES ODBIORNIKA (ESP32-S3) ---
//28:84:85:8a:0d:b4
uint8_t broadcastAddress[] = {0x28, 0x84, 0x85, 0x8a, 0x0d, 0xb4};

Adafruit_BME280 bme;
int consecutive_messages = 0;

// Callback po wysłaniu danych
void OnDataSent(const uint8_t *mac_addr, esp_now_send_status_t status) {
  Serial.print("\r\nStatus wysyłania ostatniego pakietu:\t");
  Serial.println(status == ESP_NOW_SEND_SUCCESS ? "Sukces" : "Porażka");
}

void setup() {
  Serial.begin(115200);
  
  // Inicjalizacja BME280
  if (!bme.begin(0x76)) {
    Serial.println("Nie znaleziono czujnika BME280!");
    while (1);
  }

  // Inicjalizacja ESP-NOW
  WiFi.mode(WIFI_STA);
  if (esp_now_init() != ESP_OK) {
    Serial.println("Błąd inicjalizacji ESP-NOW");
    return;
  }
  
  esp_now_register_send_cb(OnDataSent);
  
  // Dodanie peer'a (odbiornika)
  esp_now_peer_info_t peerInfo;
  memcpy(peerInfo.peer_addr, broadcastAddress, 6);
  peerInfo.channel = 0;  
  peerInfo.encrypt = false;
  
  if (esp_now_add_peer(&peerInfo) != ESP_OK){
    Serial.println("Błąd dodawania peer'a");
    return;
  }
}

void loop() {
  consecutive_messages++;
  
  // Odczyt danych z czujnika
  myData.temperature = bme.readTemperature();
  myData.humidity = bme.readHumidity();
  myData.pressure = bme.readPressure() / 100.0F; // hPa
  myData.instance = consecutive_messages;
  
  // Wysyłka danych
  esp_now_send(broadcastAddress, (uint8_t *) &myData, sizeof(myData));
  
  delay(2000); // Wysyłaj co 2 sekundy
}
