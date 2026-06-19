#include <WiFi.h>
#include <HTTPClient.h>
#include <DHT.h>

#define DHTPIN 4
#define DHTTYPE DHT22

#define COMPRESSOR_LED 21
#define FAN_LED        19
#define ALARM_LED      22
#define BUZZER_LED     18

#define DOOR_BUTTON    23
#define POWER_BUTTON   25

const char* ssid = "Wokwi-GUEST";
const char* password = "";

const char* firebaseURL =
"https://cold-stroage-room-monitor-default-rtdb.firebaseio.com/coldStorage";

DHT dht(DHTPIN, DHTTYPE);

void setup() {

  Serial.begin(115200);

  pinMode(COMPRESSOR_LED, OUTPUT);//yellow led
  pinMode(FAN_LED, OUTPUT);//blue led
  pinMode(ALARM_LED, OUTPUT);//red led
  pinMode(BUZZER_LED, OUTPUT);//red last led

  pinMode(DOOR_BUTTON, INPUT_PULLUP);
  pinMode(POWER_BUTTON, INPUT_PULLUP);

  dht.begin();

  WiFi.begin(ssid, password);

  Serial.print("Connecting WiFi");

  while (WiFi.status() != WL_CONNECTED) {
    delay(500);
    Serial.print(".");
  }

  Serial.println("\nWiFi Connected");
}

void uploadFirebase(String path, String value)
{
  if (WiFi.status() == WL_CONNECTED)
  {
    HTTPClient http;

    String url = String(firebaseURL) + "/" + path + ".json";

    http.begin(url);

    int responseCode = http.PUT(value);

    //Serial.print("Firebase Response: ");
    //Serial.println(responseCode);

    http.end();
  }
}

void loop() {

  float temperature = dht.readTemperature();
  float humidity = dht.readHumidity();

  bool doorOpen  = (digitalRead(DOOR_BUTTON) == LOW);
  bool powerFail = (digitalRead(POWER_BUTTON) == LOW);

  bool compressorStatus = false;
  bool fanStatus = false;
  bool alarmStatus = false;
  bool buzzerStatus = false;
  unsigned long lastUpload = 0;
  // Compressor
  if (temperature > 8)
  {
    compressorStatus = true;
    digitalWrite(COMPRESSOR_LED, HIGH);
  }
  else if (temperature < 4)
  {
    digitalWrite(COMPRESSOR_LED, LOW);
  }

  // Fan
  if (temperature > 5)
  {
    fanStatus = true;
    digitalWrite(FAN_LED, HIGH);
  }
  else if (temperature < 3)
  {
    digitalWrite(FAN_LED, LOW);
  }

  // Alarm
  if (temperature > 10 || doorOpen || powerFail)
  {
    alarmStatus = true;
    buzzerStatus = true;

    digitalWrite(ALARM_LED, HIGH);
    digitalWrite(BUZZER_LED, HIGH);
  }
  else
  {
    digitalWrite(ALARM_LED, LOW);
    digitalWrite(BUZZER_LED, LOW);
  }

  Serial.println("===== Cold Storage =====");

  Serial.print("Temperature: ");
  Serial.println(temperature);

  Serial.print("Humidity: ");
  Serial.println(humidity);

  Serial.print("Door: ");
  Serial.println(doorOpen ? "OPEN" : "CLOSED");

  Serial.print("Power: ");
  Serial.println(powerFail ? "FAIL" : "OK");
if (millis() - lastUpload >= 10000)
{
  uploadFirebase("temperature", String(temperature));
  uploadFirebase("humidity", String(humidity));

  uploadFirebase("doorStatus",
    doorOpen ? "\"OPEN\"" : "\"CLOSED\"");

  uploadFirebase("powerStatus",
    powerFail ? "\"FAIL\"" : "\"OK\"");

  uploadFirebase("compressorStatus",
    compressorStatus ? "\"ON\"" : "\"OFF\"");

  uploadFirebase("fanStatus",
    fanStatus ? "\"ON\"" : "\"OFF\"");

  uploadFirebase("alarmStatus",
    alarmStatus ? "\"ON\"" : "\"OFF\"");

  uploadFirebase("alertStatus",
    alarmStatus ? "\"ALERT\"" : "\"NORMAL\"");

  lastUpload = millis();

  Serial.println("Firebase Updated");
  
}delay(500);

}