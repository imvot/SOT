#include <ArduinoJson.h>   // ❌ supprimé .hpp

// ✅ JSON document global (évite stack overflow)
StaticJsonDocument<128> doc;

void setup() {
  Serial.begin(9600);

  const uint8_t READING_PINS[] = {A5, A4};
  const uint8_t WRITING_PINS[] = {2, 4};

  const uint8_t READING_PINS_LENGTH = sizeof(READING_PINS) / sizeof(READING_PINS[0]);
  const uint8_t WRITING_PINS_LENGTH = sizeof(WRITING_PINS) / sizeof(WRITING_PINS[0]);

  Serial.println();
  Serial.println(F("-------------"));
  Serial.println(F("NEW EXECUTION"));
  Serial.println(F("-------------"));

  unsigned long seed = getSeed();
  Serial.print(F("Seed:"));
  Serial.println(seed);
  randomSeed(seed);

  setPinModes(READING_PINS, READING_PINS_LENGTH, INPUT);
  setPinModes(WRITING_PINS, WRITING_PINS_LENGTH, OUTPUT);

  uint8_t pinStates[WRITING_PINS_LENGTH] = {0};
  unsigned long startReadingTime[READING_PINS_LENGTH] = {0};
  unsigned long endReadingTime[READING_PINS_LENGTH] = {0};
  uint8_t expectedReadingPins[READING_PINS_LENGTH / 2] = {0};

  unsigned long startTime = millis();
  unsigned long duration = 2000;
  unsigned long endTime = startTime + duration;

  Serial.print(F("startTime:")); Serial.println(startTime);
  Serial.print(F("duration:")); Serial.println(duration);
  Serial.print(F("endTime:")); Serial.println(endTime);

  pinStates[0] = 1;
  pinStates[1] = 0;

  writePinStates(WRITING_PINS, WRITING_PINS_LENGTH, pinStates);

  setExpectedReadingPins(expectedReadingPins, READING_PINS, pinStates, READING_PINS_LENGTH);

  bool endTimeReading = false;
  bool endTimeReached = false;

  while (true) {
    Serial.print(F("Time: "));
    Serial.println(millis());

    Serial.print(expectedReadingPins[0]);
    Serial.print(F(") = "));
    Serial.println(digitalRead(expectedReadingPins[0]) ? F("HIGH") : F("LOW"));

    if ((long)(millis() - endTime) >= 0 && !endTimeReached) {
      endTimeReached = true;

      Serial.println(F("Pins rewritten"));

      for (uint8_t i = 0; i < WRITING_PINS_LENGTH; i++) {
        pinStates[i] = 0;
      }

      printJsonArray("pinStates", pinStates, WRITING_PINS_LENGTH);
      writePinStates(WRITING_PINS, WRITING_PINS_LENGTH, pinStates);
    }

    if (!endTimeReading) {
      if (havePinsStatus(startReadingTime, expectedReadingPins, (READING_PINS_LENGTH / 2), HIGH)) {
        endTimeReading = true;
        Serial.println(F("start time reading finish !"));
      }
    } else {
      if (havePinsStatus(endReadingTime, expectedReadingPins, (READING_PINS_LENGTH / 2), LOW)) {
        Serial.println(F("end time reading finish !"));
        break;
      }
    }

    delay(200);
  }

  printJsonArray("pinStates", pinStates, WRITING_PINS_LENGTH);
  printJsonArray("startReadingTime", startReadingTime, READING_PINS_LENGTH);
  printJsonArray("endReadingTime", endReadingTime, READING_PINS_LENGTH);
}

template<typename T>
void printJsonArray(const char* name, const T* data, uint8_t length) {
  doc.clear();  // ✅ crucial

  JsonArray array = doc.createNestedArray(name);

  for (uint8_t i = 0; i < length; i++) {
    array.add(data[i]);
  }

  serializeJson(doc, Serial);
  Serial.println();
}

void writePinStates(const uint8_t pins[], uint8_t length, const uint8_t states[]) {
  for (uint8_t i = 0; i < length; i++) {
    digitalWrite(pins[i], states[i] ? HIGH : LOW);
  }
}

bool havePinsStatus(unsigned long times[], uint8_t pins[], uint8_t length, int status) {
  for (int i = 0; i < length; i++) {
    if (digitalRead(pins[i]) == status) {

      if (times[i] == 0) {
        times[i] = millis();

        Serial.print("Time for pin ");
        Serial.print((status) ? "HIGH " : "LOW ");
        Serial.print(pins[i]);
        Serial.print(": ");
        Serial.print(times[i]);
        Serial.println();
      } else {
        return false;
      }

    } else {
      return false;
    }
  }
  return true;
}

void setExpectedReadingPins(uint8_t expectedPins[], uint8_t pins[], uint8_t states[], uint8_t length) {
  for (int i = 0; i < (length / 2); i++) {
    if ((states[2 * i] ^ states[2 * i + 1]) == 1) {
      expectedPins[i] = (states[2 * i] == 1) ? pins[2 * i] : pins[2 * i + 1];
    }
  }
}

void setPinModes(uint8_t pins[], uint8_t length, int status) {
  for (int i = 0; i < length; i++) {
    pinMode(pins[i], status);
  }
}

void setPinRandomStates(int states[], int length) {
  for (int i = 0; i < length; i++) {
    states[i] = random(0, 2);
  }
}

void writePinStates(int pins[], int length, int states[]) {
  for (int i = 0; i < length; i++) {
    delay(100);
    digitalWrite(pins[i], states[i]);
  }
}

long getSeed() {
  unsigned long seed = micros();

  for (int i = 0; i < 10; i++) {
    seed ^= analogRead(A0) + analogRead(A1) + analogRead(A2) +
            analogRead(A3) + analogRead(A4) + analogRead(A5) +
            micros();
    delay(1);
  }

  return seed;
}

void loop() {}