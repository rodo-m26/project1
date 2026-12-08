#include "motor_hal.h"

// motor config PWM
static void motor_config_pwm() {
    // Configurar temporizador y canales LEDC a 1000 Hz y 10 bits
    ledcSetup(PWM_CHANNEL_IN1, PWM_FREQ_HZ, PWM_RESOLUTION);
    ledcSetup(PWM_CHANNEL_IN2, PWM_FREQ_HZ, PWM_RESOLUTION);

    // Asociar canales PWM a los pines fisicos IO12 e IO14
    ledcAttachPin(MOTOR_PIN_IN1, PWM_CHANNEL_IN1);
    ledcAttachPin(MOTOR_PIN_IN2, PWM_CHANNEL_IN2);
}

// init motor
void motor_hal_init() {
    pinMode(ESTOP_PIN, INPUT_PULLUP);
    motor_config_pwm();
    motor_coast(); // Iniciar en estado seguro (motor detenido)
}

// Impulsar motor hacia adelante (duty: 0 a 1023)
void motor_forward(uint16_t duty) {
    if (duty > PWM_MAX_DUTY) {
        duty = PWM_MAX_DUTY;
    }
    ledcWrite(PWM_CHANNEL_IN1, duty);
    ledcWrite(PWM_CHANNEL_IN2, 0);
}

// Frenado dinamico (Dynamic Braking): ambos pines en HIGH (1023)
void motor_dynamic_brake() {
    ledcWrite(PWM_CHANNEL_IN1, PWM_MAX_DUTY);
    ledcWrite(PWM_CHANNEL_IN2, PWM_MAX_DUTY);
}

// Giro por inercia (Coast): ambos pines en LOW (0)
void motor_coast() {
    ledcWrite(PWM_CHANNEL_IN1, 0);
    ledcWrite(PWM_CHANNEL_IN2, 0);
}

// motor stop emergencia
void motor_emergency_stop() {
    // Aplicamos frenado dinamico inmediato para detener el eje
    motor_dynamic_brake();
}