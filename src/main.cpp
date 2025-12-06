#include <WiFi.h>

// WOKWI: https://wokwi.com/projects/446346915124385793
// Video: https://msoe365-my.sharepoint.com/:v:/r/personal/zupanm_msoe_edu/Documents/Documents/MSOE/MechaT/20251110_202228000_iOS.MOV?csf=1&web=1&e=fmrudP

//Wifi stuff
const char* ssid = "NSA Security Van HQ";
const char* password = "windowstothehallway";
#define NTP_SERVER "time.google.com"
#define UTC_OFFSET -21600      // Central Standard Time (UTC-6)
#define UTC_OFFSET_DST 3600    // Daylight Savings (+1 hr)

//Pins
int stepPin1 = 11;
int dirPin1  = 12;
int stepPin2 = 9;
int dirPin2  = 10;
int limitPin1 = 5; // Hour
int limitPin2 = 6; // Min

//Moving/Misc
const int STEPS_PER_REV = 200;
float lastHourSteps = 0;
float lastMinuteSteps = 0;
int hour = 0;
int prevHour = -1;
int minute = 0;
int prevMinute = -1;
int second = 0;
int prevSecond = -1;

void stepMotor(int stepPin, int dirPin, bool dir, int steps) {
  digitalWrite(dirPin, dir);
  for (int i = 0; i < steps; i++) {
    digitalWrite(stepPin, HIGH);
    delayMicroseconds(10000);
    digitalWrite(stepPin, LOW);
    delayMicroseconds(10000);
  }
}

void moveToPosition(int stepPin, int dirPin, float &lastPos, float newPos) {
  // Always move forward (CW), wrap around as needed
  int diff = round(newPos - lastPos);
  if (diff < 0) diff += STEPS_PER_REV;  // Wrap forward instead of backward

  digitalWrite(dirPin, LOW); // Always clockwise
  stepMotor(stepPin, dirPin, LOW, diff);

  lastPos = fmod(newPos, STEPS_PER_REV);
  if (lastPos < 0) lastPos += STEPS_PER_REV;
}

void homeMotors() {
  Serial.println("Homing motors...");
  int homeDelay = 20000; // microseconds

  // Hour motor — always CW
  digitalWrite(dirPin1, LOW);
  while (!digitalRead(limitPin1)) { // HIGH = not pressed (using INPUT_PULLUP)
    digitalWrite(stepPin1, HIGH);
    delayMicroseconds(homeDelay);
    digitalWrite(stepPin1, LOW);
    delayMicroseconds(homeDelay);
  }
  Serial.println("Hour motor homed.");
  lastHourSteps = 0;

  // Minute motor — always CW
  digitalWrite(dirPin2, LOW);
  while (!digitalRead(limitPin2)) {
    digitalWrite(stepPin2, HIGH);
    delayMicroseconds(homeDelay);
    digitalWrite(stepPin2, LOW);
    delayMicroseconds(homeDelay);
  }
  Serial.println("Minute motor homed.");
  lastMinuteSteps = 0;

  Serial.println("Homing complete.");
  delay(5000);
}

void updateLocalTime() {
  struct tm timeinfo;
  if (!getLocalTime(&timeinfo)) {
    Serial.println("Time not available yet...");
    return;
  }

  Serial.printf("%02d:%02d\n", timeinfo.tm_hour, timeinfo.tm_min);
  hour = timeinfo.tm_hour % 12; // makes it 12 hours
  minute = timeinfo.tm_min;
  second = timeinfo.tm_sec;
}

void setup() {
  Serial.begin(115200);
  delay(1000);

  //Wifi Connection Things
  Serial.println("Connecting to WiFi...");
  WiFi.mode(WIFI_STA);
  WiFi.begin(ssid, password);

  unsigned long startAttemptTime = millis();
  while (WiFi.status() != WL_CONNECTED && millis() - startAttemptTime < 20000) {
    Serial.print(".");
    delay(500);
  }

  if (WiFi.status() == WL_CONNECTED) {
    Serial.println("WiFi connected!");
    Serial.print("IP Address: ");
    Serial.println(WiFi.localIP());
  } else {
    Serial.println("Failed to connect to WiFi. Check credentials or signal.");
    return;
  }

  //Connect to NTP stuffs
  configTime(UTC_OFFSET, UTC_OFFSET_DST, NTP_SERVER);
  Serial.print("Syncing time from NTP");

  struct tm timeinfo;
  int retry = 0;
  const int retry_count = 20;
  while (!getLocalTime(&timeinfo) && retry < retry_count) {
    Serial.print(".");
    delay(500);
    retry++;
  }
  Serial.println();

  if (retry == retry_count) {
    Serial.println("Failed to get time from NTP.");
  } else {
    Serial.println("Time successfully synced!");
  }

  //Pin Setups
  pinMode(stepPin1, OUTPUT);
  pinMode(dirPin1, OUTPUT);
  pinMode(stepPin2, OUTPUT);
  pinMode(dirPin2, OUTPUT);
  pinMode(limitPin1, INPUT_PULLUP);
  pinMode(limitPin2, INPUT_PULLUP);

  //Homing Motors
  homeMotors();
}

void loop() {
  updateLocalTime();

  if (minute != prevMinute || hour != prevHour) {
    float hourPos = ((hour) / 12.0) * STEPS_PER_REV + 2;
    float minutePos = ((minute) / 60.0) * STEPS_PER_REV-4;

    Serial.print("Moving to Hour Pos: "); Serial.println(hourPos);
    Serial.print("Moving to Minute Pos: "); Serial.println(minutePos);

    // Hour motor: clockwise counts up
    moveToPosition(stepPin1, dirPin1, lastHourSteps, hourPos);

    // Minute motor: counterclockwise counts up
    moveToPosition(stepPin2, dirPin2, lastMinuteSteps, minutePos);

    prevHour = hour;
    prevMinute = minute;
  }
  
  delay(1000);
}