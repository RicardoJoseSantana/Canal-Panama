// src/MqttClient.cpp
#include "mqttClient.h"
#include "esp_log.h"
#include <string.h>

static const char *TAG = "MQTT_CLIENT";

// Inicializamos el puntero estático
MqttClient* MqttClient::instance = nullptr;

MqttClient::MqttClient(const char* broker_ip) {
    // Construimos la URI completa del broker
    static char uri[100];
    sprintf(uri, "mqtt://%s", broker_ip);
    this->broker_uri = uri;
    instance = this; // Guardamos la instancia actual en el puntero estático
}

void MqttClient::on_data(MqttDataCallback callback) {
    this->data_callback = callback;
}

void MqttClient::start() {
    esp_mqtt_client_config_t mqtt_cfg = {};
    mqtt_cfg.broker.address.uri = this->broker_uri;

    this->client_handle = esp_mqtt_client_init(&mqtt_cfg);
    // Registramos la función estática como manejador de eventos
    esp_mqtt_client_register_event(this->client_handle, (esp_mqtt_event_id_t)ESP_EVENT_ANY_ID, MqttClient::event_handler_static, NULL);
    esp_mqtt_client_start(this->client_handle);
}

void MqttClient::publish(const char* topic, const char* data) {
    esp_mqtt_client_publish(this->client_handle, topic, data, 0, 1, 0);
}

void MqttClient::subscribe(const char* topic) {
    esp_mqtt_client_subscribe(this->client_handle, topic, 1);
}

// El manejador estático que es llamado por el sistema de eventos de ESP-IDF
void MqttClient::event_handler_static(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data) {
    // Si tenemos una instancia válida, llamamos a su manejador de eventos no estático
    if (instance != nullptr) {
        instance->event_handler(handler_args, base, event_id, event_data);
    }
}

// El manejador de eventos de la instancia, donde ocurre la lógica
void MqttClient::event_handler(void *handler_args, esp_event_base_t base, int32_t event_id, void *event_data) {
    ESP_LOGD(TAG, "Event dispatched from event loop base=%s, event_id=%ld", base, event_id);
    esp_mqtt_event_handle_t event = (esp_mqtt_event_handle_t)event_data;
    
    switch ((esp_mqtt_event_id_t)event_id) {
    case MQTT_EVENT_CONNECTED:
        ESP_LOGI(TAG, "MQTT_EVENT_CONNECTED");
        // Nos suscribimos a un tópico de control al conectar
        // subscribe("esp32/control/bomba");
        // subscribe("esclusa/control/comando");
        subscribe("esclusas/control/bomba");
        subscribe("esclusas/control/valvula_a");
        break;
    case MQTT_EVENT_DISCONNECTED:
        ESP_LOGI(TAG, "MQTT_EVENT_DISCONNECTED");
        break;
    case MQTT_EVENT_SUBSCRIBED:
        ESP_LOGI(TAG, "MQTT_EVENT_SUBSCRIBED, msg_id=%d", event->msg_id);
        break;
    case MQTT_EVENT_PUBLISHED:
        ESP_LOGI(TAG, "MQTT_EVENT_PUBLISHED, msg_id=%d", event->msg_id);
        break;
    case MQTT_EVENT_DATA:
        ESP_LOGI(TAG, "MQTT_EVENT_DATA");
        printf("TOPIC=%.*s\r\n", event->topic_len, event->topic);
        printf("DATA=%.*s\r\n", event->data_len, event->data);
        // Llamar al callback si está registrado
        if (this->data_callback != nullptr) {
            this->data_callback(event->topic, event->topic_len, event->data, event->data_len);
        }
        break;
    default:
        ESP_LOGI(TAG, "Other event id:%d", event->event_id);
        break;
    }
}