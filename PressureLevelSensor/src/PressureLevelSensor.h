#ifndef PRESSURE_LEVEL_SENSOR_H
#define PRESSURE_LEVEL_SENSOR_H

#include <Arduino.h>
#include <ModbusMaster.h>

// ---- Modbus instance (shared across library) ----
extern ModbusMaster node;

// ---- Holykell Pressure & Level Transmitter register map (RS485 Modbus RTU, V1.3) ----
// All multi-register values (float/int32/uint32/uint64) are BIG-ENDIAN:
// the first register holds the most significant word.

// User-written configuration
#define SENSOR_TYPE_ADDRESS         0x00  // 1 reg,  uint16, READ ONLY   - Span 1-65535
#define SLAVE_ADDRESS_ADDRESS       0x01  // 1 reg,  uint16, R/W         - 1-254, 0=broadcast
#define BAUD_RATE_ADDRESS           0x02  // 1 reg,  uint16, R/W         - 0:19200 1:9600(default) 2:4800 3:2400 4:1200
#define CHECK_BIT_ADDRESS           0x03  // 1 reg,  uint16, R/W         - 0:odd 1:none(default) 2:even
#define DENSITY_ADDRESS             0x04  // 2 regs, float,  R/W         - default 1000 -> 1.000 g/cm3

// Display units (same code table shared by pressure/level/temp - see pressureLevelUnitToString)
#define PRESSURE_UNIT_ADDRESS       0x06  // 1 reg,  uint16, R/W (pressure sensors only)
#define LEVEL_UNIT_ADDRESS          0x07  // 1 reg,  uint16, R/W (level sensors only)
#define TEMP_UNIT_ADDRESS           0x08  // 1 reg,  uint16, R/W (temp-output sensors only)

// Integer measurement values (need external decimal-point scaling)
#define PRESSURE_VALUE_ADDRESS      0x10  // 2 regs, int32,  R/W (pressure sensors only)
#define PRESSURE_DECIMALS_ADDRESS   0x12  // 1 reg,  uint16, READ ONLY
#define LEVEL_VALUE_ADDRESS         0x13  // 2 regs, int32,  R/W (level sensors only)
#define LEVEL_DECIMALS_ADDRESS      0x15  // 1 reg,  uint16, READ ONLY
#define TEMP_VALUE_ADDRESS          0x16  // 2 regs, int32,  R/W (temp-output sensors only)
#define TEMP_DECIMALS_ADDRESS       0x18  // 1 reg,  uint16, READ ONLY

// Device identity
#define HARDWARE_VERSION_ADDRESS    0x22  // 1 reg,  uint16, READ ONLY
#define SOFTWARE_VERSION_ADDRESS    0x23  // 1 reg,  uint16, READ ONLY
#define CALIBRATION_DATE_ADDRESS    0x2D  // 2 regs, uint32, R/W
#define SERIAL_NUMBER_ADDRESS       0x2F  // 4 regs, uint64, R/W

// Operating configuration
#define OPERATING_MODE_ADDRESS      0x33  // 1 reg,  uint16, R/W - 0:low power 1:normal
#define FILTER_TIME_ADDRESS         0x34  // 1 reg,  uint16, R/W - 1 decimal place (10 = 1.0s)
#define FACTORY_RESET_ADDRESS       0x35  // 1 reg,  uint16, WRITE ONLY - any value restores defaults & restarts device
#define REPORT_INTERVAL_ADDRESS     0x36  // 1 reg,  uint16, R/W - seconds, 0=disabled (puts device into unsolicited push mode if >0!)

// Calibration
#define PRESSURE_OFFSET_ADDRESS     0x37  // 2 regs, float, R/W
#define BLIND_AREA_ADDRESS          0x39  // 2 regs, float, R/W - mm
#define TEMP_OFFSET_ADDRESS         0x3B  // 1 reg,  int16, R/W - 1 decimal place (15 = 1.5 degC)

// Floating point measurement values (recommended - already in engineering units)
#define PRESSURE_FLOAT_ADDRESS      0x3C  // 2 regs, float, READ ONLY (pressure sensors only)
#define LEVEL_FLOAT_ADDRESS         0x3E  // 2 regs, float, READ ONLY (level sensors only)
#define TEMP_FLOAT_ADDRESS          0x40  // 2 regs, float, READ ONLY (temp-output sensors only)

// ---- Display unit codes (registers 0x06 / 0x07 / 0x08) ----
#define UNIT_PA      0
#define UNIT_KPA     1
#define UNIT_MPA     2
#define UNIT_BAR     3
#define UNIT_PSI     4
#define UNIT_ATM     5
#define UNIT_MH2O    6
#define UNIT_CMH2O   7
#define UNIT_MMH2O   8
#define UNIT_INH2O   9
#define UNIT_FTH2O   10
#define UNIT_KGCM2   11
#define UNIT_MBAR    12
#define UNIT_MMHG    13
#define UNIT_INHG    14
#define UNIT_TORR    15
#define UNIT_M       16
#define UNIT_CM      17
#define UNIT_MM      18
#define UNIT_DEGC    19

// ---- Initialization ----
void pressureLevelBegin(uint8_t slaveID, HardwareSerial &serialPort, uint8_t DE_pin, uint8_t RE_pin);

// ---- Identity / status (read only) ----
bool readSensorType(uint16_t &type);
bool readHardwareVersion(uint16_t &version);
bool readSoftwareVersion(uint16_t &version);
bool readSerialNumber(uint64_t &serial);
bool readCalibrationDate(uint32_t &date);

// ---- Serial port configuration ----
bool readSlaveAddress(uint16_t &address);
bool setSlaveAddress(uint8_t address);
bool readBaudRateCode(uint16_t &code);
bool setBaudRateCode(uint8_t code);
bool readCheckBitCode(uint16_t &code);
bool setCheckBitCode(uint8_t code);

// ---- Measurement configuration ----
bool readDensity(float &density);
bool setDensity(float density);
bool readPressureUnit(uint16_t &unit);
bool setPressureUnit(uint8_t unit);
bool readLevelUnit(uint16_t &unit);
bool setLevelUnit(uint8_t unit);
bool readTempUnit(uint16_t &unit);
bool setTempUnit(uint8_t unit);

// ---- Calibration ----
bool readPressureOffset(float &offset);
bool setPressureOffset(float offset);
bool readBlindArea(float &mm);
bool setBlindArea(float mm);
bool readTemperatureOffset(int16_t &tenthsDegC);
bool setTemperatureOffset(int16_t tenthsDegC);

// ---- Operating configuration ----
bool readOperatingMode(uint16_t &mode);
bool setOperatingMode(uint8_t mode);
bool readFilterTime(uint16_t &tenthsSeconds);
bool setFilterTime(uint8_t tenthsSeconds);
bool readReportInterval(uint16_t &seconds);
bool setReportInterval(uint16_t seconds);
bool restoreFactorySettings();

// ---- Integer measurement values + their decimal-point registers ----
bool readPressureValueRaw(int32_t &raw);
bool readPressureDecimals(uint16_t &decimals);
bool readLevelValueRaw(int32_t &raw);
bool readLevelDecimals(uint16_t &decimals);
bool readTempValueRaw(int32_t &raw);
bool readTempDecimals(uint16_t &decimals);

// ---- Floating point measurement values (recommended) ----
bool readPressureFloat(float &pressure);
bool readLevelFloat(float &level);
bool readTemperatureFloat(float &temperature);

// Reads pressure, level and temperature float registers (0x3C-0x41) in a
// SINGLE Modbus transaction, since they are contiguous.
bool readAllMeasurements(float &pressure, float &level, float &temperature);

// ---- Helpers ----
const char* pressureLevelUnitToString(uint16_t unit);
void printMeasurements();

#endif