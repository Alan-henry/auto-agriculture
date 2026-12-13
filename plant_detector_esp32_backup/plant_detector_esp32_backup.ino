#include "esp_camera.h"
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <ArduinoJson.h>
#include "Base64.h"

// ==========================
// 🔧 CAMERA PIN CONFIG (AI Thinker)
// ==========================
#define PWDN_GPIO_NUM     32
#define RESET_GPIO_NUM    -1
#define XCLK_GPIO_NUM      0
#define SIOD_GPIO_NUM     26
#define SIOC_GPIO_NUM     27

#define Y9_GPIO_NUM       35
#define Y8_GPIO_NUM       34
#define Y7_GPIO_NUM       39
#define Y6_GPIO_NUM       36
#define Y5_GPIO_NUM       21
#define Y4_GPIO_NUM       19
#define Y3_GPIO_NUM       18
#define Y2_GPIO_NUM        5
#define VSYNC_GPIO_NUM    25
#define HREF_GPIO_NUM     23
#define PCLK_GPIO_NUM     22

#define PLANT_SIGNAL_PIN 14  // GPIO14 connected to Arduino D8

// ==========================
// 🌐 Network & API Settings
// ==========================
const char* ssid = "Airtel_I cant breathe";
const char* password = "icantsavehim";

const char* host = "api.plant.id";
const int httpsPort = 443;
String endpoint = "https://plant.id/api/v3/identification";
String apiKey = "Ac2d0wwZmRvzBO0YAFUyurNpQsWYwMKsT9yRMSaWsfLMiPEFGv";

WiFiClientSecure client;

// ==========================
// 📸 Setup Camera
// ==========================
void startCamera() {
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer   = LEDC_TIMER_0;
  config.pin_d0       = Y2_GPIO_NUM;
  config.pin_d1       = Y3_GPIO_NUM;
  config.pin_d2       = Y4_GPIO_NUM;
  config.pin_d3       = Y5_GPIO_NUM;
  config.pin_d4       = Y6_GPIO_NUM;
  config.pin_d5       = Y7_GPIO_NUM;
  config.pin_d6       = Y8_GPIO_NUM;
  config.pin_d7       = Y9_GPIO_NUM;
  config.pin_xclk     = XCLK_GPIO_NUM;
  config.pin_pclk     = PCLK_GPIO_NUM;
  config.pin_vsync    = VSYNC_GPIO_NUM;
  config.pin_href     = HREF_GPIO_NUM;
  config.pin_sscb_sda = SIOD_GPIO_NUM;
  config.pin_sscb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn     = PWDN_GPIO_NUM;
  config.pin_reset    = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;

  if (psramFound()) {
    config.frame_size = FRAMESIZE_QVGA;
    config.jpeg_quality = 10;
    config.fb_count = 1;
  } else {
    config.frame_size = FRAMESIZE_QQVGA;
    config.jpeg_quality = 12;
    config.fb_count = 1;
  }

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x", err);
    return;
  }
}

// ==========================
// 🌱 Extract Plant Name
// ==========================
  void sendPlantSignal() {
  digitalWrite(PLANT_SIGNAL_PIN, HIGH);  // tell Arduino to stop
  delay(5000);                           // hold HIGH for 5 seconds
  digitalWrite(PLANT_SIGNAL_PIN, LOW);   // reset signal
  }

void printPlantNameOnly(String response) {
  DynamicJsonDocument doc(32768);
  DeserializationError error = deserializeJson(doc, response);
  
  if (error) {
    Serial.println("❌ JSON parse failed");
    return;
  }

  const char* plantName = doc["result"]["classification"]["suggestions"][0]["name"];

  if (plantName) 
  {
    Serial.print("🌿 Plant name: ");
    Serial.println(plantName);
  } 
  else {
    Serial.println("⚠️ No plant name found in response.");
  }
}

// ==========================
// 🚀 Identify Plant
// ==========================
void identifyPlant() {
  camera_fb_t* fb = esp_camera_fb_get();
  if (!fb) {
    Serial.println("Camera capture failed");
    return;
  }

  String imageBase64 = base64::encode(fb->buf, fb->len);
  esp_camera_fb_return(fb);

  String jsonBody = "{\"images\": [\"" + imageBase64 + "\"],"
                    "\"classification_level\": \"species\","
                    "\"health\": \"auto\"}";

  client.setInsecure();
  Serial.println("Connecting to Plant.id...");

  if (!client.connect(host, httpsPort)) {
    Serial.println("❌ Connection failed!");
    return;
  }

  Serial.println("✅ Connected to Plant.id");

  client.println("POST " + endpoint + " HTTP/1.1");
  client.println("Host: " + String(host));
  client.println("Content-Type: application/json");
  client.println("Api-Key: " + apiKey);
  client.print("Content-Length: ");
  client.println(jsonBody.length());
  client.println();
  client.print(jsonBody);

  // Wait for headers
  while (client.connected()) {
    String line = client.readStringUntil('\n');
    if (line == "\r") break;
  }

  // Read JSON response
  String response = client.readString();
  Serial.println("🌿 Raw Response:");
  Serial.println(response);

  printPlantNameOnly(response); // ✅ Extract and show only name
}

// ==========================
// 🔄 Setup + Loop
// ==========================
void setup() {
  pinMode(PLANT_SIGNAL_PIN, OUTPUT);
  digitalWrite(PLANT_SIGNAL_PIN, LOW);
  Serial.begin(115200);
  Serial.println("\n🌱 Plant Identifier Starting...");

  WiFi.begin(ssid, password);
  Serial.print("Connecting to WiFi");
  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }
  Serial.println("\n✅ WiFi connected!");

  startCamera();
  identifyPlant();
}


void loop() {
  // nothing here
}
