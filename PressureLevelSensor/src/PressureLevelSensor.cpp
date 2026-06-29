#include "PressureLevelSensor.h"
#include <string.h>

static uint8_t _DE_pin = 255;
static uint8_t _RE_pin = 255;

// Define the ModbusMaster instance
ModbusMaster node;

// Pre-transmission callback: put the RS485 transceiver into transmit mode
static void preTransmission() {
  if (_DE_pin != 255 && _RE_pin != 255) {
    digitalWrite(_DE_pin, HIGH);
    digitalWrite(_RE_pin, HIGH);
  }
}

// Post-transmission callback: back to receive mode
static void postTransmission() {
  if (_DE_pin != 255 && _RE_pin != 255) {
    digitalWrite(_DE_pin, LOW);
    digitalWrite(_RE_pin, LOW);
  }
}

// Initialize the sensor (Modbus RTU, slave address, RS485 control pins)
void pressureLevelBegin(uint8_t slaveID, HardwareSerial &serialPort, uint8_t DE_pin, uint8_t RE_pin) {
  _DE_pin = DE_pin;
  _RE_pin = RE_pin;

  pinMode(_DE_pin, OUTPUT);
  pinMode(_RE_pin, OUTPUT);
  digitalWrite(_DE_pin, LOW);
  digitalWrite(_RE_pin, LOW);

  node.begin(slaveID, serialPort);
  node.preTransmission(preTransmission);
  node.postTransmission(postTransmission);
}

// ----------------------------------------------------------------
//  Low-level helpers
//  All multi-register values are BIG-ENDIAN: first register = most
//  significant word (verified against the datasheet's own example:
//  regs 0x3ef6,0x4eab -> 0.481f level reading).
// ----------------------------------------------------------------
static float wordsToFloat(uint16_t hiWord, uint16_t loWord) {
  uint32_t raw = ((uint32_t)hiWord << 16) | (uint32_t)loWord;
  float value;
  memcpy(&value, &raw, sizeof(value));
  return value;
}

static void floatToWords(float value, uint16_t &hiWord, uint16_t &loWord) {
  uint32_t raw;
  memcpy(&raw, &value, sizeof(raw));
  hiWord = (uint16_t)(raw >> 16);
  loWord = (uint16_t)(raw & 0xFFFF);
}

// ---- READS ----
static bool read16(uint16_t address, uint16_t &value) {
  if (node.readHoldingRegisters(address, 1) != node.ku8MBSuccess) return false;
  value = node.getResponseBuffer(0);
  return true;
}

static bool read16Signed(uint16_t address, int16_t &value) {
  uint16_t raw;
  if (!read16(address, raw)) return false;
  value = (int16_t)raw;
  return true;
}

static bool read32(uint16_t address, uint32_t &value) {
  if (node.readHoldingRegisters(address, 2) != node.ku8MBSuccess) return false;
  value = ((uint32_t)node.getResponseBuffer(0) << 16) | (uint32_t)node.getResponseBuffer(1);
  return true;
}

static bool read32Signed(uint16_t address, int32_t &value) {
  uint32_t raw;
  if (!read32(address, raw)) return false;
  value = (int32_t)raw;
  return true;
}

static bool readFloat32(uint16_t address, float &value) {
  if (node.readHoldingRegisters(address, 2) != node.ku8MBSuccess) return false;
  value = wordsToFloat(node.getResponseBuffer(0), node.getResponseBuffer(1));
  return true;
}

static bool read64(uint16_t address, uint64_t &value) {
  if (node.readHoldingRegisters(address, 4) != node.ku8MBSuccess) return false;
  value = ((uint64_t)node.getResponseBuffer(0) << 48) |
          ((uint64_t)node.getResponseBuffer(1) << 32) |
          ((uint64_t)node.getResponseBuffer(2) << 16) |
          (uint64_t)node.getResponseBuffer(3);
  return true;
}

// ---- WRITES (function code 0x06 single register / 0x10 multiple registers) ----
static bool write16(uint16_t address, uint16_t value) {
  bool success = false;
  for (uint8_t attempt = 0; !success && attempt < 3; attempt++) {
    success = (node.writeSingleRegister(address, value) == node.ku8MBSuccess);
    if (!success) delay(50);
  }
  return success;
}

static bool write16Signed(uint16_t address, int16_t value) {
  return write16(address, (uint16_t)value);
}

static bool write32(uint16_t address, uint32_t value) {
  node.setTransmitBuffer(0, (uint16_t)(value >> 16));
  node.setTransmitBuffer(1, (uint16_t)(value & 0xFFFF));

  bool success = false;
  for (uint8_t attempt = 0; !success && attempt < 3; attempt++) {
    success = (node.writeMultipleRegisters(address, 2) == node.ku8MBSuccess);
    if (!success) delay(50);
  }
  return success;
}

static bool writeFloat32(uint16_t address, float value) {
  uint16_t hi, lo;
  floatToWords(value, hi, lo);
  node.setTransmitBuffer(0, hi);
  node.setTransmitBuffer(1, lo);

  bool success = false;
  for (uint8_t attempt = 0; !success && attempt < 3; attempt++) {
    success = (node.writeMultipleRegisters(address, 2) == node.ku8MBSuccess);
    if (!success) delay(50);
  }
  return success;
}

static bool write64(uint16_t address, uint64_t value) {
  node.setTransmitBuffer(0, (uint16_t)(value >> 48));
  node.setTransmitBuffer(1, (uint16_t)(value >> 32));
  node.setTransmitBuffer(2, (uint16_t)(value >> 16));
  node.setTransmitBuffer(3, (uint16_t)(value & 0xFFFF));

  bool success = false;
  for (uint8_t attempt = 0; !success && attempt < 3; attempt++) {
    success = (node.writeMultipleRegisters(address, 4) == node.ku8MBSuccess);
    if (!success) delay(50);
  }
  return success;
}

// ----------------------------------------------------------------
//                   IDENTITY / STATUS (read only)
// ----------------------------------------------------------------
bool readSensorType(uint16_t &type)         { return read16(SENSOR_TYPE_ADDRESS, type); }
bool readHardwareVersion(uint16_t &version) { return read16(HARDWARE_VERSION_ADDRESS, version); }
bool readSoftwareVersion(uint16_t &version) { return read16(SOFTWARE_VERSION_ADDRESS, version); }
bool readSerialNumber(uint64_t &serial)     { return read64(SERIAL_NUMBER_ADDRESS, serial); }
bool readCalibrationDate(uint32_t &date)    { return read32(CALIBRATION_DATE_ADDRESS, date); }

// ----------------------------------------------------------------
//                   SERIAL PORT CONFIGURATION
// ----------------------------------------------------------------
bool readSlaveAddress(uint16_t &address) { return read16(SLAVE_ADDRESS_ADDRESS, address); }
bool setSlaveAddress(uint8_t address) {
  bool success = write16(SLAVE_ADDRESS_ADDRESS, address);
  Serial.print("Cambio Slave Address - ");
  Serial.println(success ? "OK" : "ERROR");
  return success;
}

bool readBaudRateCode(uint16_t &code) { return read16(BAUD_RATE_ADDRESS, code); }
bool setBaudRateCode(uint8_t code) {
  bool success = write16(BAUD_RATE_ADDRESS, code);
  Serial.print("Cambio Baud Rate Code - ");
  Serial.println(success ? "OK" : "ERROR");
  return success;
}

bool readCheckBitCode(uint16_t &code) { return read16(CHECK_BIT_ADDRESS, code); }
bool setCheckBitCode(uint8_t code) {
  bool success = write16(CHECK_BIT_ADDRESS, code);
  Serial.print("Cambio Check Bit Code - ");
  Serial.println(success ? "OK" : "ERROR");
  return success;
}

// ----------------------------------------------------------------
//                   MEASUREMENT CONFIGURATION
// ----------------------------------------------------------------
bool readDensity(float &density) { return readFloat32(DENSITY_ADDRESS, density); }
bool setDensity(float density) {
  bool success = writeFloat32(DENSITY_ADDRESS, density);
  Serial.print("Cambio Density - ");
  Serial.println(success ? "OK" : "ERROR");
  return success;
}

bool readPressureUnit(uint16_t &unit) { return read16(PRESSURE_UNIT_ADDRESS, unit); }
bool setPressureUnit(uint8_t unit) {
  bool success = write16(PRESSURE_UNIT_ADDRESS, unit);
  Serial.print("Cambio Pressure Unit - ");
  Serial.println(success ? "OK" : "ERROR");
  return success;
}

bool readLevelUnit(uint16_t &unit) { return read16(LEVEL_UNIT_ADDRESS, unit); }
bool setLevelUnit(uint8_t unit) {
  bool success = write16(LEVEL_UNIT_ADDRESS, unit);
  Serial.print("Cambio Level Unit - ");
  Serial.println(success ? "OK" : "ERROR");
  return success;
}

bool readTempUnit(uint16_t &unit) { return read16(TEMP_UNIT_ADDRESS, unit); }
bool setTempUnit(uint8_t unit) {
  bool success = write16(TEMP_UNIT_ADDRESS, unit);
  Serial.print("Cambio Temp Unit - ");
  Serial.println(success ? "OK" : "ERROR");
  return success;
}

// ----------------------------------------------------------------
//                          CALIBRATION
// ----------------------------------------------------------------
bool readPressureOffset(float &offset) { return readFloat32(PRESSURE_OFFSET_ADDRESS, offset); }
bool setPressureOffset(float offset) {
  bool success = writeFloat32(PRESSURE_OFFSET_ADDRESS, offset);
  Serial.print("Cambio Pressure Offset - ");
  Serial.println(success ? "OK" : "ERROR");
  return success;
}

bool readBlindArea(float &mm) { return readFloat32(BLIND_AREA_ADDRESS, mm); }
bool setBlindArea(float mm) {
  bool success = writeFloat32(BLIND_AREA_ADDRESS, mm);
  Serial.print("Cambio Blind Area - ");
  Serial.println(success ? "OK" : "ERROR");
  return success;
}

bool readTemperatureOffset(int16_t &tenthsDegC) { return read16Signed(TEMP_OFFSET_ADDRESS, tenthsDegC); }
bool setTemperatureOffset(int16_t tenthsDegC) {
  bool success = write16Signed(TEMP_OFFSET_ADDRESS, tenthsDegC);
  Serial.print("Cambio Temperature Offset - ");
  Serial.println(success ? "OK" : "ERROR");
  return success;
}

// ----------------------------------------------------------------
//                   OPERATING CONFIGURATION
// ----------------------------------------------------------------
bool readOperatingMode(uint16_t &mode) { return read16(OPERATING_MODE_ADDRESS, mode); }
bool setOperatingMode(uint8_t mode) {
  bool success = write16(OPERATING_MODE_ADDRESS, mode);
  Serial.print("Cambio Operating Mode - ");
  Serial.println(success ? "OK" : "ERROR");
  return success;
}

bool readFilterTime(uint16_t &tenthsSeconds) { return read16(FILTER_TIME_ADDRESS, tenthsSeconds); }
bool setFilterTime(uint8_t tenthsSeconds) {
  bool success = write16(FILTER_TIME_ADDRESS, tenthsSeconds);
  Serial.print("Cambio Filter Time - ");
  Serial.println(success ? "OK" : "ERROR");
  return success;
}

bool readReportInterval(uint16_t &seconds) { return read16(REPORT_INTERVAL_ADDRESS, seconds); }
bool setReportInterval(uint16_t seconds) {
  bool success = write16(REPORT_INTERVAL_ADDRESS, seconds);
  Serial.print("Cambio Report Interval - ");
  Serial.println(success ? "OK" : "ERROR");
  return success;
}

bool restoreFactorySettings() {
  // Writing any value restores factory defaults; the sensor restarts afterwards.
  return write16(FACTORY_RESET_ADDRESS, 1);
}

// ----------------------------------------------------------------
//        INTEGER MEASUREMENT VALUES + DECIMAL-POINT REGISTERS
// ----------------------------------------------------------------
bool readPressureValueRaw(int32_t &raw)        { return read32Signed(PRESSURE_VALUE_ADDRESS, raw); }
bool readPressureDecimals(uint16_t &decimals)  { return read16(PRESSURE_DECIMALS_ADDRESS, decimals); }

bool readLevelValueRaw(int32_t &raw)           { return read32Signed(LEVEL_VALUE_ADDRESS, raw); }
bool readLevelDecimals(uint16_t &decimals)     { return read16(LEVEL_DECIMALS_ADDRESS, decimals); }

bool readTempValueRaw(int32_t &raw)            { return read32Signed(TEMP_VALUE_ADDRESS, raw); }
bool readTempDecimals(uint16_t &decimals)      { return read16(TEMP_DECIMALS_ADDRESS, decimals); }

// ----------------------------------------------------------------
//          FLOATING POINT MEASUREMENT VALUES (recommended)
// ----------------------------------------------------------------
bool readPressureFloat(float &pressure)       { return readFloat32(PRESSURE_FLOAT_ADDRESS, pressure); }
bool readLevelFloat(float &level)             { return readFloat32(LEVEL_FLOAT_ADDRESS, level); }
bool readTemperatureFloat(float &temperature) { return readFloat32(TEMP_FLOAT_ADDRESS, temperature); }

// Registers 0x3C-0x41 (pressure, level, temperature floats) are contiguous,
// so all three can be fetched in a SINGLE Modbus transaction.
bool readAllMeasurements(float &pressure, float &level, float &temperature) {
  if (node.readHoldingRegisters(PRESSURE_FLOAT_ADDRESS, 6) != node.ku8MBSuccess)
    return false;

  pressure    = wordsToFloat(node.getResponseBuffer(0), node.getResponseBuffer(1));
  level       = wordsToFloat(node.getResponseBuffer(2), node.getResponseBuffer(3));
  temperature = wordsToFloat(node.getResponseBuffer(4), node.getResponseBuffer(5));
  return true;
}

const char* pressureLevelUnitToString(uint16_t unit) {
  switch (unit) {
    case UNIT_PA:    return "Pa";
    case UNIT_KPA:   return "KPa";
    case UNIT_MPA:   return "MPa";
    case UNIT_BAR:   return "bar";
    case UNIT_PSI:   return "psi";
    case UNIT_ATM:   return "atm";
    case UNIT_MH2O:  return "mH2O";
    case UNIT_CMH2O: return "cmH2O";
    case UNIT_MMH2O: return "mmH2O";
    case UNIT_INH2O: return "inH2O";
    case UNIT_FTH2O: return "ftH2O";
    case UNIT_KGCM2: return "kg/cm2";
    case UNIT_MBAR:  return "mbar";
    case UNIT_MMHG:  return "mmHg";
    case UNIT_INHG:  return "inHg";
    case UNIT_TORR:  return "Torr";
    case UNIT_M:     return "m";
    case UNIT_CM:    return "cm";
    case UNIT_MM:    return "mm";
    case UNIT_DEGC:  return "degC";
    default:         return "unknown";
  }
}

void printMeasurements() {
  float pressure, level, temperature;
  uint16_t pressureUnit, levelUnit;

  if (!readAllMeasurements(pressure, level, temperature)) {
    Serial.println("SENSOR DESCONECTADO (readAllMeasurements)");
    return;
  }

  Serial.println();
  Serial.print("Pressure: ");
  Serial.print(pressure, 4);
  if (readPressureUnit(pressureUnit)) {
    Serial.print(" ");
    Serial.println(pressureLevelUnitToString(pressureUnit));
  } else {
    Serial.println();
  }

  Serial.print("Level: ");
  Serial.print(level, 4);
  if (readLevelUnit(levelUnit)) {
    Serial.print(" ");
    Serial.println(pressureLevelUnitToString(levelUnit));
  } else {
    Serial.println();
  }

  Serial.print("Temperature: ");
  Serial.print(temperature, 2);
  Serial.println(" degC");
}