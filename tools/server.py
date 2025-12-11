from flask import Flask, request, jsonify
from datetime import datetime
import json

app = Flask(__name__)

# Almacenar últimos datos recibidos
latest_data = {}

@app.route("/telemetry", methods=["POST"])
def telemetry():
    """Recibe datos de telemetría en formato JSON del ESP32"""
    global latest_data
    
    try:
        data = request.get_json(silent=True)
        
        if not data:
            return jsonify({"ok": False, "error": "No JSON data received"}), 400
        
        # Agregar timestamp del servidor
        data["server_timestamp"] = datetime.now().isoformat()
        
        # Almacenar los datos
        latest_data = data
        
        print("\n" + "="*60)
        print(f"[{datetime.now().strftime('%Y-%m-%d %H:%M:%S')}] JSON Recibido del ESP32:")
        print("="*60)
        print(json.dumps(data, indent=2))
        print("="*60 + "\n")
        
        return jsonify({"ok": True, "message": "Data received successfully"}), 200
    
    except Exception as e:
        print(f"Error procesando JSON: {str(e)}")
        return jsonify({"ok": False, "error": str(e)}), 500

@app.route("/status", methods=["GET"])
def status():
    """Devuelve el último estado del sistema"""
    if not latest_data:
        return jsonify({"ok": False, "error": "No data received yet"}), 404
    
    return jsonify({
        "ok": True,
        "latest_data": latest_data
    }), 200

@app.route("/health", methods=["GET"])
def health():
    """Health check del servidor"""
    return jsonify({
        "ok": True,
        "status": "Flask server is running",
        "timestamp": datetime.now().isoformat()
    }), 200

if __name__ == "__main__":
    print("\n" + "="*60)
    print("🏠 SERVIDOR DOMÓTICO FLASK")
    print("="*60)
    print("📡 Escuchando en http://10.18.76.14:5000")
    print("📊 POST  /telemetry - Recibir datos de telemetría")
    print("📋 GET   /status    - Ver último estado del sistema")
    print("💚 GET   /health    - Health check")
    print("="*60 + "\n")
    
    app.run(host="10.18.76.14", port=5000, debug=True)