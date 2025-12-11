#!/usr/bin/env python3
"""
Script de prueba MQTT para proyecto domótica ESP32
Permite recibir datos de sensores y enviar comandos
"""

import paho.mqtt.client as mqtt
import json
import time
import sys

# Configuración
BROKER = "broker.hivemq.com"
PORT = 1883
TOPIC_SENSORES = "domotica/sensores"
TOPIC_COMANDOS = "domotica/comandos"

def on_connect(client, userdata, flags, rc):
    """Callback cuando se conecta al broker"""
    if rc == 0:
        print("✅ Conectado al broker MQTT")
        # Suscribirse a los topics
        client.subscribe(TOPIC_SENSORES)
        client.subscribe(TOPIC_COMANDOS)
        print(f"👂 Suscrito a: {TOPIC_SENSORES}")
        print(f"👂 Suscrito a: {TOPIC_COMANDOS}")
    else:
        print(f"❌ Error de conexión. Código: {rc}")

def on_message(client, userdata, msg):
    """Callback cuando llega un mensaje"""
    print(f"\n{'='*50}")
    print(f"📨 MENSAJE RECIBIDO:")
    print(f"   Topic: {msg.topic}")
    print(f"   Mensaje:")
    
    try:
        # Intentar parsear como JSON
        data = json.loads(msg.payload.decode())
        print(json.dumps(data, indent=2, ensure_ascii=False))
        
        # Mostrar datos de sensores de forma legible
        if msg.topic == TOPIC_SENSORES:
            print(f"\n📊 DATOS DE SENSORES:")
            if 'temperatura' in data:
                print(f"   🌡️  Temperatura: {data['temperatura']}°C")
            if 'humedad' in data:
                print(f"   💧 Humedad: {data['humedad']}%")
            if 'distancia' in data:
                print(f"   📏 Distancia: {data['distancia']} cm")
            if 'luz_exterior' in data:
                print(f"   💡 Luz exterior: {data['luz_exterior']}")
            if 'luz_interior' in data:
                print(f"   💡 Luz interior: {data['luz_interior']}")
                
    except json.JSONDecodeError:
        # Si no es JSON, mostrar como texto
        print(f"   {msg.payload.decode()}")

def on_publish(client, userdata, mid):
    """Callback cuando se publica un mensaje"""
    print(f"✅ Mensaje publicado (ID: {mid})")

def enviar_comando(client, comando):
    """Enviar comando al ESP32"""
    mensaje_json = json.dumps(comando)
    result = client.publish(TOPIC_COMANDOS, mensaje_json)
    return result

def main():
    """Función principal"""
    print("🚀 INICIANDO CLIENTE MQTT DE PRUEBA")
    print("="*50)
    
    # Crear cliente
    client = mqtt.Client()
    
    # Configurar callbacks
    client.on_connect = on_connect
    client.on_message = on_message
    client.on_publish = on_publish
    
    # Conectar al broker
    print(f"🔗 Conectando a {BROKER}:{PORT}...")
    try:
        client.connect(BROKER, PORT, 60)
    except Exception as e:
        print(f"❌ Error conectando: {e}")
        sys.exit(1)
    
    # Iniciar loop en segundo plano
    client.loop_start()
    
    # Menú interactivo
    while True:
        print(f"\n{'='*50}")
        print("🎮 MENÚ DE COMANDOS - Elige una opción:")
        print("1. Encender LED exterior")
        print("2. Apagar LED exterior")
        print("3. Encender LED temperatura")
        print("4. Apagar LED temperatura")
        print("5. Enviar comando personalizado")
        print("6. Salir")
        
        try:
            opcion = input("\nSelecciona opción (1-6): ").strip()
            
            if opcion == "1":
                comando = {"led_exterior": True, "mensaje": "Encendiendo luz exterior"}
                enviar_comando(client, comando)
                print("💡 Comando: ENCENDER LED exterior")
                
            elif opcion == "2":
                comando = {"led_exterior": False, "mensaje": "Apagando luz exterior"}
                enviar_comando(client, comando)
                print("💡 Comando: APAGAR LED exterior")
                
            elif opcion == "3":
                comando = {"led_temperatura": True, "mensaje": "Encendiendo indicador temperatura"}
                enviar_comando(client, comando)
                print("🔴 Comando: ENCENDER LED temperatura")
                
            elif opcion == "4":
                comando = {"led_temperatura": False, "mensaje": "Apagando indicador temperatura"}
                enviar_comando(client, comando)
                print("🔴 Comando: APAGAR LED temperatura")
                
            elif opcion == "5":
                print("\n📝 Comando personalizado:")
                led_ext = input("LED exterior (1=Encender, 0=Apagar, enter=no cambiar): ")
                led_temp = input("LED temperatura (1=Encender, 0=Apagar, enter=no cambiar): ")
                mensaje = input("Mensaje (opcional): ")
                
                comando = {}
                if led_ext == "1":
                    comando["led_exterior"] = True
                elif led_ext == "0":
                    comando["led_exterior"] = False
                    
                if led_temp == "1":
                    comando["led_temperatura"] = True
                elif led_temp == "0":
                    comando["led_temperatura"] = False
                    
                if mensaje:
                    comando["mensaje"] = mensaje
                    
                if comando:
                    enviar_comando(client, comando)
                    print("✅ Comando personalizado enviado")
                else:
                    print("❌ No se especificaron cambios")
                    
            elif opcion == "6":
                print("👋 Saliendo...")
                break
                
            else:
                print("❌ Opción no válida")
                
            # Pequeña pausa
            time.sleep(1)
            
        except KeyboardInterrupt:
            print("\n👋 Saliendo...")
            break
        except Exception as e:
            print(f"❌ Error: {e}")
    
    # Limpiar
    client.loop_stop()
    client.disconnect()
    print("✅ Cliente MQTT cerrado correctamente")

if __name__ == "__main__":
    main()