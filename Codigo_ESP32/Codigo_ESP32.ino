//Codigo ESP32
// Pines de salida para los LEDs
#define LED_OPEN 4  // Representa el bit "01" (abrir)
#define LED_CLOSE 5 // Representa el bit "10" (cerrar)

// Variables para almacenar los datos de la cadena recibida
String receivedData;
char motor;
char task;
char direction;
int cycles;
int openTime;
int closeTime;
int delayM1 = 2; //tiempo en segundos que tarda en rotar los grados necesarios para abrirse (sale con pruebas físicas)

void setup() {
  Serial.begin(115200);  // Inicializa la comunicación serial
  pinMode(LED_OPEN, OUTPUT);
  pinMode(LED_CLOSE, OUTPUT);
  digitalWrite(LED_OPEN, LOW);
  digitalWrite(LED_CLOSE, LOW);
}

void loop() {
  // Si hay datos disponibles en el Serial, los leemos
  if (Serial.available() > 0) {
    receivedData = Serial.readStringUntil('\n');  // Leer hasta un salto de línea

    if (parseData(receivedData)) {
      executeTask();  // Ejecutar la tarea
    } else {
      Serial.println("Error: cadena no válida");
    }
  }
}

bool parseData(String data) {
  if (data.length() != 16) return false;  // Verifica longitud de la cadena

  motor = data.charAt(1);                 // Obtiene el número de motor
  task = data.charAt(2);                  // Obtiene la tarea
  direction = data.charAt(3);             // Obtiene la dirección
  cycles = data.substring(4, 7).toInt();  // Obtiene los ciclos
  openTime = data.substring(8, 11).toInt();  // Obtiene el tiempo de apertura
  closeTime = data.substring(12, 15).toInt(); // Obtiene el tiempo de cierre

  return motor == '1';  // Solo acepta motor 1
}

void executeTask() {
  digitalWrite(LED_OPEN, LOW);
  digitalWrite(LED_CLOSE, LOW);

  switch (task) {
    case 'A':  // Tarea A: Solo mover a derecha o izquierda
      Serial.println("Tarea A: Puntual");
      if (direction == 'D') {
        Serial.println("Mover a la derecha");
        digitalWrite(LED_OPEN, HIGH);  // Enciende el LED
        Serial.println("M1A");  // Enviar el estado "M1A" cuando el motor está abierto
      } else if (direction == 'I') {
        Serial.println("Mover a la izquierda");
        digitalWrite(LED_CLOSE, HIGH); // Enciende el LED
        Serial.println("M1C");  // Enviar el estado "M1C" cuando el motor está cerrado
      } else {
        Serial.println("Dirección inválida para tarea A");
      }
      break;

    case 'B':  // Tarea B: Ciclos de apertura y cierre
      Serial.println("Tarea B: cíclico");

      if (cycles <= 0) {
        Serial.println("Error: El número de ciclos no es válido.");
        return; // Salir si el número de ciclos no es válido
      }

      // Realiza los ciclos
      for (int i = 0; i < cycles; i++) {
        Serial.print("Iniciando ciclo ");
        Serial.println(i + 1);

        // Abrir y mantener abierto el motor durante el tiempo de apertura
        digitalWrite(LED_OPEN, HIGH);  // Enciende el LED de apertura
        Serial.println("M1A");  // Enviar el estado "M1A" cuando el motor está abierto
        delay((openTime + delayM1) * 1000);  // Mantiene encendido el LED durante 'openTime' + 'delayM1' (en milisegundos)
        digitalWrite(LED_OPEN, LOW);   // Apaga el LED de apertura

        // Cerrar y mantener cerrado el motor durante el tiempo de cierre
        digitalWrite(LED_CLOSE, HIGH);  // Enciende el LED de cierre
        Serial.println("M1C");  // Enviar el estado "M1C" cuando el motor está cerrado
        delay((closeTime + delayM1) * 1000);  // Mantiene encendido el LED durante 'closeTime' + 'delayM1' (en milisegundos)
        digitalWrite(LED_CLOSE, LOW);   // Apaga el LED de cierre

        // Imprimir el ciclo completado
        Serial.print("Ciclo ");
        Serial.print(i + 1);
        Serial.println(" completado.");
      }
      break;

    case 'C':  // Tarea C: Abrir y mantener abierto, luego cerrar
      Serial.println("Tarea C: apertura por un tiempo determinado");
      // Abrir y mantener abierto durante el tiempo indicado en openTime
      digitalWrite(LED_OPEN, HIGH);  // Enciende el pin de apertura
      Serial.println("M1A");  // Enviar el estado "M1A" cuando el motor está abierto
      delay((openTime + delayM1) * 1000); // Mantiene encendido el pin de apertura durante 'openTime' segundos
      digitalWrite(LED_OPEN, LOW);
      // Luego, cerrar y mantener cerrado durante el tiempo indicado en closeTime
      digitalWrite(LED_CLOSE, HIGH); // Enciende el pin de cierre
      Serial.println("M1C");  // Enviar el estado "M1C" cuando el motor está cerrado
      delay(delayM1 * 1000);       // Mantiene encendido el pin de cierre durante 'closeTime' segundos

      // Apagar los pines después de completar la acción (esto es opcional si quieres dejar los LEDs apagados al final)
      digitalWrite(LED_OPEN, LOW);   // Apaga el pin de apertura
      digitalWrite(LED_CLOSE, LOW);  // Apaga el pin de cierre
      break; 

    case 'E':  // Tarea E: No hacer nada
      Serial.println("Motor en reposo");
      digitalWrite(LED_OPEN, LOW);   // Apaga el pin de apertura
      digitalWrite(LED_CLOSE, LOW);  // Apaga el pin de cierre
      break;

    default:
      Serial.println("Tarea no reconocida");
      break;
  }
}

void setOutput(int pin, int duration) {
  digitalWrite(pin, HIGH);
  delay(duration);
  digitalWrite(pin, LOW);
}
