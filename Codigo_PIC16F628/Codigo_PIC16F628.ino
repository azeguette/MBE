// Codigo PIC16F628 (C)
// Declaración de funciones
void setup(void);
void EnableMotor(char enable);
void SetDirection(char direction);
void StepMotor(void);
void MoveMotor(int steps, char direction, char sensorPin);
char ReadSwitches(void); // Función para leer los bits de entrada
char ReadSensor(char sensorPin); // Función para leer los sensores

// Definición de pines
#define ENABLE_PIN  2  // RA2 para Enable
#define DIR_PIN     1  // RA1 para Dirección (DIR)
#define PUL_PIN     0  // RA0 para Pulsos (PUL)

// Definir pines de entrada (bits de entrada y sensores)
#define IN1_PIN     0  // RB0 para el primer bit de entrada
#define IN2_PIN     1  // RB1 para el segundo bit de entrada
#define SENSOR_OPEN_PIN 2  // RB2 para el sensor de apertura
#define SENSOR_CLOSE_PIN 3 // RB3 para el sensor de cierre

int stepsToMoveOpen = 48;  // Aproximadamente 60° (suponiendo 1.25° por paso)
int stepsToMoveClose = 48; // Aproximadamente 60° en sentido contrario

// Variables para el estado del motor y entradas
char lastInput = 0xFF;     // Estado anterior de los switches
char motorState = 0xFF;    // Estado actual del motor (0 = cerrado, 1 = abierto)

// Variables de entrada de switches
char input = 0x00;         // Entrada de switches (0x00, 0x01, 0x02)

void main() {
    // Configuración inicial
    setup();

    while (1) {
        // Leer los 2 bits de entrada (RB0 y RB1)
        input = ReadSwitches();  // Obtener los dos bits de entrada (RB0 y RB1)

        // Solo proceder si hay un cambio en la entrada
        if (input != lastInput) {
            lastInput = input;  // Actualizamos el estado anterior con el estado actual

            // Habilitar el motor solo cuando el ENABLE está activado
            EnableMotor(1);

            // Verificar las entradas y ejecutar las acciones correspondientes
            if (input == 0x00) {
                // Entrada '00': Motor detenido (quedarse en la misma posición)
                EnableMotor(0); // Deshabilitar el motor
            }
            else if (input == 0x01) {
                // Entrada '01': Mover el motor a la derecha (abierto) 60°
                if (motorState != 1) {  // Verificamos si el motor ya está abierto
                    MoveMotor(stepsToMoveOpen, 1, SENSOR_OPEN_PIN);  // Mover 60° o hasta que el sensor 1 se active
                    motorState = 1;  // Actualizamos el estado del motor
                    EnableMotor(0);  // Detener el motor
                }
            }
            else if (input == 0x02) {
                // Entrada '10': Mover el motor a la izquierda (cerrado) 60°
                if (motorState != 0) {  // Verificamos si el motor ya está cerrado
                    MoveMotor(stepsToMoveClose, 0, SENSOR_CLOSE_PIN);  // Mover 60° o hasta que el sensor 2 se active
                    motorState = 0;  // Actualizamos el estado del motor
                    EnableMotor(0);  // Detener el motor
                }
            }
        }

        Delay_ms(100);  // Espera de 100 ms entre lecturas
    }
}

// Función para configurar los pines
void setup(void) {
    TRISA = 0b11110000;  // RA0-RA2 como salidas, el resto como entradas
    TRISB = 0b00001111;  // RB0-RB3 como entradas (2 switches y 2 sensores)
    PORTA = 0b00000000;  // Inicializar todos los pines en bajo
    PORTB = 0b00000000;  // Inicializar RB en bajo
}

// Función para habilitar el motor
void EnableMotor(char enable) {
    if (enable) {
        PORTA |= (1 << ENABLE_PIN);  // Enable en HIGH
    } else {
        PORTA &= ~(1 << ENABLE_PIN);  // Enable en LOW
    }
}

// Función para definir la dirección del motor
void SetDirection(char direction) {
    if (direction) {
        PORTA |= (1 << DIR_PIN);  // DIR en HIGH (sentido horario)
    } else {
        PORTA &= ~(1 << DIR_PIN);  // DIR en LOW (sentido antihorario)
    }
}

// Función para mover el motor un paso
void StepMotor(void) {
    PORTA |= (1 << PUL_PIN);  // Pulso en HIGH
    Delay_ms(10);              // Retardo para la duración del pulso
    PORTA &= ~(1 << PUL_PIN);  // Pulso en LOW
    Delay_ms(10);              // Retardo entre pasos
}

// Función para mover el motor un número específico de pasos o hasta que se active el sensor
void MoveMotor(int steps, char direction, char sensorPin) {
    unsigned int i;  // Declaramos 'i' fuera del bucle
    SetDirection(direction);  // Establecer la dirección

    for (i = 0; i < steps; i++) {
        if (ReadSensor(sensorPin)) {  // Verificar si el sensor se activa
            break;  // Salir del bucle si el sensor se activa
        }
        StepMotor();  // Generar un pulso de paso
    }
}

// Función para leer los dipswitches (RB0 y RB1)
char ReadSwitches(void) {
    return PORTB & 0x03;  // Leer solo los primeros dos bits de PORTB (RB0 y RB1)
}

// Función para leer el estado de un sensor
char ReadSensor(char sensorPin) {
    return (PORTB & (1 << sensorPin)) != 0;  // Retorna 1 si el sensor está activado
}
