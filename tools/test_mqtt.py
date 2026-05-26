#!/usr/bin/env python3
"""
Cliente MQTT de prueba para MyDomusV1.

Monitorea los topics del firmware actual y permite enviar comandos manuales
al ESP32 usando el broker configurado por defecto en include/config.h.
"""

from __future__ import annotations

import json
import os
import ssl
import sys

import paho.mqtt.client as mqtt


BROKER = os.getenv("MYDOMUS_MQTT_HOST", "ffd0a24d.ala.eu-central-1.emqxsl.com")
PORT = int(os.getenv("MYDOMUS_MQTT_PORT", "8883"))
USERNAME = os.getenv("MYDOMUS_MQTT_USERNAME", "kedinv")
PASSWORD = os.getenv("MYDOMUS_MQTT_PASSWORD", "123456")
CLIENT_ID = os.getenv("MYDOMUS_MQTT_CLIENT_ID", "mydomus_test_client")
USE_TLS = os.getenv("MYDOMUS_MQTT_TLS", "1") == "1"
TLS_INSECURE = os.getenv("MYDOMUS_MQTT_TLS_INSECURE", "1") == "1"

TOPIC_SENSOR_DHT = "casa_inteligente/sensor/dht"
TOPIC_SENSOR_LUZ = "casa_inteligente/sensor/luz"
TOPIC_SENSOR_ULTRA = "casa_inteligente/sensor/ultrasonico"
TOPIC_ESTADO_GENERAL = "casa_inteligente/estado"
TOPIC_ESTADO_MOTOR = "casa_inteligente/estado/motor"
TOPIC_LED = "casa_inteligente/comandos/led_sala"
TOPIC_PUERTA = "casa_inteligente/comandos/puerta"
TOPIC_VENTILADOR = "casa_inteligente/comandos/ventilador_1"
TOPIC_MOTOR_MODO = "casa_inteligente/comandos/motor_modo"
TOPIC_JSON = "casa_inteligente/json"
TOPIC_MONITOR = "casa_inteligente/#"


def print_header() -> None:
    print("=" * 60)
    print("MYDOMUSV1 - CLIENTE MQTT DE PRUEBA")
    print("=" * 60)
    print(f"Broker: {BROKER}:{PORT}")
    print(f"TLS: {'ON' if USE_TLS else 'OFF'}")
    print(f"Monitor: {TOPIC_MONITOR}")
    print("=" * 60)


def decode_payload(payload: bytes) -> str:
    return payload.decode("utf-8", errors="replace")


def pretty_print_message(topic: str, payload_text: str) -> None:
    print("\n" + "-" * 60)
    print(f"Topic: {topic}")

    try:
        data = json.loads(payload_text)
    except json.JSONDecodeError:
        print(f"Payload: {payload_text}")
        return

    print("Payload JSON:")
    print(json.dumps(data, indent=2, ensure_ascii=False))

    if topic == TOPIC_SENSOR_DHT:
        temp = data.get("temp")
        hum = data.get("hum")
        if temp is not None or hum is not None:
            print(f"Resumen: temperatura={temp} C, humedad={hum} %")


def on_connect(client: mqtt.Client, userdata, flags, reason_code, properties=None) -> None:
    if int(reason_code) == 0:
        print("Conexion MQTT exitosa.")
        client.subscribe(TOPIC_MONITOR)
        print(f"Suscrito a {TOPIC_MONITOR}")
    else:
        print(f"Error de conexion MQTT. Codigo: {reason_code}")


def on_message(client: mqtt.Client, userdata, msg: mqtt.MQTTMessage) -> None:
    payload_text = decode_payload(msg.payload)
    pretty_print_message(msg.topic, payload_text)


def on_publish(client: mqtt.Client, userdata, mid: int) -> None:
    print(f"Publicado correctamente. MID={mid}")


def build_client() -> mqtt.Client:
    client = mqtt.Client(client_id=CLIENT_ID, protocol=mqtt.MQTTv311)
    client.username_pw_set(USERNAME, PASSWORD)

    if USE_TLS:
        client.tls_set(cert_reqs=ssl.CERT_NONE if TLS_INSECURE else ssl.CERT_REQUIRED)
        client.tls_insecure_set(TLS_INSECURE)

    client.on_connect = on_connect
    client.on_message = on_message
    client.on_publish = on_publish
    return client


def publish_and_report(client: mqtt.Client, topic: str, payload: str) -> None:
    result = client.publish(topic, payload)
    if result.rc != mqtt.MQTT_ERR_SUCCESS:
        print(f"No se pudo publicar en {topic}. Codigo={result.rc}")
    else:
        print(f"Enviado a {topic}: {payload}")


def ask(prompt: str) -> str:
    return input(prompt).strip()


def menu() -> None:
    print("\nOpciones:")
    print("1. Encender LED sala")
    print("2. Apagar LED sala")
    print("3. Fijar intensidad LED sala")
    print("4. Abrir puerta")
    print("5. Cerrar puerta")
    print("6. Motor en BAJO")
    print("7. Motor en MEDIO")
    print("8. Motor en RAPIDO")
    print("9. Motor con velocidad manual")
    print("10. Detener motor")
    print("11. Motor en modo AUTOMATICO")
    print("12. Motor en modo MANUAL")
    print("13. Enviar comando JSON")
    print("14. Publicar en topic personalizado")
    print("15. Mostrar topics soportados")
    print("16. Salir")


def show_topics() -> None:
    print("\nTopics de sensores:")
    print(f"- {TOPIC_SENSOR_DHT}")
    print(f"- {TOPIC_SENSOR_LUZ}")
    print(f"- {TOPIC_SENSOR_ULTRA}")
    print(f"- {TOPIC_ESTADO_GENERAL}")
    print(f"- {TOPIC_ESTADO_MOTOR}")
    print("\nTopics de comando:")
    print(f"- {TOPIC_LED}")
    print(f"- {TOPIC_PUERTA}")
    print(f"- {TOPIC_VENTILADOR}")
    print(f"- {TOPIC_MOTOR_MODO}")
    print(f"- {TOPIC_JSON}")


def interactive_loop(client: mqtt.Client) -> None:
    while True:
        menu()
        option = ask("\nSelecciona una opcion: ")

        if option == "1":
            publish_and_report(client, TOPIC_LED, "ON")
        elif option == "2":
            publish_and_report(client, TOPIC_LED, "OFF")
        elif option == "3":
            value = ask("Intensidad 0-255: ")
            publish_and_report(client, TOPIC_LED, value)
        elif option == "4":
            publish_and_report(client, TOPIC_PUERTA, "OPEN")
        elif option == "5":
            publish_and_report(client, TOPIC_PUERTA, "CLOSE")
        elif option == "6":
            publish_and_report(client, TOPIC_VENTILADOR, "BAJO")
        elif option == "7":
            publish_and_report(client, TOPIC_VENTILADOR, "MEDIO")
        elif option == "8":
            publish_and_report(client, TOPIC_VENTILADOR, "RAPIDO")
        elif option == "9":
            value = ask("Velocidad 1-255: ")
            publish_and_report(client, TOPIC_VENTILADOR, value)
        elif option == "10":
            publish_and_report(client, TOPIC_VENTILADOR, "STOP")
        elif option == "11":
            publish_and_report(client, TOPIC_MOTOR_MODO, "AUTO")
        elif option == "12":
            publish_and_report(client, TOPIC_MOTOR_MODO, "MANUAL")
        elif option == "13":
            print('Ejemplo: {"led":255,"puerta":"OPEN","motor":"MEDIO","modo_motor":"AUTO"}')
            payload = ask("JSON: ")
            try:
                json.loads(payload)
            except json.JSONDecodeError as exc:
                print(f"JSON invalido: {exc}")
                continue
            publish_and_report(client, TOPIC_JSON, payload)
        elif option == "14":
            topic = ask("Topic: ")
            payload = ask("Payload: ")
            publish_and_report(client, topic, payload)
        elif option == "15":
            show_topics()
        elif option == "16":
            print("Cerrando cliente MQTT.")
            return
        else:
            print("Opcion no valida.")


def main() -> int:
    print_header()
    client = build_client()

    try:
        print("Conectando...")
        client.connect(BROKER, PORT, keepalive=60)
        client.loop_start()
        interactive_loop(client)
    except KeyboardInterrupt:
        print("\nInterrupcion recibida. Cerrando.")
    except Exception as exc:
        print(f"Fallo el cliente MQTT: {exc}")
        return 1
    finally:
        try:
            client.loop_stop()
            client.disconnect()
        except Exception:
            pass

    return 0


if __name__ == "__main__":
    sys.exit(main())
