#include <OneWire.h>
#include <DallasTemperature.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <SoftwareSerial.h>
#include <WiFiEsp.h>
#include <PubSubClient.h>

#define ONE_WIRE_PIN   2
#define FIRE_PIN       3
#define BUZZER_PIN     8
#define RED_LED_PIN    9
#define GREEN_LED_PIN  10
#define ESP_RX_PIN     6
#define ESP_TX_PIN     7

#define BUZZER_ON      LOW
#define BUZZER_OFF     HIGH

const float T_MAX = 55.0;
const unsigned long READ_INTERVAL = 2000;
const unsigned long TS_INTERVAL   = 15000;

char ssid[] = "oppo";
char pass[] = "12345678";

const char* MQTT_SERVER = "broker.hivemq.com";
const int   MQTT_PORT   = 1883;
const char* MQTT_TOPIC  = "safetyfirst/viraj/status";

const char* TS_HOST = "api.thingspeak.com";
const char* TS_KEY  = "YOUR_WRITE_API_KEY";

OneWire oneWire(ONE_WIRE_PIN);
DallasTemperature sensors(&oneWire);
LiquidCrystal_I2C lcd(0x27, 16, 2);

SoftwareSerial espSerial(ESP_RX_PIN, ESP_TX_PIN);
WiFiEspClient mqttNet;
WiFiEspClient tsClient;
PubSubClient mqtt(mqttNet);

unsigned long lastRead = 0;
unsigned long lastTS   = 0;
unsigned long lastBeep = 0;
bool buzzerState = false;
bool alertActive = false;
bool wifiOK = false;

float tempC = 0.0;
bool fireDetected = false;

void setNormalOutputs() {
  digitalWrite(GREEN_LED_PIN, HIGH);
  digitalWrite(RED_LED_PIN, LOW);
  digitalWrite(BUZZER_PIN, BUZZER_OFF);
  buzzerState = false;
}

void setAlertOutputs() {
  digitalWrite(GREEN_LED_PIN, LOW);
  digitalWrite(RED_LED_PIN, HIGH);
}

void showLCD() {
  lcd.clear();
  lcd.setCursor(0, 0);
  if (tempC <= -100) {
    lcd.print(F("Temp: sensor err"));
  } else {
    lcd.print(F("Temp:"));
    lcd.print(tempC, 1);
    lcd.print((char)223);
    lcd.print('C');
  }
  lcd.setCursor(0, 1);
  if (alertActive) {
    lcd.print(fireDetected ? F("ALERT! FIRE!") : F("ALERT! HIGH TEMP"));
  } else {
    lcd.print(F("Status: Normal"));
  }
}

void publishMQTT() {
  if (!wifiOK) return;
  if (!mqtt.connected()) {
    String clientId = "safetyfirst-" + String(random(0xffff), HEX);
    mqtt.connect(clientId.c_str());
  }
  if (!mqtt.connected()) return;

  char payload[64];
  char tbuf[10];
  dtostrf(tempC, 4, 1, tbuf);
  snprintf(payload, sizeof(payload),
           "{\"temp\":%s,\"fire\":%d,\"alert\":%d}",
           tbuf, fireDetected ? 1 : 0, alertActive ? 1 : 0);
  mqtt.publish(MQTT_TOPIC, payload);
}

void publishThingSpeak() {
  if (!wifiOK) return;
  if (!alertActive) {
    lcd.setCursor(0, 1);
    lcd.print(F("Uploading...    "));
  }
  if (tsClient.connect(TS_HOST, 80)) {
    tsClient.print(F("GET /update?api_key="));
    tsClient.print(TS_KEY);
    tsClient.print(F("&field1="));
    tsClient.print(tempC, 1);
    tsClient.print(F("&field2="));
    tsClient.print(fireDetected ? 1 : 0);
    tsClient.print(F("&field3="));
    tsClient.print(alertActive ? 1 : 0);
    tsClient.println(F(" HTTP/1.1"));
    tsClient.print(F("Host: "));
    tsClient.println(TS_HOST);
    tsClient.println(F("Connection: close"));
    tsClient.println();
    delay(100);
    tsClient.stop();
  }
}

void setup() {
  Serial.begin(9600);

  pinMode(FIRE_PIN, INPUT);
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(RED_LED_PIN, OUTPUT);
  pinMode(GREEN_LED_PIN, OUTPUT);
  setNormalOutputs();

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print(F("Safety First"));
  lcd.setCursor(0, 1);
  lcd.print(F("Initialising..."));

  sensors.begin();

  espSerial.begin(9600);
  WiFi.init(&espSerial);
  if (WiFi.status() == WL_NO_SHIELD) {
    wifiOK = false;
  } else {
    lcd.setCursor(0, 1);
    lcd.print(F("Connecting WiFi "));
    int tries = 0;
    while (WiFi.begin(ssid, pass) != WL_CONNECTED && tries < 3) tries++;
    wifiOK = (WiFi.status() == WL_CONNECTED);
  }
  mqtt.setServer(MQTT_SERVER, MQTT_PORT);

  lcd.clear();
  lcd.print(wifiOK ? F("WiFi connected") : F("Offline mode"));
  delay(1500);
}

void loop() {
  unsigned long now = millis();

  if (now - lastRead >= READ_INTERVAL) {
    lastRead = now;

    sensors.requestTemperatures();
    tempC = sensors.getTempCByIndex(0);
    if (tempC == DEVICE_DISCONNECTED_C) tempC = -127.0;

    fireDetected = (digitalRead(FIRE_PIN) == LOW);
    bool newAlert = fireDetected || (tempC > T_MAX);

    if (newAlert && !alertActive) {
      alertActive = true;
      setAlertOutputs();
    } else if (!newAlert && alertActive) {
      alertActive = false;
      setNormalOutputs();
      digitalWrite(BUZZER_PIN, BUZZER_ON);
      delay(150);
      digitalWrite(BUZZER_PIN, BUZZER_OFF);
    }

    showLCD();
    publishMQTT();

    if (now - lastTS >= TS_INTERVAL) {
      lastTS = now;
      publishThingSpeak();
    }

    Serial.print(F("Temp: "));
    Serial.print(tempC);
    Serial.print(F("  Fire: "));
    Serial.print(fireDetected);
    Serial.print(F("  Alert: "));
    Serial.println(alertActive);
  }

  if (alertActive && (now - lastBeep >= 300)) {
    lastBeep = now;
    buzzerState = !buzzerState;
    digitalWrite(BUZZER_PIN, buzzerState ? BUZZER_ON : BUZZER_OFF);
  }

  mqtt.loop();
}