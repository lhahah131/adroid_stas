/**
 * Arduino / ESP32 / ESP8266 Code untuk Mengirim Data Sensor ke Server Node.js
 * 
 * Pustaka yang diperlukan (bisa dicari di Arduino Library Manager):
 * 1. "DHT sensor library" oleh Adafruit (untuk sensor suhu DHT11 / DHT22)
 * 2. "Adafruit Unified Sensor" oleh Adafruit
 */

// Otomatis memilih library WiFi berdasarkan jenis Board (ESP8266 / ESP32)
#if defined(ESP8266)
#include <ESP8266WiFi.h>
#include <ESP8266HTTPClient.h>
#elif defined(ESP32)
#include <WiFi.h>
#include <HTTPClient.h>
#endif

#include <DHT.h>

// ==========================================
// KONDIGURASI WI-FI & SERVER
// ==========================================
const char* ssid = "telkomuniversity.ac.id"; // Nama Wi-Fi Anda
const char* password = "PASSWORD_WIFI_ANDA"; // Password Wi-Fi Anda (Kosongkan "" jika open network)

// URL Server Node.js Anda dengan IP laptop
const char* serverUrl = "http://10.20.112.0:4000/api/sensor";

// ==========================================
// KONFIGURASI SENSOR DHT
// ==========================================
#define DHTPIN 4          // Pin DATA DHT terhubung ke GPIO 4 (D4)
#define DHTTYPE DHT11     // Ubah menjadi DHT22 jika Anda menggunakan sensor DHT22
DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(115200);
  dht.begin();

  // Koneksi ke Wi-Fi
  Serial.print("Menghubungkan ke Wi-Fi");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("");
  Serial.print("Terhubung! IP ESP: ");
  Serial.println(WiFi.localIP());
}

void loop() {
  // Mengirim data setiap 5 detik
  delay(5000);

  if (WiFi.status() == WL_CONNECTED) {
    // Membaca data dari sensor DHT
    float h = dht.readHumidity();
    float t = dht.readTemperature();

    // Jika pembacaan sensor gagal (misal sensor belum dipasang/kabel longgar)
    if (isnan(h) || isnan(t)) {
      Serial.println("Gagal membaca sensor DHT. Mengirim data simulasi...");
      // Membuat data simulasi acak agar tetap bisa dicoba tanpa sensor fisik
      t = random(240, 350) / 10.0; // Simulasi suhu: 24.0°C - 35.0°C
      h = random(550, 800) / 10.0; // Simulasi kelembaban: 55.0% - 80.0%
    }

    WiFiClient client;
    HTTPClient http;

    // Mulai koneksi HTTP ke URL Server
    http.begin(client, serverUrl);
    
    // Tambahkan header JSON
    http.addHeader("Content-Type", "application/json");

    // Membuat JSON Payload: {"temperature": xx.x, "humidity": yy.y}
    String jsonPayload = "{\"temperature\":" + String(t) + ",\"humidity\":" + String(h) + "}";

    Serial.print("Mengirim ke Server -> ");
    Serial.println(jsonPayload);

    // Mengirim HTTP POST Request
    int httpResponseCode = http.POST(jsonPayload);

    if (httpResponseCode > 0) {
      String response = http.getString();
      Serial.print("HTTP Response Code: ");
      Serial.println(httpResponseCode);
      Serial.print("Server Response   : ");
      Serial.println(response);
    } else {
      Serial.print("Gagal mengirim POST. Error code: ");
      Serial.println(http.errorToString(httpResponseCode).c_str());
    }

    // Tutup koneksi
    http.end();
  } else {
    Serial.println("Koneksi Wi-Fi terputus!");
  }
}
