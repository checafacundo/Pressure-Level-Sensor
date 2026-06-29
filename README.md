# PressureLevelSensor

Librería de Arduino para sensores de presión y nivel industriales con comunicación Modbus RTU (RS485). Diseñada específicamente para sensores Holykell F518-V1.3 y compatibles.

## Características

- Lectura de presión, nivel y temperatura en una sola transacción Modbus
- Soporte para múltiples unidades de medida (Pa, kPa, bar, psi, mH2O, etc.)
- Configuración completa del sensor (dirección esclavo, baud rate, filtros, etc.)
- Funciones de calibración (offset de presión, zona ciega, offset de temperatura)
- Lectura de identidad del sensor (número de serie, versión de hardware/software)
- Compatible con cualquier arquitectura Arduino

## Dependencia

Esta librería requiere [ModbusMaster](https://github.com/4-20ma/ModbusMaster).

## Instalación

### Opción 1: Arduino Library Manager
1. Abrir Arduino IDE
2. Ir a Sketch → Include Library → Manage Libraries...
3. Buscar "PressureLevel"
4. Hacer clic en Instalar

### Opción 2: Instalación manual
1. Descargar este repositorio
2. Copiar la carpeta `PressureLevelSensor` en `Documents/Arduino/Libraries/`
3. Reiniciar Arduino IDE

## Uso Básico

```cpp
#include "PressureLevelSensor.h"

#define MAX485_DE     32
#define MAX485_RE     33
#define SENSOR_ID      2

HardwareSerial SerialEmulado(1);

void setup() {
  Serial.begin(115200);
  SerialEmulado.begin(9600, SERIAL_8N1, 25, 26);
  pressureLevelBegin(SENSOR_ID, SerialEmulado, MAX485_DE, MAX485_RE);
}

void loop() {
  float pressure, level, temperature;
  
  if (readAllMeasurements(pressure, level, temperature)) {
    Serial.printf("Presión: %.4f kPa\n", pressure);
    Serial.printf("Nivel: %.4f m\n", level);
    Serial.printf("Temperatura: %.2f °C\n", temperature);
  }
  
  delay(1000);
}
```

## Funciones Principales

### Inicialización
- `pressureLevelBegin(slaveID, serialPort, DE_pin, RE_pin)` - Inicializa el sensor

### Lectura de Mediciones
- `readAllMeasurements(pressure, level, temperature)` - Lee todos los valores en una transacción
- `readPressureFloat(pressure)` - Lee presión como float
- `readLevelFloat(level)` - Lee nivel como float
- `readTemperatureFloat(temperature)` - Lee temperatura como float

### Configuración
- `setSlaveAddress(address)` - Cambia dirección del esclavo
- `setBaudRateCode(code)` - Cambia velocidad de comunicación
- `setPressureUnit(unit)` - Cambia unidad de presión
- `setLevelUnit(unit)` - Cambia unidad de nivel
- `setDensity(density)` - Configura densidad del líquido

### Calibración
- `setPressureOffset(offset)` - Ajusta offset de presión
- `setBlindArea(mm)` - Configura zona ciega en mm
- `setTemperatureOffset(tenthsDegC)` - Ajusta offset de temperatura

### Identidad
- `readSensorType(type)` - Lee tipo de sensor
- `readSerialNumber(serial)` - Lee número de serie
- `readHardwareVersion(version)` - Lee versión de hardware
- `readSoftwareVersion(version)` - Lee versión de software

## Unidades Soportadas

| Código | Unidad | Código | Unidad |
|--------|--------|--------|--------|
| 0 | Pa | 10 | ftH2O |
| 1 | kPa | 11 | kg/cm² |
| 2 | MPa | 12 | mbar |
| 3 | bar | 13 | mmHg |
| 4 | psi | 14 | inHg |
| 5 | atm | 15 | Torr |
| 6 | mH2O | 16 | m |
| 7 | cmH2O | 17 | cm |
| 8 | mmH2O | 18 | mm |
| 9 | inH2O | 19 | °C |

## Ejemplos

Ver la carpeta `examples/PressureLevelSensor/` para un ejemplo completo con todas las opciones de uso.

## Documentación

El manual del sensor Holykell F518-V1.3 se encuentra en la carpeta `doc/`.

## Licencia

Ver archivo `LICENSE` en la carpeta de la librería.

## Autor

Facundo Checa