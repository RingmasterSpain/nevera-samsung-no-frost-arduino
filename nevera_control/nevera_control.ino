// CONTROL PRELIMINAR v0.6 - nevera Samsung (hibrido placa DA41-00022A + Arduino Uno + LCD Keypad Shield)
// Escrito el 13/12/2026 para dejar la nevera funcionando sola unas horas. Sensores SIN calibrar.
//
// Que hace:
//  - Compresor: segun el congelador (consigna -18, margen +-2) y, si la nevera pasa de 5 C, tambien por la nevera.
//    Minimo 10 min parado (tambien al arrancar el Arduino) y minimo 10 min en marcha.
//  - Compuerta: el motor gira siempre igual y el reed da un pulso por vuelta (~12 s). Se usan 4 paradas:
//    0 y 2 = en el pulso, 1 y 3 = media vuelta despues. El programa NO sabe cual abre: lo deduce mirando si la
//    nevera se enfria con el compresor en marcha (ventanas de 8 min) y recuerda que paradas enfrian (+) y cuales no (-).
//  - Desescarche: cada 8 h de compresor; resistencia hasta +15 C en el evaporador o 45 min como maximo (150 W); 5 min de goteo.
//  - Registro: cada 10 min guarda un dato en la EEPROM (unas 21 h) y lo envia por el puerto serie (9600).
//    Enviar la letra L por el puerto serie vuelca el registro completo.
//  - Ordenes por el puerto serie (v0.3): D fuerza un desescarche, X lo corta, R n / F n cambian la consigna de
//    nevera (2 a 8) y congelador (-24 a -14) y la guardan, ? muestra la configuracion.
//  - v0.5: la resistencia de desescarche esta cortada (medida el 13/12/2026, 4,6 Mohm). Mientras no se monte la
//    nueva, el desescarche automatico NO se hace (no pararia el hielo y solo pararia el compresor). compMin sigue
//    contando: son los minutos de compresor sin desescarchar. Orden H 1 = hay resistencia, H 0 = no hay (se guarda).
//    La orden D sigue activando el rele, para probar la resistencia nueva. Avisa (AVISO) cada 24 h de compresor sin
//    desescarche y cuando una parada de la compuerta que enfriaba deja de enfriar con el congelador frio (hielo).
//  - v0.6: resistencia nueva de 150 W (16/12/2026): desescarche hasta 45 min (25 sin sonda de evaporador).
//    Compuerta con solo dos paradas medidas a la vista: cerrada en el pulso del reed y abierta 4,3 s despues.
//    Modo manual de la compuerta para ajustarla viendola: M 1 entra (la compuerta deja de moverse sola), J n mueve el
//    motor n ms, J 0 lo mueve hasta el pulso del reed; cada parada dice los ms de motor desde el ultimo pulso. M 0 sale.
//  - v0.6: orden T n: prueba la resistencia n minutos (1-10) aunque el evaporador este caliente; corta a +35 C.
//  - v0.6: interruptor de puerta en A5: avisa por el puerto serie y enciende la luz interior (5 min como mucho).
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
const byte PIN_REED = A4, PIN_PUERTA = A5;
const bool PUERTA_ABIERTA = LOW;               // el interruptor cierra a masa al abrir la puerta (a comprobar)
const unsigned long PUERTA_LUZ = 300000UL;     // la luz interior se apaga a los 5 min aunque siga abierta
const byte PIN_NTC[3] = {A1, A2, A3};          // congelador, evaporador, nevera

const float R_PULLUP = 5000.0;

// ---- Consignas ----
float SET_F = -18.0; const float HIS_F = 2.0;        // congelador: marcha a -16, paro a -20
float SET_R = 3.0; const float HIS_R = 1.0;          // nevera: abrir a 4, cerrar a 2
#define R_PIDE_COMP (SET_R + 2.0)              // la nevera arranca el compresor por encima de esto
#define F_MIN_POR_NEVERA (SET_F - 4.0)         // ...pero sin bajar el congelador de aqui
const float R_ANTIHIELO = 0.0;                 // nevera bajo cero: no arrancar el compresor (salvo congelador caliente)

const unsigned long MIN_OFF = 600000UL, MIN_ON = 600000UL;      // 10 min
const unsigned long EMERG_ON = 1200000UL, EMERG_OFF = 1200000UL; // sin sensor de congelador: 20 min si / 20 min no

// ---- Desescarche ----
const unsigned int DESC_CADA_MIN = 480;        // minutos de compresor entre desescarches
const float DESC_FIN_TEMP = 15.0;              // 15 C: la resistencia pasa junto al tubo de la sonda (16/12/2026)
const unsigned long DESC_PAUSA = 5000UL, DESC_MAX = 2700000UL, DESC_MAX_SIN_SENSOR = 1500000UL, GOTEO = 300000UL;

// ---- Compuerta ----
const unsigned long ASIENTO = 120000UL, VENTANA = 480000UL;     // 2 min de espera + 8 min de medida
const float D_ENFRIA = -0.25, D_NO_ENFRIA = -0.08;              // cambio de la nevera en la ventana
const unsigned long DAMP_TIMEOUT = 30000UL;

// ---- EEPROM ----
const unsigned int MAGIC = 0x4E31;
const int EE_MAGIC = 0, EE_HEAD = 2, EE_CNT = 3, EE_SEQ = 4, EE_COMPMIN = 6, EE_NDESC = 8, EE_SETR = 10, EE_SETF = 11, EE_RESIST = 12, EE_LOG = 16;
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
bool primerReg = true, descForzado = false;
bool hayResist = false;                       // false: resistencia averiada, sin desescarche automatico
unsigned int avisoHielo = 0;

enum { NORMAL, D_ESPERA, D_CALOR, D_GOTEO };
byte fase = NORMAL;
unsigned long tFase = 0, tResOn = 0;
float fIniDesc = 0, eIniDesc = 0;
bool subeVisto = false;

enum { D_QUIETO, D_BUSCA_PULSO, D_TIEMPO, D_JOG };
bool manual = false, jogPulso = false;
unsigned long tJog = 0, tJogIni = 0, durJog = 0, msBase = 0, msPulso = 0;     // msPulso: ms de motor desde el ultimo pulso
byte dEst = D_QUIETO, pos = 0, pasos = 0, contra = 0;
byte clase[4] = {2, 1, 0, 0};                  // parada 0 = cerrada (no enfria), 1 = abierta (enfria)
const unsigned long ABRE_MS = 4300UL;          // abierta del todo: 4,3 s de motor tras el pulso (comprobado a la vista el 16/12/2026)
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

// Tabla de la sonda 502AT del manual de servicio Samsung SR-L39 (pag. 24); 25 C = 5000 ohm nominal.
const int8_t NTC_T[] PROGMEM = { -35, -30, -25, -20, -15, -10, -5, 0, 4, 12, 25, 44};
const unsigned long NTC_OHM[] PROGMEM = {68150, 52840, 41190, 32430, 25650, 20408, 16430, 13290, 11250, 8166, 5000, 2593};

float tempDeR(float r) {                       // interpola en la tabla (lineal en el logaritmo de la resistencia)
  byte i = 0;
  while (i < 10 && r < pgm_read_dword(&NTC_OHM[i + 1])) i++;
  float r1 = pgm_read_dword(&NTC_OHM[i]), r2 = pgm_read_dword(&NTC_OHM[i + 1]);
  float t1 = (int8_t)pgm_read_byte(&NTC_T[i]), t2 = (int8_t)pgm_read_byte(&NTC_T[i + 1]);
  return t1 + (t2 - t1) * log(r1 / r) / log(r1 / r2);
}

float leerTemp(byte pin) {
  analogRead(pin);                             // se descarta la primera lectura tras cambiar de pin
  long s = 0;
  for (byte i = 0; i < 32; i++) s += analogRead(pin);
  int a = s / 32;
  if (a < 15 || a > 1008) return -999;
  float r = R_PULLUP * a / (1023.0 - a);
  float t = tempDeR(r);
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

bool prueba = false;                           // orden T n: prueba de la resistencia n minutos aunque el evaporador este caliente
unsigned long durPrueba = 0;
void descTarea() {
  switch (fase) {
    case NORMAL:
      if (descForzado || (hayResist && compMin >= DESC_CADA_MIN && (!compOn || millis() - tCompCambio >= MIN_ON))) {
        descForzado = false;
        setComp(false); fase = D_ESPERA; tFase = millis(); evt(F("desescarche: inicio"));
      }
      break;
    case D_ESPERA:
      if (millis() - tFase >= DESC_PAUSA) {
        fase = D_CALOR; tFase = millis(); tResOn = millis();
        fIniDesc = temp[0]; eIniDesc = temp[1]; subeVisto = false;
        if (!compOn) digitalWrite(PIN_DESC, HIGH);
        evt(F("desescarche: resistencia ON"));
      }
      break;
    case D_CALOR: {
      unsigned long dur = millis() - tFase;
      unsigned long mx = fallo[1] ? DESC_MAX_SIN_SENSOR : DESC_MAX;
      // Salvaguardas: termina si CUALQUIERA de las dos sondas del congelador llega a +10 (por si estan cambiadas),
      // y corta si a los 8 min ninguna ha subido 2 grados (resistencia o sonda averiada) o si fallan las dos.
      float lim = prueba ? 35.0 : DESC_FIN_TEMP;   // en la prueba solo corta por seguridad a +35 C
      if (prueba) mx = durPrueba;
      bool finTemp = (!fallo[1] && temp[1] >= lim) || (!fallo[0] && temp[0] >= lim);
      if (!fallo[1] && temp[1] < eIniDesc) eIniDesc = temp[1];     // la subida se mide desde el minimo
      if (!fallo[0] && temp[0] < fIniDesc) fIniDesc = temp[0];
      if ((!fallo[1] && temp[1] >= eIniDesc + 2.0) || (!fallo[0] && temp[0] >= fIniDesc + 2.0)) subeVisto = true;
      bool noSube = dur >= 480000UL && !subeVisto;
      bool sinSondas = fallo[0] && fallo[1] && dur >= 60000UL;
      if (finTemp || dur >= mx || noSube || sinSondas) {
        digitalWrite(PIN_DESC, LOW);
        if (prueba) {                            // la prueba no cuenta como desescarche ni pasa por el goteo
          prueba = false; fase = NORMAL;
          Serial.print(F("EVT,")); Serial.print(millis() / 1000); Serial.print(F(",prueba resistencia: fin, evaporador "));
          Serial.print(temp[1]); Serial.print(F(" (al empezar ")); Serial.print(eIniDesc); Serial.println(F(")"));
          break;
        }
        fase = D_GOTEO; tFase = millis();
        if (hayResist) compMin = 0;              // sin resistencia el contador sigue: mide el tiempo sin desescarchar
        if (noSube) evt(F("FALLO desescarche: ninguna sonda sube en 8 min, resistencia cortada"));
        else if (sinSondas) evt(F("FALLO desescarche: sin sondas, resistencia cortada"));
        else { nDesc++; evt(finTemp ? F("desescarche: fin de resistencia por temperatura") : F("desescarche: fin de resistencia por TIEMPO MAXIMO")); }
        guardaCabecera();
      }
      break;
    }
    case D_GOTEO:
      if (millis() - tFase >= GOTEO) { fase = NORMAL; evt(F("desescarche: terminado")); }
      break;
  }
}

// ---------- Puerta ----------
bool puertaAb = false, puertaUlt = false;
byte puertaCnt = 0;
unsigned long tPuerta = 0, tPuertaLee = 0;
void puertaTarea() {                           // antirrebote de unos 150 ms
  if (millis() - tPuertaLee < 50) return;
  tPuertaLee = millis();
  bool ab = digitalRead(PIN_PUERTA) == PUERTA_ABIERTA;
  if (ab == puertaUlt) { if (puertaCnt < 3) puertaCnt++; } else { puertaCnt = 0; puertaUlt = ab; }
  if (puertaCnt >= 3 && ab != puertaAb) {
    unsigned long d = millis() - tPuerta;
    puertaAb = ab; tPuerta = millis();
    Serial.print(F("EVT,")); Serial.print(millis() / 1000);
    Serial.print(ab ? F(",puerta abierta") : F(",puerta cerrada tras ")); if (!ab) { Serial.print(d / 1000); Serial.print(F(" s")); }
    Serial.println();
  }
  digitalWrite(PIN_LUZ, (puertaAb && millis() - tPuerta < PUERTA_LUZ) ? HIGH : LOW);
}

// ---------- Compuerta ----------
void evalReset() { evalFase = 0; tEval = millis(); }

void dampInicia() {
  if (dEst != D_QUIETO) return;
  digitalWrite(PIN_DAMP, HIGH);
  tDamp = millis(); vistoAlto = false;
  movimientos++; if (movInt < 15) movInt++;
  if (!posConocida || pos == 1) dEst = D_BUSCA_PULSO;       // cerrar = girar hasta el pulso del reed
  else { dEst = D_TIEMPO; durTiempo = ABRE_MS; }             // abrir = 4,3 s desde el pulso
  evalReset();
}

void dampFin(bool porPulso) {
  digitalWrite(PIN_DAMP, LOW);
  unsigned long dur = millis() - tDamp;
  if (porPulso) falloDamp = false;
  if (dEst == D_BUSCA_PULSO && !porPulso) {    // no llego el pulso: posicion desconocida, se reintenta mas tarde
    posConocida = false; pasos = 0;
  } else if (porPulso) {                       // en el pulso: cerrada
    if (posConocida && pos == 1) {             // apertura + resto hasta el pulso = vuelta entera
      unsigned long p = ABRE_MS + dur;
      if (p >= 9000UL && p <= 16000UL) periodo = (periodo * 3 + p) / 4;
    }
    pos = 0; posConocida = true;
  } else pos = 1;                              // por tiempo desde el pulso: abierta
  dEst = D_QUIETO; tDampFin = millis(); contra = 0;
  if (pasos) pasos--;
  evalReset();
  Serial.print(F("EVT,")); Serial.print(millis() / 1000);
  Serial.print(F(",compuerta en parada ")); Serial.print(pos);
  Serial.print(porPulso ? F(" (pulso) ") : F(" (tiempo) ")); Serial.print(dur);
  Serial.print(F(" ms, periodo ")); Serial.println(periodo);
}

void jogFin() {
  digitalWrite(PIN_DAMP, LOW); dEst = D_QUIETO; tDampFin = millis();
  msPulso = msBase + (millis() - tJog);
  Serial.print(F("JOG,parado a ")); Serial.print(msPulso); Serial.print(F(" ms del pulso, reed "));
  Serial.print(reedEstable ? F("abierto") : F("cerrado")); Serial.print(F(", vuelta ~")); Serial.println(periodo);
}

void dampTarea() {
  if (dEst == D_JOG) {
    if (reedEstable) vistoAlto = true;
    if (vistoAlto && !reedEstable) {           // pulso del reed: se cuenta desde aqui
      Serial.print(F("JOG,pulso tras ")); Serial.print(msBase + (millis() - tJog)); Serial.println(F(" ms"));
      vistoAlto = false; msBase = 0; tJog = millis();
      if (jogPulso) { jogFin(); return; }
    }
    if (jogPulso ? (millis() - tJog > DAMP_TIMEOUT) : (millis() - tJogIni >= durJog)) jogFin();
    return;
  }
  if (dEst == D_BUSCA_PULSO) {
    if (reedEstable) vistoAlto = true;
    if (vistoAlto && !reedEstable) dampFin(true);
    else if (millis() - tDamp > DAMP_TIMEOUT) { falloDamp = true; evt(F("FALLO compuerta: sin pulso del reed")); dampFin(false); }
  } else if (dEst == D_TIEMPO) {
    if (millis() - tDamp >= durTiempo) dampFin(false);
  } else if (!manual && (pasos || !posConocida) && millis() - tDampFin > (falloDamp ? 300000UL : 2000UL)) {   // tras un fallo, reintento a los 5 min
    dampInicia();
  }
}

// Decide cuantas paradas avanzar. sondear = probar la siguiente aunque no se sepa si es buena.
void planifica(bool sondear) {
  if (!posConocida || dEst != D_QUIETO || pasos) return;
  byte deseada = (quiereAbierta && fase == NORMAL) ? 1 : 0;   // en el desescarche, cerrada
  if (pos != deseada) pasos = 1;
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
  if (!hayResist && c == 2 && clase[pos] == 1 && !fallo[0] && temp[0] < SET_F + 4.0) {
    avisoHielo++;
    evt(F("AVISO posible hielo: una parada que enfriaba ya no enfria la nevera con el congelador frio"));
  }
  // v0.6: las paradas ya no se aprenden (abierta y cerrada se midieron a la vista); la ventana solo informa.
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
    snprintf(buf, sizeof(buf), "C%5um D%02u %s ", compMin, nDesc % 100, hayResist ? "res" : "SIN");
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

// ---------- Ordenes por el puerto serie ----------
void configSerie() {
  Serial.print(F("CFG,nevera ")); Serial.print(SET_R, 0); Serial.print(F(",congelador ")); Serial.print(SET_F, 0);
  Serial.print(F(",fase ")); Serial.print(fase); Serial.print(F(",compMin ")); Serial.print(compMin);
  Serial.print(F(",desescarches ")); Serial.print(nDesc);
  Serial.print(hayResist ? F(",resistencia SI") : F(",resistencia NO (sin desescarche automatico)"));
  Serial.print(F(",avisos hielo ")); Serial.println(avisoHielo);
}

void serieTarea() {
  if (!Serial.available()) return;
  char c = Serial.read();
  if (c == 'L' || c == 'l') vuelcaLog();
  else if (c == '?') configSerie();
  else if (c == 'D' || c == 'd') {
    if (fase == NORMAL) { descForzado = true; evt(F("orden: desescarche forzado")); }
    else evt(F("orden D ignorada: ya hay un desescarche en curso"));
  }
  else if (c == 'T' || c == 't') {
    long v = Serial.parseInt();
    if (fase != NORMAL || v < 1 || v > 10) { Serial.println(F("ERR,T: 1..10 minutos, sin desescarche en curso")); return; }
    prueba = true; durPrueba = v * 60000UL; descForzado = true;
    evt(F("orden: prueba de resistencia"));
  }
  else if (c == 'X' || c == 'x') {
    if (fase == D_ESPERA || fase == D_CALOR) {
      digitalWrite(PIN_DESC, LOW); fase = D_GOTEO; tFase = millis();
      evt(F("orden: desescarche cortado, pasa a goteo"));
    }
    descForzado = false; prueba = false;
  }
  else if (c == 'M' || c == 'm') {
    manual = Serial.parseInt() == 1;
    if (!manual) { if (dEst == D_JOG) jogFin(); posConocida = false; pasos = 0; }   // al salir se resincroniza con el reed
    evt(manual ? F("orden: compuerta en modo manual") : F("orden: compuerta en automatico"));
  }
  else if (c == 'J' || c == 'j') {
    long v = Serial.parseInt();
    if (!manual || dEst != D_QUIETO || v < 0 || v > 20000) { Serial.println(F("ERR,J: primero M 1, compuerta parada, 0..20000 ms")); return; }
    jogPulso = (v == 0); durJog = v; msBase = msPulso; tJog = tJogIni = millis(); vistoAlto = false;
    dEst = D_JOG; digitalWrite(PIN_DAMP, HIGH);
  }
  else if (c == 'H' || c == 'h') {
    long v = Serial.parseInt();
    hayResist = (v == 1); EEPROM.update(EE_RESIST, hayResist ? 1 : 0);
    if (hayResist) { compMin = 0; avisoHielo = 0; guardaCabecera(); }   // se parte de un evaporador recien desescarchado
    evt(hayResist ? F("orden: resistencia disponible, desescarche automatico activado") : F("orden: sin resistencia, desescarche automatico anulado"));
    configSerie();
  }
  else if (c == 'R' || c == 'r' || c == 'F' || c == 'f') {
    long v = Serial.parseInt();
    bool esR = (c == 'R' || c == 'r');
    if (esR && v >= 2 && v <= 8) { SET_R = v; EEPROM.update(EE_SETR, (byte)(int8_t)v); }
    else if (!esR && v >= -24 && v <= -14) { SET_F = v; EEPROM.update(EE_SETF, (byte)(int8_t)v); }
    else { Serial.println(F("ERR,consigna fuera de rango")); return; }
    evt(F("orden: consigna cambiada"));
    configSerie();
  }
}

// ---------- Arranque ----------
void setup() {
  const byte salidas[5] = {PIN_COMP, PIN_DESC, PIN_DAMP, PIN_LUZ, PIN_ZUMB};
  for (byte i = 0; i < 5; i++) { digitalWrite(salidas[i], LOW); pinMode(salidas[i], OUTPUT); }
  pinMode(PIN_REED, INPUT_PULLUP); pinMode(PIN_PUERTA, INPUT_PULLUP);
  Serial.begin(9600); Serial.setTimeout(300);
  lcd.begin(16, 2);
  lcd.print(F("Nevera v0.5"));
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
  if (compMin > 60000U) compMin = 0;
  hayResist = EEPROM.read(EE_RESIST) == 1;
  int8_t cr = (int8_t)EEPROM.read(EE_SETR), cf = (int8_t)EEPROM.read(EE_SETF);
  if (cr >= 2 && cr <= 8) SET_R = cr;
  if (cf >= -24 && cf <= -14) SET_F = cf;

  delay(800);
  leerSensores();
  reedUlt = reedEstable = digitalRead(PIN_REED);
  tCompCambio = millis(); tDampFin = millis(); evalReset();
  Serial.print(F("ARRANQUE nevera_control v0.5, datos guardados: ")); Serial.println(logCnt);
  configSerie();
  lcd.clear();
  wdt_enable(WDTO_2S);
}

void loop() {
  wdt_reset();
  static unsigned long t2s = 0, t1s = 0, tMin = 0, tLog = 0, tEst = 0;
  unsigned long ahora = millis();

  leerReed();
  dampTarea();
  puertaTarea();

  // seguridad resistencia: nunca con el compresor, nunca fuera de su fase, nunca mas del maximo aunque falle la logica
  if (digitalRead(PIN_DESC) && (compOn || fase != D_CALOR || millis() - tResOn > DESC_MAX + 5000UL)) digitalWrite(PIN_DESC, LOW);

  serieTarea();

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
  if (ahora - tMin >= 60000UL) { tMin = ahora; if (compOn) {
    if (compMin < 60000U) compMin++;
    marchaInt++;
    if (!hayResist && compMin % 1440 == 0) evt(F("AVISO: otras 24 h de compresor sin desescarche"));
  } }
  if (ahora - tEst >= 10000UL) { tEst = ahora; estadoSerie(); }
  if (ahora - tLog >= 600000UL || (primerReg && ahora > 20000UL)) { tLog = ahora; guardaReg(); }
}
