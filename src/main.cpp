#include <Arduino.h>
#include <xtensa/core-macros.h>
#include "motor_hal.h"
#include "fsm_core.h"

// Parámetros de tiempo y antirrebote
#define DEBOUNCE_CYCLES      4000000UL  // 25 ms aprox. en ciclos de CPU
#define RUN_TIMEOUT_MS       5000UL     // 5 segundos de giro automático antes de TIMEOUT

// Sincronización ISR <-> Loop mediante Spinlock
portMUX_TYPE btn_mux = portMUX_INITIALIZER_UNLOCKED;
volatile bool btn_isr_flag = false;
volatile uint32_t btn_press_counter = 0;
volatile uint32_t last_isr_cycles = 0;

// ============================================================================
// ISR (IRAM_ATTR + Cycle Debouncing con XTHAL_GET_CCOUNT)
// ============================================================================
void IRAM_ATTR on_button_isr() {
    uint32_t now_cycles = XTHAL_GET_CCOUNT();

    if ((uint32_t)(now_cycles - last_isr_cycles) >= DEBOUNCE_CYCLES) {
        portENTER_CRITICAL_ISR(&btn_mux);
        btn_isr_flag = true;
        btn_press_counter++;
        last_isr_cycles = now_cycles;
        portEXIT_CRITICAL_ISR(&btn_mux);
    }
}

// ============================================================================
// SETUP Y LOOP (100% No bloqueante)
// ============================================================================
void setup() {
    Serial.begin(115200);
    delay(200); // Breve estabilización inicial del puerto Serial

    motor_hal_init();
    fsm_init();

    attachInterrupt(digitalPinToInterrupt(ESTOP_PIN), on_button_isr, FALLING);
    Serial.println("[INFO] Presione el microinterruptor en IO33 para iniciar/detener/rearmar.");
}

void loop() {
    SystemEvent current_event = SystemEvent::NONE;
    uint32_t total_presses = 0;

    // 1. Lectura segura de la bandera volatile usando Spinlock
    portENTER_CRITICAL(&btn_mux);
    if (btn_isr_flag) {
        btn_isr_flag = false;
        current_event = SystemEvent::BTN_PRESS;
        total_presses = btn_press_counter;
    }
    portEXIT_CRITICAL(&btn_mux);

    // 2. Si no hubo pulsación, verificar evento TIMEOUT de forma no bloqueante (millis)
    if (current_event == SystemEvent::NONE && fsm_get_state() == SystemState::RUNNING) {
        if ((uint32_t)(millis() - fsm_get_state_enter_time()) >= RUN_TIMEOUT_MS) {
            current_event = SystemEvent::TIMEOUT;
        }
    }

    // 3. Despachar el evento a través de la matriz FSM
    if (current_event != SystemEvent::NONE) {
        if (current_event == SystemEvent::BTN_PRESS) {
            Serial.printf("[ISR] Pulsacion valida #%lu detectada.\n", total_presses);
        }
        fsm_dispatch(current_event);
    }
}