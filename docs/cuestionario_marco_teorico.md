Proyecto 1: Firmware Controlador Banda Transportadora
Investigación – Análisis y Comprensión
Concurrencia en FreeRTOS: Mutex, Spinlocks y Deadlocks
Contexto de Tarea vs. Excepción:
¿Cuál es la diferencia fundamental entre el Contexto de una Tarea de FreeRTOS y el Contexto de una Excepción (ISR)?
La diferencia fundamental radica en que el Contexto de Tarea es gestionado por el planificador (scheduler) y posee su propio bloque de control y pila (stack), mientras que el Contexto de Excepción (ISR) es asíncrono, impulsado por hardware y carece de un contexto de tarea bloqueable.
¿Por qué invocar una función bloqueante del sistema operativo (como vTaskDelay) dentro de una ISR desencadena un pánico fatal en el núcleo?
	Contexto de Tarea: Cada tarea tiene su propio Task Control Block (TCB) y su propio stack. Puede entrar en estado Blocked, Suspended o Ready, permitiendo que el scheduler guarde sus registros y ceda la CPU a otra tarea.
	Contexto de Excepción (ISR): Ocurre por una interrupción de hardware de alta prioridad. No pertenece a ninguna tarea, utiliza la pila principal del sistema (Main Stack) y no es administrado por el planificador de FreeRTOS.
	Por qué falla vTaskDelay en una ISR: Las funciones bloqueantes intentan mover la "tarea actual" de la lista de Running a la lista de Blocked y forzar un cambio de contexto. Como una ISR no tiene un TCB asociado ni puede suspenderse a sí misma esperando un tick del sistema, el scheduler intenta manipular estructuras de control de tarea inválidas o detener el flujo de interrupciones, provocando una aserción fallida (configASSERT) y un pánico fatal del núcleo (Kernel Panic).


Spinlocks vs. Mutexes
¿Cuál es la diferencia arquitectónica entre un Mutex de tarea de FreeRTOS (SemaphoreHandle_t) y un Spinlock SMP de hardware (portMUX_TYPE)?
Diferencia arquitectónica
	Mutex (SemaphoreHandle_t): Es una estructura de datos a nivel de software del kernel de FreeRTOS. Cuando está ocupado, interactúa con el planificador para cambiar el estado de la tarea solicitante a Blocked, liberando el núcleo para que ejecute otras tareas.
	Spinlock SMP (portMUX_TYPE): Es un mecanismo de sincronización a nivel de hardware/arquitectura (basado en instrucciones atómicas como S32C1I o LDREX/STREX y el enmascaramiento de interrupciones locales). Mantiene el núcleo en un bucle de espera activa (busy-wait) sin invocar al planificador.

¿Por qué se debe usar obligatoriamente un Spinlock en lugar en un Mutex para proteger variables compartidas entre el loop() y una interrupción?
En arquitecturas multinúcleo (como ESP32), la tarea loop() puede ejecutarse en el Núcleo 1 mientras la interrupción se dispara en el Núcleo 0 (o en el mismo núcleo).
	No bloqueo en ISR: Una ISR no puede usar un Mutex porque no puede pasar a estado Blocked.
	Exclusión física real: Al usar un Spinlock (taskENTER_CRITICAL), se deshabilitan las interrupciones en el núcleo local y se bloquea atómicamente el acceso al otro núcleo físico. Esto garantiza que ni una interrupción local ni el otro núcleo modifiquen la variable simultáneamente.


Inversión de Prioridad
Defina el concepto de Inversión de Prioridad en Sistemas Operativos de Tiempo Real.
	Inversión de Prioridad: Ocurre cuando una tarea de alta prioridad (H) queda bloqueada esperando un Mutex que retiene una tarea de baja prioridad (L), pero una tarea de prioridad media (M) —que no necesita el Mutex— interrumpe constantemente a L. Como resultado, M se ejecuta antes que H, invirtiendo la jerarquía de prioridades del sistema.

¿Cómo previene la “Herencia de Prioridad” (Primority Inheritance) de un Mutex que el sistema se bloquee si una tarea de baja prioridad retiene un recurso que necesita una tarea de alta prioridad?
	Mecanismo de Herencia de Prioridad: Cuando la tarea H intenta tomar el Mutex retenido por L, FreeRTOS eleva temporalmente la prioridad de L al mismo nivel que H. Esto impide que la tarea de prioridad media M desaloje a L. Así, L termina su sección crítica rápidamente, libera el Mutex, recupera su prioridad original y permite que H tome el recurso de inmediato.


Condiciones de Deadlock
Enumere las cuatro condiciones de Coffman para que exista un Abrazo Mortal (Deadlock).
Las cuatro condiciones de Coffman
Para que exista un Deadlock deben cumplirse simultáneamente:
	Exclusión Mutua: Al menos un recurso debe estar en modo no compartible (solo una entidad lo usa a la vez).
	Retención y Espera (Hold and Wait): Una entidad retiene al menos un recurso mientras espera adquirir otros recursos adicionales.
	No Apropiación (No Preemption): Los recursos no pueden ser arrebatados por la fuerza; solo quien los posee puede liberarlos voluntariamente.
	Espera Circular: Existe una cadena cerrada de entidades donde cada una espera un recurso retenido por la siguiente.

Describa la secuencia exacta de eventos que causaría un Deadlock si el bucle principal retiene un Mutex y una ISR intenta adquirir ese mismo Mutex.
Secuencia exacta del Deadlock (loop() vs. ISR en el mismo núcleo)
(Nota: Aunque FreeRTOS prohíbe usar xSemaphoreTake en una ISR, si se forzara esta lógica en un solo núcleo, la secuencia sería la siguiente):
	Adquisición: La tarea loop() entra en su sección crítica y adquiere el Mutex_A.
	Interrupción: Antes de que loop() libere el Mutex_A, ocurre una interrupción de hardware en ese mismo núcleo.
	Apropiación de CPU: El hardware pausa abruptamente la ejecución de loop() y salta a ejecutar la ISR (la ISR tiene mayor prioridad de hardware que cualquier tarea).
	Intento de toma y bloqueo: La ISR intenta adquirir el Mutex_A con tiempo de espera infinito. Como loop() aún lo retiene, la ISR entra en un bucle esperando a que se libere.
	Abrazo Mortal: La ISR no puede avanzar ni terminar hasta que loop() libere el Mutex_A, pero loop() jamás volverá a recibir tiempo de CPU para liberarlo porque la ISR monopoliza el procesador al no haber finalizado su ejecución.

Arquitectura de Memoria y Restricciones del Silicio
Caché de Flash e IRAM_ATTR
El ESP32 ejecuta código desde una memoria Flash SPI externa a través de un controlador de caché. ¿Qué le ocurre a esta caché cuando el sistema escribe datos en la memoria no volátil (NVS) o realiza una actualización OTA?
	Qué ocurre durante NVS / OTA: La memoria Flash SPI externa del ESP32 no permite lecturas y escrituras simultáneas sobre el mismo bus físico. Cuando el controlador SPI escribe o borra sectores de la Flash (operaciones de NVS u OTA), ESP-IDF desactiva la caché de instrucciones y datos (Instruction/Data Cache) y suspende temporalmente las tareas en ambos núcleos que ejecutan código desde Flash.
¿Por qué omitir la macro IRAM_ATTR en la ISR causa un colapso del sistema (Guru Meditation Error) durante estas operaciones?
	Por qué falla una ISR sin IRAM_ATTR: Por defecto, el enlazador (linker) coloca todas las funciones en la memoria Flash. Al ocurrir una interrupción de hardware de alta prioridad (como una interrupción de GPIO o Timer que no fue deshabilitada durante la escritura en Flash), la CPU salta inmediatamente a la dirección de la ISR.
	Si la ISR no tiene IRAM_ATTR, su dirección apunta a la Flash, pero la caché está apagada.
	El controlador de memoria detecta un fallo de caché (Cache Miss) con la caché deshabilitada y dispara una excepción fatal de hardware (Cache disabled but cached memory region accessed), generando un Guru Meditation Error.
	Usar IRAM_ATTR obliga al compilador a ubicar la ISR en la IRAM (Instruction RAM interna), permitiendo que se ejecute directamente sin tocar el bus SPI ni la caché.


Lecturas Fragmentadas (Torn Reads)
El ESP32 posee un bus de datos de 32 bits. Si una ISR actualiza un contador de 64 bits (uint64_t), ¿por qué su lectura en el bucle principal requiere dos instrucciones máquina de 32 bits separadas?
	Por qué requiere dos instrucciones: El núcleo Xtensa LX6/LX7 del ESP32 tiene una arquitectura de 32 bits, lo que significa que sus registros internos (a0–a15) y su bus de datos solo pueden transferir palabras de 32 bits (4 bytes) por ciclo de lectura. Una variable uint64_t ocupa 8 bytes (dos palabras: parte baja LSB y parte alta MSB), por lo que el compilador genera dos instrucciones de carga independientes (ej. dos L32I).

Explique cómo una interrupción que se dispare exactamente entre estas dos instrucciones provoca una corrupta (Torn Read).
	Secuencia de corrupción (Torn Read): Supongamos que el contador vale 0x00000000_FFFFFFFF y la ISR lo incrementará a 0x00000001_00000000:
	Instrucción 1 (loop()): La CPU lee los 32 bits inferiores (LSB) desde la RAM y guarda 0xFFFFFFFF en un registro.
	Interrupción (ISR): Exactamente en ese instante se dispara la ISR. La ISR incrementa el contador de 64 bits en RAM a 0x00000001_00000000 (hay acarreo hacia la parte alta).
	Instrucción 2 (loop()): La CPU retoma el bucle principal y ejecuta la segunda lectura para los 32 bits superiores (MSB), leyendo el nuevo valor 0x00000001.
	Resultado corrupto: El loop() ensambla el valor 0x00000001_FFFFFFFF (un salto falso de más de 4 mil millones de unidades que jamás existió).

La palabra clave volatile
Explique la optimización de Asignación de Registros (Register Allocation) del compilador bajo el nivel -O2.
	Asignación de Registros (Register Allocation) en -O2: Con niveles altos de optimización (-O2), el compilador analiza el flujo de control de una función para minimizar los accesos a la memoria RAM (que son más lentos que los registros internos de la CPU). Si el compilador observa que dentro de loop() ninguna línea de código modifica una variable global (ej. bool flag), aplica una optimización llamada Loop-Invariant Code Motion (LICM).

Si una bandera no se declara como volatile, ¿por qué el loop() podría evaluar un registro obsoleto de la CPU (como el registro a2) ignorando permanentemente los cambios físicos en la RAM realizados por la ISR?
	Por qué loop() ignora la RAM:
	Antes de entrar al ciclo repetitivo, el compilador genera una única instrucción L8UI / L32I para cargar el valor inicial de flag desde la DRAM hacia un registro de propósito general de la CPU (por ejemplo, el registro a2).
	Dentro del bucle, las comparaciones (BEQZ a2, ...) evalúan únicamente el registro a2, asumiendo que su valor nunca cambiará porque el flujo secuencial del loop() no lo escribe.
	Cuando la ISR se ejecuta, modifica el valor físico en la dirección de DRAM, pero al salir de la ISR se restauran los registros de contexto del loop(), dejando intacto el valor obsoleto en a2. El bucle queda atrapado leyendo a2 indefinidamente.
	Efecto de volatile: Prohíbe al compilador cachear la variable en registros de la CPU entre accesos, obligándolo a emitir una instrucción de lectura física a la DRAM cada vez que el código evalúa la variable.

Física del Rebote Mecánico y Depuración (Debouncing)
Física del Conteo
¿Qué ocurre físicamente a nivel microscópico cuando los contactos metálicos de un microinterruptor se cierran?
	Qué ocurre a nivel microscópico: Las superficies metálicas no son planas, sino que presentan irregularidades microscópicas (asperezas) y una fina capa de óxido. Al presionar el botón, la lámina móvil (con masa y elasticidad propias) impacta el contacto fijo. La energía cinética del impacto se transforma en energía elástica, haciendo que la lámina rebote varias veces (como una pelota en el suelo). Además, antes del contacto físico pleno, la proximidad nanométrica genera micro-arcos eléctricos que ionizan el aire.

¿Por qué una sola pulsación humana es interpretada por un microcontrolador de 160 MHz como ráfagas de 20 a 50 cambios de nivel lógico?
	Por qué el silicio detecta de 20 a 50 cambios: Un rebote mecánico completo dura entre 5 ms y 20 ms. Mientras tanto, un microcontrolador a 160 MHz ejecuta una instrucción cada 6.25 nanosegundos (160,000 ciclos por milisegundo). Debido a esta enorme brecha temporal, el circuito detector de flancos del GPIO es miles de veces más rápido que la inercia del metal y registra cada micro-separación y micro-impacto como una pulsación independiente.


Depuración por Ciclos (CCOUNT)
¿Por qué el uso de millis() o delay() dentro de una ISR constituye una mala práctica de ingeniería?
Por qué millis() y delay() son malas prácticas en una ISR
	delay() (Bloqueo fatal): Suspende la ejecución en un bucle activo o intenta ceder la CPU al scheduler. Bloquea el núcleo, impide que se atiendan otras interrupciones de igual o menor prioridad y viola la regla fundamental de que una ISR debe ejecutarse en microsegundos.
	millis() (Latencia y dependencia de interrupciones): Depende de una interrupción de temporizador de software (SysTick / esp_timer). Dentro de una ISR, las interrupciones de igual o menor prioridad están enmascaradas, por lo que millis() no avanza mientras estás dentro de la ISR. Además, invocar la función añade sobrecarga de llamadas a subrutinas y lecturas de memoria flash (si no está en IRAM) o divisiones de 64 bits.

¿De qué manera el registro de hardware XTHAL_GET_CCOUNT() provee una marca de tiempo en un solo ciclo de reloj (non-blocking)?
Cómo opera XTHAL_GET_CCOUNT() en un solo ciclo
	Registro interno del núcleo: En la arquitectura Xtensa (ESP32), CCOUNT (Cycle Count) es un registro especial de 32 bits integrado directamente en el silicio del procesador (SR 234), incrementado por hardware en cada pulso del reloj maestro de la CPU.
	Lectura no bloqueante: La macro XTHAL_GET_CCOUNT() se compila directamente a una única instrucción ensamblador: RSR a2, CCOUNT (Read Special Register). No accede a buses externos, no depende de interrupciones activas y no bloquea el flujo; lee el contador exacto de ciclos directamente hacia un registro interno de la CPU en 1 ciclo de reloj (6.25 ns a 160 MHz).


Aritmética Modular
El registro de 32 bits CCOUNT se desborda y vuelve a cero (rollover) cada 26,84 segundos. Demuestre matemáticamente por qué la resta de enteros sin signo de 32 bits (currentCycles – isrLastCycle) calcula el tiempo transcurrido de forma perfecta sin importar si ocurre un desbordamiento.
Demostración Matemática de la Aritmética Modular en 32 bits
El registro CCOUNT es un entero sin signo de 32 bits (uint32_t), lo que significa que opera en aritmética modular módulo 2^32, donde M=2^32=4,294,967,296.
A 160 MHz, el tiempo de desbordamiento es:
T_rollover=(2^32 ciclos)/(160 x10^6 ciclos/s)≈26.8435 segundos
Demostración del cálculo sin error ante desbordamiento (Rollover)
Sean:
	A=isrLastCycle (instante inicial)
	B=currentCycle (instante actual)
	∆t=número real de ciclos transcurridos, con la única condición física de que ∆t<2^32 (es decir han pasado menos de 26.84 s entre eventos).
Caso 1: Sin desbordamiento (B≥A)
B=A+∆t⟹(B-A)mod2^32=∆t
Caso 2: Con desbordamiento (B<A)
Cuando el contador alcanza 2^32-1, el siguiente ciclo lo reinicia a 0. Por lo tanto, el valor almacenado en B es:
B=(A+∆t)-2^32
En arquitectura de 32 bits sin signo, la resta hardware (uint32_t) (B - A) aplica automáticamente el operador mod 2^32 (descartando el bit de acarreo/préstamo borrow):
Resultado=(B-A)mod2^32
Resultado=((A+∆t-2^32 )-A)mod2^32
Resultado=(∆t-2^32 )mod2^32
Dado que cualquier múltiplo entero de 2^32 es congruente con 0 en módulo 2^32  (-2^32≡0(mod 2^32 )):
(∆t-2^32 )mod 2^32=∆t mod 2^32=∆t

Ejemplo numérico (simplificado a 4 bits, M = 16):
	A = 14 (0xE) y transcurren ∆t=5 ciclos.
	El contador pasa por 15 -> 0 -> 1 -> 2 -> 3, quedando B = 3 (0x3).
	Resta binaria en 4 bits: 3-14=-11. En complemento a dos de 4 bits, -11 se representa como 0101 binario = 5.

Así, la resta currentCycles - isrLastCycle entrega siempre el número exacto de ciclos transcurridos en una sola instrucción máquina (SUB), sin necesidad de condicionales if para detectar el reinicio del contador.

Periféricos de la IdeaBoard y Determinismo Algorítmico
Hardware PWM
¿Por qué es necesario configurar el hardware timer LEDC_TIMER_0 con una resolución de 10 bits y una frecuencia especifica antes de asignar los canales para controlar el puente H L9110S en los pines IO12 e IO14?
	Dependencia Arquitectónica (Timer -> Channel): En el silicio del ESP32, los canales PWM (LEDC_CHANNEL_x) no poseen contadores propios; son comparadores digitales que leen el valor actual de un temporizador asignado (LEDC_TIMER_0). Sin configurar previamente el Timer, el canal carece de referencia temporal y no genera pulsos.
	Relación Frecuencia vs. Resolución de 10 bits: El contador del timer incrementa a partir del reloj base (f_clk=80 MHz APB). Existe un compromiso matemático estricto:
f_PWM=f_clk/(Divisor x 2^Resolución )

Al fijar 10 bits, se establecen 2^10=1024 pasos discretos de control (0 a 1023), lo que determina el valor máximo que el registro de comparación del canal puede aceptar.
	Física del Puente H L9110S: El L9110S utiliza transistores bipolares/MOSFET internos que requieren una frecuencia PWM específica (típicamente entre 10 kHz y 25 kHz):
	Si la frecuencia es muy baja (< 1 kHz), las bobinas del motor DC vibran en el espectro audible (zumbido) y presentan rizado de corriente alto.
	Si la frecuencia es excesiva (> 50 kHz), los tiempos de conmutación del L9110S generan pérdidas térmicas por conmutación y degradan el par motor.
	Configurar primero el Timer garantiza que ambos pines (IO12 e IO14, correspondientes a las entradas IA/IB del puente H) operen sincronizados bajo la misma base de tiempo y escala de resolución.

Resistencias Pull-up
Si el interruptor de paro de emergencia se trasladara del pin IO33 al pin IO34, ¿por qué el circuito dejaría de funcionar por completo a menos que se soldara una resistencia externa?
	Diferencia Física en el Silicio: En la arquitectura del ESP32, los pines GPIO 34, 35, 36 y 39 pertenecen al bloque de solo entrada (Input-Only GPIOs dentro del dominio RTC).
	Ausencia de Etapas de Salida y Pulls: Para ahorrar área de silicio y reducir fugas de corriente en modo Deep Sleep, Espressif omitió físicamente en estos pines tanto los transistores de salida (push-pull / open-drain) como los circuitos internos de resistencias Pull-up y Pull-down (GPIO_PULLUP_ENABLE no tiene efecto en el hardware de IO34).
	Consecuencia en el Paro de Emergencia: Si un interruptor de paro de emergencia conectado a GND se traslada de IO33 (que sí posee pull-up interno de ~45 kΩ) a IO34 sin una resistencia externa hacia 3.3V:
	Cuando el interruptor está abierto, el pin queda en estado flotante (alta impedancia, Hi-Z).
	La capacitancia parásita de la pista del PCB actúa como una antena que capta ruido electromagnético (EMI) de los motores PWM y oscilaciones térmicas.
	El búfer de entrada CMOS lee niveles lógicos aleatorios (0 y 1 oscilantes), disparando falsos paros de emergencia continuos o impidiendo que el sistema arranque.


Matrices de Transición y Complejidad O(1)
El proyecto mapea Estados (Filas) y Eventos (Columnas) utilizando un arreglo bidimensional de punteros a funciones (constexprTransition FSM [] []). ¿Por qué el tiempo de evaluación de esta matriz se considera de complejidad constante O(1)?
	Por qué la evaluación es de complejidad O(1)
Un arreglo bidimensional estático en memoria (constexpr Transition FSM[NUM_ESTADOS][NUM_EVENTOS]) se almacena en memoria contigua (Flash/DROM). Dado un estado_actual (i) y un evento (j), la CPU calcula la dirección exacta en memoria mediante aritmética de punteros pura en un número fijo y constante de instrucciones:

Dirección=Base+(i x NUM_EVENTOS+j)  x sizeof(Transition)

No importa si la máquina tiene 3 estados o 500 estados: el tiempo de búsqueda es idéntico, determinista y no requiere iteraciones ni comparaciones sucesivas.

¿Por qué esto es superior a múltiples sentencias anidadas de switch-case en términos de predicción de bifurcaciones del procesador (Branch Prediction)?
	Superioridad frente a switch-case anidados en el Pipeline de la CPU
Los procesadores modernos utilizan ejecución segmentada (pipelining) y unidades de Predicción de Bifurcaciones (Branch Prediction) para anticipar qué instrucciones cargar antes de resolver una condición:
	Penalización por Branch Misprediction en switch-case:
	Múltiples switch-case anidados se compilan en cascadas de saltos condicionales (BEQ, BNE, BLT) o tablas de salto indirectas con múltiples niveles de decisión.
	Dado que los eventos externos en un sistema embebido son asíncronos e impredecibles, el predictor de saltos del procesador falla con frecuencia (branch misprediction).
	Cada fallo obliga a vaciar el pipeline de instrucciones (pipeline flush) y recargar desde memoria Flash/caché, introduciendo ciclos de latencia variables que rompen el determinismo temporal (WCET).
	Flujo lineal con Tabla de Transición (FSM[ ][ ]):
	Al indexar directamente la matriz constexpr, se eliminan todas las bifurcaciones condicionales de búsqueda.
	La CPU realiza una lectura indexada determinista y ejecuta un único salto indirecto (CALLX) al puntero de función de acción, manteniendo el pipeline estable y garantizando un tiempo de respuesta completamente predecible ante cualquier evento.


