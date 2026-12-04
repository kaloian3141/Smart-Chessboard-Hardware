#ifndef ALS31300_H
#define ALS31300_H
#include <Wire.h>
#include <Arduino.h>

#define ALS31300_DEFAULT_ADDRESS 0x00
#define ALS31300_REG_CONFIG 0x02
#define ALS31300_REG_ACCESS 0x35
#define ALS31300_ACCESS_CODE 0x2C413534UL
#define ALS31300_SLAVE_ADDR_SHIFT 10
#define ALS31300_SLAVE_ADDR_MASK 0x7F
#define ALS31300_DISABLE_SLAVE_ADC_BIT 17
#define ALS31300_EEPROM_WRITE_DELAY_MS 50

// Data registers
#define ALS31300_REG_DATA_MSB    0x28
#define ALS31300_REG_DATA_LSB    0x29

// Register 0x28 bit layout (X/Y/Z MSBs, flags, Temp MSB)
#define ALS31300_X_MSB_SHIFT 24
#define ALS31300_X_MSB_MASK 0xFF
#define ALS31300_Y_MSB_SHIFT 16
#define ALS31300_Y_MSB_MASK 0xFF
#define ALS31300_Z_MSB_SHIFT 8
#define ALS31300_Z_MSB_MASK 0xFF
#define ALS31300_NEW_DATA_BIT 7
#define ALS31300_INTERRUPT_BIT 6
#define ALS31300_TEMP_MSB_SHIFT 0
#define ALS31300_TEMP_MSB_MASK 0x3F

// Register 0x29 bit layout (X/Y/Z LSBs, hall status, Temp LSB)

#define ALS31300_INT_WRITE_BIT 20
#define ALS31300_X_LSB_SHIFT 16
#define ALS31300_X_LSB_MASK 0x0F
#define ALS31300_Y_LSB_SHIFT 12
#define ALS31300_Y_LSB_MASK 0x0F 
#define ALS31300_Z_LSB_SHIFT 8
#define ALS31300_Z_LSB_MASK 0x0F
#define ALS31300_TEMP_LSB_SHIFT 0
#define ALS31300_TEMP_LSB_MASK 0x3F

// Data assembly constants
#define ALS31300_MSB_SHIFT_IN_12BIT 4
#define ALS31300_12BIT_SIGN_BIT 0x0800
#define ALS31300_12BIT_SIGN_EXTEND 0xF000

// Temperature conversion
#define ALS31300_TEMP_MULTIPLIER 302
#define ALS31300_TEMP_OFFSET 1708
#define ALS31300_TEMP_DIVIDER 4096.0f


// Sensitivity values (LSB per gauss)
#define ALS31300_SENS_500G 4.0f
#define ALS31300_SENS_1000G 2.0f
#define ALS31300_SENS_2000G 1.0f
#define ALS31300_SENS_JOY_XY 1.0f
#define ALS31300_SENS_JOY_Z 0.25f

enum ALS31300_Variant {
    ALS31300_VARIANT_500G,
    ALS31300_VARIANT_1000G,
    ALS31300_VARIANT_2000G,
    ALS31300_VARIANT_JOY
};

class ALS31300 {
private:
    uint8_t _address;
    TwoWire *_wire;
    bool _access_mode_entered;
    ALS31300_Variant _variant;

    // Returns sensitivity for XY axes based on current variant
    float _getSensitivityXY() const;
    // Returns sensitivity for Z axis based on current variant
    float _getSensitivityZ() const;

public:
    //Constructor
    ALS31300(uint8_t address,
            TwoWire &wire = Wire, 
            ALS31300_Variant variant = ALS31300_VARIANT_500G);

    bool begin();
    bool enterCustomerAccessMode();

    //Slave address management
    bool readStoredAddress(uint8_t &out_address);
    bool writeStoredAddress(uint8_t new_address);

    // Disable Slave ADC bit (bit 17 of 0x02)
    bool setDisableSlaveADC(bool disable);
    bool getDisableSlaveADC(bool &out_disabled);

    //Cached state (no I²C)
    uint8_t getConfiguredAddress() const;

    //Low-level register access
    bool readRegister(uint8_t register_address, uint32_t &value);
    bool writeRegister(uint8_t register_address, uint32_t value);

    // Sensor variant management
    void setVariant(ALS31300_Variant variant);
    ALS31300_Variant getVariant() const;

    // Magnetic field reading
    // Reads X, Y, Z as raw 12-bit signed values
    bool readFieldRaw(int16_t &x, int16_t &y, int16_t &z);

    // Reads X, Y, Z in gauss (requires correct variant set)
    bool readFieldGauss(float &x, float &y, float &z);

    // Temperature reading
    // Reads raw 12-bit unsigned temperature value (combined from 0x28 and 0x29)
    bool readTemperatureRaw(uint16_t &raw_value);

    // Reads temperature in Celsius
    bool readTemperatureCelsius(float &celsius);


    // Status flags (reads register 0x28)
    bool isNewDataAvailable(bool &available);
    bool isInterruptTriggered(bool &triggered);

    // Static helper – sign extension
    static int16_t signExtend12bit(uint16_t value);
};

#endif