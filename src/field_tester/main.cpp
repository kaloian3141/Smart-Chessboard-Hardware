#include <Arduino.h>
#include <Wire.h>
#include "ALS31300.h"

#define SDA_PIN 21
#define SCL_PIN 22
#define BUTTON_PIN 25


#define SENSOR_ADDRESS 0x10

#define SAMPLES_PER_READING 8

ALS31300 sensor(SENSOR_ADDRESS, Wire, ALS31300_VARIANT_2000G);

volatile bool button_pressed = false;

void onButtonPress(void);

void setup() 
{
    Serial.begin(115200);
    delay(500);
    
    pinMode(BUTTON_PIN, INPUT_PULLUP);
    attachInterrupt(digitalPinToInterrupt(BUTTON_PIN), onButtonPress, FALLING);
    
    Wire.begin(SDA_PIN, SCL_PIN);
    Wire.setClock(400000);
    
    Serial.println("\n=== ALS31300 Field Tester ===");
    Serial.print("Sensor address: 0x");
    Serial.println(SENSOR_ADDRESS, HEX);
    
    if(!sensor.begin()) 
    {
        Serial.println("ERROR: Sensor not found!");
        while(1) 
           delay(1000);
    }
    
    Serial.println("Sensor OK. Press button to take a reading.");
    Serial.println();
}

void loop()
{
    if(!button_pressed) 
    {
        delay(10);
        return;
    }
    button_pressed = false;
    
    float sum_x = 0, sum_y = 0, sum_z = 0;
    int ok = 0;
    
    for(int i = 0; i < SAMPLES_PER_READING; i++) 
    {
        float x, y, z;
        if(sensor.readFieldGauss(x, y, z)) 
        {
            sum_x += x;
            sum_y += y;
            sum_z += z;
            ok++;
        }
        delay(2);
    }
    
    if(ok == 0) 
    {
        Serial.println("Read failed");
        return;
    }
    
    float x = sum_x / ok;
    float y = sum_y / ok;
    float z = sum_z / ok;
    float magnitude = sqrt(x*x + y*y + z*z);
    
    Serial.print("X=");
    Serial.print(x, 2);
    Serial.print(" G   Y=");
    Serial.print(y, 2);
    Serial.print(" G   Z=");
    Serial.print(z, 2);
    Serial.print(" G   |B|=");
    Serial.print(magnitude, 2);
    Serial.println(" G");

    Serial.println("Reading complete.");
}

void IRAM_ATTR onButtonPress(void) 
{
    button_pressed = true;
}