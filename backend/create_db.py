# Dentro de backend_app.py

import mysql.connector
DB_NAME = 'esp32_data_db'

def init_db():
    """
    Se conecta a MySQL y se asegura de que todas las tablas necesarias existan.
    """
    try:
        # Nos conectamos sin especificar una base de datos al principio para poder crearla
        conn = mysql.connector.connect(
            host='host',
            user='user',
            password='password'
        )
        cursor = conn.cursor()

        # Crear la base de datos si no existe
        cursor.execute(f"CREATE DATABASE IF NOT EXISTS {DB_NAME}")
        cursor.execute(f"USE {DB_NAME}") # Seleccionar la base de datos

        # Crear la tabla de historial de niveles
        cursor.execute('''
            CREATE TABLE IF NOT EXISTS historico_niveles (
                id INT AUTO_INCREMENT PRIMARY KEY,
                timestamp TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
                esclusa_id INT NOT NULL,
                nivel_porcentaje DOUBLE NOT NULL
            )
        ''')

        # Crear la tabla de estado actual
        cursor.execute('''
            CREATE TABLE IF NOT EXISTS estado_actual (
                componente VARCHAR(50) PRIMARY KEY,
                estado VARCHAR(50) NOT NULL,
                ultimo_cambio TIMESTAMP DEFAULT CURRENT_TIMESTAMP ON UPDATE CURRENT_TIMESTAMP
            )
        ''')

        # Crear la tabla de registro de eventos
        cursor.execute('''
            CREATE TABLE IF NOT EXISTS registro_eventos (
                id INT AUTO_INCREMENT PRIMARY KEY,
                timestamp TIMESTAMP DEFAULT CURRENT_TIMESTAMP,
                componente VARCHAR(50) NOT NULL,
                accion VARCHAR(255) NOT NULL
            )
        ''')

        conn.commit()
        conn.close()
        print("Base de datos y tablas verificadas/creadas exitosamente.")
        return True
    except mysql.connector.Error as e:
        print(f"Error al inicializar la base de datos MySQL: {e}")
        return False

# --- Programa Principal ---
if __name__ == "__main__":
    # La primera línea ahora es llamar a la función de inicialización
    if init_db():
        # Si la DB está lista, iniciar el resto del sistema
        print("Creacion de la base de datos completada. Iniciando el sistema...")
        # ... (el resto de tu código de inicio)