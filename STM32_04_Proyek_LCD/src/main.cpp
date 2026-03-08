/**
 * @file main.cpp
 * @brief Program 04: Button Debounce State Machine (Pull-Up) + LCD 16x2 I2C
 *
 * WIRING:
 *   PB0  → Tombol → GND  (pull-up internal, aktif-LOW)
 *   PC13 → LED built-in  (active LOW)
 *   PB6  → SCL LCD I2C
 *   PB7  → SDA LCD I2C
 *   LCD VCC → 5V, LCD GND → GND
 */

#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>

// ==================== KONFIGURASI ====================
#define BUTTON_PIN      PB0       // Tombol → GND (pull-up internal)
#define LED_PIN         PC13      // LED built-in (active LOW)
#define DEBOUNCE_MS     50
#define LCD_ADDR        0x27      // Ganti 0x3F jika LCD tidak tampil
#define LCD_COLS        16
#define LCD_ROWS        2

// ==================== LCD ====================
LiquidCrystal_I2C lcd(LCD_ADDR, LCD_COLS, LCD_ROWS);

// Active levels for clearer intent with active-LOW LED
const bool LED_ON_LEVEL = LOW;
const bool LED_OFF_LEVEL = HIGH;

// ==================== STATE MACHINE ====================
typedef enum {
    BTN_IDLE,
    BTN_DEBOUNCE,
    BTN_PRESSED,
    BTN_RELEASED
} ButtonState_t;

// ==================== VARIABEL ====================
ButtonState_t buttonState = BTN_IDLE;
bool lastButtonRead = HIGH;
unsigned long debounceStartTime = 0;
unsigned long pressStartTime = 0;
uint32_t      pressCount     = 0;
unsigned long lastDuration   = 0;
bool          lcdNeedsUpdate = true;

// ==================== FUNGSI LCD ====================
void updateLCD() {
    lcd.clear();

    // Baris 1: status state
    lcd.setCursor(0, 0);
    switch (buttonState) {
        case BTN_IDLE:     lcd.print("Status : IDLE   "); break;
        case BTN_DEBOUNCE: lcd.print("Status : BOUNCE "); break;
        case BTN_PRESSED:  lcd.print("Status : PRESSED"); break;
        case BTN_RELEASED: lcd.print("Status :RELEASED"); break;
    }

    // Baris 2: jumlah tekan + durasi terakhir
    lcd.setCursor(0, 1);
    lcd.print("Cnt:");
    lcd.print(pressCount);
    lcd.print(" Dur:");
    if (lastDuration > 0) {
        lcd.print(lastDuration);
        lcd.print("ms");
    } else {
        lcd.print("--      ");
    }
}

// ==================== SETUP ====================
void setup() {
    Serial.begin(115200);
    delay(2000);

    // Init LCD
    Wire.begin();
    lcd.init();
    lcd.backlight();
    lcd.setCursor(0, 0);
    lcd.print(" Button Pull-Up ");
    lcd.setCursor(0, 1);
    lcd.print("  + LCD 16x2   ");
    delay(2000);
    lcd.clear();

    // Init pin
    pinMode(BUTTON_PIN, INPUT_PULLUP);
    pinMode(LED_PIN, OUTPUT);
    digitalWrite(LED_PIN, LED_OFF_LEVEL);

    Serial.println("\n========================================");
    Serial.println("Button Debounce Pull-Up + LCD 16x2");
    Serial.println("========================================");
    Serial.println("PB0=Tombol-GND | PB6=SCL | PB7=SDA\n");

    updateLCD();
}

// ==================== LOOP ====================
void loop() {
    bool currentRead = digitalRead(BUTTON_PIN);
    
    switch (buttonState) {
        case BTN_IDLE:
            if (currentRead == LOW && lastButtonRead == HIGH) {
                buttonState = BTN_DEBOUNCE;
                debounceStartTime = millis();
                lcdNeedsUpdate = true;
            }
            break;
            
        case BTN_DEBOUNCE:
            if (millis() - debounceStartTime >= DEBOUNCE_MS) {
                if (currentRead == LOW) {
                    buttonState    = BTN_PRESSED;
                    pressStartTime = millis();
                    pressCount++;
                    digitalWrite(LED_PIN, LED_ON_LEVEL);
                    Serial.printf("Button PRESSED #%lu - LED ON\n", pressCount);
                    lcdNeedsUpdate = true;
                } else {
                    buttonState    = BTN_IDLE;
                    lcdNeedsUpdate = true;
                }
            }
            break;
            
        case BTN_PRESSED:
            if (currentRead == HIGH) {
                buttonState = BTN_RELEASED;
                debounceStartTime = millis();
                lcdNeedsUpdate = true;
            }
            break;
            
        case BTN_RELEASED:
            if (millis() - debounceStartTime >= DEBOUNCE_MS) {
                if (currentRead == HIGH) {
                    lastDuration = millis() - pressStartTime;
                    digitalWrite(LED_PIN, LED_OFF_LEVEL);
                    Serial.printf("Button RELEASED - Duration: %lu ms\n\n", lastDuration);
                    buttonState    = BTN_IDLE;
                    lcdNeedsUpdate = true;
                } else {
                    buttonState    = BTN_PRESSED;
                    lcdNeedsUpdate = true;
                }
            }
            break;
    }
    
    // Update LCD hanya saat ada perubahan state
    if (lcdNeedsUpdate) {
        updateLCD();
        lcdNeedsUpdate = false;
    }

    lastButtonRead = currentRead;
}

/**
 * WIRING:
 *   PB0  → Tombol → GND  (pull-up internal)
 *   PC13 → LED built-in  (active LOW)
 *   PB6  → SCL LCD I2C
 *   PB7  → SDA LCD I2C
 *   LCD VCC → 5V, LCD GND → GND
 *   Alamat I2C: 0x27 (ganti 0x3F jika tidak tampil)
 */
