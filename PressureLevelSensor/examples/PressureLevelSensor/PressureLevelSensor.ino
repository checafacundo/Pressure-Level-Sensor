#include "PressureLevelSensor.h"

// [DEFINICIONES DE PINES Y CONFIGURACIÓN]
#define MAX485_DE     32   // Pin de control Driver Enable para el módulo RS485 (MAX485)
#define MAX485_RE     33   // Pin de control Receiver Enable para el módulo RS485 (MAX485)
#define SENSOR_ID      2   // Dirección Modbus del sensor de nivel/presión (Slave ID)

const float OFFSET_METERS = 0.0; 

// [RS485]
HardwareSerial SerialEmulado(1);

// [SETUP]
void setup() {
  Serial.begin(115200);
  SerialEmulado.begin(9600, SERIAL_8N1, 25, 26);
  // Inicializa la librería del sensor con la dirección Modbus y los pines de control RS485
  pressureLevelBegin(SENSOR_ID, SerialEmulado, MAX485_DE, MAX485_RE);

  delay(100);

  // ----------------------------------------------------------------
  // Identidad y Estado: Lectura única al iniciar
  // ----------------------------------------------------------------
  Serial.println("=== Información del Sensor (Identidad/Estado) ===");

  uint16_t sensorType, hwVersion, swVersion;
  uint64_t serialNumber;
  uint32_t calibDate;

  if (readSensorType(sensorType))         { Serial.print("Tipo de Sensor: ");                  Serial.println(sensorType); }
  if (readHardwareVersion(hwVersion))     { Serial.print("Versión del Hardware: ");            Serial.println(hwVersion); }
  if (readSoftwareVersion(swVersion))     { Serial.print("Versión del Software: ");            Serial.println(swVersion); }
  if (readSerialNumber(serialNumber))     { Serial.print("Número de Serie: ");                 Serial.println((unsigned long long)serialNumber); }
  if (readCalibrationDate(calibDate))     { Serial.print("Fecha de Calibración (AAAAMMDD): "); Serial.println(calibDate); }
}

// [LOOP]
void loop() {
  // ----------------------------------------------------------------
  // OPCIÓN 1: Lectura combinada (Recomendado)
  // Lee presión, nivel y temperatura en una SOLA transacción Modbus.
  // Es la forma más rápida y eficiente de obtener todos los valores.
  // ----------------------------------------------------------------
  float pressure, levelMeters, temperature;

  if (readAllMeasurements(pressure, levelMeters, temperature)) {
    Serial.println();
    Serial.println("--- Lectura Combinada ---");
    Serial.printf("Presión: %.4f kPa\n", pressure);
    Serial.printf("Nivel (con offset): %.4f m\n", levelMeters + OFFSET_METERS);
    Serial.printf("Temperatura: %.2f °C\n", temperature);
  } else {
    Serial.println("ERROR: SENSOR DESCONECTADO");
  }

  // ----------------------------------------------------------------
  // OPCIÓN 2: Función auxiliar de impresión (printMeasurements)
  // Muestra las mediciones con sus unidades correspondientes en una sola llamada.
  // ----------------------------------------------------------------
  Serial.println();
  Serial.println("=== Impresión Automática (printMeasurements) ===");
  printMeasurements();

  // ----------------------------------------------------------------
  // OPCIÓN 3: Lecturas individuales de tipo Float
  // Realiza una transacción Modbus independiente para cada parámetro.
  // (Descomenta las líneas de abajo si deseas probarlo)
  // ----------------------------------------------------------------
  /*
  Serial.println();
  Serial.println("=== Lecturas Individuales Float ===");

  float p, l, t;
  if (readPressureFloat(p))      { Serial.printf("Presión (float): %.4f\n", p); }
  if (readLevelFloat(l))         { Serial.printf("Nivel (float): %.4f\n", l); }
  if (readTemperatureFloat(t))   { Serial.printf("Temperatura (float): %.2f\n", t); }
  */

  // ----------------------------------------------------------------
  // OPCIÓN 4: Lectura de valores enteros crudos (Raw) + decimales
  // Alternativa manual a los registros float.
  // Valor real = valor_crudo / 10^decimales
  // ----------------------------------------------------------------
  // Serial.println();
  // Serial.println("=== Lectura de Enteros Crudos (Raw) y Escalamiento ===");

  // int32_t pRaw, lRaw, tRaw;
  // uint16_t pDec, lDec, tDec;

  // if (readPressureValueRaw(pRaw) && readPressureDecimals(pDec)) {
  //   Serial.print("Presión (cruda): "); Serial.print(pRaw);
  //   Serial.print(" / 10^"); Serial.print(pDec);
  //   Serial.print(" = "); Serial.println(pRaw / pow(10, pDec), 4);
  // }
  // if (readLevelValueRaw(lRaw) && readLevelDecimals(lDec)) {
  //   Serial.print("Nivel (crudo): "); Serial.print(lRaw);
  //   Serial.print(" / 10^"); Serial.print(lDec);
  //   Serial.print(" = "); Serial.println(lRaw / pow(10, lDec), 4);
  // }
  // if (readTempValueRaw(tRaw) && readTempDecimals(tDec)) {
  //   Serial.print("Temperatura (cruda): "); Serial.print(tRaw);
  //   Serial.print(" / 10^"); Serial.print(tDec);
  //   Serial.print(" = "); Serial.println(tRaw / pow(10, tDec), 2);
  // }

  // ----------------------------------------------------------------
  // OPCIÓN 5: Lectura de Configuración actual del dispositivo
  // ----------------------------------------------------------------
  // Serial.println();
  // Serial.println("=== Lectura de Configuración del Sensor ===");

  // uint16_t slaveAddr, baudCode, checkCode, pressureUnit, levelUnit, tempUnit;
  // uint16_t opMode, filterTime, reportInterval;
  // float density, pressureOffset, blindArea;
  // int16_t tempOffset;

  // if (readSlaveAddress(slaveAddr))       { Serial.print("Dirección del Esclavo: ");   Serial.println(slaveAddr); }
  // if (readBaudRateCode(baudCode))        { Serial.print("Código de Baud Rate: ");      Serial.println(baudCode); }
  // if (readCheckBitCode(checkCode))       { Serial.print("Código de Bit de Paridad: "); Serial.println(checkCode); }
  // if (readDensity(density))              { Serial.print("Densidad del Líquido: ");     Serial.println(density, 2); }
  // if (readPressureUnit(pressureUnit))    { Serial.print("Unidad de Presión: ");        Serial.println(pressureLevelUnitToString(pressureUnit)); }
  // if (readLevelUnit(levelUnit))          { Serial.print("Unidad de Nivel: ");          Serial.println(pressureLevelUnitToString(levelUnit)); }
  // if (readTempUnit(tempUnit))            { Serial.print("Unidad de Temperatura: ");    Serial.println(pressureLevelUnitToString(tempUnit)); }
  // if (readPressureOffset(pressureOffset)){ Serial.print("Offset de Presión: ");        Serial.println(pressureOffset, 4); }
  // if (readBlindArea(blindArea))          { Serial.print("Zona Ciega (mm): ");          Serial.println(blindArea, 2); }
  // if (readTemperatureOffset(tempOffset)) { Serial.print("Offset de Temperatura: ");    Serial.println(tempOffset / 10.0, 1); }
  // if (readOperatingMode(opMode))         { Serial.print("Modo de Operación: ");        Serial.println(opMode == 0 ? "Bajo Consumo (Low power)" : "Normal"); }
  // if (readFilterTime(filterTime))        { Serial.print("Tiempo de Filtro (s): ");     Serial.println(filterTime / 10.0, 1); }
  // if (readReportInterval(reportInterval)){ Serial.print("Intervalo de Reporte (s): ");  Serial.println(reportInterval); }

  // ----------------------------------------------------------------
  // OPCIÓN 6: Escritura de Configuración (DEMO)
  // Nota: Estas funciones modifican de manera persistente el comportamiento
  // del sensor. Descomenta y utiliza con precaución.
  // ----------------------------------------------------------------
  
  // const bool ACTIVAR_DEMO_ESCRITURA = true; // Para escribir parámetros de configuración descomentar esto y ponerlo en true
  
  // if (ACTIVAR_DEMO_ESCRITURA) { // Descomentar condicional y funciones de interés para cambiar dichos parámetros de configuración
  //   Serial.println();
  //   Serial.println("=== Escritura de Configuración (DEMO) ===");

  //   setDensity(1000.0);                   // 1000.0 kg/m3 o 1.000 g/cm3 (por defecto)
  // setPressureUnit(UNIT_BAR);           // Cambiar unidad de presión a bar
    // setLevelUnit(UNIT_M);              // Cambiar unidad de nivel a metros
    // setTempUnit(UNIT_DEGC);             // Cambiar unidad de temperatura a °C
    // setPressureOffset(-0.44);              // Dejar por Default en -0.44 (Valores entre -0.3 a -0.6)
    // setBlindArea(0.0);                   // Zona ciega de -35.0 a -55.0 mm
    // setTemperatureOffset(0);            // Offset de temperatura a 0.0 °C
    // setOperatingMode(1);                // Modo de funcionamiento normal
    // setFilterTime(30);                     // Factor de filtro a 1.0 segundos (10 * 0.1s)
    // setReportInterval(0);               // Desactivar envío automático push (modo consulta activo)

    // CUIDADO: Modificar estos parámetros alterará los detalles de la comunicación Modbus.
    // Asegúrate de actualizar los pines o la configuración de inicio del sketch si los cambias.
    // setCheckBitCode(1);              // 1 = Sin paridad / N1 (por defecto)
    // setBaudRateCode(1);              // 1 = 9600 bps (por defecto)
    // setSlaveAddress(SENSOR_ID);      // Debe coincidir con la dirección configurada en el inicio
    // restoreFactorySettings();        // Restaura los valores de fábrica y reinicia el dispositivo
  // }

  Serial.println("--------------------------------------------------");
  delay(1000);
}
