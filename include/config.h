#ifndef CONFIG_H
#define CONFIG_H

// ===============================================================
//                INFORMACIÓN DEL PROYECTO
// ===============================================================

#define PROJECT_NAME "Sistema Domótico ESP32"
#define PROJECT_VERSION "3.2.0"
#define PROJECT_DATE "2025-02-01"

// ===============================================================
//                      WIFI
// ===============================================================

#define WIFI_SSID      "riego"
#define WIFI_PASSWORD  "123456789"

// ===============================================================
//                MQTT (ThingSpeak MQTT)
// ===============================================================

#define MQTT_THINGSPEAK_SERVER     "mqtt3.thingspeak.com"
#define MQTT_THINGSPEAK_PORT       1883

#define MQTT_THINGSPEAK_CLIENT_ID  "Og03MDYWGSAtJBwHIA8WODk"
#define MQTT_THINGSPEAK_USERNAME   "Og03MDYWGSAtJBwHIA8WODk"
#define MQTT_THINGSPEAK_PASSWORD   "2XnNpDAJzND+43q7DyWPzHVK"

// TOPICS PARA PUBLICAR DATOS DE SENSORES Y ESTADO
#define MQTT_TOPIC_PUERTA          "casa_inteligente/puerta"
#define MQTT_TOPIC_LAMPARA_SALA    "casa_inteligente/luz_sala"
#define MQTT_TOPIC_MOTORES         "casa_inteligente/motores"
#define MQTT_TOPIC_SENSOR_DHT      "casa_inteligente/sensor/dht"
#define MQTT_TOPIC_SENSOR_LUZ      "casa_inteligente/sensor/luz"
#define MQTT_TOPIC_SENSOR_ULTRA    "casa_inteligente/sensor/ultrasonico"
#define MQTT_TOPIC_ESTADO_GENERAL  "casa_inteligente/estado"
#define MQTT_TOPIC_ESTADO_MOTOR    "casa_inteligente/estado/motor"
#define MQTT_TOPIC_JSON            "casa_inteligente/json"

// TOPICS PARA RECIBIR COMANDOS DE CONTROL MANUAL
#define MQTT_TOPIC_SUBSCRIBE_LED_SALA      "casa_inteligente/comandos/led_sala"
#define MQTT_TOPIC_SUBSCRIBE_PUERTA        "casa_inteligente/comandos/puerta"
#define MQTT_TOPIC_SUBSCRIBE_VENTILADOR_1  "casa_inteligente/comandos/ventilador_1"
#define MQTT_TOPIC_SUBSCRIBE_MOTOR_MODO    "casa_inteligente/comandos/motor_modo"

// ===============================================================
//                       BROKER MQTT PERSONALIZADO
// ===============================================================
// Broker provisto por el usuario (EMQX)
#define MQTT_BROKER_HOST           "ffd0a24d.ala.eu-central-1.emqxsl.com"
#define MQTT_BROKER_PORT           8883

// Credenciales para el broker proporcionado
#define MQTT_CLIENT_ID             "kedinv"
#define MQTT_USERNAME              "kedinv"
#define MQTT_PASSWORD              "123456"

// Usar TLS para conexión MQTT (puerto 8883)
// - Si se usa certificado autofirmado durante pruebas, poner MQTT_TLS_INSECURE a 1
#define MQTT_USE_TLS               1
#define MQTT_TLS_INSECURE         1

// ===============================================================
//                      THINGSPEAK API
// ===============================================================

#define THINGSPEAK_CHANNEL_ID     3159031
#define THINGSPEAK_WRITE_API_KEY  "V86DJ8FIO01JYF3F"

#define TS_FIELD_TEMPERATURA   1
#define TS_FIELD_HUMEDAD       2
#define TS_FIELD_LUZ           3
#define TS_FIELD_DISTANCIA     4
#define TS_FIELD_PUERTA        5
#define TS_FIELD_LED_SALA      6
#define TS_FIELD_MOTOR         7
#define TS_FIELD_ALERTA        8

// ===============================================================
//                       SERVO MOTOR SG5010
// ===============================================================

#define SERVO_ANGULO_ABIERTO  180
#define SERVO_ANGULO_CERRADO   0
#define SERVO_VELOCIDAD_MS    15
#define TIEMPO_PUERTA_ABIERTA  5000
#define DISTANCIA_ACTIVACION   50
#define DISTANCIA_MINIMA       10

// ===============================================================
//                   LED PRINCIPAL (3W)
// ===============================================================

#define LED_INTENSIDAD_MIN     0
#define LED_INTENSIDAD_MAX     255
#define LED_FADE_INTERVAL_MS   20

// UMBRALES LDR CALIBRADOS PARA TU SENSOR
// ⚠️ Valores ajustados según tu monitor serial:
//    - Oscuro (tapado/noche): 137-785
//    - Luz (lámpara/ambiente): 1787-4091
// 
// CONFIGURACIÓN OPTIMIZADA:
// - Si LDR < 900  → LED ENCIENDE (está oscuro)
// - Si LDR > 1200 → LED APAGA (hay luz suficiente)
// - Entre 900-1200 = zona de histéresis (mantiene estado)

#define LDR_UMBRAL_OSCURO    900   // Debajo = LED ON (está oscuro)
#define LDR_UMBRAL_LUZ       1200  // Encima = LED OFF (hay luz)

// ===============================================================
//                          SENSORES
// ===============================================================

#define DHT_TIPO  DHT11
#define DHT_INTERVALO_MS  2000

#define LDR_INTERVALO_MS   500
#define LDR_VALOR_MIN      0
#define LDR_VALOR_MAX      4095

#define SRF05_INTERVALO_MS   200

// ===============================================================
//                      MOTORES L298N
// ===============================================================

#define MOTOR_VELOCIDAD_MIN        90
#define MOTOR_VELOCIDAD_BAJA      110
#define MOTOR_VELOCIDAD_MEDIA     180
#define MOTOR_VELOCIDAD_ALTA      255
#define MOTOR_VELOCIDAD_MAX       255

#define MOTOR_ADELANTE  true
#define MOTOR_ATRAS     false

// Umbrales de temperatura para control automático
#define TEMP_MOTOR_APAGADO_MAX   23.0f
#define TEMP_MOTOR_BAJO_MAX      25.0f
#define TEMP_MOTOR_MEDIO_MAX     28.0f

// Compatibilidad con versiones anteriores del firmware
#define TEMP_ACTIVACION_MOTOR    TEMP_MOTOR_MEDIO_MAX
#define TEMP_DESACTIVACION       TEMP_MOTOR_BAJO_MAX

#define MOTOR_TIEMPO_MAX_FWD   8000
#define MOTOR_TIEMPO_MAX_REV   3000
#define MOTOR_FRENO_SUAVE_MS   400

// ===============================================================
//                        BUZZER / ALERTAS
// ===============================================================

#define BUZZER_ACTIVO         false
#define BUZZER_PIN            15
#define ALARMA_INTERVALO_MS   300

#define ALARMA_TONO_1  1200
#define ALARMA_TONO_2   800
#define ALARMA_TONO_3  2000

// ===============================================================
//                           FILTROS
// ===============================================================

#define FILTRO_PROMEDIO_DISTANCIA  5
#define FILTRO_SUAVIZADO_LUZ       0.2f  // Más agresivo para estabilidad
#define FILTRO_SUAVIZADO_TEMP      0.15f
#define FILTRO_SUAVIZADO_HUM       0.15f

// ===============================================================
//                       INTERVALOS DE REPORTE
// ===============================================================

#define INTERVALO_REPORTE_ESTADO    8000
#define INTERVALO_MQTT_PUBLISH      5000
#define INTERVALO_THINGSPEAK        20000
#define INTERVALO_JSON_EXPORT       10000

// ===============================================================
//                       DEBUG / LOGGING
// ===============================================================

#define DEBUG_ACTIVO true

#define LOG(x)       if (DEBUG_ACTIVO) { Serial.println(x); }
#define LOG2(x,y)    if (DEBUG_ACTIVO) { Serial.print(x); Serial.println(y); }
#define LOG3(x,y,z)  if (DEBUG_ACTIVO) { Serial.print(x); Serial.print(y); Serial.println(z); }

// ===============================================================
//                    SERVIDOR FLASK LOCAL
// ===============================================================
// IP o hostname del servidor Flask (cambiar por tu IP local)
#define FLASK_SERVER_HOST    "10.18.76.14"  // Cambiar a tu IP del servidor
#define FLASK_SERVER_PORT    5000
#define FLASK_ENDPOINT       "/telemetry"

// Intervalo de envío a Flask (ms)
#define INTERVALO_FLASK      30000  // 30 segundos

#define ENABLE_MQTT           true
#define ENABLE_THINGSPEAK     true
#define ENABLE_JSON_EXPORT    true
#define ENABLE_AUTO_LED       true
#define ENABLE_AUTO_MOTOR     true
#define ENABLE_AUTO_PUERTA    true

#define WIFI_TIMEOUT_MS       15000
#define WIFI_RETRY_INTERVAL   30000

#define MQTT_KEEPALIVE        60
#define MQTT_TIMEOUT          5000

#endif
