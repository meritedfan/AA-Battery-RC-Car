const byte THROTTLE_PIN = 2;
const byte STEERING_PIN = 3;
const uint32_t SIGNAL_TIMEOUT_US = 100000;

struct Channel {
  volatile uint32_t riseUs;
  volatile uint32_t lastPulseUs;
  volatile uint16_t widthUs;
  volatile bool sawRise;
};

Channel throttle = {};
Channel steering = {};

// Declare this explicitly so the Arduino build sees the Channel type.
void capturePulse(Channel &channel, byte pin);

void capturePulse(Channel &channel, byte pin) {
  const uint32_t now = micros();

  if (digitalRead(pin) == HIGH) {
    channel.riseUs = now;
    channel.sawRise = true;
    return;
  }

  if (channel.sawRise) {
    channel.sawRise = false;
    const uint32_t width = now - channel.riseUs;

    if (width >= 750 && width <= 2250) {
      channel.widthUs = width;
      channel.lastPulseUs = now;
    }
  }
}

void throttleChanged() {
  capturePulse(throttle, THROTTLE_PIN);
}

void steeringChanged() {
  capturePulse(steering, STEERING_PIN);
}

void printChannel(uint16_t widthUs, uint32_t ageUs) {
  if (widthUs == 0 || ageUs > SIGNAL_TIMEOUT_US) {
    Serial.print(F("NO SIGNAL"));
  } else {
    Serial.print(widthUs);
    Serial.print(F(" us"));
  }
}

void setup() {
  Serial.begin(115200);
  Serial.setTimeout(100);

  pinMode(THROTTLE_PIN, INPUT);
  pinMode(STEERING_PIN, INPUT);

  attachInterrupt(digitalPinToInterrupt(THROTTLE_PIN), throttleChanged, CHANGE);
  attachInterrupt(digitalPinToInterrupt(STEERING_PIN), steeringChanged, CHANGE);

  Serial.println(F("Type start or stop"));
}

void loop() {
  static bool printing = false;
  static unsigned long lastPrintMs = 0;

  if (Serial.available() > 0) {
    String command = Serial.readStringUntil('\n');
    command.trim();
    command.toLowerCase();

    if (command == "start") {
      printing = true;
      Serial.println(F("Readings started"));
    } else if (command == "stop") {
      printing = false;
      Serial.println(F("Readings stopped"));
    } else if (command.length() > 0) {
      Serial.println(F("Type start or stop"));
    }
  }

  const unsigned long nowMs = millis();
  if (!printing || nowMs - lastPrintMs < 250) {
    return;
  }
  lastPrintMs = nowMs;

  // Read both channels while their interrupt handlers are paused.
  noInterrupts();
  const uint32_t nowUs = micros();
  const uint16_t throttleUs = throttle.widthUs;
  const uint32_t throttleAgeUs = nowUs - throttle.lastPulseUs;
  const uint16_t steeringUs = steering.widthUs;
  const uint32_t steeringAgeUs = nowUs - steering.lastPulseUs;
  interrupts();

  Serial.print(F("Throttle: "));
  printChannel(throttleUs, throttleAgeUs);
  Serial.print(F("  |  Steering: "));
  printChannel(steeringUs, steeringAgeUs);
  Serial.println();
}