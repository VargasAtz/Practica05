# 🌡️ Práctica: Sistema automatizado de control térmico con ajuste analógico por potenciómetros en ESP32

---

## 📋 Descripción

En esta práctica se desarrolla un sistema embebido de control térmico en lazo cerrado basado en **ESP32**, capaz de regular la temperatura de una cámara o recinto mediante un ciclo continuo de **calentamiento** y **enfriamiento** con **histéresis ajustable de forma analógica**.

A diferencia de las interfaces digitales por botones, este sistema emplea **dos potenciómetros** conectados a los canales ADC1 del ESP32 (`GPIO 34` y `GPIO 35`) para fijar de manera continua y directa los límites inferior (`LT`) y superior (`HT`). La temperatura es adquirida mediante un sensor digital **DS18B20** (*OneWire*), visualizada en una **pantalla LCD 16×2 I2C**, y controlada mediante **5 módulos de relevadores** y **2 LEDs indicadores** que gobiernan un foco calefactor, una celda Peltier y tres ventiladores de disipación.

La práctica integra:
- 🌡️ Adquisición digital de temperatura mediante sensor **DS18B20** (*OneWire*).
- 🎛️ Lectura analógica (**ADC de 12 bits**, `0`–`4095`) mediante dos potenciómetros para ajuste directo de `LT` y `HT`.
- 🔄 Control automático *On/Off* con banda de histéresis e interbloqueo de seguridad (`HT >= LT + 1`).
- 🔌 Conmutación de 5 cargas mediante módulos de relevadores (*Active-Low*):
  - **Fase de calentamiento:** Foco calefactor + LED Rojo.
  - **Fase de enfriamiento:** Celda Peltier + Ventiladores 1, 2 y 3 + LED Azul.
- 📟 Visualización en tiempo real en **LCD 16×2 I2C**.
- ⏱️ Ejecución periódica no bloqueante mediante `millis()`.
- 🧪 Simulación mediante **Wokwi**.

---

## 🎯 Objetivo

Implementar un sistema de control de temperatura de doble etapa (calentamiento y enfriamiento) con ajuste analógico de consignas (*setpoints*) utilizando un **ESP32**, un sensor **DS18B20**, dos potenciómetros, una pantalla **LCD 16×2 I2C** y un banco de relevadores.

Al finalizar la práctica, el estudiante será capaz de:
1. Configurar y leer entradas analógicas del convertidor **ADC** del ESP32 (`GPIO 34` y `GPIO 35`, pines *Input-Only* de 12 bits).
2. Escalar lecturas analógicas (`0`–`4095`) hacia rangos térmicos útiles mediante `map()` implementando candados lógicos entre `LT` y `HT`.
3. Adquirir temperatura digital mediante el bus **OneWire** con un sensor **DS18B20**.
4. Coordinar bancos de relevadores con lógica activa en bajo (*Active-Low*) para el accionamiento de cargas térmicas y sistemas de ventilación.
5. Desplegar variables de proceso y estados operativos en una pantalla **LCD 16×2 I2C** sin bloquear la lectura de los potenciómetros.

---

## 🧰 Material requerido

### Hardware

| Componente | Especificación | Cantidad |
| :--- | :--- | :---: |
| **ESP32 DevKit** | Módulo ESP32-WROOM-32 (38 pines) | 1 |
| **Sensor de Temperatura** | DS18B20 digital (Protocolo OneWire) | 1 |
| **Resistencia Pull-Up** | 4.7 kΩ (4700 Ω) para línea de datos `DQ` del DS18B20 | 1 |
| **Potenciómetros** | Lineales de 10 kΩ (1 para `LT` y 1 para `HT`) | 2 |
| **Pantalla LCD 16×2** | Con módulo adaptador I2C (Dirección `0x27`) | 1 |
| **Módulos de Relevador** | 1 canal / banco de 5 canales (5 V, disparo *Active-Low*) | 5 |
| **Actuadores Térmicos** | Foco calefactor (120 V AC) y Celda Peltier (12 V DC) | 2 |
| **Ventiladores** | 12 V DC (3 unidades para disipación de la etapa de enfriamiento) | 3 |
| **LEDs Indicadores** | 1 LED Rojo (Calentamiento) y 1 LED Azul (Enfriamiento) | 2 |
| **Resistencias Limitadoras** | 1 kΩ (1000 Ω) para protección de los LEDs | 2 |
| **Protoboard** | Tablero de pruebas | 2 |
| **Cables Dupont** | Macho-Macho / Macho-Hembra | Varios |

---

## 🔌 Diagrama de conexión

### 🌡️ Sensor de Temperatura DS18B20 (OneWire)

El sensor **DS18B20** transmite los datos digitales por el **GPIO 4**, requiriendo una resistencia *pull-up* externa de **4.7 kΩ** entre la línea `DQ` y alimentación:

| Pin DS18B20 | Conexión | Observación |
| :--- | :--- | :--- |
| **VCC** | **3.3 V / 5 V** | Alimentación del sensor |
| **DQ (DATA)** | **GPIO 4** | Bus OneWire con resistencia *pull-up* de **4.7 kΩ** a VCC |
| **GND** | **GND** | Tierra común del sistema |

```text
                  VCC (3.3 V)
                    │
                 [4.7 kΩ]
                    │
ESP32 GPIO 4 ───────┴──────── DQ (DS18B20)
```

### 🎛️ Potenciómetros Analógicos (`ADC1`)

Se utilizan los pines **GPIO 34** y **GPIO 35**, los cuales pertenecen al bloque **ADC1** del ESP32 (pines exclusivamente de entrada, ideales para lecturas analógicas sin interferencia con Wi-Fi ni funciones de arranque). Ambos se alimentan a **3.3 V** para respetar el rango máximo de conversión del ADC (`0 V` a `3.3 V` = `0` a `4095`):

| Potenciómetro | Pin `VCC` | Pin `SIG` (Cursor) | Pin `GND` | Rango Mapeado |
| :--- | :---: | :---: | :---: | :---: |
| **POT_LT (`pot1`)** | **3.3 V** | **GPIO 34** | **GND** | `10 °C` a `40 °C` (Límite Inferior) |
| **POT_HT (`pot2`)** | **3.3 V** | **GPIO 35** | **GND** | `15 °C` a `80 °C` (Límite Superior) |

```text
3.3 V ────┬────[ Potenciómetro LT ]────► GPIO 34 (ADC1_CH6)
          │             │
          │            GND
          │
          └────[ Potenciómetro HT ]────► GPIO 35 (ADC1_CH7)
                        │
                       GND
```

### 📟 Pantalla LCD 16×2 con interfaz I2C

| Pin LCD I2C | Conexión ESP32 | Función |
| :--- | :--- | :--- |
| **GND** | **GND** | Referencia de tierra |
| **VCC** | **5 V** (`VIN`) | Alimentación de pantalla y luz de fondo |
| **SDA** | **GPIO 21** | Datos seriales I2C |
| **SCL** | **GPIO 22** | Reloj serial I2C |

### 🔌 Banco de Relevadores y LEDs Indicadores

Los cinco relevadores operan con **lógica activa en bajo (`LOW` = Encendido, `HIGH` = Apagado)**:

| Componente / Relevador | Pin ESP32 | Carga / Señal | Fase en la que se activa |
| :--- | :---: | :--- | :--- |
| **Relé 1 (`IN1`)** | **GPIO 26** | **Foco Calefactor** | Calentamiento (`calentando = true`) |
| **Relé 2 (`IN2`)** | **GPIO 27** | **Celda Peltier** | Enfriamiento (`calentando = false`) |
| **Relé 3 (`IN3`)** | **GPIO 14** | **Ventilador 1** (Peltier) | Enfriamiento (`calentando = false`) |
| **Relé 4 (`IN4`)** | **GPIO 12** | **Ventilador 2** (Peltier) | Enfriamiento (`calentando = false`) |
| **Relé 5 (`IN5`)** | **GPIO 13** | **Ventilador 3** (Peltier) | Enfriamiento (`calentando = false`) |
| **LED_ROJO** | **GPIO 18** | LED Rojo + R **1 kΩ** a GND | Calentamiento (`HIGH` = Encendido) |
| **LED_AZUL** | **GPIO 5** | LED Azul + R **1 kΩ** a GND | Enfriamiento (`HIGH` = Encendido) |

---

## 🔗 Conexión completa

```text
                                      ESP32
                             ┌─────────────────────┐
                             │                     │
  DS18B20 DQ ───[4.7kΩ]─────►┤ GPIO 4              │
                             │                     │
  Pot LT (10kΩ) ────────────►┤ GPIO 34 (ADC)       │
  Pot HT (10kΩ) ────────────►┤ GPIO 35 (ADC)       │
                             │                     │
  LED Rojo (Calor) ◄─[1kΩ]───┤ GPIO 18     GPIO 21 ├────────► LCD SDA
  LED Azul (Frío)  ◄─[1kΩ]───┤ GPIO 5      GPIO 22 ├────────► LCD SCL
                             │                     │
  Relé 1 (Foco) ◄────────────┤ GPIO 26             │
  Relé 2 (Peltier) ◄─────────┤ GPIO 27             │
  Relé 3 (Vent 1) ◄──────────┤ GPIO 14             │
  Relé 4 (Vent 2) ◄──────────┤ GPIO 12             │
  Relé 5 (Vent 3) ◄──────────┤ GPIO 13             │
                             │                     │
  3.3V (Potenciómetros) ◄────┤ 3V3             GND ├────────► Tierra Común
                             └─────────────────────┘
```

---

## 📚 Librerías

### PlatformIO (`platformio.ini`)

```ini
[env:esp32dev]
platform = espressif32
board = esp32dev
framework = arduino
monitor_speed = 115200
lib_deps =
    paulstoffregen/OneWire
    milesburton/DallasTemperature
    marcoschwartz/LiquidCrystal_I2C
```

---

## 💻 Código

Archivo: `src/main.cpp`

```cpp
#include <Arduino.h>
#include <Wire.h>
#include <LiquidCrystal_I2C.h>
#include <OneWire.h>
#include <DallasTemperature.h>

// === PROTOTIPO DE FUNCIÓN ===
void actualizarPantalla();

// Configuración de la pantalla LCD
LiquidCrystal_I2C lcd(0x27, 16, 2); 

// Pin del sensor DS18B20
const int ONE_WIRE_BUS = 4;
OneWire oneWire(ONE_WIRE_BUS);
DallasTemperature sensors(&oneWire);

// Pines de Actuadores 
const int RELAY_FOCO = 26;    // IN1 - Calentamiento
const int RELAY_PELTIER = 27; // IN2 - Enfriamiento
const int RELAY_VENT1 = 14;   // IN3 - Ventilador 1 (Acompaña a la Peltier)
const int RELAY_VENT2 = 12;   // IN4 - Ventilador 2 (Acompaña a la Peltier)
const int RELAY_VENT3 = 13;   // IN5 - Ventilador 3 (Acompaña a la Peltier)

// Pines para los LEDs Indicadores
const int LED_ROJO = 18;  // GPIO 18 (Enciende cuando está calentando)
const int LED_AZUL = 5;   // GPIO 5  (Enciende cuando está enfriando)

// Pines Analógicos para los Potenciómetros
const int POT_LT = 34;    // GPIO 34 (Controla el Límite Inferior LT)
const int POT_HT = 35;    // GPIO 35 (Controla el Límite Superior HT)

// Variables de Temperatura
float tempActual = 0.0;
int HT = 35; // High Temp
int LT = 25; // Low Temp

bool calentando = true; 

unsigned long tiempoAnterior = 0;
const long intervaloMedicion = 1000;

void setup() {
  Serial.begin(115200);

  lcd.init();
  lcd.backlight();
  lcd.setCursor(0, 0);
  lcd.print("Iniciando...");
  delay(1500);
  lcd.clear();

  sensors.begin();

  pinMode(RELAY_FOCO, OUTPUT);
  pinMode(RELAY_PELTIER, OUTPUT);
  pinMode(RELAY_VENT1, OUTPUT);
  pinMode(RELAY_VENT2, OUTPUT);
  pinMode(RELAY_VENT3, OUTPUT);
  pinMode(LED_ROJO, OUTPUT);
  pinMode(LED_AZUL, OUTPUT);

  digitalWrite(RELAY_FOCO, HIGH); 
  digitalWrite(RELAY_PELTIER, HIGH);
  digitalWrite(RELAY_VENT1, HIGH);
  digitalWrite(RELAY_VENT2, HIGH);
  digitalWrite(RELAY_VENT3, HIGH);
  digitalWrite(LED_ROJO, LOW);
  digitalWrite(LED_AZUL, LOW);
  
  actualizarPantalla();
}

void loop() {

  int valorPotLT = analogRead(POT_LT);
  int valorPotHT = analogRead(POT_HT);

  LT = map(valorPotLT, 0, 4095, 10, 40); // Rango de LT de 10°C a 40°C
  HT = map(valorPotHT, 0, 4095, 15, 80); // Rango de HT de 15°C a 80°C

  // Candado de seguridad: Garantiza que HT siempre sea al menos 1°C mayor que LT
  if (HT <= LT) {
    HT = LT + 1; 
  }

  // ==========================================
  // BLOQUE 2: LECTURA DE SENSOR Y CONTROL TÉRMICO
  // ==========================================
  unsigned long tiempoActual = millis();
  
  if (tiempoActual - tiempoAnterior >= intervaloMedicion) {
    tiempoAnterior = tiempoActual; 

    sensors.requestTemperatures(); 
    float lectura = sensors.getTempCByIndex(0);

    if (lectura != DEVICE_DISCONNECTED_C) {
      tempActual = lectura;
    }

    if (tempActual >= HT) {
      calentando = false; 
    } 
    else if (tempActual <= LT) {
      calentando = true; 
    }

    if (calentando) {
      digitalWrite(RELAY_FOCO, LOW);     // Encendido
      digitalWrite(LED_ROJO, HIGH);      // Encendido

      digitalWrite(RELAY_PELTIER, HIGH); // APAGADO
      digitalWrite(RELAY_VENT1, HIGH);   // APAGADO
      digitalWrite(RELAY_VENT2, HIGH);   // APAGADO
      digitalWrite(RELAY_VENT3, HIGH);   // APAGADO
      digitalWrite(LED_AZUL, LOW);       // APAGADO
    } else {
      digitalWrite(RELAY_FOCO, HIGH);    // APAGADO
      digitalWrite(LED_ROJO, LOW);       // APAGADO

      digitalWrite(RELAY_PELTIER, LOW);  // Encendido
      digitalWrite(RELAY_VENT1, LOW);    // Encendido
      digitalWrite(RELAY_VENT2, LOW);    // Encendido
      digitalWrite(RELAY_VENT3, LOW);    // Encendido
      digitalWrite(LED_AZUL, HIGH);      // Encendido
    }

    actualizarPantalla();
  }
}

// ==========================================
// FUNCIÓN AUXILIAR: ACTUALIZAR PANTALLA LCD
// ==========================================
void actualizarPantalla() {
  lcd.setCursor(0, 0);
  lcd.print("HT:");
  lcd.print(HT);
  lcd.print("C  ");

  lcd.setCursor(8, 0);
  lcd.print("T:");
  lcd.print(tempActual, 1);
  lcd.print((char)223);
  lcd.print("C ");

  lcd.setCursor(0, 1);
  lcd.print("LT:");
  lcd.print(LT);
  lcd.print("C  ");

  lcd.setCursor(8, 1);
  if (calentando) {
    lcd.print("FOCO ON ");
  } else {
    lcd.print("COOL ON ");
  }
}
```

---

## 🖥️ Resultado esperado

### Pantalla LCD 16×2

Al girar cualquiera de los dos potenciómetros, los límites `HT` y `LT` se actualizan automáticamente en pantalla cada segundo junto con la temperatura medida y la fase activa:

**En fase de calentamiento (`T < HT`):**
```text
┌────────────────┐
│HT:45C  T:32.0°C│
│LT:22C  FOCO ON │
└────────────────┘
```

**En fase de enfriamiento (`T >= HT` hasta bajar a `LT`):**
```text
┌────────────────┐
│HT:45C  T:46.5°C│
│LT:22C  COOL ON │
└────────────────┘
```

### Matriz de estados de salida

| Estado del Sistema | Relé 1 (Foco) | Relé 2 (Peltier) | Relés 3, 4 y 5 (Vent 1, 2 y 3) | LED Rojo | LED Azul |
| :--- | :---: | :---: | :---: | :---: | :---: |
| **Calentando (`FOCO ON`)** | **ON** (`LOW`) | OFF (`HIGH`) | OFF (`HIGH`) | **ON** | OFF |
| **Enfriando (`COOL ON`)** | OFF (`HIGH`) | **ON** (`LOW`) | **ON** (`LOW`) | OFF | **ON** |

---

## 🧪 Simulación en Wokwi

La práctica puede simularse utilizando los siguientes componentes en Wokwi:
- `board-esp32-devkit-c-v4`
- `wokwi-ds18b20`
- `wokwi-potentiometer` (x2)
- `wokwi-lcd1602` (`pins: "i2c"`)
- `wokwi-relay-module` (x5)
- `wokwi-led` (x2: rojo y azul)
- `wokwi-resistor` (x3: 4700 Ω para DS18B20, 1000 Ω x2 para LEDs)
- `wokwi-breadboard` (x2)

### Estructura de archivos recomendada

```text
control-termico-potenciometros-esp32/
│
├── include/
├── lib/
├── src/
│   └── main.cpp
├── diagram.json
├── platformio.ini
└── README.md
```

### Archivo `diagram.json` (Wokwi)

```json
{
  "version": 1,
  "author": "Uri Shaked",
  "editor": "wokwi",
  "parts": [
    {
      "type": "wokwi-breadboard",
      "id": "bb1",
      "top": -145.8,
      "left": -53.2,
      "rotate": 270,
      "attrs": {}
    },
    {
      "type": "wokwi-breadboard",
      "id": "bb2",
      "top": -145.8,
      "left": -254.8,
      "rotate": 270,
      "attrs": {}
    },
    { "type": "board-esp32-devkit-c-v4", "id": "esp", "top": 57.6, "left": 120.04, "attrs": {} },
    {
      "type": "wokwi-resistor",
      "id": "r1",
      "top": -24.85,
      "left": 38.4,
      "attrs": { "value": "1000" }
    },
    {
      "type": "wokwi-resistor",
      "id": "r2",
      "top": -44.05,
      "left": 38.4,
      "attrs": { "value": "1000" }
    },
    {
      "type": "wokwi-lcd1602",
      "id": "lcd1",
      "top": -118.4,
      "left": 399.2,
      "attrs": { "pins": "i2c" }
    },
    {
      "type": "wokwi-relay-module",
      "id": "relay1",
      "top": 447.8,
      "left": -16.4,
      "rotate": 90,
      "attrs": {}
    },
    {
      "type": "wokwi-relay-module",
      "id": "relay2",
      "top": 447.8,
      "left": -83.6,
      "rotate": 90,
      "attrs": {}
    },
    {
      "type": "wokwi-relay-module",
      "id": "relay3",
      "top": 447.8,
      "left": -150.8,
      "rotate": 90,
      "attrs": {}
    },
    {
      "type": "wokwi-relay-module",
      "id": "relay4",
      "top": 447.8,
      "left": -218,
      "rotate": 90,
      "attrs": {}
    },
    {
      "type": "wokwi-relay-module",
      "id": "relay5",
      "top": 447.8,
      "left": -285.2,
      "rotate": 90,
      "attrs": {}
    },
    { "type": "wokwi-gnd", "id": "gnd2", "top": 0, "left": -135, "attrs": {} },
    {
      "type": "wokwi-ds18b20",
      "id": "temp1",
      "top": 162.07,
      "left": 455.28,
      "attrs": { "temperature": "82.8" }
    },
    {
      "type": "wokwi-resistor",
      "id": "r3",
      "top": 195.95,
      "left": 259.2,
      "attrs": { "value": "4700" }
    },
    {
      "type": "wokwi-led",
      "id": "led1",
      "top": -90,
      "left": -101.4,
      "attrs": { "color": "red", "flip": "" }
    },
    {
      "type": "wokwi-led",
      "id": "led2",
      "top": -42,
      "left": -91.8,
      "attrs": { "color": "blue", "flip": "" }
    },
    { "type": "wokwi-potentiometer", "id": "pot1", "top": -58.9, "left": -461, "attrs": {} },
    { "type": "wokwi-potentiometer", "id": "pot2", "top": -58.9, "left": -374.6, "attrs": {} }
  ],
  "connections": [
    [ "esp:TX", "$serialMonitor:RX", "", [] ],
    [ "esp:RX", "$serialMonitor:TX", "", [] ],
    [ "relay1:VCC", "bb2:tp.2", "red", [ "v-124.8", "h-105.6", "v9.6" ] ],
    [ "esp:5V", "bb2:tp.1", "red", [ "h-143.85" ] ],
    [ "relay1:GND", "bb2:tn.3", "black", [ "v-115.2", "h-105.2", "v-76.8" ] ],
    [ "relay2:VCC", "bb2:tp.4", "red", [ "v-105.6", "h-67.2", "v-96", "h9.6" ] ],
    [ "relay2:GND", "bb2:tn.5", "black", [ "v-96", "h-66.8", "v-115.2" ] ],
    [ "relay3:VCC", "bb2:tp.6", "red", [ "v-86.4", "h-19.2", "v-134.4" ] ],
    [ "relay3:GND", "bb2:tn.7", "black", [ "v-76.8", "h-18.8", "v-163.2" ] ],
    [ "relay4:VCC", "bb2:tp.8", "red", [ "v0" ] ],
    [ "relay4:GND", "bb2:tn.9", "black", [ "v-259.2", "h0.4" ] ],
    [ "relay5:VCC", "bb2:tp.10", "red", [ "v0" ] ],
    [ "relay5:GND", "bb2:tn.11", "black", [ "v-288", "h0.4" ] ],
    [ "relay1:IN", "bb2:10b.i", "violet", [ "v-134.4", "h77" ] ],
    [ "relay2:IN", "bb2:9b.h", "blue", [ "v-86.4", "h134.6" ] ],
    [ "relay3:IN", "bb2:8b.g", "green", [ "v-67.2", "h192.2", "v-9.6" ] ],
    [ "relay4:IN", "bb2:7b.f", "gold", [ "v-57.6", "h230.6", "v-153.6" ] ],
    [ "relay5:IN", "bb2:5b.f", "orange", [ "v-48", "h307.4" ] ],
    [ "temp1:GND", "bb1:bn.3", "black", [ "v0" ] ],
    [ "temp1:VCC", "bb1:bp.2", "red", [ "v0" ] ],
    [ "temp1:DQ", "bb1:7t.c", "orange", [ "v38.4", "h-134.4" ] ],
    [ "bb1:7b.j", "bb1:bp.5", "gold", [ "h0" ] ],
    [ "lcd1:GND", "bb2:tn.30", "black", [ "v0" ] ],
    [ "esp:18", "bb2:32b.i", "cyan", [ "h9.6", "v-144" ] ],
    [ "esp:5", "bb2:30b.i", "cyan", [ "h48", "v-192", "h-9.6" ] ],
    [ "lcd1:VCC", "bb2:tp.27", "red", [ "v0" ] ],
    [ "lcd1:SDA", "bb1:14t.d", "blue", [ "v230.4", "h-191.8" ] ],
    [ "lcd1:SCL", "bb1:17t.d", "purple", [ "v0" ] ],
    [ "esp:GND.1", "bb2:tn.1", "black", [ "h-124.65", "v28.8" ] ],
    [ "led2:A", "bb2:30t.a", "green", [ "v0", "h28.4", "v-19.2" ] ],
    [ "led1:A", "bb2:32t.b", "green", [ "v9.6", "h28.4" ] ],
    [ "led1:C", "gnd2:GND", "green", [ "v0", "h-38.4" ] ],
    [ "led2:C", "gnd2:GND", "green", [ "v0" ] ],
    [ "pot2:SIG", "bb2:15b.f", "green", [ "v28.8", "h287.6", "v76.8", "h57.6", "v9.6" ] ],
    [ "pot1:SIG", "bb2:14b.f", "green", [ "v48", "h431.6", "v76.8" ] ],
    [ "pot2:VCC", "bb2:19b.f", "red", [ "v57.6", "h8.8" ] ],
    [ "pot1:VCC", "bb2:19b.g", "red", [ "v67.2", "h316" ] ],
    [ "pot2:GND", "bb2:tn.13", "black", [ "v0" ] ],
    [ "pot1:GND", "bb2:tn.14", "black", [ "v0" ] ],
    [ "r1:1", "bb2:30t.c", "", [ "$bb" ] ],
    [ "r1:2", "bb2:30b.g", "", [ "$bb" ] ],
    [ "r2:1", "bb2:32t.c", "", [ "$bb" ] ],
    [ "r2:2", "bb2:32b.g", "", [ "$bb" ] ],
    [ "r3:1", "bb1:7t.e", "", [ "$bb" ] ],
    [ "r3:2", "bb1:7b.i", "", [ "$bb" ] ],
    [ "esp:0", "bb1:6t.a", "", [ "$bb" ] ],
    [ "esp:2", "bb1:5t.a", "", [ "$bb" ] ],
    [ "esp:4", "bb1:7t.a", "", [ "$bb" ] ],
    [ "esp:5", "bb1:10t.a", "", [ "$bb" ] ],
    [ "esp:15", "bb1:4t.a", "", [ "$bb" ] ],
    [ "esp:16", "bb1:8t.a", "", [ "$bb" ] ],
    [ "esp:17", "bb1:9t.a", "", [ "$bb" ] ],
    [ "esp:18", "bb1:11t.a", "", [ "$bb" ] ],
    [ "esp:19", "bb1:12t.a", "", [ "$bb" ] ],
    [ "esp:21", "bb1:14t.a", "", [ "$bb" ] ],
    [ "esp:22", "bb1:17t.a", "", [ "$bb" ] ],
    [ "esp:23", "bb1:18t.a", "", [ "$bb" ] ],
    [ "esp:GND.2", "bb1:19t.a", "", [ "$bb" ] ],
    [ "esp:TX", "bb1:16t.a", "", [ "$bb" ] ],
    [ "esp:RX", "bb1:15t.a", "", [ "$bb" ] ],
    [ "esp:GND.3", "bb1:13t.a", "", [ "$bb" ] ],
    [ "esp:D1", "bb1:3t.a", "", [ "$bb" ] ],
    [ "esp:D0", "bb1:2t.a", "", [ "$bb" ] ],
    [ "esp:CLK", "bb1:1t.a", "", [ "$bb" ] ],
    [ "esp:12", "bb2:7b.j", "", [ "$bb" ] ],
    [ "esp:13", "bb2:5b.j", "", [ "$bb" ] ],
    [ "esp:14", "bb2:8b.j", "", [ "$bb" ] ],
    [ "esp:25", "bb2:11b.j", "", [ "$bb" ] ],
    [ "esp:26", "bb2:10b.j", "", [ "$bb" ] ],
    [ "esp:27", "bb2:9b.j", "", [ "$bb" ] ],
    [ "esp:32", "bb2:13b.j", "", [ "$bb" ] ],
    [ "esp:33", "bb2:12b.j", "", [ "$bb" ] ],
    [ "esp:34", "bb2:15b.j", "", [ "$bb" ] ],
    [ "esp:35", "bb2:14b.j", "", [ "$bb" ] ],
    [ "esp:3V3", "bb2:19b.j", "", [ "$bb" ] ],
    [ "esp:EN", "bb2:18b.j", "", [ "$bb" ] ],
    [ "esp:VP", "bb2:17b.j", "", [ "$bb" ] ],
    [ "esp:VN", "bb2:16b.j", "", [ "$bb" ] ],
    [ "esp:GND.1", "bb2:6b.j", "", [ "$bb" ] ],
    [ "esp:D2", "bb2:4b.j", "", [ "$bb" ] ],
    [ "esp:D3", "bb2:3b.j", "", [ "$bb" ] ],
    [ "esp:CMD", "bb2:2b.j", "", [ "$bb" ] ],
    [ "esp:5V", "bb2:1b.j", "", [ "$bb" ] ]
  ],
  "dependencies": {}
}
```

---

## ⚠️ Problemas frecuentes

| Problema | Causa probable | Posible solución |
| :--- | :--- | :--- |
| **Lecturas de `HT` o `LT` saturan antes de llegar al tope del potenciómetro** | Potenciómetros alimentados con `5 V` en lugar de `3.3 V` | Conectar `VCC` de ambos potenciómetros al pin **`3V3`** del ESP32 para aprovechar todo el recorrido de `0` a `4095`. |
| **Fluctuación de ±1 °C en `HT` o `LT` en la pantalla** | Ruido eléctrico en la conversión ADC | Aplicar un promedio de 10 muestras en `analogRead()` o agregar un capacitor cerámico de `100 nF` entre `SIG` y `GND`. |
| **La temperatura se queda en `0.0 °C`** | Falta resistencia *pull-up* en `DQ` o sensor desconectado | Verificar la resistencia de **4.7 kΩ** entre `GPIO 4` y `VCC`. |
| **El ESP32 falla al cargar código nuevo** | Carga conectada en `GPIO 12` (*strapping pin*) | Desconectar momentáneamente el cable del Relé 4 (`GPIO 12`) durante la programación por USB. |
| **Sobrecalentamiento de la celda Peltier** | Disipación insuficiente en su cara caliente | Confirmar que los **3 ventiladores** (Relés 3, 4 y 5) enciendan junto con la celda Peltier durante `COOL ON`. |

---

## 🧠 Conceptos aprendidos

### 1. Conversión Analógica-Digital (ADC) y Mapeo de Consignas
El ESP32 posee un ADC con resolución de **12 bits** ($2^{12} - 1 = 4095$ niveles). Mediante la función `map()`, los valores crudos de voltaje se transforman en consignas térmicas con protección contra traslape (`if (HT <= LT) HT = LT + 1;`):

```text
Potenciómetro LT (GPIO 34):  0 ──► 10 °C   |   4095 ──► 40 °C
Potenciómetro HT (GPIO 35):  0 ──► 15 °C   |   4095 ──► 80 °C
```

### 2. Control Térmico Dual con Disipación Reforzada
Durante la etapa de enfriamiento, la celda Peltier requiere extraer tanto el calor absorbido de la cámara como el calor generado por efecto Joule en su interior; por ello, el sistema activa simultáneamente **tres ventiladores** (Relés 3, 4 y 5) junto con la celda (Relé 2):

```text
Temperatura (°C)
  80 °C ┼───────────────────────────────── (Máximo del Potenciómetro HT)
   HT   ┼───────┐                 ┌───────► Apaga Foco │ Enciende Peltier + Vent 1, 2 y 3
        │       │                 │
        │  Calentando         Enfriando
        │  (FOCO ON)          (COOL ON)
        │       │                 │
   LT   ┼───────┴─────────────────┴───────► Apaga Peltier + Vents │ Enciende Foco
  10 °C ┼───────────────────────────────── (Mínimo del Potenciómetro LT)
```

---

## 📊 Flujo del programa

```text
               INICIO
                 │
                 ▼
  Inicializar Serial, LCD I2C y DS18B20
                 │
                 ▼
  Configurar Salidas (5 Relés y 2 LEDs)
                 │
                 ▼
  Apagar Relés (HIGH) y LEDs (LOW)
                 │
                 ▼
  ┌──────► Leer Potenciómetros (GPIO 34 y 35)
  │              │
  │              ▼
  │     Mapear LT (10–40°C) y HT (15–80°C)
  │              │
  │              ▼
  │     Aplicar Candado (Si HT <= LT → HT = LT + 1)
  │              │
  │              ▼
  │     ¿Pasaron 1000 ms (millis)? ── NO ──┐
  │              │                         │
  │             SÍ                         │
  │              │                         │
  │              ▼                         │
  │    Leer DS18B20 (OneWire)              │
  │              │                         │
  │              ▼                         │
  │     Evaluar Histéresis (HT / LT)       │
  │              │                         │
  │         ┌────┴────┐                    │
  │         │         │                    │
  │   ¿Calentando?    │                    │
  │         │         │                    │
  │        SÍ        NO                    │
  │         │         │                    │
  │         ▼         ▼                    │
  │    Foco ON     Peltier + 3 Vents ON    │
  │    LED Rojo    LED Azul                │
  │         │         │                    │
  │         └────┬────┘                    │
  │              ▼                         │
  │     Actualizar Pantalla LCD            │
  │              │                         │
  └──────────────┴─────────────────────────┘
```

---

## 📝 Actividad para el estudiante

Modifique el programa y el circuito para perfeccionar la estabilidad de lectura analógica y la respuesta térmica:

### Nivel 1 — Básico
1. Implementar una **actualización inmediata en el LCD** cuando se gire cualquiera de los dos potenciómetros (detectando un cambio mayor a `1 °C` en `HT` o `LT`), sin tener que esperar el ciclo de `1000 ms` del sensor de temperatura.
2. Imprimir en el **Monitor Serial** los valores crudos del ADC (`0`–`4095`), los límites `LT` y `HT`, la temperatura actual y el estado de los relevadores.

### Nivel 2 — Intermedio
1. Agregar un **filtro de sobremuestreo (promedio de 16 lecturas ADC)** para eliminar el ruido térmico característico del convertidor analógico-digital del ESP32 y evitar que los valores de `HT` y `LT` oscilen entre dos números enteros.
2. Incorporar un interruptor físico de **Modo Manual / Automático** para probar cada relevador de manera individual durante el mantenimiento.

### Nivel 3 — Integración
1. Reemplazar el control *On/Off* por un algoritmo **PID** utilizando salidas **PWM** hacia un driver MOSFET (para la celda Peltier) y un módulo Dimmer AC (para el foco calefactor), manteniendo la temperatura constante en un punto fijo sin oscilaciones.
2. Enviar los datos de temperatura y consignas por **Wi-Fi (MQTT)** hacia una interfaz gráfica para registrar la respuesta escalón del sistema térmico.

---

## 📈 Extensión: Controlador de procesos industriales con consigna analógica

A partir de esta arquitectura que combina entradas analógicas de referencia (`ADC`), sensado digital (`OneWire`) y etapas de potencia aisladas (`Relés`), el sistema puede adaptarse a múltiples procesos mecatrónicos:

```text
  Potenciómetros (Consignas HT/LT) ──┐
                                     ├──► ESP32 (Control Histéresis) ──► Banco de 5 Relés ──► Planta Térmica
  Sensor DS18B20 (Retroalimentación) ┘             │
                                                   ▼
                                             LCD 16×2 I2C (HMI)
```

---

## 📌 Competencias desarrolladas

- Lectura y acondicionamiento de entradas analógicas (**ADC de 12 bits**) en microcontroladores ESP32.
- Escalado de variables físicas y protección lógica contra traslape de consignas (`HT` y `LT`).
- Adquisición de temperatura digital mediante el bus **OneWire** y sensores **DS18B20**.
- Control coordinado de bancos de relevadores (*Active-Low*) y sistemas de disipación térmica.
- Visualización de datos en **LCD 16×2 I2C** y programación no bloqueante con `millis()`.

---

## 👨‍💻 Autores

**Ángel de Jesús Alaniz Guerrero**  
**Astrid Atzin Vargas Torres**  
**Edgar Antonio Ramirez Torres**  

Sistemas Embebidos — ESP32  
Práctica orientada al desarrollo de sistemas embebidos para instrumentación, control térmico y automatización mecatrónica.
````[cite: 5]
