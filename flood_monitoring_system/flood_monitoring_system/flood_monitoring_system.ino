code = r'''#include <WiFi.h>
#include <ThingSpeak.h>

// ---------------- WIFI ----------------
const char* WIFI_SSID = "YOUR_WIFI_SSID";
const char* WIFI_PASS = "YOUR_WIFI_PASSWORD";

// ---------------- THINGSPEAK ----------------
unsigned long CHANNEL_ID = 0000000;
const char* WRITE_API_KEY = "YOUR_WRITE_API_KEY";
WiFiClient client;

// ---------------- WATER LEVEL SETTINGS ----------------
const float SENSOR_HEIGHT = 5.0;
const float WARNING_LEVEL = 3.0;
const float DANGER_LEVEL = 4.0;

// ---------------- PROTOTYPE DEMO SETTINGS ----------------
const float DEMO_RISE_RATE = 0.20;

// ---------------- VILLAGE TRAVEL TIMES (minutes) ----------------
const float VILLAGE_A_TRAVEL = 10.0;
const float VILLAGE_B_TRAVEL = 25.0;
const float VILLAGE_C_TRAVEL = 45.0;

// ---------------- PINS ----------------
#define WARN_SENSOR   33
#define DANGER_SENSOR 32
#define TRIG_PIN       5
#define ECHO_PIN      18
#define GREEN_LED      2
#define YELLOW_LED     4
#define RED_LED       27
#define BUZZER        13

// ---------------- VARIABLES ----------------
float waterLevel = 0.0, distance = 0.0, riseRate = 0.0;
float dangerETA = 0.0;
float villageAETA = 0.0, villageBETA = 0.0, villageCETA = 0.0;
int state = 0;

float levels[5];
unsigned long times[5];
int historyIndex = 0;
bool historyFull = false;

unsigned long lastRead = 0, lastTrend = 0, lastCloud = 0;

// ---------------- ULTRASONIC DISTANCE ----------------
float readDistance()
{
  digitalWrite(TRIG_PIN, LOW);
  delayMicroseconds(2);
  digitalWrite(TRIG_PIN, HIGH);
  delayMicroseconds(10);
  digitalWrite(TRIG_PIN, LOW);

  long duration = pulseIn(ECHO_PIN, HIGH, 35000);
  if (duration == 0) return -1;

  float measuredDistance = (duration * 0.0343) / 2.0;
  return measuredDistance;
}

float getAverageDistance()
{
  float total = 0;
  int validReadings = 0;

  for (int i = 0; i < 5; i++)
  {
    float d = readDistance();

    if (d > 0 && d <= SENSOR_HEIGHT + 10)
    {
      total += d;
      validReadings++;
    }

    delay(50);
  }

  if (validReadings == 0) return -1;
  return total / validReadings;
}

void readWaterLevel()
{
  float measuredDistance = getAverageDistance();

  if (measuredDistance > 0)
  {
    distance = measuredDistance;
    waterLevel = SENSOR_HEIGHT - distance;

    if (waterLevel < 0) waterLevel = 0;
    if (waterLevel > SENSOR_HEIGHT) waterLevel = SENSOR_HEIGHT;
  }
}

// ---------------- RISE RATE AND ETA PREDICTION ----------------
void calculatePrediction()
{
  unsigned long now = millis();

  // Store current reading in circular history
  levels[historyIndex] = waterLevel;
  times[historyIndex] = now;
  historyIndex++;

  if (historyIndex >= 5)
  {
    historyIndex = 0;
    historyFull = true;
  }

  // Not enough data yet: use prototype demo rate
  if (!historyFull && historyIndex < 2)
  {
    riseRate = DEMO_RISE_RATE;

    if (waterLevel < DANGER_LEVEL)
      dangerETA = (DANGER_LEVEL - waterLevel) / riseRate;
    else
      dangerETA = 0;

    villageAETA = dangerETA + VILLAGE_A_TRAVEL;
    villageBETA = dangerETA + VILLAGE_B_TRAVEL;
    villageCETA = dangerETA + VILLAGE_C_TRAVEL;
    return;
  }

  // Oldest and newest samples
  int oldest, newest;

  if (historyFull)
  {
    oldest = historyIndex;
    newest = (historyIndex + 4) % 5;
  }
  else
  {
    oldest = 0;
    newest = historyIndex - 1;
  }

  float levelDifference = levels[newest] - levels[oldest];
  float timeDifference = (times[newest] - times[oldest]) / 60000.0;

  // Rise rate (cm/min)
  if (timeDifference > 0)
    riseRate = levelDifference / timeDifference;
  else
    riseRate = 0;

  // Ignore small ultrasonic fluctuations
  if (riseRate < 0.02) riseRate = 0;

  // If water is not rising, use the configured demo rate
  if (riseRate <= 0) riseRate = DEMO_RISE_RATE;

  // Dam danger ETA
  if (waterLevel >= DANGER_LEVEL)
    dangerETA = 0;
  else
    dangerETA = (DANGER_LEVEL - waterLevel) / riseRate;

  // Village ETAs
  villageAETA = dangerETA + VILLAGE_A_TRAVEL;
  villageBETA = dangerETA + VILLAGE_B_TRAVEL;
  villageCETA = dangerETA + VILLAGE_C_TRAVEL;
}

// ---------------- FLOOD STATE CLASSIFICATION ----------------
void checkState()
{
  bool warningSensor = digitalRead(WARN_SENSOR);
  bool dangerSensor = digitalRead(DANGER_SENSOR);

  if (waterLevel >= DANGER_LEVEL || dangerSensor == HIGH)
    state = 2;
  else if (waterLevel >= WARNING_LEVEL ||
           warningSensor == HIGH || dangerETA <= 1.0)
    state = 1;
  else
    state = 0;
}

// ---------------- LED AND BUZZER CONTROL ----------------
void updateOutputs()
{
  if (state == 0)  // SAFE
  {
    digitalWrite(GREEN_LED, HIGH);
    digitalWrite(YELLOW_LED, LOW);
    digitalWrite(RED_LED, LOW);
    noTone(BUZZER);
  }
  else if (state == 1)  // WARNING
  {
    digitalWrite(GREEN_LED, LOW);
    digitalWrite(YELLOW_LED, HIGH);
    digitalWrite(RED_LED, LOW);
    noTone(BUZZER);
  }
  else  // DANGER
  {
    digitalWrite(GREEN_LED, LOW);
    digitalWrite(YELLOW_LED, LOW);
    digitalWrite(RED_LED, HIGH);
    tone(BUZZER, 2400);
  }
}

// ---------------- WIFI CONNECTION ----------------
void connectWiFi()
{
  Serial.println();
  Serial.print("Connecting to Wi-Fi");

  WiFi.begin(WIFI_SSID, WIFI_PASS);

  unsigned long start = millis();

  while (WiFi.status() != WL_CONNECTED && millis() - start < 15000)
  {
    delay(500);
    Serial.print(".");
  }

  Serial.println();

  if (WiFi.status() == WL_CONNECTED)
  {
    Serial.println("Wi-Fi connected!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
    ThingSpeak.begin(client);
  }
  else
  {
    Serial.println("Wi-Fi connection failed!");
  }
}

// ---------------- THINGSPEAK UPLOAD ----------------
void uploadThingSpeak()
{
  if (WiFi.status() != WL_CONNECTED)
  {
    Serial.println("Wi-Fi disconnected!");
    return;
  }

  ThingSpeak.setField(1, state);
  ThingSpeak.setField(2, waterLevel);
  ThingSpeak.setField(3, riseRate);
  ThingSpeak.setField(4, dangerETA);
  ThingSpeak.setField(5, villageAETA);
  ThingSpeak.setField(6, villageBETA);
  ThingSpeak.setField(7, villageCETA);

  int response = ThingSpeak.writeFields(CHANNEL_ID, WRITE_API_KEY);

  if (response == 200)
    Serial.println("ThingSpeak update successful!");
  else
  {
    Serial.print("ThingSpeak error: ");
    Serial.println(response);
  }
}

void printETA(float eta)
{
  if (eta < 0)
    Serial.print("0 min");
  else
  {
    Serial.print(eta, 1);
    Serial.print(" min");
  }
}

// ---------------- SETUP ----------------
void setup()
{
  Serial.begin(115200);

  pinMode(WARN_SENSOR, INPUT_PULLDOWN);
  pinMode(DANGER_SENSOR, INPUT_PULLDOWN);
  pinMode(TRIG_PIN, OUTPUT);
  pinMode(ECHO_PIN, INPUT);
  pinMode(GREEN_LED, OUTPUT);
  pinMode(YELLOW_LED, OUTPUT);
  pinMode(RED_LED, OUTPUT);
  pinMode(BUZZER, OUTPUT);

  digitalWrite(GREEN_LED, HIGH);
  digitalWrite(YELLOW_LED, LOW);
  digitalWrite(RED_LED, LOW);
  noTone(BUZZER);

  // Initial ETA using the demo rise rate
  dangerETA = DANGER_LEVEL / DEMO_RISE_RATE;
  villageAETA = dangerETA + VILLAGE_A_TRAVEL;
  villageBETA = dangerETA + VILLAGE_B_TRAVEL;
  villageCETA = dangerETA + VILLAGE_C_TRAVEL;

  connectWiFi();

  Serial.println();
  Serial.println("==============================================");
  Serial.println("       ESP32 FLOOD MONITORING SYSTEM");
  Serial.println("==============================================");
  Serial.print("Prototype Glass Height : ");
  Serial.print(SENSOR_HEIGHT);
  Serial.println(" cm");

  Serial.print("Warning Level          : ");
  Serial.print(WARNING_LEVEL);
  Serial.println(" cm");

  Serial.print("Danger Level           : ");
  Serial.print(DANGER_LEVEL);
  Serial.println(" cm");

  Serial.print("Demo Rise Rate         : ");
  Serial.print(DEMO_RISE_RATE);
  Serial.println(" cm/min");

  Serial.println("==============================================");
}

// ---------------- MAIN LOOP ----------------
void loop()
{
  unsigned long now = millis();

  if (now - lastRead >= 1000)
  {
    readWaterLevel();
    lastRead = now;
  }

  if (now - lastTrend >= 5000)
  {
    calculatePrediction();
    lastTrend = now;
  }

  checkState();
  updateOutputs();

  if (now - lastCloud >= 20000)
  {
    uploadThingSpeak();
    lastCloud = now;
  }

  // Serial Monitor status block
  Serial.println();
  Serial.println("----------------------------------------------");

  Serial.print("Ultrasonic Distance : ");
  Serial.print(distance, 2);
  Serial.println(" cm");

  Serial.print("Water Level         : ");
  Serial.print(waterLevel, 2);
  Serial.println(" cm");

  Serial.print("Rise Rate           : ");
  Serial.print(riseRate, 2);
  Serial.println(" cm/min");

  Serial.print("Dam Danger ETA      : ");
  printETA(dangerETA);
  Serial.println();

  Serial.print("Village A ETA       : ");
  printETA(villageAETA);
  Serial.println();

  Serial.print("Village B ETA       : ");
  printETA(villageBETA);
  Serial.println();

  Serial.print("Village C ETA       : ");
  printETA(villageCETA);
  Serial.println();

  Serial.print("Flood State         : ");

  if (state == 0)
    Serial.println("SAFE");
  else if (state == 1)
    Serial.println("WARNING");
  else
    Serial.println("DANGER");

  Serial.println("----------------------------------------------");
  delay(500);
}
'''
path = "/mnt/data/flood_monitoring_system.ino"
with open(path, "w", encoding="utf-8") as f:
    f.write(code)
print(f"Created {path} ({len(code.splitlines())} lines)")
