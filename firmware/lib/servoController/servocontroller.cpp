// src/ServoController.cpp
#include "servoController.h"
#include "esp_log.h"

static const char *TAG = "SERVO_CTRL";

ServoController::ServoController(gpio_num_t pin, ledc_channel_t channel) {
    _pin = pin;
    _channel = channel;
}

void ServoController::init() {
    // 1. Configurar el Temporizador LEDC (Frecuencia de 50Hz para servos)
    ledc_timer_config_t timer_conf = {};
    timer_conf.speed_mode       = LEDC_LOW_SPEED_MODE;
    timer_conf.timer_num        = LEDC_TIMER_0;
    timer_conf.duty_resolution  = LEDC_TIMER_14_BIT; // Resolución de 14 bits
    timer_conf.freq_hz          = 50;                // 50 Hz
    timer_conf.clk_cfg          = LEDC_AUTO_CLK;
    ledc_timer_config(&timer_conf);

    // 2. Configurar el Canal LEDC asociado al pin del servo
    ledc_channel_config_t channel_conf = {};
    channel_conf.gpio_num       = _pin;
    channel_conf.speed_mode     = LEDC_LOW_SPEED_MODE;
    channel_conf.channel        = _channel;
    channel_conf.timer_sel      = LEDC_TIMER_0;
    channel_conf.duty           = 0;                 // Inicia en 0
    channel_conf.hpoint         = 0;
    ledc_channel_config(&channel_conf);

    ESP_LOGI(TAG, "Servo inicializado en GPIO %d", _pin);
}

void ServoController::set_angle(int angle) {
    // Limitar el ángulo entre 0 y 180 para evitar dañar el servo
    if (angle < 0) angle = 0;
    if (angle > 180) angle = 180;

    // Calcular la duración del pulso en microsegundos
    int pulse_us = _min_pulse_us + ((_max_pulse_us - _min_pulse_us) * angle) / 180;

    // Convertir la duración del pulso a "ticks" del ciclo de trabajo (Duty Cycle)
    // Fórmula: (pulse_us * 2^resolución) / periodo_us
    uint32_t duty = (pulse_us * (1 << _resolution)) / _period_us;

    // Aplicar el nuevo ciclo de trabajo
    ledc_set_duty(LEDC_LOW_SPEED_MODE, _channel, duty);
    ledc_update_duty(LEDC_LOW_SPEED_MODE, _channel);

    ESP_LOGI(TAG, "Moviendo a %d grados (Duty: %lu)", angle, duty);
}

void ServoController::run_test_sequence() {
    ESP_LOGI(TAG, "--- Iniciando Secuencia de Prueba del Servo ---");
    
    // Bucle infinito para la prueba
    while (1) {
        // Mover a 0 grados
        set_angle(0);
        vTaskDelay(pdMS_TO_TICKS(5000)); // Esperar 5 segundos

        // Mover a 90 grados
        set_angle(90);
        vTaskDelay(pdMS_TO_TICKS(5000)); // Esperar 5 segundos

        // Mover a 180 grados
        set_angle(180);
        vTaskDelay(pdMS_TO_TICKS(5000)); // Esperar 5 segundos
    }
}