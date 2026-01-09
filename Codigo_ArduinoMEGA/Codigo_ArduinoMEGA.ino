// Codigo_ArduinoMEGA

#define NUM_MOTORES 9
#define Task 0
#define Direction 1
#define Cycles 2
#define OpenT 3
#define ClosedT 4

#include <pt.h>

// --- Buffers de parámetros ---
int parametros[NUM_MOTORES][5];
int PhasesNumber = 0;
int PhaseCount = 0;
String phases[100];
String receivedData;
String pausa   = "XXXXXXXXXXXXXXXX";
String reanuda = "YYYYYYYYYYYYYYYY";
String home    = "PPPPPPPPPPPPPPPP";
bool paused     = false;
bool crecimiento = false;
bool running     = false;
bool accesoMotores[NUM_MOTORES] = {false};
bool estadoMotores[NUM_MOTORES] = {false};
bool terminado[NUM_MOTORES] = {false};
bool enHome = false;

// Pines
const int pinDirection[NUM_MOTORES]   = {2, 3, 4, 5, 6, 7, 8, 9, 10};
const int pinPulse[NUM_MOTORES]       = {11,12,13,14,15,16,17,18,19};
const int pinOpenSensor[NUM_MOTORES]  = {20,21,22,23,24,25,26,27,28};
const int pinCloseSensor[NUM_MOTORES] = {29,30,31,32,33,34,35,36,37};

// Variables para home
bool homeListo[NUM_MOTORES] = {false};

// --- Variables estáticas para case 2 y 3 ---
static int ciclo_actual[NUM_MOTORES] = {0};
static int estado_etapa[NUM_MOTORES] = {0};
static unsigned long timer[NUM_MOTORES] = {0};
static unsigned long elapsedTimeOpen[NUM_MOTORES] = {0};
static unsigned long elapsedTimeClosed[NUM_MOTORES] = {0};

static int estado_etapa_C[NUM_MOTORES] = {0};
static unsigned long timer_C[NUM_MOTORES] = {0};
static unsigned long elapsedTimeOpen_C[NUM_MOTORES] = {0};

// Protothreads
struct pt Coordinador;
struct pt MotorThreads[NUM_MOTORES];
struct pt HomeThreads[NUM_MOTORES];

// Prototipos
void clearPhases();
void processPhases(const String &data);
void parsePhase(const String &phase);
void coordinar(struct pt *pt);
void Motores(struct pt *pt, int m);
void MotoresHome(struct pt *pt, int m);

void setup() {
  randomSeed(analogRead(A0));
  Serial.begin(9600);
  for (int i = 0; i < NUM_MOTORES; i++) {
    pinMode(pinDirection[i], OUTPUT);
    pinMode(pinPulse[i], OUTPUT);
    pinMode(pinOpenSensor[i], INPUT);
    pinMode(pinCloseSensor[i], INPUT);
  }
  PT_INIT(&Coordinador);
  for (int i = 0; i < NUM_MOTORES; i++) {
    PT_INIT(&MotorThreads[i]);
    PT_INIT(&HomeThreads[i]);
  }
}

void loop() {
  // 1) Recibe comandos por Serial
  if (Serial.available() > 0) {
    receivedData = Serial.readStringUntil('\n');
    if (receivedData == pausa && running) {
      paused = true;
      Serial.println("pausado");
      for (int m = 0; m < NUM_MOTORES; m++) {
        if (accesoMotores[m]) {
          if (parametros[m][Task] == 1) digitalWrite(pinPulse[m], LOW);
          if (parametros[m][Task] == 2) if (estado_etapa[m] == 0 || estado_etapa[m] == 2) digitalWrite(pinPulse[m], LOW);
          if (parametros[m][Task] == 3 && estado_etapa_C[m] == 0) digitalWrite(pinPulse[m], LOW);
        }
      }
    }
    else if (receivedData == reanuda && running) {
      paused = false;
      Serial.println("Reanudado");
      for (int m = 0; m < NUM_MOTORES; m++) {
        if (accesoMotores[m] && !terminado[m]) {
          if (parametros[m][Task] == 1) {
            int direccion = parametros[m][Direction];
            int sensor = direccion ? pinOpenSensor[m] : pinCloseSensor[m];
            if (!digitalRead(sensor)) {
              digitalWrite(pinDirection[m], direccion ? HIGH : LOW);
              digitalWrite(pinPulse[m], HIGH);
            }
          }
          if (parametros[m][Task] == 2) {
            if (estado_etapa[m] == 0 && !digitalRead(pinOpenSensor[m])) {
              digitalWrite(pinDirection[m], HIGH);
              digitalWrite(pinPulse[m], HIGH);
            } else if (estado_etapa[m] == 2 && !digitalRead(pinCloseSensor[m])) {
              digitalWrite(pinDirection[m], LOW);
              digitalWrite(pinPulse[m], HIGH);
            }
          }
          if (parametros[m][Task] == 3 && estado_etapa_C[m] == 0 && !digitalRead(pinOpenSensor[m])) {
            digitalWrite(pinDirection[m], HIGH);
            digitalWrite(pinPulse[m], HIGH);
          }
        }
      }
    }
    else if (receivedData == home) {
      paused = true;
      crecimiento = false;
      running = false;
      enHome = true;
      Serial.println("Home solicitado");

      for (int m = 0; m < NUM_MOTORES; m++) {
        homeListo[m] = false;
        PT_INIT(&HomeThreads[m]);
      }
    }
    else if (!running && receivedData.length() > 0 &&
             receivedData != pausa && receivedData != reanuda && receivedData != home) {
      Serial.println("sigue o inicia el crecimiento");
      clearPhases();
      processPhases(receivedData);
      receivedData = "";
      crecimiento = true;
    }
  }

  // Despacha hilos: si estamos en home, ejecuta sólo home
  if (enHome) {
    int listos = 0;
    for (int m = 0; m < NUM_MOTORES; m++) {
      MotoresHome(&HomeThreads[m], m);
      if (homeListo[m]) listos++;
    }
    if (listos == NUM_MOTORES) {
      enHome = false;
      paused = false;
      Serial.println("Todos los motores en home (cerrado). Listo para nueva secuencia.");
      clearPhases();
      PhasesNumber = 0;
      crecimiento = false;
      running = false;
      for (int m = 0; m < NUM_MOTORES; m++) {
        accesoMotores[m] = false;
        estadoMotores[m] = false;
        terminado[m] = false;
        ciclo_actual[m] = 0;
        estado_etapa[m] = 0;
        timer[m] = 0;
        elapsedTimeOpen[m] = 0;
        elapsedTimeClosed[m] = 0;
        estado_etapa_C[m] = 0;
        timer_C[m] = 0;
        elapsedTimeOpen_C[m] = 0;
      }
    }
  } else {
    coordinar(&Coordinador);
    for (int i = 0; i < NUM_MOTORES; i++) {
      Motores(&MotorThreads[i], i);
    }
  }

  // -------------- CADENA DE RETORNO --------------
  static unsigned long ultimoEnvio = 0;
  unsigned long ahora = millis();

  if (ahora - ultimoEnvio >= 200) { // Cada 200 ms (ajusta si quieres)
      String cadenaEstado = "";
      for (int i = 0; i < NUM_MOTORES; i++) {
          cadenaEstado += "M";
          cadenaEstado += (i+1);
          if (digitalRead(pinDirection[i]) == HIGH)
              cadenaEstado += "A";
          else
              cadenaEstado += "C";
      }
      Serial.println(cadenaEstado);
      ultimoEnvio = ahora;
  }
  // -----------------------------------------------
} 

void MotoresHome(struct pt *pt, int m) {
  PT_BEGIN(pt);

  if (digitalRead(pinCloseSensor[m])) {
    digitalWrite(pinPulse[m], LOW);
    digitalWrite(pinDirection[m], LOW);
    homeListo[m] = true;
    PT_EXIT(pt);
  }

  digitalWrite(pinDirection[m], LOW);
  digitalWrite(pinPulse[m], HIGH);

  while (!digitalRead(pinCloseSensor[m])) {
    PT_YIELD(pt);
  }

  digitalWrite(pinPulse[m], LOW);
  digitalWrite(pinDirection[m], LOW);
  Serial.print("Motor ");
  Serial.print(m+1);
  Serial.println(" en home (cerrado)");
  homeListo[m] = true;

  PT_END(pt);
}

void clearPhases() {
  for (uint8_t i = 0; i < 100; i++) phases[i] = "";
}
void processPhases(const String &data) {
  const char DELIM = '&';
  PhasesNumber = 0;
  int startIdx = 0, endIdx;
  while ((endIdx = data.indexOf(DELIM, startIdx)) != -1) {
    phases[PhasesNumber++] = data.substring(startIdx, endIdx);
    startIdx = endIdx + 1;
  }
  phases[PhasesNumber++] = data.substring(startIdx);
}
void parsePhase(const String &phase) {
  for (int m = 0; m < NUM_MOTORES; m++) {
    parametros[m][Task] = 0;
    parametros[m][Direction] = -1;
    parametros[m][Cycles] = 0;
    parametros[m][OpenT] = 0;
    parametros[m][ClosedT] = 0;
  }
  for (int i = 0; i + 16 <= phase.length(); i += 16) {
    String blk = phase.substring(i, i + 16);
    int m = blk.charAt(1) - '0' - 1;
    parametros[m][Task]      = blk.charAt(2) - 64;
    parametros[m][Direction] = (blk.charAt(3) == 'I') ? 0 :
                               (blk.charAt(3) == 'D') ? 1 : -1;
    parametros[m][Cycles]    = blk.substring(4, 8).toInt();
    parametros[m][OpenT]     = blk.substring(8, 12).toInt();
    parametros[m][ClosedT]   = blk.substring(12,16).toInt();
  }
}
void coordinar(struct pt *pt) {
  PT_BEGIN(pt);
  while (1) {
    PT_WAIT_UNTIL(pt, crecimiento);
    PT_WAIT_WHILE(pt, paused);

    running = true;
    PhaseCount = 0;

    while (PhaseCount < PhasesNumber) {
      Serial.print("Numero de fase: "); Serial.println(PhaseCount + 1);
      parsePhase(phases[PhaseCount]);
      for (int m = 0; m < NUM_MOTORES; m++) {
        terminado[m] = false;
        ciclo_actual[m] = 0;
        estado_etapa[m] = 0;
        timer[m] = 0;
        elapsedTimeOpen[m] = 0;
        elapsedTimeClosed[m] = 0;
        estado_etapa_C[m] = 0;
        timer_C[m] = 0;
        elapsedTimeOpen_C[m] = 0;
      }
      for (int m = 0; m < NUM_MOTORES; m++) {
        accesoMotores[m] = true;
        estadoMotores[m] = false;
      }
      int motoresTerminados = 0;
      while (motoresTerminados < NUM_MOTORES) {
        PT_YIELD(pt);
        motoresTerminados = 0;
        for (int m = 0; m < NUM_MOTORES; m++) {
          if (!accesoMotores[m]) estadoMotores[m] = false;
          if (estadoMotores[m]) motoresTerminados++;
        }
        if (paused) PT_WAIT_WHILE(pt, paused);
      }
      for (int m = 0; m < NUM_MOTORES; m++) accesoMotores[m] = false;
      Serial.println("Fase completada.");
      PhaseCount++;
    }
    running = false;
    crecimiento = false;
    Serial.println("Crecimiento completo.");
  }
  PT_END(pt);
}
void Motores(struct pt *pt, int m) {
  PT_BEGIN(pt);
  while (1) {
    PT_WAIT_UNTIL(pt, accesoMotores[m]);
    PT_WAIT_WHILE(pt, paused);

    switch(parametros[m][Task]){
      case 1: {
        if (!terminado[m]) {
          int direccion = parametros[m][Direction];
          int sensor = direccion ? pinOpenSensor[m] : pinCloseSensor[m];
          digitalWrite(pinDirection[m], direccion ? HIGH : LOW);
          if (paused) {
            digitalWrite(pinPulse[m], LOW);
            PT_WAIT_WHILE(pt, paused);
          }
          if (!estadoMotores[m]) {
            digitalWrite(pinPulse[m], HIGH);
            if (digitalRead(sensor)) {
              digitalWrite(pinPulse[m], LOW);
              estadoMotores[m] = true;
              terminado[m] = true;
              Serial.print("Motor "); Serial.print(m+1); Serial.println(" TERMINADO case 1.");
            }
          }
        }
        break;
      }
      case 2: {
        if (!terminado[m]) {
          int cycles  = parametros[m][Cycles];
          int openT   = parametros[m][OpenT];
          int closedT = parametros[m][ClosedT];
          switch (estado_etapa[m]) {
            case 0:
              digitalWrite(pinDirection[m], HIGH);
              digitalWrite(pinPulse[m], HIGH);
              if (paused) {
                digitalWrite(pinPulse[m], LOW);
                PT_WAIT_WHILE(pt, paused);
                digitalWrite(pinDirection[m], HIGH);
                digitalWrite(pinPulse[m], HIGH);
              }
              if (digitalRead(pinOpenSensor[m])) {
                digitalWrite(pinPulse[m], LOW);
                timer[m] = millis();
                elapsedTimeOpen[m] = 0;
                estado_etapa[m] = 1;
                Serial.print("Motor "); Serial.print(m+1); Serial.println(" ABIERTO, esperando...");
              }
              break;
            case 1:
              if (paused) {
                elapsedTimeOpen[m] += millis() - timer[m];
                PT_WAIT_WHILE(pt, paused);
                timer[m] = millis();
              }
              if ((millis() - timer[m] + elapsedTimeOpen[m]) >= (unsigned long)openT * 1000UL) {
                estado_etapa[m] = 2;
                Serial.print("Motor "); Serial.print(m+1); Serial.println(" CERRANDO...");
              }
              break;
            case 2:
              digitalWrite(pinDirection[m], LOW);
              digitalWrite(pinPulse[m], HIGH);
              if (paused) {
                digitalWrite(pinPulse[m], LOW);
                PT_WAIT_WHILE(pt, paused);
                digitalWrite(pinDirection[m], LOW);
                digitalWrite(pinPulse[m], HIGH);
              }
              if (digitalRead(pinCloseSensor[m])) {
                digitalWrite(pinPulse[m], LOW);
                timer[m] = millis();
                elapsedTimeClosed[m] = 0;
                estado_etapa[m] = 3;
                Serial.print("Motor "); Serial.print(m+1); Serial.println(" CERRADO, esperando...");
              }
              break;
            case 3:
              if (paused) {
                elapsedTimeClosed[m] += millis() - timer[m];
                PT_WAIT_WHILE(pt, paused);
                timer[m] = millis();
              }
              if ((millis() - timer[m] + elapsedTimeClosed[m]) >= (unsigned long)closedT * 1000UL) {
                ciclo_actual[m]++;
                if (ciclo_actual[m] < cycles) {
                  estado_etapa[m] = 0;
                  Serial.print("Motor "); Serial.print(m+1); Serial.print(" iniciando ciclo #"); Serial.println(ciclo_actual[m]+1);
                } else {
                  estadoMotores[m] = true;
                  terminado[m] = true;
                  Serial.print("Motor "); Serial.print(m+1); Serial.println(" TERMINADO case 2.");
                }
              }
              break;
          }
        }
        break;
      }
      case 3: {
        if (!terminado[m]) {
          int openT = parametros[m][OpenT];
          switch (estado_etapa_C[m]) {
            case 0:
              digitalWrite(pinDirection[m], HIGH);
              digitalWrite(pinPulse[m], HIGH);
              if (paused) {
                digitalWrite(pinPulse[m], LOW);
                PT_WAIT_WHILE(pt, paused);
                digitalWrite(pinDirection[m], HIGH);
                digitalWrite(pinPulse[m], HIGH);
              }
              if (digitalRead(pinOpenSensor[m])) {
                digitalWrite(pinPulse[m], LOW);
                timer_C[m] = millis();
                elapsedTimeOpen_C[m] = 0;
                estado_etapa_C[m] = 1;
                Serial.print("Motor "); Serial.print(m+1); Serial.println(" ABIERTO (tarea C), esperando...");
              }
              break;
            case 1:
              if (paused) {
                elapsedTimeOpen_C[m] += millis() - timer_C[m];
                PT_WAIT_WHILE(pt, paused);
                timer_C[m] = millis();
              }
              if ((millis() - timer_C[m] + elapsedTimeOpen_C[m]) >= (unsigned long)openT * 1000UL) {
                estado_etapa_C[m] = 2;
                Serial.print("Motor "); Serial.print(m+1); Serial.println(" CERRANDO (tarea C)...");
              }
              break;
            case 2:
              digitalWrite(pinDirection[m], LOW);
              digitalWrite(pinPulse[m], HIGH);
              if (paused) {
                digitalWrite(pinPulse[m], LOW);
                PT_WAIT_WHILE(pt, paused);
                digitalWrite(pinDirection[m], LOW);
                digitalWrite(pinPulse[m], HIGH);
              }
              if (digitalRead(pinCloseSensor[m])) {
                digitalWrite(pinPulse[m], LOW);
                estadoMotores[m] = true;
                terminado[m] = true;
                estado_etapa_C[m] = 0;
                Serial.print("Motor "); Serial.print(m+1); Serial.println(" TERMINADO (tarea C).");
              }
              break;
          }
        }
        break;
      }
      case 0:
      default:
        estadoMotores[m] = true;
        break;
    }
    PT_YIELD(pt);
  }
  PT_END(pt);
}
