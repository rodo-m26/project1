#ifndef MOTOR_HAL_H
#define MOTOR_HAL_H

#include <Arduino.h>

// Mapeo de pines IdeaBoard
#define MOTOR_PIN_IN1     12
#define MOTOR_PIN_IN2     14
#define ESTOP_PIN         33

// Configuración PWM (LEDC) - Fase 2
#define PWM_FREQ_HZ       1000
#define PWM_RESOLUTION    10       // 10 bits: valores de 0 a 1023
#define PWM_MAX_DUTY      1023
#define PWM_CHANNEL_IN1   0
#define PWM_CHANNEL_IN2   1

// Prototipos de funciones HAL
void motor_hal_init();
void motor_forward(uint16_t duty);
void motor_dynamic_brake();
void motor_coast();
void motor_emergency_stop();

#endif // MOTOR_HAL_H