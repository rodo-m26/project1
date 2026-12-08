# Proyecto 1: Firmware Controlador Banda Transportadora

Estudiante: Rodolfo Martén
Materia: IEL-921 Programación 2
Firmware de control determinista desarrollado en **PlatformIO** bajo el framework **Arduino** para la placa **IdeaBoard (ESP32)**, estructurado mediante una Capa de Abstracción de Hardware (**HAL**), interrupciones deterministas por ciclos de CPU (**ISR** con `XTHAL_GET_CCOUNT()` y *spinlocks*) y una Máquina de Estados Finitos (**FSM**) orientada a eventos de complejidad $O(1)$.

---

## 📄 Documentación y Resolución del Cuestionario

La resolución completa del cuestionario del marco teórico se encuentra disponible directamente en este repositorio en formato PDF:

👉 **[Abrir resolución del cuestionario del marco teórico (`docs/cuestionario_marco_teorico.pdf`)](docs/cuestionario_marco_teorico.pdf)**

> **⚠️ Nota importante de lectura en GitHub:** El cuestionario ha sido respondido en su totalidad (11 páginas). Debido a que el visor web de PDF de GitHub carga las páginas de forma progresiva, es necesario desplazarse hacia abajo y hacer clic en el botón **"More pages"** varias veces para visualizar y leer el documento completo.

---

## 📁 Estructura del Proyecto

* `include/motor_hal.h` & `src/motor_hal.cpp`: Capa de Abstracción de Hardware (PWM `ledc` a 1000 Hz y 10 bits en `IO12` e `IO14`, marcha adelante, frenado dinámico e inercia).
* `include/fsm_core.h` & `src/fsm_core.cpp`: Máquina de Estados Finitos (`IDLE`, `RUNNING`, `FAULT`) implementada con `enum class` y matriz bidimensional `constexpr` $O(1)$.
* `src/main.cpp`: Rutina de interrupción (`IRAM_ATTR`) en `IO33` (paro de emergencia/control), depuración por ciclos (`XTHAL_GET_CCOUNT()`), exclusión mutua (`portMUX_TYPE`) y bucle no bloqueante.
* `docs/cuestionario_marco_teorico.pdf`: Resolución completa del cuestionario del marco teórico.
