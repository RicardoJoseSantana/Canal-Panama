// src/main.cpp

#include <stdio.h>
#include <string.h>
#include <string>
#include <math.h>
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"
#include "esp_system.h"
#include "esp_wifi.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"
#include "lwip/err.h"
#include "lwip/sys.h"
#include "driver/gpio.h"

#include "MqttClient.h" // Incluimos nuestro módulo MQTT
#include "ultrasonic.h" // modulo de HCSR04
#include "servoController.h" // módulo de control de servos MG90S

// --- CONFIGURACIÓN DE RED Y PINES ---
#define WIFI_SSID      "DESKTOP-7NS6HNU 0481"
#define WIFI_PASS      "25>f31Q7"
#define MQTT_BROKER_IP "192.168.137.1"

#define LED_BOMBA_PIN       GPIO_NUM_7
//#define LED_VALVULA_A_PIN   GPIO_NUM_10

// --- NUEVA CONFIGURACIÓN DEL SERVO ---
#define SERVO_VALVULA_A_PIN GPIO_NUM_4
#define SERVO_CHANNEL       LEDC_CHANNEL_0

// Configuración de Ultrasonido
#define NUM_SENSORS 2
#define TRIGGER_PIN_COMMON  GPIO_NUM_2

#define ECHO_PIN_SENSOR_1   GPIO_NUM_1
#define ECHO_PIN_SENSOR_2   GPIO_NUM_21

static const char *TAG = "MAIN_APP";

// Creamos una instancia global de nuestro cliente MQTT
MqttClient mqtt_client(MQTT_BROKER_IP);

// --- CREAR EL OBJETO SERVO ---
ServoController servo_valvula_a(SERVO_VALVULA_A_PIN, SERVO_CHANNEL);

// --- Variables y objetos para los sensores ---
UltrasonicSensor* sensors[NUM_SENSORS];
float base_distance_cm[NUM_SENSORS] = {0.0f}; // Para guardar la distancia al fondo
const float MIN_DISTANCE_CM = 2.0f; // Distancia cuando el tanque está 100% lleno

// --- Lógica de Control ---
static bool bomba_activa = false;
static bool valvula_a_abierta = false;

// --- La función que se ejecutará cuando llegue un mensaje MQTT ---
void handle_mqtt_data(const char* topic, int topic_len, const char* data, int data_len) {
    // Convertir el payload a un string para compararlo
    std::string topic_str(topic, topic_len);
    std::string payload_str(data, data_len);

    if (topic_str == "esclusas/control/bomba" && payload_str == "TOGGLE") {
        bomba_activa = !bomba_activa;
        gpio_set_level(LED_BOMBA_PIN, bomba_activa ? 0 : 1); // Activo en bajo
        mqtt_client.publish("esclusas/estado/bomba", bomba_activa ? "ON" : "OFF");
        ESP_LOGI(TAG, "Bomba ahora está %s", bomba_activa ? "ON" : "OFF");
    }
    else if (topic_str == "esclusas/control/valvula_a" && payload_str == "TOGGLE") {
        valvula_a_abierta = !valvula_a_abierta;
        //gpio_set_level(LED_VALVULA_A_PIN, valvula_a_abierta ? 0 : 1);
        if (valvula_a_abierta) {
            servo_valvula_a.set_angle(90); // Mover a 90 grados si está abierta
        } else {
            servo_valvula_a.set_angle(0);  // Mover a 0 grados si está cerrada
        }
        mqtt_client.publish("esclusas/estado/valvula_a", valvula_a_abierta ? "ABIERTA" : "CERRADA");
        ESP_LOGI(TAG, "Válvula A ahora está %s", valvula_a_abierta ? "ABIERTA" : "CERRADA");
    }
}

// --- TAREA PARA PUBLICAR NIVELES (MODIFICADA) ---
static void publish_levels_task(void *pvParameters) {
    while(1) {
        for (int i = 0; i < NUM_SENSORS; i++) {
            // Medir la distancia actual al agua
            float current_distance = sensors[i]->measure_distance();

            if (current_distance > 0 && base_distance_cm[i] > 0) {
                // Calcular la altura del agua
                float water_height = base_distance_cm[i] - current_distance;
                // Calcular el rango total de altura de agua posible
                float total_water_range = base_distance_cm[i] - MIN_DISTANCE_CM;

                // Calcular el nivel en porcentaje
                float level_percentage = 0.0f;
                if (total_water_range > 0) {
                    level_percentage = (water_height / total_water_range) * 100.0f;
                }
                
                // Asegurarse de que el porcentaje esté entre 0 y 100
                level_percentage = fmax(0.0f, fmin(100.0f, level_percentage));

                // Publicar en MQTT
                char topic[30];
                char data[10];
                sprintf(topic, "esclusas/nivel/%d", i + 1);
                sprintf(data, "%.1f", level_percentage);
                mqtt_client.publish(topic, data);

                //ESP_LOGI(TAG, "Sensor %d: Distancia=% .1fcm, Nivel=%.1f%%", i + 1, current_distance, level_percentage);
            } else {
                //ESP_LOGW(TAG, "Sensor %d: Lectura inválida o no calibrado.", i + 1);
            }
        }
        
        vTaskDelay(pdMS_TO_TICKS(2000));
    }
}

// --- Conexión Wi-Fi (sin cambios, llama a nuestro módulo) ---
static void wifi_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data) {
    if (event_id == WIFI_EVENT_STA_START) { esp_wifi_connect(); }
    else if (event_id == WIFI_EVENT_STA_DISCONNECTED) { esp_wifi_connect(); }
}

static void ip_event_handler(void* arg, esp_event_base_t event_base, int32_t event_id, void* event_data) {
    if (event_id == IP_EVENT_STA_GOT_IP) {
        ip_event_got_ip_t* event = (ip_event_got_ip_t*) event_data;
        ESP_LOGI(TAG, "Obtenida IP:" IPSTR, IP2STR(&event->ip_info.ip));
        mqtt_client.start();
    }
}

void wifi_init_sta(void) {
    ESP_ERROR_CHECK(esp_netif_init());
    ESP_ERROR_CHECK(esp_event_loop_create_default());
    esp_netif_create_default_wifi_sta();
    wifi_init_config_t cfg = WIFI_INIT_CONFIG_DEFAULT();
    ESP_ERROR_CHECK(esp_wifi_init(&cfg));
    esp_event_handler_instance_t instance_any_id, instance_got_ip;
    ESP_ERROR_CHECK(esp_event_handler_instance_register(WIFI_EVENT, ESP_EVENT_ANY_ID, &wifi_event_handler, NULL, &instance_any_id));
    ESP_ERROR_CHECK(esp_event_handler_instance_register(IP_EVENT, IP_EVENT_STA_GOT_IP, &ip_event_handler, NULL, &instance_got_ip));
    wifi_config_t wifi_config = {};
    strcpy((char *)wifi_config.sta.ssid, WIFI_SSID);
    strcpy((char *)wifi_config.sta.password, WIFI_PASS);
    ESP_ERROR_CHECK(esp_wifi_set_mode(WIFI_MODE_STA));
    ESP_ERROR_CHECK(esp_wifi_set_config(WIFI_IF_STA, &wifi_config));
    ESP_ERROR_CHECK(esp_wifi_start());
}

extern "C" void app_main(void) {
    ESP_LOGI(TAG, "[APP] Startup..");
    esp_err_t ret = nvs_flash_init();
    if (ret == ESP_ERR_NVS_NO_FREE_PAGES || ret == ESP_ERR_NVS_NEW_VERSION_FOUND) {
      ESP_ERROR_CHECK(nvs_flash_erase());
      ret = nvs_flash_init();
    }
    ESP_ERROR_CHECK(ret);

    // --- Configuración del pin del LED ---
    gpio_reset_pin(LED_BOMBA_PIN);
    gpio_set_direction(LED_BOMBA_PIN, GPIO_MODE_OUTPUT);
    gpio_set_level(LED_BOMBA_PIN, 1); // Apagado al inicio

    //gpio_reset_pin(LED_VALVULA_A_PIN);
    //gpio_set_direction(LED_VALVULA_A_PIN, GPIO_MODE_OUTPUT);
    //gpio_set_level(LED_VALVULA_A_PIN, 1);

    // --- INICIALIZAR EL SERVO ---
    servo_valvula_a.init();
    servo_valvula_a.set_angle(0); // Asegurarse de que empieza en la posición cerrada

    // --- NUEVO: Inicialización de Sensores Ultrasónicos ---
    ESP_LOGI(TAG, "Inicializando %d sensores ultrasónicos...", NUM_SENSORS);
    gpio_num_t echo_pins[NUM_SENSORS] = { ECHO_PIN_SENSOR_1, ECHO_PIN_SENSOR_2 };
    for (int i = 0; i < NUM_SENSORS; i++) {
        sensors[i] = new UltrasonicSensor(TRIGGER_PIN_COMMON, echo_pins[i]);
    }
    
    // --- NUEVO: Proceso de Calibración ---
    ESP_LOGI(TAG, "--- INICIANDO CALIBRACIÓN ---");
    ESP_LOGI(TAG, "Asegúrate de que los tanques estén VACÍOS.");
    ESP_LOGI(TAG, "Calibrando en 5 segundos...");
    vTaskDelay(pdMS_TO_TICKS(5000));

    for (int i = 0; i < NUM_SENSORS; i++) {
        base_distance_cm[i] = sensors[i]->measure_distance();
        if (base_distance_cm[i] > 0) {
            ESP_LOGI(TAG, "Sensor %d calibrado. Distancia base (vacío): %.2f cm", i + 1, base_distance_cm[i]);
        } else {
            ESP_LOGE(TAG, "¡Fallo al calibrar sensor %d! Revisa las conexiones.", i + 1);
        }
    }
    ESP_LOGI(TAG, "--- CALIBRACIÓN COMPLETADA ---");

     // --- Registrar nuestra función de callback en el cliente MQTT ---
    mqtt_client.on_data(handle_mqtt_data);

    // Iniciar conexión Wi-Fi (que luego iniciará MQTT)
    wifi_init_sta();

    // Crear la tarea que publicará mensajes
    xTaskCreate(&publish_levels_task, "publish_levels_task", 4096, NULL, 5, NULL);
}