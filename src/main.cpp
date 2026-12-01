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
     
      digitalWrite(RELAY_FOCO, LOW);    // Encendido
      digitalWrite(LED_ROJO, HIGH);     // Encendido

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