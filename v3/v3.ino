#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include "soc/soc.h"
#include "soc/rtc_cntl_reg.h"
#include "esp_camera.h"
#include <UniversalTelegramBot.h>
#include <ArduinoJson.h>

// Wi-Fi credentials
const char* ssid = "A";
const char* password = "Pass@123";

// Telegram Bot Token
String BOTtoken = "7759630683:AAEksUStWBrNHLNW_Uesre11GBaiGPXMEGU";  // Replace with your Bot Token

// Maximum number of chat IDs
const int MAX_CHAT_IDS = 5;
String CHAT_IDS[MAX_CHAT_IDS] = {
  "741283985",  // First Chat ID
  "6479231464"  // Second Chat ID
  // Add more Chat IDs as needed
};

bool sendPhoto = false;

WiFiClientSecure clientTCP;
UniversalTelegramBot bot(BOTtoken, clientTCP);

// Pin definitions
#define FLASH_LED_PIN 4
#define BUZZER_PIN 15
#define RELAY_PIN 12
#define PUSH_SWITCH_PIN 13

bool flashState = LOW;

// Bot request delay (reduced for faster response)
int botRequestDelay = 500;  // Reduced from 1000ms to 500ms
unsigned long lastTimeBotRan;

// Camera pin configuration for AI Thinker ESP32-CAM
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

// Function to initialize the camera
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

  // Initialize with high specs if PSRAM is available
  if (psramFound()) {
    config.frame_size = FRAMESIZE_SVGA;  // Reduced resolution for faster processing
    config.jpeg_quality = 20;           // Lower quality for smaller image size
    config.fb_count = 1;
  } else {
    config.frame_size = FRAMESIZE_SVGA;  // Reduced resolution
    config.jpeg_quality = 20;            // Lower quality
    config.fb_count = 1;
  }

  // Initialize the camera
  esp_err_t err = esp_camera_init(&config);
  if (err != ESP_OK) {
    Serial.printf("Camera init failed with error 0x%x", err);
    delay(1000);
    ESP.restart();
  }
}

// Function to handle new messages from Telegram
void handleNewMessages(int numNewMessages) {
  for (int i = 0; i < numNewMessages; i++) {
    String chat_id = String(bot.messages[i].chat_id);
    bool authorized = false;

    // Check if the chat ID is authorized
    for (int j = 0; j < MAX_CHAT_IDS; j++) {
      if (chat_id == CHAT_IDS[j]) {
        authorized = true;
        break;
      }
    }

    if (!authorized) {
      bot.sendMessage(chat_id, "Unauthorized user", "");
    } else {
      String text = bot.messages[i].text;
      String from_name = bot.messages[i].from_name;

      if (text == "/start") {
        String welcome = "Welcome, " + from_name + "\n";
        welcome += "Use the following commands:\n";
        welcome += "/photo : Take a photo\n";
        welcome += "/flash : Toggle flash LED\n";
        welcome += "/open : Open the door\n";
        welcome += "/close : Close the door\n";
        bot.sendMessage(chat_id, welcome, "");
      } else if (text == "/flash") {
        flashState = !flashState;
        digitalWrite(FLASH_LED_PIN, flashState);
        bot.sendMessage(chat_id, "Flash toggled", "");
      } else if (text == "/photo") {
        sendPhoto = true;
        bot.sendMessage(chat_id, "Taking a photo...", "");
      } else if (text == "/open") {
        digitalWrite(RELAY_PIN, HIGH);
        bot.sendMessage(chat_id, "Door is open", "");
      } else if (text == "/close") {
        digitalWrite(RELAY_PIN, LOW);
        bot.sendMessage(chat_id, "Door is closed", "");
      }
    }
  }
}

// Function to send a photo to all authorized chats
void sendPhotoToAllChats() {
  for (int i = 0; i < MAX_CHAT_IDS; i++) {
    String chat_id = CHAT_IDS[i];
    sendPhotoTelegram(chat_id);
  }
}

// Function to send a photo to a specific chat ID
String sendPhotoTelegram(String chat_id) {
  const char* myDomain = "api.telegram.org";
  String getAll = "";
  String getBody = "";

  // Capture a photo
  camera_fb_t * fb = esp_camera_fb_get();
  if (!fb) {
    Serial.println("Camera capture failed");
    return "Camera capture failed";
  }

  // Connect to Telegram server
  if (clientTCP.connect(myDomain, 443)) {
    String head = "--RandomNerdTutorials\r\nContent-Disposition: form-data; name=\"chat_id\"; \r\n\r\n" + chat_id + "\r\n--RandomNerdTutorials\r\nContent-Disposition: form-data; name=\"photo\"; filename=\"esp32-cam.jpg\"\r\nContent-Type: image/jpeg\r\n\r\n";
    String tail = "\r\n--RandomNerdTutorials--\r\n";

    size_t imageLen = fb->len;
    size_t extraLen = head.length() + tail.length();
    size_t totalLen = imageLen + extraLen;

    clientTCP.println("POST /bot" + BOTtoken + "/sendPhoto HTTP/1.1");
    clientTCP.println("Host: " + String(myDomain));
    clientTCP.println("Content-Length: " + String(totalLen));
    clientTCP.println("Content-Type: multipart/form-data; boundary=RandomNerdTutorials");
    clientTCP.println();
    clientTCP.print(head);

    uint8_t *fbBuf = fb->buf;
    size_t fbLen = fb->len;
    for (size_t n = 0; n < fbLen; n += 1024) {
      if (n + 1024 < fbLen) {
        clientTCP.write(fbBuf, 1024);
        fbBuf += 1024;
      } else if (fbLen % 1024 > 0) {
        size_t remainder = fbLen % 1024;
        clientTCP.write(fbBuf, remainder);
      }
    }

    clientTCP.print(tail);
    esp_camera_fb_return(fb);

    // Wait for response
    int waitTime = 10000;  // 10-second timeout
    long startTimer = millis();
    boolean state = false;

    while ((startTimer + waitTime) > millis()) {
      while (clientTCP.available()) {
        char c = clientTCP.read();
        if (state) getBody += String(c);
        if (c == '\n') {
          if (getAll.length() == 0) state = true;
          getAll = "";
        } else if (c != '\r') {
          getAll += String(c);
        }
        startTimer = millis();
      }
      if (getBody.length() > 0) break;
    }
    clientTCP.stop();
    Serial.println(getBody);
  } else {
    getBody = "Connection to api.telegram.org failed.";
    Serial.println(getBody);
  }
  return getBody;
}

// Interrupt Service Routine for the push button
volatile bool buttonPressed = false;
unsigned long lastDebounceTime = 0;
const unsigned long debounceDelay = 50;  // 50ms debounce delay

void IRAM_ATTR buttonISR() {
  if (millis() - lastDebounceTime > debounceDelay) {
    buttonPressed = true;
    lastDebounceTime = millis();
  }
}

void setup() {
  WRITE_PERI_REG(RTC_CNTL_BROWN_OUT_REG, 0);  // Disable brownout detector
  Serial.begin(115200);

  // Initialize pins
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(RELAY_PIN, OUTPUT);
  digitalWrite(RELAY_PIN, LOW);
  pinMode(FLASH_LED_PIN, OUTPUT);
  digitalWrite(FLASH_LED_PIN, flashState);
  pinMode(PUSH_SWITCH_PIN, INPUT_PULLUP);
  attachInterrupt(digitalPinToInterrupt(PUSH_SWITCH_PIN), buttonISR, FALLING);

  // Initialize the camera
  configInitCamera();

  // Connect to Wi-Fi
  WiFi.mode(WIFI_STA);
  Serial.println();
  Serial.print("Connecting to ");
  Serial.println(ssid);
  WiFi.begin(ssid, password);
  clientTCP.setCACert(TELEGRAM_CERTIFICATE_ROOT);  // Add root certificate for api.telegram.org
  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(500);
  }
  Serial.println();
  Serial.print("ESP32-CAM IP Address: ");
  Serial.println(WiFi.localIP());
}

void loop() {
  // Handle button press
  if (buttonPressed) {
    buttonPressed = false;
    Serial.println("Button pressed!");

    digitalWrite(BUZZER_PIN, HIGH);
    delay(500);
    digitalWrite(BUZZER_PIN, LOW);

    sendPhoto = true;
    for (int i = 0; i < MAX_CHAT_IDS; i++) {
      bot.sendMessage(CHAT_IDS[i], "Someone is at the door!", "");
    }
  }

  // Send photo if requested
  if (sendPhoto) {
    Serial.println("Preparing photo");
    sendPhotoToAllChats();
    sendPhoto = false;
  }

  // Check for new messages
  if (millis() > lastTimeBotRan + botRequestDelay) {
    int numNewMessages = bot.getUpdates(bot.last_message_received + 1);
    if (numNewMessages) {
      handleNewMessages(numNewMessages);
    }
    lastTimeBotRan = millis();
  }
}