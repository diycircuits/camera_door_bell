#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"
#include "esp_camera.h"
#include <UniversalTelegramBot.h>
#include <ArduinoJson.h>

const char* ssid = "Warade";
const char* password = "Pass@123";

// Telegram Bot Credentials
String BOTtoken = "7759630683:AAEksUStWBrNHLNW_Uesre11GBaiGPXMEGU";
String CHAT_IDS[] = {"741283985", "6479231464"}; // Multiple chat IDs supported
const int MAX_CHAT_IDS = sizeof(CHAT_IDS) / sizeof(CHAT_IDS[0]);

bool sendPhoto = false;
WiFiClientSecure clientTCP;
UniversalTelegramBot bot(BOTtoken, clientTCP);

#define FLASH_LED_PIN 4
#define BUZZER_PIN 15
#define RELAY_PIN 12
#define PUSH_SWITCH_PIN 13

volatile bool buttonPressed = false;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 30;

// ESP32-CAM Configuration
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

void IRAM_ATTR buttonISR() {
  if (millis() - lastDebounceTime > debounceDelay) {
    buttonPressed = true;
    lastDebounceTime = millis();
  }
}

void configInitCamera() {
  camera_config_t config;
  config.ledc_channel = LEDC_CHANNEL_0;
  config.ledc_timer = LEDC_TIMER_0;
  config.pin_d0 = Y2_GPIO_NUM;
  config.pin_d1 = Y3_GPIO_NUM;
  config.pin_d2 = Y4_GPIO_NUM;
  config.pin_d3 = Y5_GPIO_NUM;
  config.pin_d4 = Y6_GPIO_NUM;
  config.pin_d5 = Y7_GPIO_NUM;
  config.pin_d6 = Y8_GPIO_NUM;
  config.pin_d7 = Y9_GPIO_NUM;
  config.pin_xclk = XCLK_GPIO_NUM;
  config.pin_pclk = PCLK_GPIO_NUM;
  config.pin_vsync = VSYNC_GPIO_NUM;
  config.pin_href = HREF_GPIO_NUM;
  config.pin_sccb_sda = SIOD_GPIO_NUM;
  config.pin_sccb_scl = SIOC_GPIO_NUM;
  config.pin_pwdn = PWDN_GPIO_NUM;
  config.pin_reset = RESET_GPIO_NUM;
  config.xclk_freq_hz = 20000000;
  config.pixel_format = PIXFORMAT_JPEG;
  config.grab_mode = CAMERA_GRAB_LATEST;

  if (psramFound()) {
    config.frame_size = FRAMESIZE_UXGA;
    config.jpeg_quality = 12;
    config.fb_count = 1;
  } else {
    config.frame_size = FRAMESIZE_SVGA;
    config.jpeg_quality = 15;
    config.fb_count = 1;
  }

  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x\n", err);
    ESP.restart();
  }
}

String sendPhotoTelegram(String chat_id) {
  const char* server = "api.telegram.org";
  camera_fb_t *fb = esp_camera_fb_get();
  if (!fb) {
    Serial.println("Camera capture failed");
    return "Camera capture failed";
  }

  if (!clientTCP.connect(server, 443)) {
    Serial.println("Connection to Telegram failed!");
    return "Failed to connect";
  }

  String head = "--boundary\r\n"
                "Content-Disposition: form-data; name=\"chat_id\"\r\n\r\n" + chat_id + "\r\n"
                "--boundary\r\n"
                "Content-Disposition: form-data; name=\"photo\"; filename=\"image.jpg\"\r\n"
                "Content-Type: image/jpeg\r\n\r\n";

  String tail = "\r\n--boundary--\r\n";

  clientTCP.println("POST /bot" + BOTtoken + "/sendPhoto HTTP/1.1");
  clientTCP.println("Host: " + String(server));
  clientTCP.println("Content-Type: multipart/form-data; boundary=boundary");
  clientTCP.println("Content-Length: " + String(head.length() + fb->len + tail.length()));
  clientTCP.println();
  clientTCP.print(head);

  clientTCP.write(fb->buf, fb->len);
  clientTCP.print(tail);

  esp_camera_fb_return(fb);
  clientTCP.stop();

  return "Photo sent";
}

void sendPhotoToAllChats() {
  for (int i = 0; i < MAX_CHAT_IDS; i++) {
    sendPhotoTelegram(CHAT_IDS[i]);
  }
}

void handleNewMessages(int numNewMessages) {
  for (int i = 0; i < numNewMessages; i++) {
    String chat_id = bot.messages[i].chat_id;
    String text = bot.messages[i].text;
    
    bool authorized = false;
    for (int j = 0; j < MAX_CHAT_IDS; j++) {
      if (chat_id == CHAT_IDS[j]) {
        authorized = true;
        break;
      }
    }

    if (!authorized) {
      bot.sendMessage(chat_id, "Unauthorized user", "");
      continue;
    }

    if (text == "/start") {
      bot.sendMessage(chat_id, "Commands: \n/photo - Capture Image\n/open - Open Door\n/close - Close Door", "");
    } else if (text == "/photo") {
      sendPhotoTelegram(chat_id);
    } else if (text == "/open") {
      digitalWrite(RELAY_PIN, HIGH);
      bot.sendMessage(chat_id, "Door Opened", "");
    } else if (text == "/close") {
      digitalWrite(RELAY_PIN, LOW);
      bot.sendMessage(chat_id, "Door Closed", "");
    }
  }
}

void setup() {
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);
  Serial.begin(115200);

  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(RELAY_PIN, OUTPUT);
  pinMode(FLASH_LED_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);
  pinMode(PUSH_SWITCH_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PUSH_SWITCH_PIN), buttonISR, FALLING);

  configInitCamera();
  WiFi.begin(ssid, password);
  clientTCP.setCACert(TELEGRAM_CERTIFICATE_ROOT);

  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(300);
  }
  Serial.println("\nConnected!");
}

void loop() {
  if (buttonPressed) {
    buttonPressed = false;
    digitalWrite(BUZZER_PIN, HIGH);
    delay(200);
    digitalWrite(BUZZER_PIN, LOW);
    sendPhotoToAllChats();
  }

  int numNewMessages = bot.getUpdates(bot.last_message_received + 1);
  if (numNewMessages) {
    handleNewMessages(numNewMessages);
  }
}
