#include "fsm_core.h"
#include "motor_hal.h"

// Variables internas de estado de la FSM
static SystemState current_state = SystemState::IDLE;
static uint32_t state_enter_ms = 0;

// Velocidad de prueba del motor (10 bits: 0 - 1023)
static constexpr uint16_t MOTOR_RUN_DUTY = 700;

// Función auxiliar interna para cambiar de estado y registrar timestamp
static void transition_to(SystemState next_state, const char* msg) {
    current_state = next_state;
    state_enter_ms = millis();
    Serial.println(msg);
}

// ============================================================================
// ACCIONES HANDLERS
// ============================================================================

// Handler nulo (combinaciones Estado-Evento que no producen transición)
static void handler_ignore() {
    // No se realiza ninguna acción
}

// fsm start: IDLE + BTN_PRESS -> RUNNING
static void handler_start_motor() {
    motor_forward(MOTOR_RUN_DUTY);
    transition_to(SystemState::RUNNING, "[FSM] IDLE -> RUNNING: Motor encendido hacia adelante.");
}

// fsm stop normal: RUNNING + TIMEOUT -> IDLE
static void handler_timeout_stop() {
    motor_coast();
    transition_to(SystemState::IDLE, "[FSM] RUNNING -> IDLE: Tiempo completado (Coast).");
}

// fsm fallos: RUNNING + BTN_PRESS -> FAULT (Paro de emergencia)
static void handler_emergency_fault() {
    motor_emergency_stop();
    transition_to(SystemState::FAULT, "[FSM] RUNNING -> FAULT: ¡PARO DE EMERGENCIA! Frenado dinamico.");
}

// fsm reset: FAULT + BTN_PRESS -> IDLE
static void handler_reset_fault() {
    motor_coast();
    transition_to(SystemState::IDLE, "[FSM] FAULT -> IDLE: Sistema rearmado y listo.");
}

// ============================================================================
// MATRIZ DE TRANSICIONES (Arreglo bidimensional constexpr de punteros a función)
// ============================================================================
static constexpr size_t N_STATES = static_cast<size_t>(SystemState::NUM_STATES);
static constexpr size_t N_EVENTS = static_cast<size_t>(SystemEvent::NUM_EVENTS);

static constexpr StateHandler fsm_table[N_STATES][N_EVENTS] = {
    // Eventos:          NONE             BTN_PRESS                 TIMEOUT
    /* IDLE    */ { handler_ignore,  handler_start_motor,      handler_ignore       },
    /* RUNNING */ { handler_ignore,  handler_emergency_fault,  handler_timeout_stop },
    /* FAULT   */ { handler_ignore,  handler_reset_fault,      handler_ignore       }
};

// ============================================================================
// FUNCIONES PÚBLICAS DE CONTROL
// ============================================================================

void fsm_init() {
    motor_coast();
    transition_to(SystemState::IDLE, "[FSM] Sistema iniciado en estado IDLE.");
}

void fsm_dispatch(SystemEvent event) {
    if (event == SystemEvent::NONE || event >= SystemEvent::NUM_EVENTS) {
        return;
    }

    size_t s_idx = static_cast<size_t>(current_state);
    size_t e_idx = static_cast<size_t>(event);

    // Despacho O(1) mediante puntero a función en la matriz constexpr
    StateHandler handler = fsm_table[s_idx][e_idx];
    if (handler != nullptr) {
        handler();
    }
}

SystemState fsm_get_state() {
    return current_state;
}

uint32_t fsm_get_state_enter_time() {
    return state_enter_ms;
}