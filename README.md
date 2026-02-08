🏗️ Sistema de Control y Monitoreo de Esclusas IoT
Este proyecto es una solución integral para el control automatizado y monitoreo en tiempo real de un sistema de esclusas de 4 niveles. Utiliza una arquitectura robusta basada en contenedores para garantizar que el software funcione de manera idéntica en cualquier PC con Windows 10.

🚀 Estructura del Proyecto
El repositorio está organizado en módulos independientes para facilitar su mantenimiento y escalabilidad:

/backend: API REST construida con Flask (Python) que gestiona la lógica de negocio y la conexión con la base de datos.

/frontend: Panel de control interactivo desarrollado en React + Vite para visualizar niveles y enviar comandos.

/esp32-mqtt: Firmware desarrollado en PlatformIO para el microcontrolador ESP32-S3 que controla sensores y actuadores.

/database: Scripts SQL (init.sql) para la creación automática de las tablas de historial y estados.

/infra: Configuración de Docker para levantar el Broker MQTT y MySQL con un solo comando.

🛠️ Requisitos Previos
Para ejecutar este proyecto de forma local (sin depender de GitHub), asegúrate de tener instalados:

Docker Desktop (Recomendado para manejar base de datos y broker).

Python 3.10+ (Si se prefiere ejecución nativa en Windows).

Node.js (Para el desarrollo del frontend).

🚦 Guía de Instalación Rápida
1. Configurar Variables de Entorno
Crea un archivo .env en la carpeta backend/ basándote en el archivo .env.example. Define tus credenciales de base de datos y la IP de tu Broker MQTT.

2. Levantar la Infraestructura
Desde una terminal en la raíz del proyecto, ejecuta:

Bash
cd infra
docker-compose up -d
Esto iniciará automáticamente MySQL (importando tus datos históricos de init.sql) y el Broker Mosquitto.

3. Iniciar el Backend
Bash
cd backend
pip install -r requirements.txt
python backend_app.py
El servidor verificará la base de datos y comenzará a escuchar los datos provenientes del ESP32.

4. Lanzar el Panel de Control (Frontend)
Bash
cd frontend
npm install
npm run dev
Accede a http://localhost:5173 para monitorear los 4 niveles de las esclusas en tiempo real.

🔌 Conexión del Hardware (ESP32)
El firmware incluido en /esp32-mqtt está configurado para conectarse vía Wi-Fi y comunicarse mediante el protocolo MQTT.

Tópicos de lectura: esclusas/nivel/+

Tópicos de comando: esclusas/control/bomba y esclusas/control/valvula_a

📊 Base de Datos
El sistema registra automáticamente cada cambio de nivel y evento de los actuadores en las siguientes tablas:

estado_actual: Almacena el último estado de bombas y válvulas.

historico_niveles: Registra porcentajes de agua para gráficas históricas.

registro_eventos: Auditoría detallada de acciones del sistema.