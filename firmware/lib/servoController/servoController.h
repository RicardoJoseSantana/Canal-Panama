// src/ServoController.h
#ifndef SERVO_CONTROLLER_H
#define SERVO_CONTROLLER_H

#include "driver/ledc.h"
#include "freertos/FreeRTOS.h"
#include "freertos/task.h"

class ServoController {
public:
    // Constructor: Recibe el pin GPIO y el canal LEDC a utilizar
    ServoController(gpio_num_t pin, ledc_channel_t channel);

    // Inicializa el hardware PWM
    void init();

    // Mueve el servo a un ángulo específico (0 a 180)
    void set_angle(int angle);

    // Ejecuta la secuencia de prueba (0° -> 90° -> 180°)
    void run_test_sequence();

private:
    gpio_num_t _pin;
    ledc_channel_t _channel;

    // Constantes de configuración del servo (para un MG90S o SG90 típico)
    const int _min_pulse_us = 500;  // Pulso en microsegundos para 0 grados
    const int _max_pulse_us = 2500; // Pulso en microsegundos para 180 grados
    const int _period_us = 20000;   // Periodo para 50Hz (20ms = 20,000us)
    const int _resolution = 14;     // Resolución de 14 bits (0 a 16383)
};

#endif // SERVO_CONTROLLER_H