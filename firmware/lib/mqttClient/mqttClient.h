// src/MqttClient.h
#ifndef MQTT_CLIENT_H
#define MQTT_CLIENT_H

#include "mqtt_client.h"

// Definimos un tipo para nuestra función de callback
using MqttDataCallback = void (*)(const char* topic, int topic_len, const char* data, int data_len);

class MqttClient {
public:
    // Constructor: Recibe la IP del broker al ser creado.
    MqttClient(const char* broker_ip);

    // Inicia la conexión con el broker MQTT.
    void start();

    // Publica un mensaje en un tópico específico.
    void publish(const char* topic, const char* data);

    // Se suscribe a un tópico.
    void subscribe(const char* topic);

    // Permite que el main.cpp registre una función para ser llamada cuando lleguen datos.
    void on_data(MqttDataCallback callback);

private:
    // Manejador de eventos interno de la clase.
    void event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data);

    // Función estática "puente" que llama al manejador de la instancia.
    static void event_handler_static(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data);

    esp_mqtt_client_handle_t client_handle;
    const char* broker_uri;
    static MqttClient* instance; // Puntero estático a la instancia actual

    MqttDataCallback data_callback = nullptr; // Puntero para guardar la función de callback
};

#endif // MQTT_CLIENT_H