#include <WiFi.h>
#include <HTTPClient.h>
#include "DHT.h"

#define DHTPIN 25
#define DHTTYPE DHT22
#define LDR_PIN 35
#define POT_PIN 33
#define MQ135_PIN 32

const char* ssid = "Wokwi-GUEST";
const char* password = "";

DHT dht(DHTPIN, DHTTYPE);

void setup() {
  Serial.begin(115200);
  dht.begin();

  Serial.println("Conectando a WiFi...");
  WiFi.begin(ssid, password);
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\nWiFi conectado!");
}

void loop() {
  delay(5000); // cada 5 segundos

  // --- Lectura de sensores ---
  float humedad = dht.readHumidity();          // % humedad relativa
  float temperatura = dht.readTemperature();   // °C temperatura ambiente

  int ldrValue = analogRead(LDR_PIN);          // valor ADC (0–4095)
  int potValue = analogRead(POT_PIN);          // valor ADC (0–4095)
  int gasValue = analogRead(MQ135_PIN);        // valor ADC (0–4095)

  // --- Conversión a unidades de referencia ---
  float luzLux = map(ldrValue, 0, 4095, 0, 1000);          // Lux aproximados (0–1000)
  float presion = map(potValue, 0, 4095, 0, 100);           // kPa simulados (0–100)
  float calidadAirePPM = map(gasValue, 0, 4095, 1000, 0);   // ppm (0 limpio, 1000 sucio)
  float pesoSimulado = random(7200, 7500) / 100.0;          // kg

  // --- Simulación del nivel de picazón ---
  float nivelPicazon = (temperatura - 25) * 1.5 +     // calor aumenta picazón
                       (50 - humedad) * 0.5 +         // aire seco aumenta picazón
                       (calidadAirePPM / 10.0);       // aire contaminado aumenta picazón

  // Control manual (potenciómetro)
  float controlManual = map(potValue, 0, 4095, 0, 100);
  nivelPicazon = (nivelPicazon + controlManual) / 2.0;

  float temperaturaCorporal = random(360, 391) / 10.0;

  // Normalizar entre 0–100
  if (nivelPicazon < 0) nivelPicazon = 0;
  if (nivelPicazon > 100) nivelPicazon = 100;

  // --- Envío de datos ---
  if (WiFi.status() == WL_CONNECTED) {
    HTTPClient http;
    http.begin("https://webhook.site/b704c2d1-6a20-4cd5-a3db-302a4a32a725"); 
    http.addHeader("Content-Type", "application/json");

    String payload = "{";
    payload += "\"humedad\": " + String(humedad, 2) + ",";             // %
    payload += "\"temperaturaAmbiente\": " + String(temperatura, 2) + ",";     // °C
    payload += "\"luz\": " + String(luzLux, 2) + ",";                  // Lux
    payload += "\"presion\": " + String(presion, 2) + ",";             // kPa
    payload += "\"calidadAire\": " + String(calidadAirePPM, 2) + ",";  // ppm
    payload += "\"peso\": " + String(pesoSimulado, 2) + ",";           // kg
    payload += "\"picazon\": " + String(nivelPicazon, 2) + ",";        // %
    payload += "\"temperaturaCorporal\": " + String(temperaturaCorporal);
    payload += "}";

    int httpResponseCode = http.POST(payload);

    Serial.print("Respuesta HTTP: ");
    Serial.println(httpResponseCode);
    Serial.println(payload);

    http.end();
  } else {
    Serial.println("WiFi desconectado, reconectando...");
    WiFi.begin(ssid, password);
  }
}
