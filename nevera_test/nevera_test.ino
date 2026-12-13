// PRUEBA DE CABLEADO - nevera Samsung (hibrido placa DA41-00022A + Arduino Uno + LCD Keypad Shield)
// No es el control definitivo: sirve para comprobar reles, sensores, puerta y compuerta.
//
// Botones:  ARRIBA/ABAJO = elegir rele   SELECT = encender/apagar el rele elegido
// Linea 1:  temperaturas  F=congelador  E=evaporador  R=nevera   (--- = sensor abierto o en corto)
// Linea 2:  P=entrada puerta (0/1)  C=reed compuerta (0/1)  rele elegido y estado
//
// Protecciones de la prueba:
//  - Compresor: bloqueado 7 min tras el arranque del Arduino y tras cada parada (Lnnn = segundos que faltan)
//  - Desescarche: se apaga solo a los 60 s.  Compuerta: se apaga sola a los 120 s.
//
// MODO BANCO: arrancar el Arduino con el boton IZQUIERDA pulsado quita el bloqueo del compresor.
//  Solo para probar reles con CN71 desenchufado. Se indica con una B al final de la linea 1.

#include <LiquidCrystal.h>
#include <avr/wdt.h>

LiquidCrystal lcd(8, 9, 4, 5, 6, 7);          // pines fijos del LCD Keypad Shield (D10 = luz, no tocar)

const byte N = 4;
const byte PIN_RELE[N]   = {2, 3, 11, 12};     // a las entradas de IC04: compresor, desescarche, compuerta, luz
const char* NOMBRE[N]    = {"Comp", "Desc", "Damp", "Luz "};
const unsigned long MAX_ON[N] = {0, 60000UL, 120000UL, 0};   // 0 = sin limite
const byte PIN_ZUMB  = 13;
const byte PIN_REED  = A4;                     // naranja CN30-4
const byte PIN_PUERTA = A5;                    // rojo    CN30-5
const byte PIN_NTC[3] = {A1, A2, A3};          // azul CN30-1, rosa CN30-2, amarillo CN30-3

const float R_PULLUP = 5000.0;                 // resistencias de 5 k (si las mides, pon aqui el valor real)
const float NTC_R0 = 5000.0, NTC_B = 3324.0;   // 502AT; se ajustara tras calibrar
const unsigned long BLOQUEO_COMP = 420000UL;   // 7 min

bool estado[N] = {false, false, false, false};
unsigned long tOn[N];
unsigned long tCompOff = 0;                    // instante de la ultima parada (o del arranque)
byte sel = 0;
bool modoBanco = false;                        // true = sin bloqueo del compresor (solo en banco)

int leerMedia(byte pin) {
  analogRead(pin);                             // se descarta la primera lectura tras cambiar de pin
  long s = 0;
  for (byte i = 0; i < 16; i++) s += analogRead(pin);
  return s / 16;
}

// Devuelve grados C, o -999 si el sensor esta abierto o en corto
float leerTemp(byte pin) {
  int a = leerMedia(pin);
  if (a < 15 || a > 1008) return -999;
  float r = R_PULLUP * a / (1023.0 - a);
  return 1.0 / (1.0 / 298.15 + log(r / NTC_R0) / NTC_B) - 273.15;
}

// 0 nada, 1 derecha, 2 arriba, 3 abajo, 4 izquierda, 5 select
byte leerBoton() {
  int a = analogRead(A0);
  if (a < 60)  return 1;
  if (a < 200) return 2;
  if (a < 400) return 3;
  if (a < 600) return 4;
  if (a < 850) return 5;
  return 0;
}

void ponRele(byte i, bool on) {
  if (i == 0 && on && !modoBanco && millis() - tCompOff < BLOQUEO_COMP) return;   // compresor bloqueado
  if (i == 0 && !on && estado[0]) tCompOff = millis();
  estado[i] = on;
  tOn[i] = millis();
  digitalWrite(PIN_RELE[i], on ? HIGH : LOW);
}

void pintaTemp(char letra, float t) {
  lcd.print(letra);
  if (t < -900) { lcd.print("--- "); return; }
  int v = (int)round(t);
  char buf[5];
  snprintf(buf, sizeof(buf), "%+03d ", v);     // p.ej. -18, +05
  lcd.print(buf);
}

void setup() {
  for (byte i = 0; i < N; i++) { digitalWrite(PIN_RELE[i], LOW); pinMode(PIN_RELE[i], OUTPUT); }
  pinMode(PIN_ZUMB, OUTPUT);
  pinMode(PIN_REED, INPUT_PULLUP);
  pinMode(PIN_PUERTA, INPUT_PULLUP);
  Serial.begin(9600);
  lcd.begin(16, 2);
  lcd.print("Prueba nevera");
  delay(1000);
  if (leerBoton() == 4) {                      // IZQUIERDA pulsado al arrancar
    modoBanco = true;
    lcd.setCursor(0, 1);
    lcd.print("MODO BANCO");
    delay(1500);
  }
  lcd.clear();
  tCompOff = millis();
  wdt_enable(WDTO_2S);
}

void loop() {
  wdt_reset();
  static byte botonAnt = 0;
  static unsigned long tPinta = 0, tSerie = 0;

  byte b = leerBoton();
  if (b != botonAnt) {
    delay(30);                                  // antirrebote
    if (leerBoton() == b) {
      if (b == 2) sel = (sel + N - 1) % N;
      if (b == 3) sel = (sel + 1) % N;
      if (b == 5) { ponRele(sel, !estado[sel]); digitalWrite(PIN_ZUMB, HIGH); delay(40); digitalWrite(PIN_ZUMB, LOW); }
      botonAnt = b;
    }
  }

  for (byte i = 0; i < N; i++)                  // apagado automatico de seguridad
    if (estado[i] && MAX_ON[i] && millis() - tOn[i] > MAX_ON[i]) ponRele(i, false);

  if (millis() - tPinta > 500) {
    tPinta = millis();
    float tf = leerTemp(PIN_NTC[0]), te = leerTemp(PIN_NTC[1]), tr = leerTemp(PIN_NTC[2]);
    lcd.setCursor(0, 0);
    pintaTemp('F', tf); pintaTemp('E', te); pintaTemp('R', tr);
    lcd.print(modoBanco ? 'B' : ' ');
    lcd.setCursor(0, 1);
    lcd.print('P'); lcd.print(digitalRead(PIN_PUERTA));
    lcd.print(" C"); lcd.print(digitalRead(PIN_REED));
    lcd.print(' '); lcd.print(NOMBRE[sel]); lcd.print(':');
    unsigned long desde = millis() - tCompOff;
    if (sel == 0 && !estado[0] && !modoBanco && desde < BLOQUEO_COMP) {
      char buf[6];
      snprintf(buf, sizeof(buf), "L%03u ", (unsigned)((BLOQUEO_COMP - desde) / 1000));
      lcd.print(buf);
    } else lcd.print(estado[sel] ? "ON   " : "OFF  ");

    if (millis() - tSerie > 2000) {             // datos para calibrar, por el monitor serie a 9600
      tSerie = millis();
      Serial.print("ADC F/E/R: ");
      for (byte i = 0; i < 3; i++) { Serial.print(leerMedia(PIN_NTC[i])); Serial.print(' '); }
      Serial.print(" T: "); Serial.print(tf); Serial.print(' '); Serial.print(te); Serial.print(' '); Serial.print(tr);
      Serial.print("  puerta="); Serial.print(digitalRead(PIN_PUERTA));
      Serial.print(" reed="); Serial.println(digitalRead(PIN_REED));
    }
  }
}
