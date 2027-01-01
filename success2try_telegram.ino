#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <DHT.h>
#include <ESP32Servo.h>
#include "time.h"

// 1. TETAPAN WIFI TEAM (MESTI 2.4 GHz & MAXIMIZE COMPATIBILITY ON JIKA IPHONE)
const char* ssid = "Eshaa";
const char* password = "eshaazazii";

// 2. TOKEN & CHAT ID TELEGRAM ANDA
String botToken = "9190588900:AAE5tiqP4Dzxviu5aSXyjw0g7TbMVqt2Az4";
String chatID = "1156175350";

// 3. PIN KOMPONEN SELAMAT UNTUK ESP32
#define RAIN_SENSOR 14
#define DHTPIN 12
#define DHTTYPE DHT22
#define SERVO_PIN 13
#define BUZZER 25

// 4. TETAPAN MASA MALAYSIA (GMT+8)
const char* ntpServer = "pool.ntp.org";
const long  gmtOffset_sec = 28800;
const int   daylightOffset_sec = 0;

DHT dht(DHTPIN, DHTTYPE);
Servo myServo;

bool covered = false;
unsigned long lastWifiRetry = 0;

String getDateTime() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    return "TIME NOT ADJUST/SET";
  }
  char timeStringBuff[50];
  strftime(timeStringBuff, sizeof(timeStringBuff), "%d/%m/%Y %I:%M:%S %p", &timeinfo);
  return String(timeStringBuff);
}

void sendTelegram(String msg) {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("WIFI UNAVAILABLE/UNCONNECTED");
    return;
  }

  WiFiClientSecure client;
  client.setInsecure();
  HTTPClient https;

  msg.replace("%", "%25");
  msg.replace(" ", "%20");
  msg.replace("\n", "%0A");
  msg.replace(":", "%3A");
  msg.replace("/", "%2F");

  String url = String("https://") + "api.telegram.org" + "/bot" + botToken + "/sendMessage?chat_id=" + chatID + "&text=" + msg;

  https.setTimeout(10000);
  if (https.begin(client, url)) {
    int httpCode = https.GET();
    Serial.print("STATUS SUCCESSFULLY SENT TO TELEGRAM ");
    Serial.println(httpCode);
    https.end();
  }
}

void connectWifiNonBlocking() {
  if (WiFi.status() == WL_CONNECTED) return;
  if (millis() - lastWifiRetry < 10000 && lastWifiRetry != 0) return;

  lastWifiRetry = millis();
  WiFi.disconnect(true);
  delay(200);
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);
  Serial.println("CONNECTING TO WIFI...");

  unsigned long start = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - start < 8000) {
    delay(500);
    Serial.print(".");
  }
  Serial.println();

  if (WiFi.status() == WL_CONNECTED) {
    Serial.print("WiFi OK! IP: ");
    Serial.println(WiFi.localIP());
    configTime(gmtOffset_sec, daylightOffset_sec, ntpServer);
  } else {
    Serial.print("FAILED WIFI (STATUS: ");
    Serial.print(WiFi.status());
    Serial.println("). CHECK HOSTPOT 2.4GHz!");
  }
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  pinMode(RAIN_SENSOR, INPUT);
  pinMode(BUZZER, OUTPUT);
  digitalWrite(BUZZER, LOW);

  dht.begin();
  myServo.attach(SERVO_PIN);
  myServo.write(90);

  connectWifiNonBlocking();
  if (WiFi.status() == WL_CONNECTED) {
    delay(1500);
    sendTelegram("SMART CLOTHSYNC IS READY!\n DATE & TIME:" + getDateTime());
  }
}

void loop() {
  connectWifiNonBlocking();

  int rain = digitalRead(RAIN_SENSOR);
  float temp = dht.readTemperature();
  float hum = dht.readHumidity();

  //RAIN -> CLOTHSLINE RETRACTED

  if (rain == LOW && !covered)
  {
    Serial.println("RAIN DETECTED -> Clothesline Moving Inside");
    digitalWrite(BUZZER, HIGH);
    myServo.write(180);
    delay(800);
    myServo.write(90);
    covered = true;

    String msg = "RAIN WARNING! Clothesline Moving Outside.\n";
    msg += "DATE & TIME: " + getDateTime() + "\n";
    if (!isnan(temp)) msg += "TEMPERATURE: " + String(temp, 1) + "C\n";
    if (!isnan(hum)) msg += "HUMIDITY: " + String(hum, 1) + "%";
    
    sendTelegram(msg);

    delay(3000);
    digitalWrite(BUZZER, LOW);
  }

  // NO RAIN & TEMPERATURE >= 34 -> CLOTHSLINE EXTENDED

  else if (rain == HIGH && covered) {
    Serial.print("\nCurrent Temperature: ");
    Serial.println(temp);

    if (!isnan(temp) && temp >= 34) 
    {
      Serial.println("TEMPERATURE >= 34 -> Clothesline Moving Outside");
      myServo.write(0);
      delay(1200);
      myServo.write(90);
      covered = false;

      String msg = "GOOD WEATHER! Clothesline Moving Outside.\n";
      msg += "DATE & TIME: " + getDateTime() + "\n";
      msg += "TEMPERATURE: " + String(temp, 1) + "C\n";
      msg += "HUMIDITY: " + String(hum, 1) + "%";

      sendTelegram(msg);
    }

    else 
    {
      Serial.println("\nWaiting for Suitable Temperature");
      Serial.println("Clothesline Remains Under Roof");
    }
  }

  delay(2000);
}

