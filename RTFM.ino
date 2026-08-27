#include <Arduino.h>

#if defined(ESP32)
#include <WiFi.h>
#include <FirebaseESP32.h>
#elif defined(ESP8266)
#include <ESP8266WiFi.h>
#include <FirebaseESP8266.h>
#elif defined(ARDUINO_RASPBERRY_PI_PICO_W)
#include <WiFi.h>
#include <FirebaseESP8266.h>
#endif

#include <addons/TokenHelper.h>
#include <addons/RTDBHelper.h>

#define WIFI_SSID "Pixel6Pro"
#define WIFI_PASSWORD "1234567890"

#define API_KEY "AIzaSyBUCnViAbtTPH-PN81qBF9tni8Si5d2IHI"
#define DATABASE_URL "finalyear-project-7f5c2-default-rtdb.firebaseio.com"

#define USER_EMAIL "harishajankar@gmail.com"
#define USER_PASSWORD "Hsadguru123"

FirebaseData fbdo;
FirebaseAuth auth;
FirebaseConfig config;

unsigned long sendDataPrevMillis = 0;
unsigned long count = 0;

#if defined(ARDUINO_RASPBERRY_PI_PICO_W)
WiFiMulti multi;
#endif

#define outputA D2
#define outputB D3

const int trigPin = D1;
const int echoPin = D0;

long duration;
int distance;
int counter = 0;
int aState;
int aLastState;

unsigned long previousMillis = 0;
const long interval = 1000;

int y;

void setup() {
  pinMode(outputA, INPUT);
  pinMode(outputB, INPUT);
  pinMode(D4, OUTPUT);

  Serial.begin(9600);

  aLastState = digitalRead(outputA);

  pinMode(trigPin, OUTPUT);
  pinMode(echoPin, INPUT);

#if defined(ARDUINO_RASPBERRY_PI_PICO_W)
  multi.addAP(WIFI_SSID, WIFI_PASSWORD);
  multi.run();
#else
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
#endif

  Serial.print("Connecting to Wi-Fi");

  unsigned long ms = millis();

  while (WiFi.status() != WL_CONNECTED) {
    Serial.print(".");
    delay(300);

#if defined(ARDUINO_RASPBERRY_PI_PICO_W)
    if (millis() - ms > 10000)
      break;
#endif
  }

  Serial.println();
  Serial.print("Connected with IP: ");
  Serial.println(WiFi.localIP());
  Serial.println();

  Serial.printf("Firebase Client v%s\n\n", FIREBASE_CLIENT_VERSION);

  config.api_key = API_KEY;

  auth.user.email = USER_EMAIL;
  auth.user.password = USER_PASSWORD;

  config.database_url = DATABASE_URL;

  config.token_status_callback = tokenStatusCallback;

#if defined(ARDUINO_RASPBERRY_PI_PICO_W)
  config.wifi.clearAP();
  config.wifi.addAP(WIFI_SSID, WIFI_PASSWORD);
#endif

  Firebase.begin(&config, &auth);
  Firebase.reconnectWiFi(true);
  Firebase.setDoubleDigits(5);
}

void loop() {
  unsigned long currentMillis = millis();

  aState = digitalRead(outputA);

  if (aState != aLastState) {
    if (digitalRead(outputB) != aState) {
      counter++;
    } else {
      counter--;
    }

    Serial.print("Position: ");
    Serial.println(counter);
  }

  aLastState = aState;

  if (currentMillis - previousMillis >= interval) {
    previousMillis = currentMillis;

    digitalWrite(trigPin, LOW);
    delayMicroseconds(2);

    digitalWrite(trigPin, HIGH);
    delayMicroseconds(10);

    digitalWrite(trigPin, LOW);

    duration = pulseIn(echoPin, HIGH);

    distance = duration * 0.034 / 2;

    Serial.print("Distance: ");
    Serial.println(distance);

    y = map(distance, 1, 30, 10, 0);
  }

  if (Firebase.ready() &&
      (currentMillis - sendDataPrevMillis > 1500 ||
       sendDataPrevMillis == 0)) {

    sendDataPrevMillis = currentMillis;

    Serial.printf(
      "Set int... %s\n",
      Firebase.setInt(
        fbdo,
        F("/accident_detection/speed"),
        counter
      ) ? "ok" : fbdo.errorReason().c_str()
    );

    Serial.printf(
      "Set int... %s\n",
      Firebase.setInt(
        fbdo,
        F("/accident_detection/temp"),
        y
      ) ? "ok" : fbdo.errorReason().c_str()
    );

    int iVal = 0;

    Serial.printf(
      "Get int ref... %s\n",
      Firebase.getInt(
        fbdo,
        F("/accident_detection/switch"),
        &iVal
      ) ? String(iVal).c_str() : fbdo.errorReason().c_str()
    );

    digitalWrite(D4, iVal);
  }
}