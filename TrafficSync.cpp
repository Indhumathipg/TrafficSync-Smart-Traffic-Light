#include <TM1637Display.h>

// ---------------- Pin configuration (change to match your wiring) ----------------
const uint8_t SENSOR_PINS[4][2] = {
    {2, 3},   // North: S1 near stop line, S2 further back
    {4, 5},   // East
    {6, 7},   // South
    {8, 9}    // West
};

const uint8_t DATA_PIN  = 10;  // 74HC595 DS   (pin 14)
const uint8_t CLOCK_PIN = 11;  // 74HC595 SHCP (pin 11)
const uint8_t LATCH_PIN = 12;  // 74HC595 STCP (pin 12)
const uint8_t TM_CLK    = A0;  // TM1637 CLK
const uint8_t TM_DIO    = A1;  // TM1637 DIO

// Most IR obstacle modules (e.g. FC-51) output LOW when a vehicle is detected.
const bool SENSOR_ACTIVE_LOW = true;

// ---------------- Timing (seconds) - tune during testing ----------------
const uint8_t MIN_GREEN   = 3;   // Used when no road has demand
const uint8_t LOW_GREEN   = 8;   // Low demand
const uint8_t HIGH_GREEN  = 15;  // Higher demand
const uint8_t YELLOW_TIME = 2;
const uint8_t ALLRED_TIME = 1;
const uint8_t MAX_WAIT    = 3;   // A road skipped this many cycles gets served

// ---------------- Internals ------------------------------------------------
enum Light : uint8_t {
    RED = 0,
    YELLOW = 1,
    GREEN = 2
};

const char* ROAD_NAME[4] = {"North", "East", "South", "West"};

TM1637Display display(TM_CLK, TM_DIO);

uint8_t waited[4] = {0, 0, 0, 0};  // Cycles each road has been skipped
uint8_t lastServed = 3;            // Round-robin when everything is empty

// Send 12 LED bits to the two shift registers:
// road r uses bits 3r..3r+2 (R, Y, G).
void showSignals(const Light state[4]) {
    uint16_t word = 0;

    for (uint8_t r = 0; r < 4; r++) {
        word |= (uint16_t)1 << (r * 3 + state[r]);
    }

    digitalWrite(LATCH_PIN, LOW);
    shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, word >> 8);  // 2nd register first
    shiftOut(DATA_PIN, CLOCK_PIN, MSBFIRST, word & 0xFF);
    digitalWrite(LATCH_PIN, HIGH);
}

void setAll(Light light) {
    Light states[4] = {light, light, light, light};
    showSignals(states);
}

// Majority of 5 quick samples to ignore flicker.
bool detected(uint8_t pin) {
    uint8_t hits = 0;

    for (uint8_t i = 0; i < 5; i++) {
        bool value = digitalRead(pin);

        if (SENSOR_ACTIVE_LOW ? !value : value) {
            hits++;
        }

        delay(5);
    }

    return hits >= 3;
}

// 0 = none, 1 = low, 2 = higher.
uint8_t demandOf(uint8_t road) {
    uint8_t count = 0;

    for (uint8_t sensor = 0; sensor < 2; sensor++) {
        if (detected(SENSOR_PINS[road][sensor])) {
            count++;
        }
    }

    return count;
}

// Show one phase with a 1-second countdown on the display.
void runPhase(uint8_t road, Light light, uint8_t seconds) {
    Light states[4] = {RED, RED, RED, RED};

    if (road < 4) {
        states[road] = light;
    } else {
        for (uint8_t r = 0; r < 4; r++) {
            states[r] = light;
        }
    }

    showSignals(states);

    for (int t = seconds; t > 0; t--) {
        display.showNumberDec(t, false);
        delay(1000);
    }
}

void setup() {
    Serial.begin(9600);

    for (uint8_t r = 0; r < 4; r++) {
        for (uint8_t sensor = 0; sensor < 2; sensor++) {
            pinMode(SENSOR_PINS[r][sensor], INPUT);
        }
    }

    pinMode(DATA_PIN, OUTPUT);
    pinMode(CLOCK_PIN, OUTPUT);
    pinMode(LATCH_PIN, OUTPUT);

    display.setBrightness(7);

    setAll(RED);  // Safe start: everything red
    delay(2000);

    Serial.println(F("TrafficSync started"));
}

void loop() {
    // 1. Detect and estimate demand on all four roads.
    uint8_t demand[4];

    for (uint8_t r = 0; r < 4; r++) {
        demand[r] = demandOf(r);
    }

    // 2. Decide: highest demand, but starved roads are served first.
    int best = -1;
    int bestScore = -1;

    for (uint8_t r = 0; r < 4; r++) {
        bool starved = waited[r] >= MAX_WAIT;

        if (demand[r] == 0 && !starved) {
            continue;  // Skip empty roads
        }

        int score = (starved ? 100 : 0) + demand[r] * 10 + waited[r];

        if (score > bestScore) {
            bestScore = score;
            best = r;
        }
    }

    uint8_t green;

    if (best < 0) {
        // Nobody waiting: use round-robin.
        best = (lastServed + 1) % 4;
        green = MIN_GREEN;
    } else {
        green = (demand[best] >= 2)
                    ? HIGH_GREEN
                    : (demand[best] == 1 ? LOW_GREEN : MIN_GREEN);
    }

    Serial.print(F("Demand N/E/S/W: "));

    for (uint8_t r = 0; r < 4; r++) {
        Serial.print(demand[r]);
        Serial.print(' ');
    }

    Serial.print(F(" -> "));
    Serial.print(ROAD_NAME[best]);
    Serial.print(F(" green for "));
    Serial.print(green);
    Serial.println(F(" s"));

    // 3. Signal sequence: GREEN -> YELLOW -> ALL-RED.
    runPhase(best, GREEN, green);
    runPhase(best, YELLOW, YELLOW_TIME);
    runPhase(4, RED, ALLRED_TIME);  // 4 = all roads red

    // 4. Fairness bookkeeping.
    for (uint8_t r = 0; r < 4; r++) {
        waited[r] = (r == best) ? 0 : min(waited[r] + 1, 250);
    }

    lastServed = best;
}
