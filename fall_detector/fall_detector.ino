#include <Wire.h>
#include <MPU9250_asukiaaa.h>
#include <LiquidCrystal.h>
#include <DHT.h>

// ====================== GLOBAL DEFINITIONS ======================

// LCD connections using Arduino pins 7, 8, 9, 10, 11, 12
LiquidCrystal lcd(7, 8, 9, 10, 11, 12);

// Sensor pins and components
#define SOUND_SENSOR_AO A0   // Analog output from the sound sensor
#define SOUND_SENSOR_DO 2    // Digital output from the sound sensor
#define BUZZER_PIN 3         // Buzzer for fall detection alerts
#define LED_PIN 6            // LED for sound detection alert
#define TEMP_SENSOR_PIN 4    // DHT11 Temperature Sensor Pin
#define BUTTON_PIN 13        // Emergency button (Connected to pin 13)

// Temperature LEDs
#define TEMP_LED_HOT A1      // Red LED for high temperature
#define TEMP_LED_NORMAL A2   // White LED for normal temperature
#define TEMP_LED_COLD A3     // Blue LED for low temperature

// Create MPU9250 sensor object and DHT sensor object
MPU9250_asukiaaa mpu;
DHT dht(TEMP_SENSOR_PIN, DHT11);

// Global variables for timing and sensor readings
unsigned long lastSoundCheckTime = 0;   // Timer for sound sensor checks
unsigned long lastLCDUpdate = 0;       // Timer for LCD updates
int soundAnalog = 0;                   // Latest sound sensor reading
float totalAccel = 0.0;                // Latest total acceleration
float temperature = 0.0;               // Latest temperature reading
bool buzzerActive = false;             // Buzzer state for fall detection

// ============== FUNCTION PROTOTYPES ==============
void triggerBuzzer();
void stopBuzzer();

void setup() {
  // Begin serial communication for debugging and Telegram messages
  Serial.begin(9600);

  // Initialize I2C and MPU9250 sensor for accelerometer data
  Wire.begin();
  mpu.setWire(&Wire);
  mpu.beginAccel();

  // Initialize DHT11 sensor
  dht.begin();

  // Set pin modes
  pinMode(BUZZER_PIN, OUTPUT);
  pinMode(LED_PIN, OUTPUT);
  pinMode(SOUND_SENSOR_AO, INPUT);
  pinMode(SOUND_SENSOR_DO, INPUT);
  pinMode(BUTTON_PIN, INPUT_PULLUP); // Internal pull-up for emergency button

  // Set pin modes for temperature LEDs
  pinMode(TEMP_LED_HOT, OUTPUT);
  pinMode(TEMP_LED_NORMAL, OUTPUT);
  pinMode(TEMP_LED_COLD, OUTPUT);

  // Initialize the LCD (16 columns, 2 rows)
  lcd.begin(16, 2);
  lcd.print("LCD Connected!");
  delay(1000);
  lcd.clear();

  Serial.println("MPU9250, DHT11 & Sound Sensor Initialized!");
}

void loop() {
  unsigned long currentMillis = millis();

  // =============== SOUND DETECTION EVERY 0.5 SECONDS ===============
  if (currentMillis - lastSoundCheckTime >= 500) {
    lastSoundCheckTime = currentMillis;

    // Read the analog value from the sound sensor
    soundAnalog = analogRead(SOUND_SENSOR_AO);

    // Check if the sound level exceeds the threshold
    if (soundAnalog >= 665) {
      Serial.println("🚨 Loud Sound Detected! (Cough/Sneeze)");
      Serial.print("Sound Level: ");
      Serial.println(soundAnalog);

      // Turn on the sound detection LED for 0.5 seconds
      digitalWrite(LED_PIN, HIGH);
      delay(500);
      digitalWrite(LED_PIN, LOW);

      // Display alert on LCD
      lcd.clear();
      lcd.setCursor(0, 0);
      lcd.print("Cough/Sneeze");
      lcd.setCursor(0, 1);
      lcd.print("Need help?");
      delay(4000);
      lcd.clear();
    }
  }

  // =================== TEMPERATURE MONITORING ===================
  temperature = dht.readTemperature(); // Read temperature in Celsius

  if (!isnan(temperature)) {
    // Turn all temperature LEDs off first
    digitalWrite(TEMP_LED_HOT, LOW);
    digitalWrite(TEMP_LED_NORMAL, LOW);
    digitalWrite(TEMP_LED_COLD, LOW);

    // Turn on the corresponding LED based on the temperature
    if (temperature >= 28) {
      // High temperature → Red LED
      digitalWrite(TEMP_LED_HOT, HIGH);
      lcd.print("Warning,high temp");
      Serial.println("🔥 HIGH temperature detected, Nurse/Doctor Requested!");
      delay(10000);
      lcd.clear();

    } else if (temperature >= 18 && temperature < 28) {
      // Normal temperature → White LED
      digitalWrite(TEMP_LED_NORMAL, HIGH);
    } else {
      // Low temperature → Blue LED
      digitalWrite(TEMP_LED_COLD, HIGH);
      lcd.print("Warning,Low temp");
      Serial.println("❄️ LOW temperature detected, Nurse/Doctor Requested!");
    }
  }

  // =================== FALL DETECTION ===================
  mpu.accelUpdate();
  float accelX = mpu.accelX();
  float accelY = mpu.accelY();
  float accelZ = mpu.accelZ();
  totalAccel = sqrt(accelX * accelX + accelY * accelY + accelZ * accelZ);

  // If total acceleration is above 1.75, we consider it a fall/faint
  if (totalAccel > 1.5) {
    Serial.println("💥 FALL DETECTED! Possible Faint/fall.");
    Serial.print("Acceleration: ");
    Serial.println(totalAccel);

    // Activate buzzer continuously until stopped by button press
    buzzerActive = true;
    
    // Display fall alert on LCD
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Fall or Fainted");
    lcd.setCursor(0, 1);
    lcd.print("Urgent Help Needed");
    delay(3000);
    lcd.clear();
  }

  // =========== CHECK FOR EMERGENCY BUTTON PRESS ===========
  if (digitalRead(BUTTON_PIN) == LOW) { // Button Pressed
    Serial.println("⚠ Emergency! Nurse/Doctor Requested!");
    
    // Display emergency message on LCD
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("Emergency Alert!");
    lcd.setCursor(0, 1);
    lcd.print("Doctor Requested!");
    
    delay(3000); // Keep message for 5 seconds
    lcd.clear();

    // Stop the buzzer if it was active
    if (buzzerActive) {
      stopBuzzer();
    }
  }

  // Keep the buzzer beeping if a fall was detected
  if (buzzerActive) {
    triggerBuzzer();
  }

  // =========== DEFAULT LCD MESSAGE EVERY 2 SECONDS ===========
  if (currentMillis - lastLCDUpdate >= 4000) {
    lastLCDUpdate = currentMillis;

    // Clear LCD and show default status
    lcd.clear();
    lcd.setCursor(0, 0);
    lcd.print("All is Good");
    lcd.setCursor(0, 1);
    lcd.print("Keep Safe");

    // Send data to Serial for Telegram
    Serial.print("Accel: ");
    Serial.print(totalAccel, 2);
    Serial.print(", Sound: ");
    Serial.print(soundAnalog);
    Serial.print(", Temp: ");
    Serial.print(temperature);
    Serial.println("°C");
    Serial.println("All is good, no action needed");
    // Serial.println(".");
  }

  delay(50); // Small delay for loop stability
}

// ============== BUZZER FUNCTIONS ==============
void triggerBuzzer() {
  digitalWrite(BUZZER_PIN, HIGH);
  delay(250);
  digitalWrite(BUZZER_PIN, LOW);
  delay(250);
}

void stopBuzzer() {
  buzzerActive = false;
  digitalWrite(BUZZER_PIN, LOW);
}
