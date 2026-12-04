#include "ALS31300.h"


//Constructor
ALS31300::ALS31300(uint8_t address, TwoWire &wire, ALS31300_Variant variant)
    : _address(address), _wire(&wire), _access_mode_entered(false), _variant(variant) {}

float ALS31300::_getSensitivityXY() const
{
    switch(_variant)
    {
        case ALS31300_VARIANT_500G:  return ALS31300_SENS_500G;
        case ALS31300_VARIANT_1000G: return ALS31300_SENS_1000G;
        case ALS31300_VARIANT_2000G: return ALS31300_SENS_2000G;
        case ALS31300_VARIANT_JOY:   return ALS31300_SENS_JOY_XY;
        default:                      return ALS31300_SENS_500G;
    }
}

float ALS31300::_getSensitivityZ() const
{
    switch(_variant)
    {
        case ALS31300_VARIANT_500G:  return ALS31300_SENS_500G;
        case ALS31300_VARIANT_1000G: return ALS31300_SENS_1000G;
        case ALS31300_VARIANT_2000G: return ALS31300_SENS_2000G;
        case ALS31300_VARIANT_JOY:   return ALS31300_SENS_JOY_Z;
        default:                      return ALS31300_SENS_500G;
    }
}

bool ALS31300::begin()
{
    uint32_t read_value;
    return readRegister(ALS31300_REG_CONFIG, read_value);
}

bool ALS31300::enterCustomerAccessMode()
{
    if(!writeRegister(ALS31300_REG_ACCESS, ALS31300_ACCESS_CODE))
        return false;
    _access_mode_entered = true;
    return true;
}

//Slave address management
bool ALS31300::readStoredAddress(uint8_t &out_address)
{
    uint32_t value;
    if (!readRegister(ALS31300_REG_CONFIG, value))
        return false;
    out_address = (value >> ALS31300_SLAVE_ADDR_SHIFT) & ALS31300_SLAVE_ADDR_MASK;
    return true;
}

bool ALS31300::writeStoredAddress(uint8_t new_address)
{
    if(new_address < 0x08 || new_address > 0x77)
        return false;
    
    if(!_access_mode_entered && !enterCustomerAccessMode())
        return false;
    
    uint32_t value;
    if(!readRegister(ALS31300_REG_CONFIG, value))
        return false;
    
    value &= ~((uint32_t)ALS31300_SLAVE_ADDR_MASK << ALS31300_SLAVE_ADDR_SHIFT);
    value |= ((uint32_t)(new_address & ALS31300_SLAVE_ADDR_MASK)) << ALS31300_SLAVE_ADDR_SHIFT;
    
    if(!writeRegister(ALS31300_REG_CONFIG, value))
        return false;
    
    delay(ALS31300_EEPROM_WRITE_DELAY_MS);
    
    return true;
}

// Disable Slave ADC bit (bit 17 of 0x02)
bool ALS31300::setDisableSlaveADC(bool disable)
{
    if(!_access_mode_entered && !enterCustomerAccessMode())
        return false;
    uint32_t value;
    if(!readRegister(ALS31300_REG_CONFIG, value))
        return false;
    if(disable)
        value |= (1UL << ALS31300_DISABLE_SLAVE_ADC_BIT);
    else    
        value &= ~(1UL << ALS31300_DISABLE_SLAVE_ADC_BIT);
    
    if(!writeRegister(ALS31300_REG_CONFIG, value))
        return false;
    
    delay(ALS31300_EEPROM_WRITE_DELAY_MS);
    return true;
}

bool ALS31300::getDisableSlaveADC(bool &out_disabled)
{
    uint32_t value;
    if(!readRegister(ALS31300_REG_CONFIG, value))
        return false;
    out_disabled = (value >> ALS31300_DISABLE_SLAVE_ADC_BIT) & 1;
    return true;
}

//Cached state (no I²C)
uint8_t ALS31300::getConfiguredAddress() const 
{ 
    return _address; 
}

//Low-level register access
bool ALS31300::readRegister(uint8_t register_address, uint32_t &value)
{
    _wire->beginTransmission(_address);
    _wire->write(register_address); 
    if(_wire->endTransmission(false) != 0)
        return false;
    if(_wire->requestFrom(_address, (uint8_t)4) != 4)
        return false;
    value = 0;
    for(int i = 0; i < 4; i++)
    {
        value = value << 8;
        value |= _wire->read();
    }
    return true;
}

bool ALS31300::writeRegister(uint8_t register_address, uint32_t value)
{
    _wire->beginTransmission(_address);
    _wire->write(register_address);
    for(int i = 3; i >= 0; --i)
    {
        _wire->write((value >> (8 * i)) & 0xFF);
    }
    return _wire->endTransmission() == 0;
}




// Sensor variant management
void ALS31300::setVariant(ALS31300_Variant variant)
{
    _variant = variant;
}

ALS31300_Variant ALS31300::getVariant() const
{
    return _variant;
}

// Magnetic field reading
// Reads X, Y, Z as raw 12-bit signed values
bool ALS31300::readFieldRaw(int16_t &x, int16_t &y, int16_t &z)
{
    uint32_t reg28, reg29;
    if(!readRegister(ALS31300_REG_DATA_MSB, reg28))
        return false;
    if(!readRegister(ALS31300_REG_DATA_LSB, reg29))
        return false;

    uint16_t x_raw = (((reg28 >> ALS31300_X_MSB_SHIFT) & ALS31300_X_MSB_MASK) << ALS31300_MSB_SHIFT_IN_12BIT)
                   | ((reg29 >> ALS31300_X_LSB_SHIFT) & ALS31300_X_LSB_MASK);
    
    uint16_t y_raw = (((reg28 >> ALS31300_Y_MSB_SHIFT) & ALS31300_Y_MSB_MASK) << ALS31300_MSB_SHIFT_IN_12BIT)
                   | ((reg29 >> ALS31300_Y_LSB_SHIFT) & ALS31300_Y_LSB_MASK);
    
    uint16_t z_raw = (((reg28 >> ALS31300_Z_MSB_SHIFT) & ALS31300_Z_MSB_MASK) << ALS31300_MSB_SHIFT_IN_12BIT)
                   | ((reg29 >> ALS31300_Z_LSB_SHIFT) & ALS31300_Z_LSB_MASK);
                   
    x = signExtend12bit(x_raw);
    y = signExtend12bit(y_raw);
    z = signExtend12bit(z_raw);
    return true;
}

// Reads X, Y, Z in gauss (requires correct variant set)
bool ALS31300::readFieldGauss(float &x, float &y, float &z)
{
    int16_t x_raw, y_raw, z_raw;
    if(!readFieldRaw(x_raw, y_raw, z_raw))
        return false;
    float sens_xy = _getSensitivityXY();
    float sens_z  = _getSensitivityZ();
    x = (float)x_raw / sens_xy;
    y = (float)y_raw / sens_xy;
    z = (float)z_raw / sens_z;
    
    return true;
}


// Temperature reading
// Reads raw 12-bit unsigned temperature value (combined from 0x28 and 0x29)
bool ALS31300::readTemperatureRaw(uint16_t &raw_value)
{
    uint32_t reg28, reg29;
    
    if(!readRegister(ALS31300_REG_DATA_MSB, reg28))
        return false;
    if(!readRegister(ALS31300_REG_DATA_LSB, reg29))
        return false;

    raw_value = (((reg28 >> ALS31300_TEMP_MSB_SHIFT) & ALS31300_TEMP_MSB_MASK) << 6)
              | ((reg29 >> ALS31300_TEMP_LSB_SHIFT) & ALS31300_TEMP_LSB_MASK);
    
    return true;
}

// Reads temperature in Celsius
bool ALS31300::readTemperatureCelsius(float &celsius)
{
    uint16_t raw;
    if(!readTemperatureRaw(raw))
        return false;
    
    celsius = (ALS31300_TEMP_MULTIPLIER * ((float)raw - ALS31300_TEMP_OFFSET))
              / ALS31300_TEMP_DIVIDER;
    
    return true;
}

// Status flags (reads register 0x28)
bool ALS31300::isNewDataAvailable(bool &available)
{
    uint32_t reg28;
    if(!readRegister(ALS31300_REG_DATA_MSB, reg28))
        return false;
    
    available = (reg28 >> ALS31300_NEW_DATA_BIT) & 1;
    return true;
}

bool ALS31300::isInterruptTriggered(bool &triggered)
{
    uint32_t reg28;
    
    if(!readRegister(ALS31300_REG_DATA_MSB, reg28))
        return false;
    
    triggered = (reg28 >> ALS31300_INTERRUPT_BIT) & 1;
    return true;
}

// Static helper – sign extension
int16_t ALS31300::signExtend12bit(uint16_t value)
{
    if(value & ALS31300_12BIT_SIGN_BIT)
        return (int16_t)(value | ALS31300_12BIT_SIGN_EXTEND);
    else
        return (int16_t)value;
}