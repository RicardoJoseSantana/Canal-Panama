# 1. Usar una imagen ligera de Python
FROM python:3.10-slim

# 2. Establecer el directorio de trabajo dentro del contenedor
WORKDIR /app

# 3. Copiar el archivo de dependencias e instalarlas
COPY requirements.txt .
RUN pip install --no-cache-dir -r requirements.txt

# 4. Copiar todo el código del backend al contenedor
COPY . .

# 5. Exponer el puerto donde corre Flask
EXPOSE 5000

# 6. Comando para iniciar la aplicación
CMD ["python", "backend_app.py"]