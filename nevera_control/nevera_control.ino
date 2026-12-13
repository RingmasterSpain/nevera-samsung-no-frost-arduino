// CONTROL PRELIMINAR v0.2 - nevera Samsung (hibrido placa DA41-00022A + Arduino Uno + LCD Keypad Shield)
// Escrito el 13/12/2026 para dejar la nevera funcionando sola unas horas. Sensores SIN calibrar.
//
// Que hace:
//  - Compresor: segun el congelador (consigna -18, margen +-2) y, si la nevera pasa de 5 C, tambien por la nevera.
//    Minimo 10 min parado (tambien al arrancar el Arduino) y minimo 10 min en marcha.
//  - Compuerta: el motor gira siempre igual y el reed da un pulso por vuelta (~12 s). Se usan 4 paradas:
//    0 y 2 = en el pulso, 1 y 3 = media vuelta despues. El programa NO sabe cual abre: lo deduce mirando si la
//    nevera se enfria con el compresor en marcha (ventanas de 8 min) y recuerda que paradas enfrian (+) y cuales no (-).
//  - Desescarche: cada 8 h de compresor; resistencia hasta +10 C en el evaporador o 25 min como maximo; 5 min de goteo.
//  - Registro: cada 10 min guarda un dato en la EEPROM (unas 21 h) y lo envia por el puerto serie (9600).
//    Enviar la letra L por el puerto serie vuelca el registro completo.
//  - La luz queda apagada (interruptor de puerta sin conectar).
//
// Pantalla, linea 1: F congelador, E evaporador, R nevera (--- = sensor averiado)
// Pantalla, linea 2: C1/C0 compresor, DF desescarche, GT goteo | Pn parada | +/-/? enfria, no enfria, sin saber
//                    | A/C quiere abrir o cerrar | nNN arranques | fallos: F E R (sensores) D (compuerta)
// Boton DERECHA mantenido: periodo de la compuerta, movimientos, minutos de compresor y desescarches.

#include <LiquidCrystal.h>
#include <EEPROM.h>
#include <avr/wdt.h>

LiquidCrystal lcd(8, 9, 4, 5, 6, 7);

const byte PIN_COMP = 2, PIN_DESC = 3, PIN_DAMP = 11, PIN_LUZ = 12, PIN_ZUMB = 13;
const byte PIN_REED = A4;
const byte PIN_NTC[3] = {A1, A2, A3};          // congelador, evaporador, nevera

const float R_PULLUP = 5000.0, NTC_R0 = 5000.0, NTC_B = 3324.0;

// ---- Consignas ----
const float SET_F = -18.0, HIS_F = 2.0;        // congelador: marcha a -16, paro a -20
const float SET_R = 3.0, HIS_R = 1.0;          // nevera: abrir a 4, cerrar a 2
const float R_PIDE_COMP = 5.0;                 // la nevera arranca el compresor por encima de esto
const float F_MIN_POR_NEVERA = -22.0;          // ...pero sin bajar el congelador de aqui
const float R_ANTIHIELO = 0.0;                 // nevera bajo cero: no arrancar el compresor (salvo congelador caliente)

const unsigned long MIN_OFF = 600000UL, MIN_ON = 600000UL;      // 10 min
const unsigned long EMERG_ON = 1200000UL, EMERG_OFF = 1200000UL; // sin sensor de congelador: 20 min si / 20 min no

// ---- Desescarche ----
const unsigned int DESC_CADA_MIN = 480;        // minutos de compresor entre desescarches
const float DESC_FIN_TEMP = 10.0;
const unsigned long DESC_PAUSA = 5000UL, DESC_MAX = 1500000UL, DESC_MAX_SIN_SENSOR = 720000UL, GOTEO = 300000UL;

// ---- Compuerta ----
const unsigned long ASIENTO = 120000UL, VENTANA = 480000UL;     // 2 min de espera + 8 min de medida
const float D_ENFRIA = -0.25, D_NO_ENFRIA = -0.08;              // cambio de la nevera en la ventana
const unsigned long DAMP_TIMEOUT = 30000UL;

// ---- EEPROM ----
const unsigned int MAGIC = 0x4E31;
const int EE_MAGIC = 0, EE_HEAD = 2, EE_CNT = 3, EE_SEQ = 4, EE_COMPMIN = 6, EE_NDESC = 8, EE_LOG = 16;
const byte LOG_N = 126;
struct Reg { unsigned int seq; int8_t f, e, r; byte flags, marcha, mov; };   // 8 bytes

// ---- Estado ----
float temp[3] = {0, 0, 0};
bool fallo[3] = {true, true, true}, iniciado[3] = {false, false, false};
byte malas[3] = {0, 0, 0};

bool compOn = false;
unsigned long tCompCambio = 0;
unsigned int arranques = 0, compMin = 0, nDesc = 0, seq = 0;
byte arrInt = 0, marchaInt = 0, movInt = 0, logHead = 0, logCnt = 0;
bool primerReg = true;

enum { NORMAL, D_ESPERA, D_CALOR, D_GOTEO };
byte fase = NORMAL;
unsigned long tFase = 0;

enum { D_QUIETO, D_BUSCA_PULSO, D_TIEMPO };
byte dEst = D_QUIETO, pos = 0, pasos = 0, contra = 0;
byte clase[4] = {0, 0, 0, 0};                  // 0 sin saber, 1 enfria, 2 no enfria
bool posConocida = false, vistoAlto = false, falloDamp = false, quiereAbierta = true, flipPend = false;
unsigned long tDamp = 0, tDampFin = 0, durTiempo = 0, periodo = 12000UL;
unsigned int movimientos = 0;

bool reedEstable = true, reedUlt = true;
byte reedCnt = 0;
unsigned long tReed = 0;

byte evalFase = 0;
unsigned long tEval = 0;
float rIni = 0;

// ---------- Utilidades ----------
void evt(const __FlashStringHelper* m) {
  Serial.print(F("EVT,")); Serial.print(millis() / 1000); Serial.print(','); Serial.println(m);
}

float leerTemp(byte pin) {
  analogRead(pin);                             // se descarta la primera lectura tras cambiar de pin
  long s = 0;
  for (byte i = 0; i < 32; i++) s += analogRead(pin);
  int a = s / 32;
  if (a < 15 || a > 1008) return -999;
  float r = R_PULLUP * a / (1023.0 - a);
  float t = 1.0 / (1.0 / 298.15 + log(r / NTC_R0) / NTC_B) - 273.15;
  if (t < -45 || t > 60) return -999;
  return t;
}

void leerSensores() {
  for (byte i = 0; i < 3; i++) {
    float t = leerTemp(PIN_NTC[i]);
    if (t < -900) {
      if (malas[i] < 250) malas[i]++;
      if (malas[i] >= 5) fallo[i] = true;
    } else {
      malas[i] = 0; fallo[i] = false;
      temp[i] = iniciado[i] ? temp[i] + 0.2 * (t - temp[i]) : t;
      iniciado[i] = true;
    }
  }
}

void leerReed() {                              // antirrebote de unos 40 ms
  if (millis() - tReed < 10) return;
  tReed = millis();
  bool r = digitalRead(PIN_REED);
  if (r == reedUlt) { if (reedCnt < 3) reedCnt++; else reedEstable = r; }
  else { reedCnt = 0; reedUlt = r; }
}

// ---------- Compresor ----------
void setComp(bool on) {
  if (on == compOn) return;
  if (on && fase != NORMAL) return;
  compOn = on;
  digitalWrite(PIN_COMP, on ? HIGH : LOW);
  tCompCambio = millis();
  if (on) { arranques++; if (arrInt < 15) arrInt++; evt(F("compresor ON")); } else evt(F("compresor OFF"));
}

void controlComp() {
  if (fase != NORMAL) { setComp(false); return; }
  unsigned long d = millis() - tCompCambio;
  bool quiere;
  if (fallo[0]) {
    quiere = compOn ? (d < EMERG_ON) : (d >= EMERG_OFF);
    if (quiere && !compOn) setComp(true);
    if (!quiere && compOn) setComp(false);
    return;
  }
  bool pideF = compOn ? (temp[0] > SET_F - HIS_F) : (temp[0] > SET_F + HIS_F);
  bool pideR = !fallo[2] && temp[0] > F_MIN_POR_NEVERA && (compOn ? (temp[2] > SET_R) : (temp[2] > R_PIDE_COMP));
  quiere = pideF || pideR;
  if (!fallo[2] && temp[2] < R_ANTIHIELO && temp[0] < SET_F + 6.0) quiere = false;
  if (quiere && !compOn && d >= MIN_OFF) setComp(true);
  if (!quiere && compOn && d >= MIN_ON) setComp(false);
}

// ---------- Desescarche ----------
void guardaCabecera() {
  EEPROM.put(EE_COMPMIN, compMin);
  EEPROM.put(EE_NDESC, nDesc);
}

void descTarea() {
  switch (fase) {
    case NORMAL:
      if (compMin >= DESC_CADA_MIN && (!compOn || millis() - tCompCambio >= MIN_ON)) {
        setComp(false); fase = D_ESPERA; tFase = millis(); evt(F("desescarche: inicio"));
      }
      break;
    case D_ESPERA:
      if (millis() - tFase >= DESC_PAUSA) {
        if (!compOn) digitalWrite(PIN_DESC, HIGH);
        fase = D_CALOR; tFase = millis();
      }
      break;
    case D_CALOR: {
      unsigned long mx = fallo[1] ? DESC_MAX_SIN_SENSOR : DESC_MAX;
      if ((!fallo[1] && temp[1] >= DESC_FIN_TEMP) || millis() - tFase >= mx) {
        digitalWrite(PIN_DESC, LOW);
        fase = D_GOTEO; tFase = millis();
        nDesc++; compMin = 0; guardaCabecera();
        evt(F("desescarche: fin de resistencia"));
      }
      break;
    }
    case D_GOTEO:
      if (millis() - tFase >= GOTEO) { fase = NORMAL; evt(F("desescarche: terminado")); }
      break;
  }
}

// ---------- Compuerta ----------
void evalReset() { evalFase = 0; tEval = millis(); }

void dampInicia() {
  if (dEst != D_QUIETO) return;
  digitalWrite(PIN_DAMP, HIGH);
  tDamp = millis(); vistoAlto = false;
  movimientos++; if (movInt < 15) movInt++;
  if (!posConocida || (pos & 1)) dEst = D_BUSCA_PULSO;      // siempre se intenta con el reed
  else { dEst = D_TIEMPO; durTiempo = periodo / 2; }
  evalReset();
}

void dampFin(bool porPulso) {
  digitalWrite(PIN_DAMP, LOW);
  unsigned long dur = millis() - tDamp;
  if (porPulso) falloDamp = false;
  if (dEst == D_BUSCA_PULSO && !porPulso) {    // no llego el pulso: posicion desconocida, se reintenta mas tarde
    posConocida = false; pasos = 0;
  } else if (!posConocida) {
    pos = 0; posConocida = true;
  } else {
    if (porPulso && (pos & 1)) {               // media vuelta por tiempo + resto hasta el pulso = vuelta entera
      unsigned long p = periodo / 2 + dur;
      if (p >= 9000UL && p <= 16000UL) periodo = (periodo * 3 + p) / 4;
    }
    pos = (pos + 1) & 3;
  }
  dEst = D_QUIETO; tDampFin = millis(); contra = 0;
  if (pasos) pasos--;
  evalReset();
  Serial.print(F("EVT,")); Serial.print(millis() / 1000);
  Serial.print(F(",compuerta en parada ")); Serial.print(pos);
  Serial.print(porPulso ? F(" (pulso) ") : F(" (tiempo) ")); Serial.print(dur);
  Serial.print(F(" ms, periodo ")); Serial.println(periodo);
}

void dampTarea() {
  if (dEst == D_BUSCA_PULSO) {
    if (reedEstable) vistoAlto = true;
    if (vistoAlto && !reedEstable) dampFin(true);
    else if (millis() - tDamp > DAMP_TIMEOUT) { falloDamp = true; evt(F("FALLO compuerta: sin pulso del reed")); dampFin(false); }
  } else if (dEst == D_TIEMPO) {
    if (millis() - tDamp >= durTiempo) dampFin(false);
  } else if ((pasos || !posConocida) && millis() - tDampFin > (falloDamp ? 300000UL : 2000UL)) {   // tras un fallo, reintento a los 5 min
    dampInicia();
  }
}

// Decide cuantas paradas avanzar. sondear = probar la siguiente aunque no se sepa si es buena.
void planifica(bool sondear) {
  if (!posConocida || dEst != D_QUIETO || pasos) return;
  byte deseada = quiereAbierta ? 1 : 2;
  if (clase[pos] == deseada) return;
  for (byte k = 1; k < 4; k++) if (clase[(pos + k) & 3] == deseada) { pasos = k; return; }
  if (sondear && clase[pos] != 0) pasos = 1;
}

void actualizaQuiere() {
  if (fallo[2]) return;
  bool q = quiereAbierta;
  if (temp[2] > SET_R + HIS_R) q = true;
  else if (temp[2] < SET_R - HIS_R) q = false;
  if (q != quiereAbierta) {
    quiereAbierta = q; flipPend = true; contra = 0;
    evt(q ? F("nevera pide ABRIR") : F("nevera pide CERRAR"));
  }
}

void decide(byte c) {
  Serial.print(F("EVT,")); Serial.print(millis() / 1000);
  Serial.print(F(",ventana parada ")); Serial.print(pos);
  Serial.print(F(" cambio nevera ")); Serial.print(temp[2] - rIni);
  Serial.println(c == 1 ? F(" -> ENFRIA") : (c == 2 ? F(" -> NO ENFRIA") : F(" -> dudoso")));
  if (c == 0) return;
  if (clase[pos] != 0 && clase[pos] != c) { if (++contra < 2) return; }
  contra = 0;
  clase[pos] = c;
  planifica(true);
}

void evalTarea() {
  bool cond = compOn && fase == NORMAL && dEst == D_QUIETO && !pasos && posConocida && !fallo[2];
  if (!cond) { evalReset(); return; }
  if (evalFase == 0) {
    if (millis() - tEval >= ASIENTO) { evalFase = 1; tEval = millis(); rIni = temp[2]; }
  } else if (millis() - tEval >= VENTANA) {
    float d = temp[2] - rIni;
    byte c = d <= D_ENFRIA ? 1 : (d >= D_NO_ENFRIA ? 2 : 0);
    decide(c);
    tEval = millis(); rIni = temp[2];
  }
}

// ---------- Registro ----------
int8_t medio(byte i) {
  if (fallo[i]) return -128;
  float v = temp[i] * 2.0;
  if (v > 127) v = 127; if (v < -127) v = -127;
  return (int8_t)round(v);
}

void imprimeReg(const Reg& g) {
  Serial.print(F("LOG,")); Serial.print(g.seq); Serial.print(',');
  if (g.f == -128) Serial.print(F("NA")); else Serial.print(g.f / 2.0, 1); Serial.print(',');
  if (g.e == -128) Serial.print(F("NA")); else Serial.print(g.e / 2.0, 1); Serial.print(',');
  if (g.r == -128) Serial.print(F("NA")); else Serial.print(g.r / 2.0, 1); Serial.print(',');
  Serial.print(g.flags & 1); Serial.print(',');                 // compresor
  Serial.print((g.flags >> 1) & 1); Serial.print(',');          // desescarche
  Serial.print((g.flags >> 2) & 3); Serial.print(',');          // parada
  Serial.print((g.flags >> 5) & 3); Serial.print(',');          // clase 0/1/2
  Serial.print((g.flags >> 4) & 1); Serial.print(',');          // quiere abierta
  Serial.print(g.marcha & 15); Serial.print(',');               // min de compresor en el intervalo
  Serial.print(g.marcha >> 4); Serial.print(',');               // arranques en el intervalo
  Serial.print(g.mov & 15); Serial.print(',');                  // movimientos de compuerta
  Serial.print((g.flags >> 7) & 1); Serial.print(',');          // algun fallo
  Serial.println((g.mov >> 7) & 1);                             // 1 = primer dato tras un arranque
}

void guardaReg() {
  Reg g;
  g.seq = seq++;
  g.f = medio(0); g.e = medio(1); g.r = medio(2);
  bool hayFallo = fallo[0] || fallo[1] || fallo[2] || falloDamp;
  g.flags = (compOn ? 1 : 0) | (fase != NORMAL ? 2 : 0) | (pos << 2) | (quiereAbierta ? 16 : 0) | (clase[pos] << 5) | (hayFallo ? 128 : 0);
  g.marcha = (marchaInt > 15 ? 15 : marchaInt) | (arrInt << 4);
  g.mov = movInt | (falloDamp ? 0x40 : 0) | (primerReg ? 0x80 : 0);
  EEPROM.put(EE_LOG + (int)logHead * 8, g);
  logHead = (logHead + 1) % LOG_N;
  if (logCnt < LOG_N) logCnt++;
  EEPROM.update(EE_HEAD, logHead); EEPROM.update(EE_CNT, logCnt);
  EEPROM.put(EE_SEQ, seq);
  guardaCabecera();
  imprimeReg(g);
  marchaInt = 0; arrInt = 0; movInt = 0; primerReg = false;
}

void vuelcaLog() {
  Serial.println(F("VOLCADO,seq,F,E,R,comp,desc,parada,clase,abrir,minComp,arranques,movComp,fallo,arranqueArduino"));
  for (byte i = 0; i < logCnt; i++) {
    wdt_reset();
    Reg g;
    EEPROM.get(EE_LOG + (int)((logHead + LOG_N - logCnt + i) % LOG_N) * 8, g);
    imprimeReg(g);
  }
  Serial.println(F("FIN VOLCADO"));
}

void estadoSerie() {
  Serial.print(F("S,")); Serial.print(millis() / 1000); Serial.print(',');
  for (byte i = 0; i < 3; i++) { if (fallo[i]) Serial.print(F("NA")); else Serial.print(temp[i], 2); Serial.print(','); }
  Serial.print(compOn); Serial.print(','); Serial.print(fase); Serial.print(',');
  Serial.print(pos); Serial.print(','); Serial.print(clase[pos]); Serial.print(',');
  Serial.print(quiereAbierta); Serial.print(','); Serial.print(reedEstable); Serial.print(',');
  Serial.print(arranques); Serial.print(','); Serial.println(compMin);
}

// ---------- Pantalla ----------
void pintaTemp(char letra, byte i) {
  lcd.print(letra);
  if (fallo[i]) { lcd.print(F("--- ")); return; }
  char buf[5];
  snprintf(buf, sizeof(buf), "%+03d ", (int)round(temp[i]));
  lcd.print(buf);
}

void pinta() {
  char buf[17];
  lcd.setCursor(0, 0);
  if (analogRead(A0) < 60) {                   // boton DERECHA: pagina de datos
    snprintf(buf, sizeof(buf), "Per%5lums M%03u  ", periodo, movimientos % 1000);
    lcd.print(buf);
    lcd.setCursor(0, 1);
    snprintf(buf, sizeof(buf), "Comp%4um Des%02u  ", compMin, nDesc % 100);
    lcd.print(buf);
    return;
  }
  pintaTemp('F', 0); pintaTemp('E', 1); pintaTemp('R', 2); lcd.print(' ');
  lcd.setCursor(0, 1);
  const char* est = fase == D_GOTEO ? "GT" : (fase != NORMAL ? "DF" : (compOn ? "C1" : "C0"));
  char err[5]; byte n = 0;
  if (fallo[0]) err[n++] = 'F';
  if (fallo[1]) err[n++] = 'E';
  if (fallo[2]) err[n++] = 'R';
  if (falloDamp) err[n++] = 'D';
  if (n == 0) { err[0] = 'o'; err[1] = 'k'; n = 2; }
  err[n] = 0;
  char cc = clase[pos] == 1 ? '+' : (clase[pos] == 2 ? '-' : '?');
  snprintf(buf, sizeof(buf), "%s P%d%c%c n%02u %-4s", est, pos, cc, quiereAbierta ? 'A' : 'C', arranques % 100, err);
  lcd.print(buf);
}

// ---------- Arranque ----------
void setup() {
  const byte salidas[5] = {PIN_COMP, PIN_DESC, PIN_DAMP, PIN_LUZ, PIN_ZUMB};
  for (byte i = 0; i < 5; i++) { digitalWrite(salidas[i], LOW); pinMode(salidas[i], OUTPUT); }
  pinMode(PIN_REED, INPUT_PULLUP);
  Serial.begin(9600);
  lcd.begin(16, 2);
  lcd.print(F("Nevera v0.2"));
  digitalWrite(PIN_ZUMB, HIGH); delay(80); digitalWrite(PIN_ZUMB, LOW);

  unsigned int m; EEPROM.get(EE_MAGIC, m);
  if (m != MAGIC) {
    EEPROM.put(EE_MAGIC, MAGIC);
    EEPROM.update(EE_HEAD, 0); EEPROM.update(EE_CNT, 0);
    EEPROM.put(EE_SEQ, (unsigned int)0); EEPROM.put(EE_COMPMIN, (unsigned int)0); EEPROM.put(EE_NDESC, (unsigned int)0);
  }
  logHead = EEPROM.read(EE_HEAD); logCnt = EEPROM.read(EE_CNT);
  if (logHead >= LOG_N || logCnt > LOG_N) { logHead = 0; logCnt = 0; }
  EEPROM.get(EE_SEQ, seq); EEPROM.get(EE_COMPMIN, compMin); EEPROM.get(EE_NDESC, nDesc);
  if (compMin > 2000) compMin = 0;

  delay(800);
  leerSensores();
  reedUlt = reedEstable = digitalRead(PIN_REED);
  tCompCambio = millis(); tDampFin = millis(); evalReset();
  Serial.print(F("ARRANQUE nevera_control v0.2, datos guardados: ")); Serial.println(logCnt);
  lcd.clear();
  wdt_enable(WDTO_2S);
}

void loop() {
  wdt_reset();
  static unsigned long t2s = 0, t1s = 0, tMin = 0, tLog = 0, tEst = 0;
  unsigned long ahora = millis();

  leerReed();
  dampTarea();

  if (digitalRead(PIN_DESC) && (compOn || fase != D_CALOR)) digitalWrite(PIN_DESC, LOW);   // seguridad resistencia

  if (Serial.available()) { char c = Serial.read(); if (c == 'L' || c == 'l') vuelcaLog(); }

  if (ahora - t2s >= 2000) {
    t2s = ahora;
    leerSensores();
    actualizaQuiere();
    descTarea();
    controlComp();
    evalTarea();
    if (flipPend && dEst == D_QUIETO && !pasos && posConocida) { planifica(true); flipPend = false; }
    else planifica(false);
  }
  if (ahora - t1s >= 1000) { t1s = ahora; pinta(); }
  if (ahora - tMin >= 60000UL) { tMin = ahora; if (compOn) { compMin++; marchaInt++; } }
  if (ahora - tEst >= 10000UL) { tEst = ahora; estadoSerie(); }
  if (ahora - tLog >= 600000UL || (primerReg && ahora > 20000UL)) { tLog = ahora; guardaReg(); }
}
