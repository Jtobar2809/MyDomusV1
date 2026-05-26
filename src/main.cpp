/***************************************************************
 *     SISTEMA DOMÓTICO COMPLETO — VERSIÓN CORREGIDA
 *     Correcciones principales:
 *     - LDR con calibración automática y filtro mejorado
 *     - LED automático más confiable
 *     - Monitor serial profesional y limpio
 *     - Sistema de detección de fallas de hardware
 ***************************************************************/

#include <Arduino.h>
#include <WiFi.h>
#include <WiFiClientSecure.h>
#include <HTTPClient.h>
#include <ESP32Servo.h>
#include <DHT.h>
#include <PubSubClient.h>
#include <ThingSpeak.h>
#include <ArduinoJson.h>
#include "config.h"

// =======================================================
// PINES
// =======================================================
#define PIN_SRF05_TRIGGER 5
#define PIN_SRF05_ECHO 18
#define PIN_DHT11 4
#define PIN_LDR 34

#define PIN_SERVO 13  

// MOTORES L298N
#define MOTOR_1A 25
#define MOTOR_1B 26
#define MOTOR_2A 27
#define MOTOR_2B 14

// LED principal 3W
#define PIN_LED_PRINCIPAL 21

// =======================================================
// PWM & OBJETOS
// =======================================================
#define LED_PWM_CHANNEL 0
#define MOTOR_CH1A 1
#define MOTOR_CH1B 2
#define MOTOR_CH2A 4
#define MOTOR_CH2B 5

DHT dht(PIN_DHT11, DHT11);
WiFiClientSecure wifiClient;
PubSubClient mqtt(wifiClient);
Servo servoPuerta;

enum MotorNivel {
  MOTOR_NIVEL_APAGADO = 0,
  MOTOR_NIVEL_BAJO,
  MOTOR_NIVEL_MEDIO,
  MOTOR_NIVEL_RAPIDO
};

// =======================================================
// VARIABLES SISTEMA
// =======================================================
float temperatura = 0, humedad = 0;
int luz = 0;
long distancia = 0;

bool puertaAbierta = false;
unsigned long tiempoApertura = 0;

int intensidadActual = 0;
int intensidadObjetivo = 0;

bool servoMov = false;
bool servoAttached = false;
int servoActual = SERVO_ANGULO_CERRADO;
int servoObjetivo = SERVO_ANGULO_CERRADO;
unsigned long lastServoMove = 0;

// CONTROL AUTOMÁTICO DE MOTOR POR TEMPERATURA
bool motorTemperaturaActivo = false;
bool motorModoAutomatico = true;
MotorNivel motorNivelActual = MOTOR_NIVEL_APAGADO;
int motorVelocidadActual = 0;

// CONTROL AUTOMÁTICO DE LED POR LUZ - MEJORADO
bool ledAutoActivo = true;
bool ldrFuncional = false;
int ldrMin = 4095;  // Para calibración automática
int ldrMax = 0;

// Timers para reportes
unsigned long lastReporteEstado = 0;
unsigned long lastThingSpeakUpdate = 0;
unsigned long lastMQTTPublish = 0;
unsigned long lastFlaskUpdate = 0;

// =======================================================
// PROTOTIPOS
// =======================================================
void conectarWiFi();
void leerDHT();
void leerLDR();
long leerDistancia();
void inicializarMotores();
void motor1(int vel, bool sentido);
void motor2(int vel, bool sentido);
void detenerMotores();

void inicializarLed();
void fadeLed();
void setLed(int valor);
void controlarLedAutomatico();

void moverServo(int destino);
void actualizarServo();

void controlarPuerta();
void controlarMotorTemperatura();
MotorNivel calcularNivelMotorPorTemperatura(float temp);
MotorNivel clasificarNivelMotorPorVelocidad(int velocidad);
const char* obtenerTextoNivelMotor(MotorNivel nivel);
const char* obtenerTextoModoMotor();
void aplicarNivelMotor(MotorNivel nivel);
void aplicarVelocidadMotor(int velocidad, bool sentido);
void procesarComandoMotor(String msg);
void procesarModoMotor(String msg);

void mqttReconectar();
void publicarMQTT();
void publicarEstadoMotorMQTT();
void publicarThingSpeak();
void reportarEstadoSistema();
String generarJSON();

void testHardware();
void calibrarLDR();
void mqttCallback(char* topic, byte* payload, unsigned int length);
void enviarFlask();

// =======================================================
// SETUP
// =======================================================
void setup() {
  Serial.begin(115200);
  delay(1000);
  
  Serial.println("\n\n");
  Serial.println("╔══════════════════════════════════════════════════════╗");
  Serial.println("║                                                      ║");
  Serial.println("║          🏠 SISTEMA DOMÓTICO ESP32 🏠               ║");
  Serial.println("║                 Versión 3.2.0                        ║");
  Serial.println("║                                                      ║");
  Serial.println("╚══════════════════════════════════════════════════════╝");
  Serial.println();

  pinMode(PIN_SRF05_TRIGGER, OUTPUT);
  pinMode(PIN_SRF05_ECHO, INPUT);

  analogReadResolution(12);
  analogSetAttenuation(ADC_11db);

  dht.begin();

  ESP32PWM::allocateTimer(3);
  servoPuerta.setPeriodHertz(50);

  inicializarMotores();
  inicializarLed();

  conectarWiFi();
  ThingSpeak.begin(wifiClient);

  // Configurar cliente MQTT al broker proporcionado en `config.h`
  // Si usamos TLS y no tenemos CA local, podemos permitir conexiones inseguras
#if defined(MQTT_USE_TLS) && MQTT_USE_TLS
#if defined(MQTT_TLS_INSECURE) && MQTT_TLS_INSECURE
  wifiClient.setInsecure(); // permite certificados autofirmados (solo para pruebas)
#endif
#endif

  mqtt.setServer(MQTT_BROKER_HOST, MQTT_BROKER_PORT);
  mqtt.setCallback(mqttCallback);

  Serial.println("┌──────────────────────────────────────────────────────┐");
  Serial.println("│             PRUEBA DE HARDWARE                       │");
  Serial.println("└──────────────────────────────────────────────────────┘");
  testHardware();
  calibrarLDR();

  Serial.println("\n╔══════════════════════════════════════════════════════╗");
  Serial.println("║            ✅ SISTEMA OPERATIVO                      ║");
  Serial.println("╚══════════════════════════════════════════════════════╝\n");
  
  delay(1000);
}

// =======================================================
// LOOP PRINCIPAL
// =======================================================
void loop() {
  mqttReconectar();
  mqtt.loop();

  static unsigned long tDHT = 0, tLDR = 0, tDist = 0;

  if (millis() - tDist > 200) { 
    distancia = leerDistancia(); 
    tDist = millis(); 
  }
  
  if (millis() - tDHT > 2000) { 
    leerDHT(); 
    tDHT = millis(); 
  }
  
  if (millis() - tLDR > 500) { 
    leerLDR(); 
    tLDR = millis(); 
  }

  controlarPuerta();
  controlarMotorTemperatura();
  controlarLedAutomatico();
  actualizarServo();
  fadeLed();

  if (millis() - lastMQTTPublish > 5000) {
    publicarMQTT();
    lastMQTTPublish = millis();
  }

  if (millis() - lastThingSpeakUpdate > 20000) {
    publicarThingSpeak();
    lastThingSpeakUpdate = millis();
  }

  if (millis() - lastReporteEstado > 8000) {
    reportarEstadoSistema();
    lastReporteEstado = millis();
  }

  if (millis() - lastFlaskUpdate > INTERVALO_FLASK) {
    enviarFlask();
    lastFlaskUpdate = millis();
  }
}

// =======================================================
// FUNCIONES DE SENSORES - MEJORADAS
// =======================================================
void leerDHT() {
  float t = dht.readTemperature();
  float h = dht.readHumidity();

  if (!isnan(t) && t > 0 && t < 60) temperatura = t;
  if (!isnan(h) && h > 0 && h < 100) humedad = h;
}

void leerLDR() {
  int lecturaRaw = analogRead(PIN_LDR);
  
  // Verificar si el LDR está funcionando
  if (lecturaRaw > 10) {
    ldrFuncional = true;
    
    // Actualizar calibración automática
    if (lecturaRaw < ldrMin) ldrMin = lecturaRaw;
    if (lecturaRaw > ldrMax) ldrMax = lecturaRaw;
    
    // Filtro suavizado más agresivo para estabilidad
    luz = (int)(luz * 0.8 + lecturaRaw * 0.2);
  } else {
    // LDR posiblemente desconectado
    ldrFuncional = false;
    luz = 0;
  }
}

long leerDistancia() {
  digitalWrite(PIN_SRF05_TRIGGER, LOW);
  delayMicroseconds(2);
  digitalWrite(PIN_SRF05_TRIGGER, HIGH);
  delayMicroseconds(10);
  digitalWrite(PIN_SRF05_TRIGGER, LOW);

  long dur = pulseIn(PIN_SRF05_ECHO, HIGH, 30000);
  if (dur == 0) return distancia;

  long dist = dur * 0.034 / 2;
  
  if (dist > 2 && dist < 400) return dist;
  return distancia;
}

// =======================================================
// SERVO SG5010
// =======================================================
void moverServo(int destino) {
  servoObjetivo = constrain(destino, SERVO_ANGULO_CERRADO, SERVO_ANGULO_ABIERTO);
  servoMov = true;
  
  if (!servoAttached) {
    servoPuerta.attach(PIN_SERVO, 500, 2500);
    servoAttached = true;
    delay(50);
  }
}

void actualizarServo() {
  if (!servoMov) return;
  if (millis() - lastServoMove < SERVO_VELOCIDAD_MS) return;

  lastServoMove = millis();

  if (servoActual < servoObjetivo) servoActual++;
  else if (servoActual > servoObjetivo) servoActual--;
  else { 
    servoMov = false;
    delay(100);
    servoPuerta.detach();
    servoAttached = false;
    return; 
  }

  servoPuerta.write(servoActual);
}

// =======================================================
// CONTROL AUTOMÁTICO PUERTA
// =======================================================
void controlarPuerta() {
  if (distancia < 40 && distancia > 10 && !puertaAbierta) {
    Serial.println("│ 🚪 Puerta: ABRIENDO...                               │");
    moverServo(SERVO_ANGULO_ABIERTO);
    puertaAbierta = true;
    tiempoApertura = millis();
  }

  if (puertaAbierta && millis() - tiempoApertura > 5000) {
    Serial.println("│ 🚪 Puerta: CERRANDO...                               │");
    moverServo(SERVO_ANGULO_CERRADO);
    puertaAbierta = false;
  }
}

// =======================================================
// LED PRINCIPAL - CONTROL AUTOMÁTICO CORREGIDO
// =======================================================
void inicializarLed() {
  ledcSetup(LED_PWM_CHANNEL, 1000, 8);
  ledcAttachPin(PIN_LED_PRINCIPAL, LED_PWM_CHANNEL);
  ledcWrite(LED_PWM_CHANNEL, 0);
  
  Serial.println("│ ✓ LED 3W inicializado (PIN 21)                      │");
}

void setLed(int valor) {
  intensidadObjetivo = constrain(valor, 0, 255);
}

void fadeLed() {
  if (intensidadActual < intensidadObjetivo) {
    intensidadActual += 3;
    if (intensidadActual > intensidadObjetivo) intensidadActual = intensidadObjetivo;
  }
  if (intensidadActual > intensidadObjetivo) {
    intensidadActual -= 3;
    if (intensidadActual < intensidadObjetivo) intensidadActual = intensidadObjetivo;
  }
  
  intensidadActual = constrain(intensidadActual, 0, 255);
  ledcWrite(LED_PWM_CHANNEL, intensidadActual);
}

void controlarLedAutomatico() {
  if (!ledAutoActivo) return;

  static bool estadoAnteriorLED = false;
  static unsigned long lastChange = 0;
  
  // Evitar cambios muy rápidos
  if (millis() - lastChange < 3000) return;

  // SI EL LDR NO FUNCIONA: Modo manual/seguro
  if (!ldrFuncional) {
    if (!estadoAnteriorLED) {
      Serial.println("│ ⚠️  LDR desconectado - LED en modo manual            │");
      // No hacer nada, dejar que el usuario controle manualmente
      estadoAnteriorLED = true;
      lastChange = millis();
    }
    return;
  }
  
  // LÓGICA NORMAL CON LDR FUNCIONAL
  bool debeEncender = (luz < LDR_UMBRAL_OSCURO);
  bool debeApagar = (luz > LDR_UMBRAL_LUZ);
  
  if (debeEncender && !estadoAnteriorLED) {
    Serial.println("│ 🌙 Oscuro detectado → LED ENCENDIDO                  │");
    Serial.printf("│    Nivel de luz: %d/%d                               │\n", luz, LDR_UMBRAL_OSCURO);
    setLed(255);
    estadoAnteriorLED = true;
    lastChange = millis();
  } 
  else if (debeApagar && estadoAnteriorLED) {
    Serial.println("│ ☀️  Luz detectada → LED APAGADO                      │");
    Serial.printf("│    Nivel de luz: %d/%d                               │\n", luz, LDR_UMBRAL_LUZ);
    setLed(0);
    estadoAnteriorLED = false;
    lastChange = millis();
  }
}

// =======================================================
// MOTORES L298N
// =======================================================
void inicializarMotores() {
  ledcSetup(MOTOR_CH1A, 1000, 8);
  ledcSetup(MOTOR_CH1B, 1000, 8);
  ledcSetup(MOTOR_CH2A, 1000, 8);
  ledcSetup(MOTOR_CH2B, 1000, 8);

  ledcAttachPin(MOTOR_1A, MOTOR_CH1A);
  ledcAttachPin(MOTOR_1B, MOTOR_CH1B);
  ledcAttachPin(MOTOR_2A, MOTOR_CH2A);
  ledcAttachPin(MOTOR_2B, MOTOR_CH2B);

  detenerMotores();
  Serial.println("│ ✓ Motores L298N inicializados                       │");
}

void motor1(int vel, bool sentido) {
  vel = constrain(vel, 0, 255);
  if (sentido) {
    ledcWrite(MOTOR_CH1A, vel);
    ledcWrite(MOTOR_CH1B, 0);
  } else {
    ledcWrite(MOTOR_CH1A, 0);
    ledcWrite(MOTOR_CH1B, vel);
  }
}

void motor2(int vel, bool sentido) {
  vel = constrain(vel, 0, 255);
  if (sentido) {
    ledcWrite(MOTOR_CH2A, vel);
    ledcWrite(MOTOR_CH2B, 0);
  } else {
    ledcWrite(MOTOR_CH2A, 0);
    ledcWrite(MOTOR_CH2B, vel);
  }
}

void detenerMotores() {
  ledcWrite(MOTOR_CH1A, 0);
  ledcWrite(MOTOR_CH1B, 0);
  ledcWrite(MOTOR_CH2A, 0);
  ledcWrite(MOTOR_CH2B, 0);
}

MotorNivel calcularNivelMotorPorTemperatura(float temp) {
  if (temp < TEMP_MOTOR_APAGADO_MAX) return MOTOR_NIVEL_APAGADO;
  if (temp < TEMP_MOTOR_BAJO_MAX) return MOTOR_NIVEL_BAJO;
  if (temp < TEMP_MOTOR_MEDIO_MAX) return MOTOR_NIVEL_MEDIO;
  return MOTOR_NIVEL_RAPIDO;
}

MotorNivel clasificarNivelMotorPorVelocidad(int velocidad) {
  velocidad = constrain(abs(velocidad), 0, MOTOR_VELOCIDAD_MAX);
  if (velocidad == 0) return MOTOR_NIVEL_APAGADO;
  if (velocidad <= ((MOTOR_VELOCIDAD_BAJA + MOTOR_VELOCIDAD_MEDIA) / 2)) {
    return MOTOR_NIVEL_BAJO;
  }
  if (velocidad < ((MOTOR_VELOCIDAD_MEDIA + MOTOR_VELOCIDAD_ALTA) / 2)) {
    return MOTOR_NIVEL_MEDIO;
  }
  return MOTOR_NIVEL_RAPIDO;
}

const char* obtenerTextoNivelMotor(MotorNivel nivel) {
  switch (nivel) {
    case MOTOR_NIVEL_BAJO: return "BAJO";
    case MOTOR_NIVEL_MEDIO: return "MEDIO";
    case MOTOR_NIVEL_RAPIDO: return "RAPIDO";
    default: return "APAGADO";
  }
}

const char* obtenerTextoModoMotor() {
  return motorModoAutomatico ? "AUTOMATICO" : "MANUAL";
}

void aplicarNivelMotor(MotorNivel nivel) {
  int velocidad = 0;

  switch (nivel) {
    case MOTOR_NIVEL_BAJO:
      velocidad = MOTOR_VELOCIDAD_BAJA;
      break;
    case MOTOR_NIVEL_MEDIO:
      velocidad = MOTOR_VELOCIDAD_MEDIA;
      break;
    case MOTOR_NIVEL_RAPIDO:
      velocidad = MOTOR_VELOCIDAD_ALTA;
      break;
    default:
      velocidad = 0;
      break;
  }

  if (velocidad == 0) detenerMotores();
  else motor1(velocidad, MOTOR_ADELANTE);

  motorNivelActual = nivel;
  motorVelocidadActual = velocidad;
  motorTemperaturaActivo = (velocidad > 0);
}

void aplicarVelocidadMotor(int velocidad, bool sentido) {
  velocidad = constrain(abs(velocidad), 0, MOTOR_VELOCIDAD_MAX);

  if (velocidad == 0) detenerMotores();
  else motor1(velocidad, sentido);

  motorVelocidadActual = velocidad;
  motorNivelActual = clasificarNivelMotorPorVelocidad(velocidad);
  motorTemperaturaActivo = (velocidad > 0);
}

// =======================================================
// MOTOR CONTROLADO POR TEMPERATURA
// =======================================================
void controlarMotorTemperatura() {
  if (!motorModoAutomatico) return;

  MotorNivel nuevoNivel = calcularNivelMotorPorTemperatura(temperatura);
  if (nuevoNivel == motorNivelActual) return;

  aplicarNivelMotor(nuevoNivel);

  Serial.println("â”‚ âš™ï¸  Control termico actualizado                      â”‚");
  Serial.printf("â”‚    Temperatura: %.1f C -> %s (%d/255)\n",
                temperatura,
                obtenerTextoNivelMotor(motorNivelActual),
                motorVelocidadActual);
  return;

  static unsigned long lastDebug = 0;
  static unsigned long tiempoActivacion = 0;
  
  if (temperatura >= TEMP_ACTIVACION_MOTOR && !motorTemperaturaActivo) {
    Serial.println("│ 🔥 Temperatura alta → Motor ACTIVADO                 │");
    Serial.printf("│    Temperatura: %.1f°C (umbral: %.1f°C)              │\n", 
                  temperatura, TEMP_ACTIVACION_MOTOR);
    
    motor1(220, true);
    motorTemperaturaActivo = true;
    tiempoActivacion = millis();
  }

  if (temperatura < TEMP_DESACTIVACION && motorTemperaturaActivo) {
    Serial.println("│ ❄️  Temperatura normal → Motor DESACTIVADO           │");
    Serial.printf("│    Temperatura: %.1f°C (umbral: %.1f°C)              │\n", 
                  temperatura, TEMP_DESACTIVACION);
    
    detenerMotores();
    motorTemperaturaActivo = false;
  }
}

// =======================================================
// MQTT
// =======================================================
void mqttReconectar() {
  if (mqtt.connected()) return;

  static unsigned long lastAttempt = 0;
  if (millis() - lastAttempt < 5000) return;
  
  lastAttempt = millis();
  
  if (mqtt.connect(MQTT_CLIENT_ID,
                   MQTT_USERNAME,
                   MQTT_PASSWORD)) {
    Serial.println("│ ✓ MQTT: Conectado al broker                          │");
    // Suscribirse a topics de datos de sensores
    mqtt.subscribe(MQTT_TOPIC_PUERTA);
    mqtt.subscribe(MQTT_TOPIC_LAMPARA_SALA);
    mqtt.subscribe(MQTT_TOPIC_MOTORES);
    mqtt.subscribe(MQTT_TOPIC_JSON);
    // Suscribirse a topics de comandos manuales
    mqtt.subscribe(MQTT_TOPIC_SUBSCRIBE_LED_SALA);
    mqtt.subscribe(MQTT_TOPIC_SUBSCRIBE_PUERTA);
    mqtt.subscribe(MQTT_TOPIC_SUBSCRIBE_VENTILADOR_1);
    mqtt.subscribe(MQTT_TOPIC_SUBSCRIBE_MOTOR_MODO);
    // también suscribir wildcard para monitoreo completo
    mqtt.subscribe("casa_inteligente/#");
  } else {
    Serial.print("│ ✗ MQTT: fallo conexión, rc=");
    Serial.println(mqtt.state());
  }
}

void procesarModoMotor(String msg) {
  msg.trim();
  msg.toUpperCase();

  if (msg == "AUTO" || msg == "AUTOMATICO") {
    motorModoAutomatico = true;
    motorNivelActual = MOTOR_NIVEL_APAGADO;
    controlarMotorTemperatura();
    Serial.println("â”‚ âš™ï¸  Motor en modo AUTOMATICO                         â”‚");
    return;
  }

  if (msg == "MANUAL") {
    motorModoAutomatico = false;
    Serial.println("â”‚ âš™ï¸  Motor en modo MANUAL                             â”‚");
  }
}

void procesarComandoMotor(String msg) {
  msg.trim();
  msg.toUpperCase();

  if (msg == "AUTO" || msg == "AUTOMATICO") {
    procesarModoMotor("AUTO");
    return;
  }

  motorModoAutomatico = false;

  if (msg == "STOP" || msg == "OFF" || msg == "0") {
    aplicarNivelMotor(MOTOR_NIVEL_APAGADO);
    Serial.println("â”‚ âš™ï¸  Motor detenido en modo MANUAL                    â”‚");
    return;
  }

  if (msg == "LOW" || msg == "BAJO") {
    aplicarNivelMotor(MOTOR_NIVEL_BAJO);
    Serial.println("â”‚ âš™ï¸  Motor manual en nivel BAJO                       â”‚");
    return;
  }

  if (msg == "MEDIUM" || msg == "MEDIO") {
    aplicarNivelMotor(MOTOR_NIVEL_MEDIO);
    Serial.println("â”‚ âš™ï¸  Motor manual en nivel MEDIO                      â”‚");
    return;
  }

  if (msg == "HIGH" || msg == "RAPIDO" || msg == "FAST" || msg == "START") {
    aplicarNivelMotor(MOTOR_NIVEL_RAPIDO);
    Serial.println("â”‚ âš™ï¸  Motor manual en nivel RAPIDO                     â”‚");
    return;
  }

  int velocidad = msg.toInt();
  if (velocidad != 0) {
    aplicarVelocidadMotor(velocidad, velocidad > 0 ? MOTOR_ADELANTE : MOTOR_ATRAS);
    Serial.printf("â”‚ âš™ï¸  Motor manual a velocidad %d/255\n", motorVelocidadActual);
    return;
  }

  Serial.println("â”‚ âš ï¸  Comando de motor no reconocido                    â”‚");
}

// Callback para mensajes MQTT entrantes
void mqttCallback(char* topic, byte* payload, unsigned int length) {
  // Convertir payload a String
  String msg;
  for (unsigned int i = 0; i < length; i++) msg += (char)payload[i];

  Serial.print("│ ← MQTT recibido [");
  Serial.print(topic);
  Serial.print("]: ");
  Serial.println(msg);

  if (strcmp(topic, MQTT_TOPIC_SUBSCRIBE_MOTOR_MODO) == 0) {
    procesarModoMotor(msg);
    return;
  }

  if (strcmp(topic, MQTT_TOPIC_MOTORES) == 0 ||
      strcmp(topic, MQTT_TOPIC_SUBSCRIBE_VENTILADOR_1) == 0) {
    procesarComandoMotor(msg);
    return;
  }

  // Lógica para topics específicos
  if (strcmp(topic, MQTT_TOPIC_LAMPARA_SALA) == 0) {
    // aceptar 'ON'/'OFF', '1'/'0' o valor numérico
    msg.toUpperCase();
    if (msg == "ON" || msg == "1") setLed(255);
    else if (msg == "OFF" || msg == "0") setLed(0);
    else {
      int v = msg.toInt();
      if (v >= 0 && v <= 255) setLed(v);
    }
    return;
  }

  if (strcmp(topic, MQTT_TOPIC_PUERTA) == 0) {
    msg.toUpperCase();
    if (msg == "OPEN" || msg == "1") {
      moverServo(SERVO_ANGULO_ABIERTO);
      puertaAbierta = true;
    } else if (msg == "CLOSE" || msg == "0") {
      moverServo(SERVO_ANGULO_CERRADO);
      puertaAbierta = false;
    }
    return;
  }

  if (strcmp(topic, MQTT_TOPIC_MOTORES) == 0) {
    msg.toUpperCase();
    if (msg == "STOP") {
      detenerMotores();
      Serial.println("│ ⚙️  Motor DETENIDO                                   │");
    } 
    else if (msg == "START") {
      motor1(220, true);
      Serial.println("│ ⚙️  Motor INICIADO a velocidad máxima                │");
    } 
    else {
      int v = msg.toInt();
      if (v != 0) {
        // controlar motor1 con velocidad y sentido
        motor1(constrain(abs(v), 0, 255), v > 0 ? true : false);
      }
    }
    return;
  }

  if (strcmp(topic, MQTT_TOPIC_JSON) == 0) {
    // Intentar parsear JSON para comandos múltiples
    StaticJsonDocument<384> doc;
    DeserializationError err = deserializeJson(doc, msg);
    if (err) {
      Serial.println("│ ⚠️ JSON inválido en MQTT_JSON                         │");
      return;
    }
    if (doc.containsKey("led")) {
      int v = doc["led"];
      setLed(constrain(v, 0, 255));
    }
    if (doc.containsKey("puerta")) {
      const char* p = doc["puerta"];
      String ps = String(p);
      ps.toUpperCase();
      if (ps == "OPEN") moverServo(SERVO_ANGULO_ABIERTO);
      if (ps == "CLOSE") moverServo(SERVO_ANGULO_CERRADO);
    }
    if (doc.containsKey("motor")) {
      if (doc["motor"].is<const char*>()) {
        procesarComandoMotor(String((const char*)doc["motor"]));
      } else {
        int mv = doc["motor"];
        motorModoAutomatico = false;
        aplicarVelocidadMotor(mv, mv >= 0 ? MOTOR_ADELANTE : MOTOR_ATRAS);
      }
    }
    if (doc.containsKey("modo_motor")) {
      procesarModoMotor(String((const char*)doc["modo_motor"]));
    }
    return;
  }

  // ===== TOPICS DE COMANDOS MANUALES =====
  if (strcmp(topic, MQTT_TOPIC_SUBSCRIBE_LED_SALA) == 0) {
    Serial.println("│ 💡 Comando LED SALA recibido                         │");
    msg.toUpperCase();
    if (msg == "ON" || msg == "1") {
      setLed(255);
      Serial.println("│    → LED SALA ENCENDIDO                              │");
    }
    else if (msg == "OFF" || msg == "0") {
      setLed(0);
      Serial.println("│    → LED SALA APAGADO                                │");
    }
    else {
      int v = msg.toInt();
      if (v >= 0 && v <= 255) {
        setLed(v);
        Serial.printf("│    → LED SALA a intensidad %d\n", v);
      }
    }
    return;
  }

  if (strcmp(topic, MQTT_TOPIC_SUBSCRIBE_PUERTA) == 0) {
    Serial.println("│ 🚪 Comando PUERTA recibido                           │");
    msg.toUpperCase();
    if (msg == "OPEN" || msg == "1") {
      moverServo(SERVO_ANGULO_ABIERTO);
      puertaAbierta = true;
      Serial.println("│    → PUERTA ABRIENDO                                 │");
    } else if (msg == "CLOSE" || msg == "0") {
      moverServo(SERVO_ANGULO_CERRADO);
      puertaAbierta = false;
      Serial.println("│    → PUERTA CERRANDO                                 │");
    }
    return;
  }

  if (strcmp(topic, MQTT_TOPIC_SUBSCRIBE_VENTILADOR_1) == 0) {
    Serial.println("│ ⚙️  Comando VENTILADOR_1 recibido                    │");
    msg.toUpperCase();
    if (msg == "STOP" || msg == "0") {
      detenerMotores();
      motorTemperaturaActivo = false;
      Serial.println("│    → VENTILADOR DETENIDO                             │");
    } else {
      int v = msg.toInt();
      if (v > 0 && v <= 255) {
        motor1(constrain(v, 0, 255), true);
        motorTemperaturaActivo = true;
        Serial.printf("│    → VENTILADOR a velocidad %d\n", v);
      }
    }
    return;
  }
}

void publicarMQTT() {
  if (!mqtt.connected()) return;

  char buffer[100];
  
  snprintf(buffer, sizeof(buffer), "{\"temp\":%.1f,\"hum\":%.1f}", temperatura, humedad);
  mqtt.publish(MQTT_TOPIC_SENSOR_DHT, buffer);
  
  snprintf(buffer, sizeof(buffer), "%d", luz);
  mqtt.publish(MQTT_TOPIC_SENSOR_LUZ, buffer);
  
  snprintf(buffer, sizeof(buffer), "%ld", distancia);
  mqtt.publish(MQTT_TOPIC_SENSOR_ULTRA, buffer);

  publicarEstadoMotorMQTT();

  String estadoGeneral = generarJSON();
  mqtt.publish(MQTT_TOPIC_ESTADO_GENERAL, estadoGeneral.c_str());
}

void publicarEstadoMotorMQTT() {
  if (!mqtt.connected()) return;

  StaticJsonDocument<256> doc;
  doc["modo"] = obtenerTextoModoMotor();
  doc["nivel"] = obtenerTextoNivelMotor(motorNivelActual);
  doc["velocidad"] = motorVelocidadActual;
  doc["activo"] = motorTemperaturaActivo;
  doc["temperatura"] = temperatura;

  char payload[256];
  serializeJson(doc, payload, sizeof(payload));
  mqtt.publish(MQTT_TOPIC_ESTADO_MOTOR, payload);
}

// =======================================================
// ENVIAR A SERVIDOR FLASK
// =======================================================
void enviarFlask() {
  if (WiFi.status() != WL_CONNECTED) {
    Serial.println("│ ⚠️  WiFi desconectado - No se puede enviar a Flask   │");
    return;
  }

  HTTPClient http;
  
  // Crear URL del servidor Flask
  String url = "http://" + String(FLASK_SERVER_HOST) + ":" + String(FLASK_SERVER_PORT) + String(FLASK_ENDPOINT);
  
  // Crear JSON con los datos
  StaticJsonDocument<768> doc;
  doc["timestamp"] = millis();
  doc["temperatura"] = temperatura;
  doc["humedad"] = humedad;
  doc["luz"] = luz;
  doc["distancia"] = distancia;
  doc["puerta"] = puertaAbierta ? "abierta" : "cerrada";
  doc["led_intensidad"] = intensidadActual;
  doc["motor_activo"] = motorTemperaturaActivo;
  doc["motor_modo"] = obtenerTextoModoMotor();
  doc["motor_nivel"] = obtenerTextoNivelMotor(motorNivelActual);
  doc["motor_velocidad"] = motorVelocidadActual;
  doc["mqtt"] = mqtt.connected() ? "conectado" : "desconectado";
  doc["wifi_rssi"] = WiFi.RSSI();
  
  // Serializar JSON a string
  String jsonString;
  serializeJson(doc, jsonString);
  
  Serial.print("│ → Enviando a Flask: ");
  Serial.print(url);
  Serial.println();
  
  http.begin(url);
  http.addHeader("Content-Type", "application/json");
  
  int httpCode = http.POST(jsonString);
  
  if (httpCode > 0) {
    if (httpCode == HTTP_CODE_OK || httpCode == HTTP_CODE_CREATED) {
      Serial.print("│ ✓ Flask respuesta: ");
      Serial.println(httpCode);
      
      String response = http.getString();
      if (response.length() > 0) {
        Serial.print("│    Respuesta: ");
        Serial.println(response);
      }
    } else {
      Serial.print("│ ✗ Flask error HTTP: ");
      Serial.println(httpCode);
    }
  } else {
    Serial.print("│ ✗ Error conectando a Flask: ");
    Serial.println(http.errorToString(httpCode));
  }
  
  http.end();
}

// =======================================================
// THINGSPEAK
// =======================================================
void publicarThingSpeak() {
  ThingSpeak.setField(TS_FIELD_TEMPERATURA, temperatura);
  ThingSpeak.setField(TS_FIELD_HUMEDAD, humedad);
  ThingSpeak.setField(TS_FIELD_LUZ, luz);
  ThingSpeak.setField(TS_FIELD_DISTANCIA, distancia);
  ThingSpeak.setField(TS_FIELD_PUERTA, puertaAbierta ? 1 : 0);
  ThingSpeak.setField(TS_FIELD_LED_SALA, intensidadActual);
  ThingSpeak.setField(TS_FIELD_MOTOR, motorVelocidadActual);
  
  int resultado = ThingSpeak.writeFields(THINGSPEAK_CHANNEL_ID, THINGSPEAK_WRITE_API_KEY);
  
  if (resultado == 200) {
    Serial.println("│ ✓ ThingSpeak actualizado                             │");
  }
}

// =======================================================
// REPORTE DE ESTADO PROFESIONAL
// =======================================================
void reportarEstadoSistema() {
  Serial.println("\n╔══════════════════════════════════════════════════════╗");
  Serial.println("║                  ESTADO DEL SISTEMA                  ║");
  Serial.println("╠══════════════════════════════════════════════════════╣");
  
  // SENSORES
  Serial.printf("║ 🌡️  Temperatura:  %5.1f °C                          ║\n", temperatura);
  Serial.printf("║ 💧 Humedad:       %5.1f %%                           ║\n", humedad);
  Serial.printf("║ 💡 Luz (LDR):     %5d / 4095  %s                ║\n", 
                luz, ldrFuncional ? "✓" : "⚠️ ");
  Serial.printf("║ 📏 Distancia:     %5ld cm                            ║\n", distancia);
  
  Serial.println("╠══════════════════════════════════════════════════════╣");
  
  // ACTUADORES
  Serial.printf("║ 🚪 Puerta:        %-30s   ║\n", 
                puertaAbierta ? "ABIERTA" : "CERRADA");
  Serial.printf("║ 💡 LED Principal: %3d/255  [%s]                     ║\n", 
                intensidadActual,
                intensidadActual > 200 ? "ON " : 
                intensidadActual > 50 ? "MED" : "OFF");
  Serial.printf("║ ⚙️  Motor Temp:   %-30s   ║\n", 
                motorTemperaturaActivo ? "ACTIVO" : "INACTIVO");
  Serial.printf("â•‘ âš™ï¸  Nivel/Modo:   %s | %s | %3d/255              â•‘\n",
                obtenerTextoModoMotor(),
                obtenerTextoNivelMotor(motorNivelActual),
                motorVelocidadActual);
  
  Serial.println("╠══════════════════════════════════════════════════════╣");
  
  // ESTADO DE CONEXIÓN
  Serial.printf("║ 📡 MQTT:          %-30s   ║\n", 
                mqtt.connected() ? "CONECTADO" : "DESCONECTADO");
  Serial.printf("║ 🌐 WiFi:          %-30s   ║\n", 
                WiFi.status() == WL_CONNECTED ? "CONECTADO" : "DESCONECTADO");
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.printf("║ 📶 Señal WiFi:    %d dBm                              ║\n", WiFi.RSSI());
  }
  
  Serial.println("╚══════════════════════════════════════════════════════╝\n");
}

// =======================================================
// EXPORTAR JSON
// =======================================================
String generarJSON() {
  String json = "{\n";
  json += "  \"timestamp\": " + String(millis()) + ",\n";
  json += "  \"sensores\": {\n";
  json += "    \"temperatura\": " + String(temperatura, 1) + ",\n";
  json += "    \"humedad\": " + String(humedad, 1) + ",\n";
  json += "    \"luz\": " + String(luz) + ",\n";
  json += "    \"distancia\": " + String(distancia) + "\n";
  json += "  },\n";
  json += "  \"actuadores\": {\n";
  json += "    \"puerta\": \"" + String(puertaAbierta ? "abierta" : "cerrada") + "\",\n";
  json += "    \"led_intensidad\": " + String(intensidadActual) + ",\n";
  json += "    \"motor_activo\": " + String(motorTemperaturaActivo ? "true" : "false") + ",\n";
  json += "    \"motor_modo\": \"" + String(obtenerTextoModoMotor()) + "\",\n";
  json += "    \"motor_nivel\": \"" + String(obtenerTextoNivelMotor(motorNivelActual)) + "\",\n";
  json += "    \"motor_velocidad\": " + String(motorVelocidadActual) + "\n";
  json += "  },\n";
  json += "  \"conectividad\": {\n";
  json += "    \"wifi\": " + String(WiFi.status() == WL_CONNECTED ? "true" : "false") + ",\n";
  json += "    \"mqtt\": " + String(mqtt.connected() ? "true" : "false") + ",\n";
  json += "    \"rssi\": " + String(WiFi.RSSI()) + "\n";
  json += "  }\n";
  json += "}";
  return json;
}

// =======================================================
// WIFI
// =======================================================
void conectarWiFi() {
  Serial.println("│                                                      │");
  Serial.print("│ 🌐 Conectando a WiFi");
  WiFi.begin(WIFI_SSID, WIFI_PASSWORD);
  
  int intentos = 0;
  while (WiFi.status() != WL_CONNECTED && intentos < 30) {
    Serial.print(".");
    delay(500);
    intentos++;
  }
  
  if (WiFi.status() == WL_CONNECTED) {
    Serial.println(" ✓");
    Serial.print("│ 📍 IP: ");
    Serial.println(WiFi.localIP());
    Serial.printf("│ 📶 Señal: %d dBm                                      │\n", WiFi.RSSI());
  } else {
    Serial.println(" ✗");
    Serial.println("│ ⚠️  Error de conexión WiFi                            │");
  }
  Serial.println("│                                                      │");
}

// =======================================================
// CALIBRACIÓN AUTOMÁTICA DEL LDR
// =======================================================
void calibrarLDR() {
  Serial.println("│                                                      │");
  Serial.println("│ 🔧 Calibrando LDR (5 segundos)...                   │");
  Serial.println("│    Por favor, cubre y descubre el sensor            │");
  
  unsigned long inicio = millis();
  while (millis() - inicio < 5000) {
    int lectura = analogRead(PIN_LDR);
    if (lectura < ldrMin) ldrMin = lectura;
    if (lectura > ldrMax) ldrMax = lectura;
    delay(100);
  }
  
  if (ldrMax - ldrMin > 100) {
    ldrFuncional = true;
    Serial.printf("│ ✓ LDR calibrado: MIN=%d, MAX=%d                 │\n", ldrMin, ldrMax);
  } else {
    ldrFuncional = false;
    Serial.println("│ ⚠️  LDR posiblemente desconectado                     │");
  }
  Serial.println("│                                                      │");
}

// =======================================================
// PRUEBA DE HARDWARE AL INICIO
// =======================================================
void testHardware() {
  Serial.println("│                                                      │");
  Serial.println("│ 🔧 Probando LDR...                                   │");
  
  int sumLDR = 0;
  for (int i = 0; i < 10; i++) {
    sumLDR += analogRead(PIN_LDR);
    delay(50);
  }
  int promedioLDR = sumLDR / 10;
  
  if (promedioLDR < 10) {
    Serial.println("│ ⚠️  LDR: Posiblemente desconectado (lectura=0)       │");
    Serial.println("│    Verifica conexión en PIN 34                      │");
  } else {
    Serial.printf("│ ✓ LDR funcionando (lectura promedio: %d)        │\n", promedioLDR);
  }
  
  Serial.println("│                                                      │");
  Serial.println("│ 🔧 Probando LED 3W...                                │");
  
  ledcWrite(LED_PWM_CHANNEL, 0);
  delay(500);
  ledcWrite(LED_PWM_CHANNEL, 128);
  delay(500);
  ledcWrite(LED_PWM_CHANNEL, 255);
  delay(500);
  ledcWrite(LED_PWM_CHANNEL, 0);
  
  Serial.println("│ ✓ LED test completado                                │");
  Serial.println("│                                                      │");
  Serial.println("│ 🔧 Probando Motor...                                 │");
  
  motor1(150, true);
  delay(800);
  detenerMotores();
  
  Serial.println("│ ✓ Motor test completado                              │");
  Serial.println("│                                                      │");
}
