const byte THROTTLE_PIN = 2;
const byte MOTOR_PIN = 5;

const uint16_t NEUTRAL_MIN_US = 1602;
const uint16_t NEUTRAL_MAX_US = 1642;
const uint16_t FORWARD_ON_US = 1700;
const uint32_t SIGNAL_TIMEOUT_US = 100000;

volatile uint32_t risingEdgeUs = 0;
volatile uint32_t lastValidPulseUs = 0;
volatile uint16_t throttleUs = 0;
volatile bool sawRisingEdge = false;

bool armed = false;

void throttleChanged() {
  const uint32_t nowUs = micros();

  if (digitalRead(THROTTLE_PIN) == HIGH) {
    risingEdgeUs = nowUs;
    sawRisingEdge = true;
  } else if (sawRisingEdge) {
    sawRisingEdge = false;
    const uint32_t widthUs = nowUs - risingEdgeUs;

    if (widthUs >= 900 && widthUs <= 2200) {
      throttleUs = widthUs;
      lastValidPulseUs = nowUs;
    }
  }
}

void setup() {
  digitalWrite(MOTOR_PIN, LOW);
  pinMode(MOTOR_PIN, OUTPUT);
  pinMode(THROTTLE_PIN, INPUT);
  Serial.begin(115200);
  Serial.println(F("Nano started"));

  attachInterrupt(digitalPinToInterrupt(THROTTLE_PIN), throttleChanged, CHANGE);
}

void loop() {
  noInterrupts();
  const uint16_t pulseUs = throttleUs;
  const uint32_t ageUs = micros() - lastValidPulseUs;
  interrupts();

  const bool signalOk = pulseUs != 0 && ageUs <= SIGNAL_TIMEOUT_US;

  if (!signalOk) {
    if (armed) {
      digitalWrite(MOTOR_PIN, LOW);
      Serial.println(F("Signal lost. Release trigger to rearm."));
    }
    armed = false;
  } else if (pulseUs >= NEUTRAL_MIN_US && pulseUs <= NEUTRAL_MAX_US) {
    armed = true;
  }

  const bool motorOn = signalOk && armed && pulseUs >= FORWARD_ON_US;
  digitalWrite(MOTOR_PIN, motorOn ? HIGH : LOW);

  static uint32_t lastPrintMs = 0;
  const uint32_t nowMs = millis();

  if (nowMs - lastPrintMs >= 250) {
    lastPrintMs = nowMs;
    Serial.print(F("D2: "));
    Serial.print(signalOk ? pulseUs : 0);
    Serial.print(F(" us | Motor: "));
    Serial.println(motorOn ? F("ON") : F("OFF"));
  }
}