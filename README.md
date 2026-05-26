# MyDomusV1

Proyecto de domotica basado en ESP32 para monitoreo y automatizacion de una maqueta o montaje real. El firmware lee sensores, controla actuadores y reporta telemetria por WiFi usando MQTT, ThingSpeak y un servidor Flask local.

## Que hace

- Lee temperatura y humedad con `DHT11`
- Lee nivel de luz con `LDR`
- Mide distancia con `SRF05`
- Abre y cierra una puerta con un servo
- Enciende un LED principal segun la luz ambiente
- Activa un motor o ventilador segun la temperatura
- Publica telemetria por MQTT
- Envia datos a ThingSpeak
- Envia un JSON periodico a un servidor Flask

## Hardware usado

- ESP32 DevKit (`board = esp32dev`)
- DHT11 en `GPIO 4`
- LDR en `GPIO 34`
- Ultrasonico SRF05 en `GPIO 5` y `GPIO 18`
- Servo de puerta en `GPIO 13`
- LED principal en `GPIO 21`
- Driver L298N en `GPIO 25`, `26`, `27` y `14`

La configuracion de pines y credenciales esta en [include/config.h](include/config.h).

## Estructura

- [src/main.cpp](src/main.cpp): firmware principal
- [include/config.h](include/config.h): WiFi, MQTT, ThingSpeak, Flask y umbrales
- [tools/server.py](tools/server.py): servidor Flask para recibir telemetria
- [tools/test_mqtt.py](tools/test_mqtt.py): cliente de prueba para monitorear y enviar comandos MQTT
- [test/README](test/README): notas sobre pruebas y diagnostico

## Requisitos de software

- VS Code con extension PlatformIO o PlatformIO Core
- Python 3.11 o superior
- Driver USB de la placa ESP32 si Windows no la reconoce

Dependencias del firmware definidas en [platformio.ini](platformio.ini):

- `ESP32Servo`
- `DHT sensor library`
- `Adafruit Unified Sensor`
- `PubSubClient`
- `ThingSpeak`
- `ArduinoJson`

Dependencias de herramientas auxiliares:

```powershell
python -m pip install flask paho-mqtt platformio
```

## Configuracion antes de probar

Revisa y ajusta en [include/config.h](include/config.h):

- `WIFI_SSID` y `WIFI_PASSWORD`
- `MQTT_BROKER_HOST`, `MQTT_BROKER_PORT`, `MQTT_USERNAME`, `MQTT_PASSWORD`
- `FLASK_SERVER_HOST`
- umbrales de luz, temperatura y distancia si tu montaje requiere calibracion

Si vas a usar el servidor Flask local, la IP del servidor debe coincidir con la IP real de tu PC en la misma red del ESP32.

## Compilar y cargar el firmware

Desde VS Code puedes usar las acciones de PlatformIO. Desde terminal:

```powershell
python -m platformio run
python -m platformio run --target upload
python -m platformio device monitor --baud 115200
```

Si no conoces el puerto del ESP32:

```powershell
python -m platformio device list
```

## Como probar

### 1. Prueba basica por monitor serial

Al iniciar, el firmware:

- conecta WiFi
- inicializa MQTT
- prueba LED y motor
- calibra el LDR
- empieza a reportar estado cada 8 segundos

Abre el monitor serie a `115200` y valida que no haya errores de conexion o lecturas nulas permanentes.

### 2. Prueba fisica del montaje

- Acerca un objeto al ultrasonico: la puerta debe abrirse y luego cerrarse
- Tapa y destapa el LDR: el LED principal debe responder
- Sube la temperatura del DHT11 por encima de `30 C`: el motor debe activarse
- Cuando la temperatura baje de `28 C`: el motor debe apagarse

### 3. Prueba del servidor Flask

Inicia el servidor:

```powershell
python tools/server.py
```

Endpoints:

- `GET /health`
- `GET /status`
- `POST /telemetry`

El ESP32 envia telemetria a Flask cada 30 segundos.

### 4. Prueba por MQTT

Ejecuta el cliente de prueba:

```powershell
python tools/test_mqtt.py
```

Topics que publica el ESP32:

- `casa_inteligente/sensor/dht`
- `casa_inteligente/sensor/luz`
- `casa_inteligente/sensor/ultrasonico`

Topics de comandos soportados por el firmware:

- `casa_inteligente/comandos/led_sala`
- `casa_inteligente/comandos/puerta`
- `casa_inteligente/comandos/ventilador_1`
- `casa_inteligente/json`

Ejemplos:

- LED: `ON`, `OFF` o `128`
- Puerta: `OPEN` o `CLOSE`
- Ventilador: `STOP` o una velocidad entre `1` y `255`
- JSON: `{"led":255,"puerta":"OPEN","motor":200}`

## Notas importantes

- El `README` anterior pertenecia a otro proyecto y fue reemplazado
- El archivo principal para esta version es [src/main.cpp](src/main.cpp)
- Hay archivos `.txt` en `src/` con pruebas antiguas y pines distintos; no son la referencia principal del firmware actual
- Las credenciales incluidas en `config.h` conviene moverlas a una configuracion privada si el repositorio se va a compartir
