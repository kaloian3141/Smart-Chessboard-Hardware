#include <Arduino.h>
#include <Wire.h>
#include <Preferences.h>
#include "ALS31300.h"

#define SDA_PIN 21
#define SCL_PIN 22
#define BUTTON_PIN 25
#define CHESS_BASE_ADDRESS 0x10

volatile bool button_pressed = false;
uint8_t current_square_index = 0;
Preferences prefs;

void IRAM_ATTR onButtonPress(void);

const char* squareName(uint8_t index);
void setup() 
{
    Serial.begin(115200);
    delay(500);
    
    pinMode(BUTTON_PIN, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), onButtonPress, FALLING);
    
    Wire.begin(SDA_PIN, SCL_PIN);
    Wire.setClock(100000);
    
    prefs.begin("chess", false);
    current_square_index = prefs.getUChar("sq_index", 0);
    
    Serial.println("\n=== ALS31300 Address Programmer ===");
    Serial.print("Next square: ");
    Serial.print(squareName(current_square_index));
    Serial.print(" (0x");
    Serial.print(CHESS_BASE_ADDRESS + current_square_index, HEX);
    Serial.println(")");
    Serial.println("Place sensor and press button.");
}

void loop() 
{
    if(!button_pressed) 
    {
        delay(10);
        return;
    }
    button_pressed = false;
    delay(50);
    if(digitalRead(BUTTON_PIN) != LOW) 
        return;
    
    if(current_square_index >= 64) 
    {
        Serial.println("All 64 squares programmed.");
        return;
    }
    
    uint8_t new_addr = CHESS_BASE_ADDRESS + current_square_index;
    const char* sq = squareName(current_square_index);
    
    Serial.println();
    Serial.print(">>> Programming sensor as ");
    Serial.print(sq);
    Serial.print(" (0x");
    Serial.print(new_addr, HEX);
    Serial.println(")");
    
    ALS31300 sensor(ALS31300_DEFAULT_ADDRESS, Wire, ALS31300_VARIANT_2000G);
    
    if(!sensor.begin()) 
    {
        Serial.println("ERROR: sensor not found");
        return;
    }
    
    if(!sensor.enterCustomerAccessMode()) 
    {
        Serial.println("ERROR: access mode");
        return;
    }
    
    if(!sensor.writeStoredAddress(new_addr)) 
    {
        Serial.println("ERROR: write address");
        return;
    }
    
    if(!sensor.setDisableSlaveADC(true)) 
    {
        Serial.println("ERROR: could not set DisableSlaveADC");
    }
    
    current_square_index++;
    prefs.putUChar("sq_index", current_square_index);

    Serial.println("Sensor address programmed successfully.");

    if(current_square_index < 64) 
    {
        Serial.print("Next: ");
        Serial.print(squareName(current_square_index));
        Serial.print(" (0x");
        Serial.print(CHESS_BASE_ADDRESS + current_square_index, HEX);
        Serial.println(")");
    }
}

void IRAM_ATTR onButtonPress(void) 
{
    button_pressed = true;
}

const char* squareName(uint8_t index) 
{
    static char buf[3];
    buf[0] = 'a' + (index / 8);
    buf[1] = '1' + (index % 8);
    buf[2] = '\0';
    return buf;
}