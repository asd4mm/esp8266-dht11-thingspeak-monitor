#include <ESP8266WiFi.h>
#include <ESP8266mDNS.h>
#include <WiFiUdp.h>
#include <ArduinoOTA.h>
#include <DHT.h>
#include <ThingSpeak.h>

// 1. Konfigurasi Wi-Fi
const char* ssid = "NAMA_WIFI_KAMU";
const char* password = "PASSWORD_WIFI_KAMU";

// 2. Konfigurasi ThingSpeak
unsigned long myChannelNumber = 1234567; // Ganti dengan Channel ID kamu
const char* myWriteAPIKey = "API_KEY_KAMU"; // Ganti dengan Write API Key kamu

// 3. Konfigurasi Sensor DHT11
#define DHTPIN D4
#define DHTTYPE DHT11
DHT dht(DHTPIN, DHTTYPE);

// 4. Konfigurasi Versi Firmware & Interval Kirim
const char* firmwareVersion = "v1.0";
float versionNumber = 1.0;
unsigned long lastSendTime = 0;
const unsigned long sendInterval = 5000; // Interval 5 detik (5000 ms)

WiFiClient client;

void setup() {
  Serial.begin(115200);
  dht.begin();

  // Koneksi ke Wi-Fi
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.print("Menghubungkan ke Wi-Fi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWi-Fi Terhubung!");
  Serial.print("IP Address ESP8266: ");
  Serial.println(WiFi.localIP());

  // Inisialisasi ThingSpeak
  ThingSpeak.begin(client);

  // Konfigurasi & Mulai Layanan OTA
  ArduinoOTA.setHostname("ESP8266-Suhu-Kelas");
  ArduinoOTA.onStart([]() {
    Serial.println("Memulai pembaruan firmware OTA...");
  });
  ArduinoOTA.onEnd([]() {
    Serial.println("\nPembaruan OTA selesai!");
  });
  ArduinoOTA.onError([](ota_error_t error) {
    Serial.printf("Error OTA[%u]\n", error);
  });
  ArduinoOTA.begin();

  Serial.print("Sistem aktif dengan Firmware: ");
  Serial.println(firmwareVersion);
}

void loop() {
  // Selalu dengarkan permintaan update OTA lewat jaringan
  ArduinoOTA.handle();

  // Cek apakah sudah waktunya mengirim data sesuai interval
  unsigned long currentMillis = millis();
  if (currentMillis - lastSendTime >= sendInterval) {
    lastSendTime = currentMillis;

    float suhu = dht.readTemperature();

    if (isnan(suhu)) {
      Serial.println("Gagal membaca sensor DHT11!");
      return;
    }

    Serial.print("[");
    Serial.print(firmwareVersion);
    Serial.print("] Suhu terbaca: ");
    Serial.print(suhu);
    Serial.println(" °C");

    // Siapkan data ke Field 1 (Suhu) dan Field 2 (Versi Firmware)
    ThingSpeak.setField(1, suhu);
    ThingSpeak.setField(2, versionNumber);

    int responseCode = ThingSpeak.writeFields(myChannelNumber, myWriteAPIKey);
    if (responseCode == 200) {
      Serial.println("Data berhasil dikirim ke ThingSpeak (200 OK).");
    } else {
      Serial.print("Gagal mengirim data. Kode HTTP: ");
      Serial.println(responseCode);
    }
  }
}
