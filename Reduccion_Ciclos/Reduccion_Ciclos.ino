// PROGRAMA REDUCCIÓN DE CICLOS
// Programa que transforma la señal de pulso proveniente del PLC a una
// señal PWM para el driver controlador de los motores a pasos
// v2 Versión con Multithread basado en el video
// https://www.youtube.com/watch?v=c3Kl4pCJzeQ para un solo elemento
// v2.1 Para dos elementos
// v2.2 Para más de dos elementos

// Librería para el Multithread
#include <pt.h>

// Pines para monitorear la señal
const int medirPulsoAl = A0;
const int medirPulsoGa = A1;
const int medirPulsoNi = A2;
const int medirPulsoIn = A3;
const int medirPulsoAs = A4;

// Salida de pulso generado por Arduino
const int stepPinAl = 2; //PD1
const int stepPinGa = 3; //PD0
const int stepPinNi = 5; //PC6
const int stepPinIn = 7; //PE6
const int stepPinAs = 9; //PB5

const int Vel_Al = 500;
const int Vel_Ga = 300;
const int Vel_Ni = 500;
const int Vel_In = 500;
const int Vel_As = 500;
const int TAR = 250;

// Struct del multithread
struct pt hiloAl;
struct pt hiloGa;
struct pt hiloNi;
struct pt hiloIn;
struct pt hiloAs;

// Inicialización
void setup() {
  pinMode(stepPinAl, OUTPUT);
  pinMode(stepPinGa, OUTPUT);
  pinMode(stepPinNi, OUTPUT);
  pinMode(stepPinIn, OUTPUT);
  pinMode(stepPinAs, OUTPUT);
  pinMode(medirPulsoAl, INPUT);
  pinMode(medirPulsoGa, INPUT);
  pinMode(medirPulsoNi, INPUT);
  pinMode(medirPulsoIn, INPUT);
  pinMode(medirPulsoAs, INPUT);
  
  PT_INIT(&hiloAl);
  PT_INIT(&hiloGa);
  PT_INIT(&hiloNi);
  PT_INIT(&hiloIn);
  PT_INIT(&hiloAs);
}

void loop() {
  comprobarAl(&hiloAl);
  comprobarGa(&hiloGa);
  comprobarNi(&hiloNi);
  comprobarIn(&hiloIn);
  comprobarAs(&hiloAs);
}

void comprobarAl(struct pt *pt) {
  PT_BEGIN(pt);
  static long t1 = 0;
  static long t11 = 0;
  static int V1 = 0;
  V1 = analogRead(medirPulsoAl);
  if (V1 >= 1023) {
    t11 = millis();
    PT_WAIT_WHILE(pt, (millis()-t11) < TAR);
    V1 = analogRead(medirPulsoAl);
    while (V1 >= 1023) {
      digitalWrite(stepPinAl, HIGH);
      t1 = micros();
      PT_WAIT_WHILE(pt, (micros()-t1) <= Vel_Al);
      digitalWrite(stepPinAl, LOW);
      t1 = micros();
      PT_WAIT_WHILE(pt, (micros()-t1) <= Vel_Al);
      V1 = analogRead(medirPulsoAl);
    }
  }
  PT_END(pt);
}

// Similar implementación para los demás motores
void comprobarGa(struct pt *pt) {
  PT_BEGIN(pt);
  static long t2 = 0;
  static long t21 = 0;
  static int V2 = 0;
  V2 = analogRead(medirPulsoGa);
  if (V2 >= 1023) {
    t21 = millis();
    PT_WAIT_WHILE(pt, (millis()-t21) < TAR);
    V2 = analogRead(medirPulsoGa);
    while (V2 >= 1023) {
      digitalWrite(stepPinGa, HIGH);
      t2 = micros();
      PT_WAIT_WHILE(pt, (micros()-t2) <= Vel_Ga);
      digitalWrite(stepPinGa, LOW);
      t2 = micros();
      PT_WAIT_WHILE(pt, (micros()-t2) <= Vel_Ga);
      V2 = analogRead(medirPulsoGa);
    }
  }
  PT_END(pt);
}

// Repetir funciones similares para comprobarNi, comprobarIn y comprobarAs.
