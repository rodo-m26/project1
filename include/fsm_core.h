#ifndef FSM_CORE_H
#define FSM_CORE_H

#include <Arduino.h>

// 1. Definición de Estados usando enum class
enum class SystemState : uint8_t {
    IDLE = 0,
    RUNNING,
    FAULT,
    NUM_STATES // Centinela para dimensionar la matriz
};

// 2. Definición de Eventos usando enum class
enum class SystemEvent : uint8_t {
    NONE = 0,
    BTN_PRESS,
    TIMEOUT,
    NUM_EVENTS // Centinela para dimensionar la matriz
};

// Tipo puntero a función controladora (Action Handler)
typedef void (*StateHandler)(void);

// API pública de la FSM
void fsm_init();
void fsm_dispatch(SystemEvent event);
SystemState fsm_get_state();
uint32_t fsm_get_state_enter_time();

#endif // FSM_CORE_H