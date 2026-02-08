# backend_app.py

import threading
import paho.mqtt.client as mqtt
import mysql.connector
from flask import Flask, jsonify, request
#from flask import Flask, jsonify, request, send_from_directory
from flask_cors import CORS 
from datetime import datetime
import os
from dotenv import load_dotenv

# Cargar variables de entorno
load_dotenv()

# topicos de interes
#MQTT_TOPIC_POTENTIOMETER = 'esp32/potenciometro/voltaje'
#MQTT_TOPIC_CONTROL = 'esclusa/control/comando'
MQTT_TOPIC_CONTROL_BOMBA = 'esclusas/control/bomba'
MQTT_TOPIC_CONTROL_VALVULA_A = 'esclusas/control/valvula_a'

# --- Variables Globales ---
current_system_status = "EN ESPERA"
pump_is_active = False #estado de la bomba
app = Flask(__name__)
CORS(app) # Habilitar CORS para que React (en otro puerto) pueda hacer peticiones

# --- Configuración desde .env ---
DB_HOST = os.getenv('DB_HOST')
DB_USER = os.getenv('DB_USER')
DB_PASS = os.getenv('DB_PASS')
DB_NAME = os.getenv('DB_NAME')
MQTT_BROKER = os.getenv('MQTT_BROKER')
print(DB_HOST, DB_USER, DB_NAME, MQTT_BROKER)

mqtt_client = mqtt.Client(mqtt.CallbackAPIVersion.VERSION2)
current_system_status_from_mqtt = 'IDLE' # Simulado por ahora

# --- Funciones de Base de Datos ---
def get_db_connection():
    return mysql.connector.connect(
        host=DB_HOST, user=DB_USER, password=DB_PASS, database=DB_NAME
    )

"""def save_potentiometer_reading(value):
    try:
        # El potenciómetro simula la cámara 1
        camera_id = 1
        # Convertimos el voltaje (0-3.3V) a un porcentaje (0-100)
        level_percentage = (float(value) / 3.3) * 100
        value_to_save = max(0, min(100, level_percentage)) # Asegurarse de que esté entre 0 y 100

        conn = get_db_connection()
        cursor = conn.cursor()
        # Asumimos que la tabla 'lecturas' tiene columnas: id, timestamp, topic, value, camera_id
        sql = "INSERT INTO lecturas (topic, value, camera_id) VALUES (%s, %s, %s)"
        cursor.execute(sql, (MQTT_TOPIC_POTENTIOMETER, value_to_save, camera_id))
        conn.commit()
        conn.close()
        print(f"Guardado en DB - Potenciómetro (Cámara 1): {value_to_save:.2f}%")
    except Exception as e:
        print(f"Error al guardar en DB: {e}")"""

def save_level_reading(topic, value):
    try:
        esclusa_id = int(topic.split('/')[-1])
        nivel = float(value)
        
        conn = get_db_connection()
        cursor = conn.cursor()
        # Guardar en la tabla de historial
        sql = "INSERT INTO historico_niveles (esclusa_id, nivel_porcentaje) VALUES (%s, %s)"
        cursor.execute(sql, (esclusa_id, nivel))
        
        # Actualizar la tabla de estado (solo para niveles, si la quieres)
        # sql_update = "INSERT INTO estado_actual (componente, estado) VALUES (%s, %s) ON DUPLICATE KEY UPDATE estado=VALUES(estado)"
        # cursor.execute(sql_update, (f"nivel_esclusa_{esclusa_id}", nivel))
        
        conn.commit()
        conn.close()
        print(f"Guardado Nivel - Esclusa {esclusa_id}: {nivel:.1f}%")
    except Exception as e:
        print(f"Error al guardar nivel: {e}")

def log_event(componente, accion):
    try:
        conn = get_db_connection()
        cursor = conn.cursor()
        # Insertar en la tabla de registro de eventos
        sql_log = "INSERT INTO registro_eventos (componente, accion) VALUES (%s, %s)"
        cursor.execute(sql_log, (componente, accion))
        
        # Actualizar la tabla de estado actual
        sql_update = "INSERT INTO estado_actual (componente, estado) VALUES (%s, %s) ON DUPLICATE KEY UPDATE estado=VALUES(estado)"
        cursor.execute(sql_update, (componente, accion))
        
        conn.commit()
        conn.close()
        print(f"Evento Registrado - Componente: {componente}, Acción: {accion}")
    except Exception as e:
        print(f"Error al registrar evento: {e}")

# --- Callbacks MQTT ---
def on_connect(client, userdata, flags, rc, properties=None):
    print(f"Conectado a MQTT con código {rc}")
    #client.subscribe(MQTT_TOPIC_POTENTIOMETER)
    client.subscribe("esclusas/nivel/+") # Suscribirse a todos los niveles
    client.subscribe("esclusas/estado/+") # Suscribirse a todos los estados reportados por el ESP32

def on_message(client, userdata, msg):
    topic_parts = msg.topic.split('/')
    payload = msg.payload.decode('utf-8')

    if topic_parts[1] == 'nivel':
        save_level_reading(msg.topic, payload)
    elif topic_parts[1] == 'estado':
        componente = topic_parts[2] # ej. 'bomba'
        accion = payload # ej. 'ON'
        log_event(componente, accion)

# --- Hilo MQTT ---
def start_mqtt_client():
    mqtt_client.on_connect = on_connect
    mqtt_client.on_message = on_message
    try:
        mqtt_client.connect(MQTT_BROKER, 1883, 60)
        mqtt_client.loop_forever()
    except Exception as e:
        print(f"Error al iniciar el cliente MQTT: {e}")

# --- RUTAS DE LA API FLASK ---

@app.route('/api/system_status')
def get_status():
    status_data = {}
    try:
        conn = get_db_connection()
        cursor = conn.cursor(dictionary=True)
        cursor.execute("SELECT * FROM estado_actual")
        results = cursor.fetchall()
        for row in results:
            status_data[row['componente']] = row['estado']
        conn.close()
    except Exception as e:
        print(f"Error DB Status: {e}")

    # Devolvemos datos que coinciden con la interfaz 'SystemStatus' de types.ts
    return jsonify({
        "state": status_data.get('sistema', 'IDLE'),
        "boatPosition": int(status_data.get('posicion_barco', 0)),
        "pumpActive": status_data.get('bomba', 'OFF') == 'ON',
        "valves": [
            status_data.get('valvula_a', 'CERRADA') == 'ABIERTA',
            status_data.get('valvula_b', 'CERRADA') == 'ABIERTA',
            status_data.get('valvula_c', 'CERRADA') == 'ABIERTA'
        ],
        "lastUpdated": datetime.now().isoformat()
    })

def get_level_status_text(level):
    if level >= 90: return 'critical'
    if level < 10: return 'draining'
    return 'normal'

@app.route('/api/levels')
def get_levels():
    # Devolvemos un ARRAY de objetos, como espera la interfaz 'LockLevel[]'
    # El frontend espera un ARRAY de objetos LockLevel, así que lo construiremos
    response_data = []
    
    try:
        conn = get_db_connection()
        cursor = conn.cursor(dictionary=True)

        for i in range(1, 5): # Iteramos de la esclusa 1 a la 4
            # Obtenemos la última lectura de nivel para la esclusa 'i'
            cursor.execute("SELECT nivel_porcentaje FROM historico_niveles WHERE esclusa_id = %s ORDER BY timestamp DESC LIMIT 1", (i,))
            result = cursor.fetchone()
            
            # Si hay un resultado en la DB, lo usamos; si no, el nivel es 0
            level = result['nivel_porcentaje'] if result else 0
            
            # Construimos el objeto con el formato que espera el frontend
            lock_object = {
                "id": i,
                "name": f"Esclusa {i}",
                "level": level,
                "status": get_level_status_text(level) # Obtenemos el texto del estado
            }
            response_data.append(lock_object) # Añadimos el objeto al array

        conn.close()
        
    except Exception as e:
        print(f"Error al leer niveles de DB: {e}")
        # Si hay un error, devolvemos un array vacío para que .map() no falle
        return jsonify([]) 
        
    # Devolvemos el array completo
    return jsonify(response_data)


@app.route('/api/history/levels')
def get_history():
    history_data = []
    try:
        conn = get_db_connection()
        cursor = conn.cursor(dictionary=True)
        
        # Obtenemos los últimos 200 registros (aprox. 100 por sensor) para tener suficientes datos
        sql = """
            SELECT timestamp, esclusa_id, nivel_porcentaje 
            FROM historico_niveles 
            ORDER BY timestamp DESC 
            LIMIT 200 
        """
        cursor.execute(sql)
        results = cursor.fetchall()
        conn.close()

        # Invertimos los resultados para que el tiempo vaya de más antiguo a más nuevo
        results.reverse()
        
        # --- LÓGICA DE PROCESAMIENTO PARA PIVOTAR LOS DATOS ---
        
        # Usamos un diccionario para agrupar los datos por timestamp
        processed_data = {}

        for row in results:
            # Formateamos el timestamp para que sea la clave de nuestro diccionario
            ts = row['timestamp'].strftime('%H:%M:%S')
            
            # Si es la primera vez que vemos este timestamp, creamos una nueva entrada
            if ts not in processed_data:
                processed_data[ts] = {'timestamp': ts}
            
            # Añadimos el valor de la esclusa correspondiente a esa entrada de tiempo
            esclusa_id = row['esclusa_id']
            processed_data[ts][f'lock{esclusa_id}'] = row['nivel_porcentaje']
            
        # Convertimos el diccionario de vuelta a una lista, que es lo que Recharts espera
        history_data = list(processed_data.values())

        # Para que el gráfico se vea bien, nos aseguramos de que cada punto tenga
        # valores para todas las esclusas, aunque sea el anterior.
        last_known_levels = {}
        for i in range(len(history_data)):
            for j in range(1, 5): # Para lock1 a lock4
                lock_key = f'lock{j}'
                if lock_key in history_data[i]:
                    last_known_levels[lock_key] = history_data[i][lock_key]
                elif lock_key in last_known_levels:
                    history_data[i][lock_key] = last_known_levels[lock_key]
        
    except Exception as e:
        print(f"Error DB History: {e}")
        
    return jsonify(history_data)

@app.route('/api/action', methods=['POST'])
def post_action():
    data = request.json
    command = data.get('command')
    
    topic_to_publish = None
    message_to_publish = "TOGGLE" # El mensaje que el ESP32 entiende

    # --- Mapear el comando del frontend al tópico MQTT correcto ---
    if command == 'TOGGLE_PUMP':
        topic_to_publish = MQTT_TOPIC_CONTROL_BOMBA
    elif command == 'TOGGLE_VALVE_1_2': # Este es el comando que envía tu HydraulicPanel.tsx
        topic_to_publish = MQTT_TOPIC_CONTROL_VALVULA_A
    
    if topic_to_publish:
        print(f"Comando '{command}' recibido. Publicando '{message_to_publish}' en el tópico '{topic_to_publish}'")
        mqtt_client.publish(topic_to_publish, message_to_publish)
        return jsonify({"success": True, "message": f"Comando {command} ejecutado"})
    else:
        print(f"Comando desconocido recibido: {command}")
        return jsonify({"success": False, "message": "Comando desconocido"}), 400

#para npm run build
"""
@app.route('/')
def serve_react_app():
    #Sirve el archivo index.html principal de React.
    return send_from_directory(app.static_folder, 'index.html')

@app.route('/<path:path>')
def serve_static_files(path):
    #Sirve cualquier otro archivo estático solicitado (CSS, JS, imágenes).
    return send_from_directory(app.static_folder, path)
"""


# --- INICIO DEL PROGRAMA ---
if __name__ == '__main__':
    print("Iniciando hilo MQTT...")
    mqtt_thread = threading.Thread(target=start_mqtt_client)
    mqtt_thread.daemon = True
    mqtt_thread.start()
    
    print("Iniciando servidor Flask en http://localhost:5000")
    app.run(host='0.0.0.0', port=5000)