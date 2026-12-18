#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// Hardware Connections
const int PHASE_R = A0;  // Voltage sensor pins
const int PHASE_Y = A1;
const int PHASE_B = A2;
const int RELAY_R = 2;   // Relay control pins
const int RELAY_Y = 3;
const int RELAY_B = 4;

LiquidCrystal_I2C lcd(0x27, 16, 2);  // I2C address 0x27

// Calibrated Settings (for 245V actual = 245V displayed)
const float VOLTAGE_SCALING = 49.0;  // Adjusted for your specific hardware
const float MIN_VOLTAGE = 180.0;     // Minimum acceptable voltage
const float MAX_VOLTAGE = 250.0;     // Maximum acceptable voltage
const float HYSTERESIS = 15.0;       // Voltage difference required (in volts)
const int DEBOUNCE_TIME = 3000;      // 3 seconds between phase switches

// Global Variables
float voltageR, voltageY, voltageB;
byte activePhase = 0;                // 0=None, 1=R, 2=Y, 3=B
unsigned long lastSwitchTime = 0;

void setup() {
  Serial.begin(9600);
  
  // Initialize Relays
  pinMode(RELAY_R, OUTPUT); digitalWrite(RELAY_R, LOW);
  pinMode(RELAY_Y, OUTPUT); digitalWrite(RELAY_Y, LOW);
  pinMode(RELAY_B, OUTPUT); digitalWrite(RELAY_B, LOW);
  
  // Initialize LCD
  lcd.init();
  lcd.backlight();
  lcd.print("System Starting");
  delay(2000);
}

void loop() {
  // 1. Read and filter voltages
  voltageR = readVoltage(PHASE_R);
  voltageY = readVoltage(PHASE_Y);
  voltageB = readVoltage(PHASE_B);
  
  // 2. Phase Selection Logic
  if (millis() - lastSwitchTime > DEBOUNCE_TIME) {
    byte newPhase = selectPhase();
    
    if (newPhase != activePhase && newPhase != 0) {
      switchPhase(newPhase);
      activePhase = newPhase;
      lastSwitchTime = millis();
    }
  }
  
  // 3. Update Display
  updateDisplay();
  
  // 4. Debug Output (optional)
  printDebug();
  
  delay(200);  // Main loop delay
}

// Accurate voltage reading with calibration
float readVoltage(int pin) {
  static float filtered[3] = {0};
  float raw = analogRead(pin) * (5.0 / 1023.0) * VOLTAGE_SCALING;
  filtered[pin-A0] = filtered[pin-A0] * 0.9 + raw * 0.1;  // Low-pass filter
  return filtered[pin-A0];
}

// Phase selection with hysteresis
byte selectPhase() {
  bool rValid = isPhaseValid(voltageR, voltageY, voltageB, 'R');
  bool yValid = isPhaseValid(voltageY, voltageR, voltageB, 'Y');
  bool bValid = isPhaseValid(voltageB, voltageR, voltageY, 'B');

  // Priority: R > Y > B
  if (rValid) return 1;
  if (yValid) return 2;
  if (bValid) return 3;
  return activePhase;  // Maintain current phase if none are valid
}

bool isPhaseValid(float mainV, float compareV1, float compareV2, char phase) {
  // Basic voltage check
  if (mainV < MIN_VOLTAGE || mainV > MAX_VOLTAGE) return false;
  
  // Hysteresis check
  float diff1 = fabs(mainV - compareV1);
  float diff2 = fabs(mainV - compareV2);
  
  return (diff1 > HYSTERESIS) && (diff2 > HYSTERESIS);
}

// Safe phase switching
void switchPhase(byte phase) {
  // 1. Turn off all relays first
  digitalWrite(RELAY_R, LOW);
  digitalWrite(RELAY_Y, LOW);
  digitalWrite(RELAY_B, LOW);
  delay(100);  // Critical break-before-make delay
  
  // 2. Activate new relay
  switch(phase) {
    case 1: digitalWrite(RELAY_R, HIGH); break;
    case 2: digitalWrite(RELAY_Y, HIGH); break;
    case 3: digitalWrite(RELAY_B, HIGH); break;
  }
  
  Serial.print("Switched to Phase ");
  Serial.println(phase == 1 ? "R" : phase == 2 ? "Y" : "B");
}

// Clear LCD display
void updateDisplay() {
  lcd.clear();
  
  // Line 1: All phase voltages
  lcd.print("R:"); lcd.print(voltageR, 1); lcd.print("V ");
  lcd.print("Y:"); lcd.print(voltageY, 1); lcd.print("V");
  
  // Line 2: Active phase
  lcd.setCursor(0, 1);
  lcd.print("Active: ");
  lcd.print(activePhase == 1 ? "R" : activePhase == 2 ? "Y" : activePhase == 3 ? "B" : "-");
}

// Optional debug output
void printDebug() {
  Serial.print("R:"); Serial.print(voltageR, 1);
  Serial.print(" Y:"); Serial.print(voltageY, 1);
  Serial.print(" B:"); Serial.print(voltageB, 1);
  Serial.print(" Active:"); 
  Serial.println(activePhase == 1 ? "R" : activePhase == 2 ? "Y" : activePhase == 3 ? "B" : "None");
}
