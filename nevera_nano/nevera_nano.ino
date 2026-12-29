// NEVERA NANO v1.5 (17/12/2026) - nevera Samsung SR-L3916B (hibrido placa DA41-00022A + Arduino Nano + Nokia 5110 + 1 boton)
// Escrito desde el 13/12/2026 a partir de nevera_control (Uno + LCD Keypad). Probado en el banco; SIN PROBAR todavia en la
// nevera. La compuerta (posiciones medidas a la vista), la puerta y la resistencia nueva se comprobaron con el Uno el 16/12.
//
// PLACA: el Nano lleva Optiboot grabado como Uno (17/12/2026). Compilar y cargar como "Arduino Uno" (arduino:avr:uno).
//
// CABLEADO (Nano)
//   D2  compresor+ventilador (IC04 patilla 2)     D8  Nokia CE        A0  LED de la Nokia, con ~380 ohm (activo a nivel alto)
//   D3  resistencia desescarche (IC04 patilla 3)  D9  Nokia RST       A1  NTC congelador  (5k a +5 V)
//   D4  motor compuerta (IC04 patilla 1)          D10 Nokia DC        A2  NTC evaporador  (5k a +5 V)
//   D5  luz interior (base de Q702)               D11 Nokia DIN       A3  NTC nevera      (5k a +5 V)
//   D6  zumbador                                  D13 Nokia CLK       A4  reed de la compuerta (a masa)
//   D7  boton (a masa)                                                A5  interruptor de puerta (a masa, cierra al abrir)
//   La Nokia va a 3,3 V; sus cinco lineas de datos, con las resistencias en serie que ya tiene montadas.
//
// QUE HACE
//   Consignas  nevera 6 C (ajuste 4 a 9) y congelador -18 C (ajuste -16 a -22, de 2 en 2). Se guardan en la EEPROM.
//   Compresor  por el congelador (consigna +-2) y por la nevera si pasa de consigna+2, sin bajar el congelador de su
//              consigna-4. No arranca con la nevera bajo cero (salvo congelador por encima de consigna+6).
//              10 min minimo parado (tambien al encender) y 10 min minimo en marcha.
//   Compuerta  el motor gira siempre en el mismo sentido y el reed da un pulso por vuelta (~13 s). 3 posiciones:
//              cerrada en el pulso, abierta a 4,3 s de motor (perpendicular) y media (~50 %) a 3,3 s o a 5,8 s
//              (pasada la perpendicular), la que quede de camino. Se decide al arrancar el compresor y cada 15 min
//              con el en marcha: abierta si la nevera esta 2 C por encima, sube 0,75 C en 15 min o solo ella pide frio;
//              media si esta algo alta (+1 a +2) y pide el congelador; cerrada si esta en consigna y el congelador
//              sigue pidiendo. Por debajo de consigna-1 y en el desescarche, cerrada al momento.
//              Sin sonda de nevera, repite el % de apertura aprendido. Si pasa dos dias sin moverse, da una vuelta.
//   Desescarche adaptativo: cada 6 a 24 h de compresor segun lo que tarde el anterior (aprende lo que tarda sin hielo y
//              mira lo que tarda de mas: si sobra margen hasta el tope, 2 o 4 h mas; si casi lo agota, 1 h menos), y como mucho cada 3 dias de reloj. Antes, preenfriado: congelador
//              3 C por debajo de la consigna (90 min como mucho). Resistencia (150 W) hasta +15 C en cualquiera de las
//              dos sondas del congelador o 52 min; luego 5 min de goteo.
//              Si en dos seguidos el evaporador sube menos de la mitad de lo habitual, modo SIN RESISTENCIA:
//              no hace mas desescarches automaticos y mantiene el fallo (se quita si uno forzado calienta, o a mano).
//              Si uno acaba por tiempo con el evaporador aun por debajo de +5 C (quedaba hielo), el intervalo baja 2 h
//              y la ultima linea alterna "Desescarche N horas" (el intervalo ya ajustado) con la del aire: es
//              informativo, no un fallo, y cede ante todo lo demas. Si acaba por tiempo ya sobre +5 C, no se toca.
//   Carga      el programa recuerda lo que dura normalmente una marcha del compresor. Si una dura 1 h mas (comida o
//              bebida caliente recien metida), la pantalla pone "Carga" y esos minutos de mas no cuentan para el
//              desescarche (6 h como mucho entre dos desescarches). Y si toca desescarche con la nevera o el
//              congelador 2 C por encima de su consigna, espera a que se enfrien (6 h como mucho) antes del preenfriado.
//   Puerta     enciende la luz interior (5 min como mucho). Al cerrarla tras 20 s abierta, durante 15 min la nevera
//              pide frio 1,5 C antes.
//   Vacaciones 15 dias sin abrir la puerta: nevera a 8 C y congelador a -18 C hasta abrirla o tocar el boton
//              (necesita el interruptor de puerta; sin el no entra nunca).
//   Sondas     temperatura segun la tabla 502AT del manual de servicio; correccion por sonda con la orden K.
//   Alarmas    corte de luz largo (al encender, congelador mucho mas caliente que el ultimo dato guardado): pitido suave
//              y aviso fijo en pantalla una semana; el pitido se repite a intervalos desiguales (CORTE_REPITE) hasta
//              anularla con 1,5 s de boton.
//              Congelador por encima de -10 C media hora o nevera 4 C por encima de su consigna dos horas (no en las
//              6 h tras encender): pitido cada hora hasta confirmarlo; se guarda la maxima del congelador.
//              Si a la hora el congelador sigue sin bajar con el compresor en marcha y la nevera bien, el fallo pasa a
//              llamarse "Puerta congelador abierta" (tambien puede ser la junta o falta de gas).
//              Puerta abierta: 1 pitido a los 2 min, 2 a los 3 min... hasta 5 pitidos cada minuto.
//              Tambien avisa de nevera bajo cero, rele pegado (sigue enfriando con el compresor parado), compresor
//              que no enfria, marcha de 8 h sin parar y posible hielo en el evaporador.
//   Rendimiento guarda el % diario de compresor; cada 30 dias compara el mes con el anterior y avisa si sube un 25 %
//              (o si pasa del 85 %). Al compararse mes a mes se adapta solo al verano y al invierno.
//   Pantalla   la luz de fondo se enciende al abrir la puerta o tocar el boton y se apaga 30 s despues.
//   Arranque   al dar corriente, con la luz encendida: 5 s con version, fecha del programa, encendidos y horas totales
//              de funcionamiento, y 5 s con horas de compresor, % de uso, consumo (110 W con el compresor en marcha
//              mas 150 W los minutos de resistencia)
//              y desescarches. Despues pasa a las temperaturas.
//   Fallos     cada fallo tiene su mensaje (lista en ERR_TXT y en MENSAJES_Y_AVISOS.md); la ultima linea los muestra en
//              una franja negra, con el texto desplazandose si no cabe; la pagina FALLOS los lista. Dos pitidos al
//              aparecer un fallo GRAVE (los avisos no graves salen en texto normal, sin franja y sin pitido). Con uno la luz
//              parpadea 6 s cada minuto (3 s con la puerta abierta) y suenan 2 pitidos al abrir la puerta, hasta
//              confirmarlo con 1,5 s de boton. Los 3 ultimos fallos quedan en la EEPROM (pagina de historial).
//   Compresor  parado con su salida activa (su protector termico salta si el rele suelta un instante): si en 10 min de
//              marcha suben a la vez evaporador (1 C) y congelador (0,5 C), corta, reposa 10 min y rearranca. La primera
//              vez solo informa ("Compresor se paro 1 vez"); otra en 24 h es fallo grave ("Compresor no enfria", pitido
//              cada hora y al abrir la puerta). Caduca a las 24 h sin repetirse.
//   Registro   un dato cada 30 min en la EEPROM (50 h, en anillo) y por el puerto serie (9600). Estado cada 10 s.
//              La marca de "EEPROM con datos" va duplicada (0 y 880): un reinicio con mala alimentacion no los borra.
//              Los contadores (horas, compresor, minutos hasta el desescarche, dias sin abrir) se guardan cada 3 h.
//
// BOTON
//   Corta: enciende la luz de la pantalla y pasa pagina: minimas/maximas 24 h -> fallos -> historial
//          -> datos generales -> datos del compresor -> temperaturas. Con alarma de corte: ver temperaturas.
//   1,5 s: con alarma de corte, la anula. Con un fallo grave sin confirmar (o "Hubo temperatura alta"): lo confirma.
//   5 s:   entra en el ajuste (un pitido). Dentro, corta = cambiar el valor y 5 s = parametro siguiente:
//          nevera -> congelador -> resistencia SI/NO -> guarda y sale (dos pitidos). Olvidado 30 s: guarda y sale.
//   20 s:  desescarche forzado (tres pitidos).
//
// PUERTO SERIE (9600): L vuelca el registro | ? configuracion (linea CFG) | K n v corrige la sonda n (0 cong, 1 evap,
//               2 nev) en v decimas de grado (ej. "K 2 -5" resta 0,5 C a la nevera) | H 1 hay resistencia de
//               desescarche, H 0 modo sin resistencia | Z n prueba un sonido (1 corte, 2 temperatura alta, otro: 2 pitidos)
// PRUEBAS:      B 1 deja fija la luz de la pantalla (B 0 normal) | P pulsacion corta | G pulsacion larga (1,5 s)
//               E mascara simula fallos (bits en el orden de la lista de fallos; E 0 los quita).

#include <SPI.h>
#include <EEPROM.h>
#include <avr/wdt.h>
#include "PCD8544_SPI.h"                   // copia local de la libreria, con DC en D10 y CE en D8

PCD8544_SPI_FB lcd;

const byte PIN_COMP = 2, PIN_DESC = 3, PIN_DAMP = 4, PIN_LUZ = 5, PIN_ZUMB = 6, PIN_BOTON = 7;
const byte PIN_LCD_LUZ = A0, PIN_REED = A4, PIN_PUERTA = A5;
const byte PIN_NTC[3] = {A1, A2, A3};          // congelador, evaporador, nevera
const bool LCD_LUZ_ON = HIGH;                  // la luz de fondo de este modulo enciende con nivel alto (comprobado)
const bool PUERTA_ABIERTA = LOW;               // el interruptor cierra a masa al abrir la puerta

const float R_PULLUP = 5000.0;

// ---- Regulacion ----
const float HIS_F = 2.0, HIS_R = 1.0;
const unsigned long MIN_OFF = 600000UL, MIN_ON = 600000UL;
const unsigned long EMERG_ON = 1200000UL, EMERG_OFF = 1200000UL;   // sin sonda de congelador: 20 min si / 20 no

// ---- Desescarche ----
const unsigned int DESC_MIN = 360, DESC_INI = 480, DESC_TOPE = 1440; // minutos de compresor entre desescarches (6 a 24 h)
const unsigned int DESC_MAX_H = 72;            // y como mucho 3 dias de reloj desde el anterior, aunque el compresor trabaje poco
const float DESC_FIN_TEMP = 15.0;              // 15 C: la resistencia pasa junto al tubo de la sonda (16/12/2026)
// La resistencia nueva es de 150 W (la original era de 310 W): los tiempos van al doble, mas o menos. Son estimaciones
// hasta ver el primer desescarche real: tope 52 min (25 x 310/150; 25 sin sonda de evaporador).
const unsigned long DESC_PAUSA = 5000UL, DESC_MAX = 3120000UL, DESC_MAX_SIN_SENSOR = 1500000UL, GOTEO = 300000UL;
const float PRE_DELTA = 3.0;                    // preenfriado: antes de desescarchar, congelador 3 C por debajo de la consigna
const unsigned long PRE_MAX = 5400000UL;       // ... o como mucho 90 min intentandolo
// Ajuste del intervalo con referencia aprendida (24/12/2026). Lo que tarda un desescarche sin hielo no se puede calcular
// bien (entre 20 y 40 min con 150 W: depende del contacto de la resistencia con las aletas), asi que se aprende: la
// referencia es el desescarche mas corto visto que empezo en frio (evaporador a -18 C o menos) y acabo por temperatura.
// Lo que tarde de mas es hielo, y se compara con el margen que queda hasta el tope de 52 min. Un poco de hielo hace
// menos mal que un calentamiento de mas: mientras gaste menos de 5/8 del margen el intervalo se alarga 2 h (4 h si
// gasta menos de 1/4), y solo se acorta 1 h si pasa de 7/8.
const byte DESC_MAX_MIN = 52, BASE_MIN = 10;   // tope en minutos (DESC_MAX); una referencia menor no es creible
const int8_t BASE_FRIO = -18;
const float DESC_SIN_HIELO = 5.0;              // con hielo la sonda se queda cerca de 0 C: si acaba por tiempo ya por encima de +5, no quedaba
// Carga (24/12/2026: 16 bebidas calientes llenaron el contador y adelantaron un desescarche que no hacia falta). El hielo
// crece poco a poco; una marcha que de golpe dura 1 h mas de lo habitual es comida caliente, y sus minutos de mas no
// cuentan para el desescarche (como mucho 6 h entre dos desescarches: despues vuelven a contar, por si es hielo).
// No se aplica con el aviso de posible hielo ni con la puerta del congelador abierta, que es lo que mas escarcha.
const unsigned int CARGA_MAS = 60, CARGA_TOPE = 360;

// ---- Compuerta ----
// Ventana de medida (2 min de asiento + 8 de medida con la compuerta abierta): solo para el aviso de posible hielo.
const unsigned long ASIENTO = 120000UL, VENTANA = 480000UL;
const float D_ENFRIA = -0.25, D_NO_ENFRIA = -0.08;
const unsigned long DAMP_TIMEOUT = 30000UL;

// ---- Alarmas ----
const int8_t CORTE_AVISO = -9, CORTE_GRAVE = 1;       // congelador al encender: revisar / comida dudosa
const int8_t CORTE_ANTES = -12;                       // solo si el ultimo dato guardado estaba por debajo de esto
const byte CORTE_HORAS = 168;                         // una semana
// Horas tras volver la luz en las que se repite el pitido de corte (intervalos 1, 12, 24, 10, 6, 30, 14, 9, 20, 11, 17 h:
// desiguales para que caigan a horas distintas del dia). Deja de sonar al anular la alarma con la pulsacion larga.
const byte CORTE_REPITE[] PROGMEM = {1, 13, 37, 47, 53, 83, 97, 106, 126, 137, 154};
const float ALTA_TEMP = -10.0;
const unsigned int ALTA_MIN = 30, ALTA_GRACIA = 360;  // media hora; no se mira en las 6 h tras encender
const unsigned int ALTA_TRAS_DESC = 45;               // ni en los 45 min siguientes a un desescarche
const float NEV_CAL = 4.0;                            // nevera 4 C por encima de su consigna 2 h: fallo "Nevera caliente"
const unsigned int NEV_CAL_MIN = 120;
const unsigned int POT_COMP_W = 110, POT_RES_W = 150; // consumo medio con el compresor en marcha y de la resistencia de desescarche, en vatios
const byte USO_TOPE = 85;                             // % de compresor que avisa siempre
const unsigned long PUERTA_PITA = 120000UL, PUERTA_LUZ = 300000UL, LCD_LUZ_T = 30000UL;   // primer pitido a los 2 min
const byte NEV_FRIA_MIN = 30;                         // nevera bajo cero media hora: "Nevera <0C"
const unsigned int RELE_MIN = 20, MARCHA_MAX = 480;   // rele pegado: 20 min parado y sigue bajando; marcha larga: 8 h seguidas

// ---- EEPROM ----
const unsigned int MAGIC = 0x4E35;
const int EE_MAGIC = 0, EE_COMPMIN = 2, EE_NDESC = 4, EE_SETR = 6, EE_SETF = 7, EE_OFS = 8, EE_ALNIV = 11, EE_ALTEMP = 12,
          EE_ALHORAS = 13, EE_DESCCADA = 14, EE_DIAS = 16, EE_BASE = 18, EE_FRAC = 19, EE_USOHEAD = 20, EE_AVISO = 21, EE_HTOT = 22, EE_CTOT = 26, EE_NENC = 30, EE_USO = 32, EE_LOG = 64, EE_HIST = 864, EE_SUBIDA = 873, EE_SINRES = 874, EE_SINABRIR = 875, EE_PVISTA = 877, EE_HDESC = 878, EE_MAGIC2 = 880, EE_RTOT = 882, EE_DBASE = 886;   // historial: 3 fallos de 3 bytes (codigo y hora)
const byte LOG_N = 100, USO_N = 30, HIST_N = 3;
struct Reg { unsigned int seq; int8_t f, e, r; byte flags, marcha, mov; };   // 8 bytes

// ---- Estado ----
float temp[3] = {0, 0, 0};
bool fallo[3] = {true, true, true}, iniciado[3] = {false, false, false};
byte malas[3] = {0, 0, 0};
int8_t ofs[3] = {0, 0, 0};                     // correccion de cada sonda, en decimas de grado
int8_t setR = 6, setF = -18;                   // nevera a 6 C por defecto (26/12/2026, el valor en uso; con 3-5 C se helaban latas)
// Modo vacaciones: 15 dias sin abrir la puerta -> nevera a 8 C y congelador a -18 C. Se quita al abrirla o tocar el
// boton. Solo funciona si alguna vez se ha visto abrirse la puerta (sin interruptor conectado no entraria nunca).
const unsigned int VAC_H = 360;
const int8_t VAC_R = 8, VAC_F = -18;
bool vacaciones = false, puertaVista = false;
unsigned int sinAbrir = 0;                     // horas sin abrir la puerta
float consR() { return vacaciones && setR < VAC_R ? VAC_R : setR; }   // con la nevera ajustada a 9, vacaciones no la baja a 8
float consF() { return vacaciones ? VAC_F : setF; }
// Adelanto por puerta: al cerrarla tras 20 s abierta, durante 15 min la nevera pide frio 1,5 C antes, porque el aire
// se ha calentado y la sonda tarda en notarlo.
const unsigned long ADEL_ABIERTA = 20000UL, ADEL_T = 900000UL;
const float ADEL_C = 1.5;
unsigned long tAdel = 0;
bool adel = false;
void salVacaciones() {
  sinAbrir = 0; EEPROM.put(EE_SINABRIR, sinAbrir);
  if (vacaciones) { vacaciones = false; evt(F("vacaciones: fin")); }
}

bool compOn = false, quiereComp = false, preenf = false;
unsigned long tPre = 0;
unsigned long tCompCambio = 0;
unsigned int horasDesc = 0;                    // horas de reloj desde el ultimo desescarche
unsigned int arranques = 0, compMin = 0, nDesc = 0, seq = 0, descCada = DESC_INI;
byte arrInt = 0, marchaInt = 0, movInt = 0, logHead = 0, logCnt = 0;
bool primerReg = true, descForzado = false;
unsigned int marchaUsual = 60;                 // minutos que dura normalmente una marcha del compresor (media de las que acaban solas)
bool pCong = false;                            // la alarma del congelador parece la puerta del congelador abierta
bool carga = false;                            // la marcha actual va 1 h mas larga de lo habitual y sus minutos no cuentan
unsigned int cargaMin = 0, preMin = 0;         // minutos de carga descontados desde el ultimo desescarche; minutos de preenfriado

enum { NORMAL, D_ESPERA, D_CALOR, D_GOTEO };
byte fase = NORMAL;
unsigned long tFase = 0, tResOn = 0;
bool avisoDesc = false;
// Modo SIN RESISTENCIA: si en dos desescarches seguidos el evaporador sube menos de la mitad de lo habitual, se dejan
// de hacer desescarches automaticos (no sirven y la nevera esta 52 min sin enfriar). Vuelve solo si un desescarche
// forzado calienta, o a mano en el ajuste "Resistencia" o con la orden H 1.
bool sinRes = false;
byte descBase = 0;                             // minutos del desescarche sin hielo (0: aun sin aprender)
byte nFallaRes = 0, subUsual = 0;              // desescarches fallidos seguidos; subida habitual del evaporador (grados)
int8_t tIniDesc = -128;                        // evaporador al conectar la resistencia (-128: sin dato)
void guardaRes() { EEPROM.update(EE_SINRES, sinRes ? 2 : nFallaRes); avisoDesc = sinRes || nFallaRes; }

enum { D_QUIETO, D_BUSCA_PULSO, D_TIEMPO };
byte dEst = D_QUIETO, pos = 0, objetivo = 0, destino = 0, contra = 0;
byte clase[4] = {2, 1, 1, 1};                  // parada 0 = cerrada (no enfria); 1 abierta, 2 y 3 media (enfrian)
const unsigned long ABRE_MS = 4300UL;          // abierta del todo: 4,3 s de motor tras el pulso del reed (medido a la vista el 16/12/2026)
// Posiciones en ms de motor desde el pulso. La media esta a los dos lados de la abierta: 2 antes (abriendose) y 3 despues
// (pasada la perpendicular, cerrandose por el otro lado). Asi de abierta a media basta con avanzar 1,5 s.
const unsigned long MEDIA_MS = 3300UL, MEDIA2_MS = 5800UL;   // ~50 %, estimadas (3000 ms = 40 %, 6000 ms = ~40 %)
unsigned long msPos(byte p) { return p == 1 ? ABRE_MS : (p == 2 ? MEDIA_MS : (p == 3 ? MEDIA2_MS : 0)); }
bool enObjetivo() { return objetivo == 2 ? (pos == 2 || pos == 3) : pos == objetivo; }
const unsigned long DECIDE_T = 900000UL;       // la apertura se revisa cada 15 min (y al arrancar el compresor)
bool decideYa = true, vueltaMant = false, rPrevOk = false;
unsigned long tDecide = 0;
float rPrev = 0;
bool posConocida = false, vistoAlto = false, falloDamp = false, quiereAbierta = true;
unsigned long tDamp = 0, tDampFin = 0, durTiempo = 0, periodo = 12000UL;
unsigned int movimientos = 0;
byte movDia = 0;

bool reedEstable = true, reedUlt = true;
byte reedCnt = 0;
unsigned long tReed = 0;

byte evalFase = 0;
unsigned long tEval = 0;
float rIni = 0;

// Alarmas, puerta, zumbador
byte alNivel = 0, alHoras = 0;
int8_t alTemp = 0;
unsigned int altaMin = 0, altaBip = 0, minDesc = 1000;      // minDesc: minutos desde el ultimo desescarche
bool altaTemp = false, avisoRend = false;
int8_t maxAl = -128;                           // maxima del congelador durante la alarma de temperatura (-128 = no hay)
bool puertaAb = false, puertaUlt = false;
byte puertaCnt = 0;
unsigned long tPuerta = 0, proxPito = 0;
byte zRest = 0;
bool zOn = false;
unsigned long tZ = 0;
unsigned int zOnMs = 80, zOffMs = 300;

// Tiempo y estadistica
unsigned long minutos = 0;
unsigned int dias = 0, compDia = 0, onMin = 0, abMin = 0;
byte usoBase = 0, fracAb = 40;
int8_t mnF[24], mxF[24], mnR[24], mxR[24];     // minimas y maximas por hora, en medios grados
byte hIdx = 0;

// Totales (se guardan cada hora) y fallos
unsigned long hTot = 0, cTot = 0, rTot = 0;    // horas de Arduino encendido y minutos de compresor y de resistencia, desde siempre
unsigned int nEnc = 0;                         // veces que se ha encendido
unsigned int errores = 0, ackMask = 0, nevMin = 0;     // ackMask: fallos ya confirmados con el boton
byte nevFrioMin = 0;
bool descLargo = false, noEnfria = false, hielo = false, nevCal = false, nevFria = false, relePeg = false,
     marchaLarga = false, huboAlta = false, bootAuto = true;
float eArr = 0;                                // evaporador al arrancar el compresor
bool eArrOk = false;                           // eArr leido con la sonda bien (si no, no se juzga "no enfria" en ese ciclo)
// Compresor parado con su salida activa (salta el protector termico tras un microcorte del rele): con el ventilador
// en marcha suben a la vez el evaporador y el congelador. Se mira cada 5 min de marcha, sobre los 10 min anteriores.
const int PARO_E = 10, PARO_F = 5;             // decimas de subida en 10 min (medido 13/12: 1,6 y 1,8 C parado; con el compresor bien, el congelador no sube)
const byte PARO_H = 24;                        // el segundo paro en 24 h ya es fallo grave; sin repetirse, el aviso caduca
byte paros = 0, pMin = 0, pN = 0;              // 0 nada, 1 aviso (una vez), 2 fallo grave; minutos y muestras de la marcha vigilada
unsigned int hParo = 0;                        // hora (hTot) del ultimo paro
int pE[2], pF[2];                              // evaporador y congelador hace 10 y 5 min, en decimas

// Fallos. Los nueve primeros son GRAVES: la luz de la pantalla parpadea 6 s cada minuto hasta confirmarlos con el boton.
#define BIT(x) (1U << (x))
enum { ER_SF, ER_SR, ER_SE, ER_DAMP, ER_ALTA, ER_NEV, ER_RES, ER_NOENF, ER_RELE,
       ER_NFRIA, ER_DLARGO, ER_HIELO, ER_REND, ER_MARCHA, ER_HUBO, ER_PUERTA, ER_N };
const unsigned int GRAVES = 0x01FF;
__attribute__((noinline)) unsigned int graves() { return (paros == 1 && !noEnfria) ? GRAVES & ~BIT(ER_NOENF) : GRAVES; }   // el primer paro solo informa
// Textos completos (sin acentos: la fuente no los tiene). En la pantalla principal pasan letra a letra por la franja negra.
const char E3[] PROGMEM = "Error compuerta";              // el motor gira 30 s y no llega el pulso del reed
const char E4[] PROGMEM = "Congelador >-10C";             // media hora por encima de -10
const char E5[] PROGMEM = "Nevera caliente";              // dos horas 4 C por encima de la consigna
const char E6[] PROGMEM = "Error resistencia desescarche"; // el desescarche acaba por tiempo con el evaporador bajo cero
const char E7[] PROGMEM = "Compresor no enfria";          // 30 min de compresor y el evaporador no baja
const char E8[] PROGMEM = "Rele compresor pegado";        // compresor parado 20 min y el congelador 8 grados bajo la consigna
const char E9[] PROGMEM = "Nevera <0C";                   // media hora bajo cero
const char E10[] PROGMEM = "Desescarche %u horas";        // informativo (no entra en los fallos): el ultimo acabo por tiempo; horas de compresor hasta el siguiente
const char E11[] PROGMEM = "Posible hielo en evaporador"; // una parada que enfriaba la nevera ya no la enfria
const char E12[] PROGMEM = "Rendimiento bajo";            // el compresor trabaja mucho mas que el mes anterior
const char E13[] PROGMEM = "Compresor 8 h sin parar";
const char E14[] PROGMEM = "Hubo temperatura alta";       // hubo alarma de temperatura y ya paso
const char E15[] PROGMEM = "Puerta abierta";              // mas de 2 min
const char E16[] PROGMEM = "Puerta congelador abierta";  // alarma del congelador con el compresor en marcha, la nevera bien y el congelador sin bajar
const char* const ERR_TXT[] PROGMEM = {E3, E4, E5, E6, E7, E8, E9, E10, E11, E12, E13, E14, E15};
const byte ERR_LEN = 40;                                  // tamano del bufer para un texto de fallo

void errNombre(char* b, byte i, bool conMax = true) {     // texto del fallo i; las tres sondas comparten "Error sonda "
  if (i < 3) { strcpy_P(b, PSTR("Error sonda ")); strcat_P(b, i == 0 ? PSTR("congelador") : (i == 1 ? PSTR("nevera") : PSTR("evaporador"))); }
  else if (i == ER_NOENF && paros == 1 && !noEnfria) strcpy_P(b, PSTR("Compresor se paro 1 vez"));
  else if (i == ER_DLARGO) snprintf_P(b, ERR_LEN, E10, descCada / 60);
  else if (i == ER_ALTA && pCong && conMax) strcpy_P(b, E16);   // en el historial y el puerto serie, siempre el nombre general
  else strcpy_P(b, (PGM_P)pgm_read_word(&ERR_TXT[i - 3]));
  if (conMax && (i == ER_ALTA || i == ER_HUBO) && maxAl != -128) snprintf_P(b + strlen(b), 12, PSTR(", max %dC"), maxAl);
}

// Pantalla y boton
enum { P_MAIN, P_MINMAX, P_ERR, P_HIST, P_INFO1, P_INFO2, P_AJ_R, P_AJ_F, P_AJ_H };
byte pagina = P_MAIN;
unsigned long tUI = 0, tLuzLcd = 0, tPulsa = 0, tVer = 0;
bool pulsado = false, largaHecha = false, cincoHecha = false, muyLargaHecha = false, largaActuo = false, verTemps = false, ajRes = true;

// ---------- Utilidades ----------
void pCent(long v) {                           // imprime centesimas como numero con dos decimales (evita printFloat)
  if (v < 0) { Serial.print('-'); v = -v; }
  Serial.print(v / 100); Serial.print('.');
  if (v % 100 < 10) Serial.print('0');
  Serial.print(v % 100);
}
void pTemp(float t) { pCent(lround(t * 100.0)); }

void evt(const __FlashStringHelper* m) {
  Serial.print(F("EVT,")); Serial.print(millis() / 1000); Serial.print(','); Serial.println(m);
}

void bip(byte n, unsigned int on = 80, unsigned int off = 300) {
  if (zRest || zOn) return;
  zRest = n; zOnMs = on; zOffMs = off; tZ = millis() - off;
}

void zumbTarea() {
  unsigned long a = millis();
  if (zOn) { if (a - tZ >= zOnMs) { digitalWrite(PIN_ZUMB, LOW); zOn = false; tZ = a; } }
  else if (zRest && a - tZ >= zOffMs) { digitalWrite(PIN_ZUMB, HIGH); zOn = true; zRest--; tZ = a; }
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

float leerTemp(byte i) {
  byte pin = PIN_NTC[i];
  analogRead(pin);                             // se descarta la primera lectura tras cambiar de pin
  long s = 0;
  for (byte k = 0; k < 32; k++) s += analogRead(pin);
  float a = s / 32.0;
  if (a < 15 || a > 1008) return -999;
  float r = R_PULLUP * a / (1023.0 - a);
  float t = tempDeR(r);
  if (t < -45 || t > 60) return -999;
  return t + ofs[i] / 10.0;
}

void leerSensores() {
  for (byte i = 0; i < 3; i++) {
    float t = leerTemp(i);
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

int8_t medio(byte i) {                         // temperatura en medios grados, -128 = sonda averiada
  if (fallo[i]) return -128;
  float v = temp[i] * 2.0;
  if (v > 127) v = 127;
  if (v < -127) v = -127;
  return (int8_t)round(v);
}

// ---------- Compresor ----------
void setComp(bool on) {
  if (on == compOn) return;
  if (on && fase != NORMAL) return;
  compOn = on;
  digitalWrite(PIN_COMP, on ? HIGH : LOW);
  tCompCambio = millis();
  if (on) { arranques++; if (arrInt < 3) arrInt++; eArr = temp[1]; eArrOk = !fallo[1]; decideYa = true; evt(F("compresor ON")); } else evt(F("compresor OFF"));
}

void controlComp() {
  if (fase != NORMAL) { quiereComp = false; setComp(false); return; }
  unsigned long d = millis() - tCompCambio;
  if (fallo[0]) {
    quiereComp = compOn ? (d < EMERG_ON) : (d >= EMERG_OFF);
    if (quiereComp && !compOn) setComp(true);
    if (!quiereComp && compOn) setComp(false);
    return;
  }
  float sf = preenf ? consF() - PRE_DELTA : consF();   // durante el preenfriado la consigna baja 3 C
  bool pideF = compOn ? (temp[0] > sf - HIS_F) : (temp[0] > sf + HIS_F);
  if (adel && millis() - tAdel >= ADEL_T) adel = false;
  float r = consR() - (adel ? ADEL_C : 0.0);
  bool pideR = !fallo[2] && temp[0] > consF() - 4.0 && (compOn ? (temp[2] > r) : (temp[2] > r + 2.0));
  quiereComp = pideF || pideR;
  if (!fallo[2] && temp[2] < 0.0 && temp[0] < setF + 6.0) quiereComp = false;    // nevera bajo cero
  if (quiereComp && !compOn && d >= MIN_OFF) setComp(true);
  if (!quiereComp && compOn && d >= MIN_ON) {
    // Media de lo que duran las marchas que acaban solas. Una mucho mas larga (carga) entra recortada: asi la media
    // sigue a un alargamiento progresivo (hielo, verano) y apenas se mueve por una carga suelta.
    if (!preenf) marchaUsual = (marchaUsual * 3 + min((unsigned int)(d / 60000UL), marchaUsual + CARGA_MAS)) / 4;
    setComp(false);
  }
}

// ---------- Desescarche ----------
void descTarea() {
  switch (fase) {
    case NORMAL:
    {
      // Preenfriado: al tocar desescarche, primero se baja el congelador 3 C (o 90 min como mucho) para que los
      // alimentos empiecen con margen. El forzado y el que llega sin sonda de congelador no lo hacen.
      bool toca = !sinRes && (compMin >= descCada || horasDesc >= DESC_MAX_H);
      if (!toca) preenf = false;
      else if (!preenf && !descForzado && !fallo[0]) { preenf = true; tPre = millis(); evt(F("preenfriado: inicio")); }
      // Con algo lejos de su consigna (carga recien metida) se espera a que se enfrie, 6 h como mucho, y los 90 min
      // del preenfriado empiezan despues. No se espera con posible hielo ni con la puerta del congelador abierta.
      bool espera = preMin < CARGA_TOPE && !pCong && !hielo && ((!fallo[2] && temp[2] > consR() + 2.0) || temp[0] > consF() + 2.0);
      if (espera) tPre = millis();
      bool listo = !preenf || fallo[0] || (!espera && (temp[0] <= consF() - PRE_DELTA || millis() - tPre >= PRE_MAX));
      if (descForzado || (toca && listo && (!compOn || millis() - tCompCambio >= MIN_ON))) {
        descForzado = false; preenf = false;
        setComp(false); fase = D_ESPERA; tFase = millis(); evt(F("desescarche: inicio"));
      }
    }
      break;
    case D_ESPERA:
      if (millis() - tFase >= DESC_PAUSA) {
        fase = D_CALOR; tFase = millis(); tResOn = millis();
        tIniDesc = fallo[1] ? -128 : (int8_t)constrain(temp[1], -60, 60);
        if (!compOn) digitalWrite(PIN_DESC, HIGH);
        evt(F("desescarche: resistencia ON"));
      }
      break;
    case D_CALOR: {
      unsigned long mx = fallo[1] ? DESC_MAX_SIN_SENSOR : DESC_MAX;
      unsigned long dur = millis() - tFase;
      bool porTemp = (!fallo[1] && temp[1] >= DESC_FIN_TEMP) || (!fallo[0] && temp[0] >= DESC_FIN_TEMP);
      bool sinSondas = fallo[0] && fallo[1] && dur >= 60000UL;
      if (porTemp || dur >= mx || sinSondas) {
        digitalWrite(PIN_DESC, LOW);
        fase = D_GOTEO; tFase = millis();
        // Fin por tiempo: con el evaporador aun bajo cero la resistencia no calienta; sobre cero, habia mucho hielo.
        // (Sin resistencia las sondas suben solas unos 0,4 C/min al parar el ventilador: medido el 13/12/2026.)
        // La resistencia se da por averiada si el evaporador sube menos de la mitad de lo habitual (o, sin dato
        // todavia, de lo que le faltaba hasta +15 C). A la segunda vez seguida se entra en modo sin resistencia.
        bool fallaRes = false;
        if (!fallo[1] && tIniDesc != -128) {
          int sub = (int)temp[1] - tIniDesc, ref = subUsual ? subUsual : (int)DESC_FIN_TEMP - tIniDesc;
          if (porTemp && sub >= 8) { subUsual = subUsual ? (subUsual * 3 + sub) / 4 : sub; EEPROM.update(EE_SUBIDA, subUsual); }
          fallaRes = !porTemp && ref >= 8 && sub * 2 < ref;
          if (fallaRes) { if (nFallaRes < 2) nFallaRes++; if (nFallaRes >= 2 && !sinRes) { sinRes = true; evt(F("MODO SIN RESISTENCIA")); } }
          else { nFallaRes = 0; sinRes = false; }
          guardaRes();
          Serial.print(F("EVT,")); Serial.print(millis() / 1000); Serial.print(F(",desesc subida "));
          Serial.print(sub); Serial.print(F(" de ")); Serial.println(ref);
        }
        bool mucho = !porTemp && temp[1] < DESC_SIN_HIELO;         // acabo por tiempo y aun quedaba hielo
        descLargo = mucho && !fallaRes && !fallo[1];
        if (porTemp) hielo = false;
        if (fallo[1] || fallaRes) descCada = DESC_INI;             // sin sonda o sin calor: intervalo fijo
        else if (mucho) descCada -= 120;                           // no llego a fundir todo: mucho hielo
        else if (porTemp) {                                        // (tope de tiempo ya sin hielo: falta potencia, no se toca)
          byte d = dur / 60000UL;
          if (tIniDesc <= BASE_FRIO && tIniDesc != -128 && d >= BASE_MIN && (!descBase || d < descBase)) { descBase = d; EEPROM.update(EE_DBASE, d); }
          if (descBase) {
            byte h = d > descBase ? d - descBase : 0, mg = DESC_MAX_MIN - descBase;   // minutos de hielo y margen hasta el tope
            if (h * 8 > mg * 7) descCada -= 60;                    // casi agota el margen: desescarchar antes
            else if (h * 8 < mg * 5 && compMin >= descCada) descCada += h * 4 < mg ? 240 : 120;   // sobra margen: 2 h mas (4 si casi no habia hielo)
          }
        }
        if (descCada < DESC_MIN) descCada = DESC_MIN;
        if (descCada > DESC_TOPE) descCada = DESC_TOPE;
        nDesc++; compMin = 0; cargaMin = 0; horasDesc = 0; EEPROM.put(EE_HDESC, horasDesc);
        EEPROM.put(EE_COMPMIN, compMin); EEPROM.put(EE_NDESC, nDesc); EEPROM.put(EE_DESCCADA, descCada);
        EEPROM.put(EE_RTOT, rTot);
        Serial.print(F("EVT,")); Serial.print(millis() / 1000);
        Serial.print(porTemp ? F(",desesc fin temp ") : F(",desesc fin TIEMPO "));
        Serial.print(dur / 1000);
        Serial.print(F(" s, prox ")); Serial.println(descCada);
      }
      break;
    }
    case D_GOTEO:
      if (millis() - tFase >= GOTEO) { fase = NORMAL; minDesc = 0; evt(F("desescarche: terminado")); }
      break;
  }
}

// ---------- Compuerta ----------
void evalReset() { evalFase = 0; tEval = millis(); }

void dampInicia() {
  if (dEst != D_QUIETO) return;
  digitalWrite(PIN_DAMP, HIGH);
  tDamp = millis(); vistoAlto = false;
  movimientos++; if (movInt < 15) movInt++; if (movDia < 250) movDia++;
  // Cerrar (o vuelta de mantenimiento, o de abierta a media) = girar hasta el pulso; desde el pulso se abre por
  // tiempo; de media a abierta basta con avanzar la diferencia.
  // Solo se avanza: abrir desde cerrada o media (2), media desde cerrada (2) o desde abierta (3). Lo demas, al pulso.
  if (!posConocida || vueltaMant || objetivo == 0 || (pos == 3 && objetivo == 1)) { dEst = D_BUSCA_PULSO; destino = 0; vueltaMant = false; }
  else { dEst = D_TIEMPO; destino = objetivo == 2 ? (pos == 1 ? 3 : 2) : 1; durTiempo = msPos(destino) - msPos(pos); }
  evalReset();
}

void dampFin(bool porPulso) {
  digitalWrite(PIN_DAMP, LOW);
  unsigned long dur = millis() - tDamp;
  if (porPulso) falloDamp = false;
  if (dEst == D_BUSCA_PULSO && !porPulso) {    // no llego el pulso: posicion desconocida, se reintenta mas tarde
    posConocida = false;
  } else if (porPulso) {                       // en el pulso: cerrada
    if (posConocida && pos != 0) {             // apertura + resto hasta el pulso = vuelta entera
      unsigned long p = msPos(pos) + dur;
      if (p >= 9000UL && p <= 16000UL) periodo = (periodo * 3 + p) / 4;
    }
    pos = 0; posConocida = true;
  } else pos = destino;                        // por tiempo desde el pulso: abierta o media
  dEst = D_QUIETO; tDampFin = millis(); contra = 0;
  evalReset();
}

void dampTarea() {
  if (dEst == D_BUSCA_PULSO) {
    if (reedEstable) vistoAlto = true;
    if (vistoAlto && !reedEstable) dampFin(true);
    else if (millis() - tDamp > DAMP_TIMEOUT) { falloDamp = true; dampFin(false); }
  } else if (dEst == D_TIEMPO) {
    if (millis() - tDamp >= durTiempo) dampFin(false);
  } else if ((!enObjetivo() || !posConocida || vueltaMant) && millis() - tDampFin > (falloDamp ? 300000UL : 2000UL)) {
    dampInicia();
  }
}

// Apertura de la compuerta: 0 cerrada, 2 media, 1 abierta. Cerrar por nevera fria o por desescarche es inmediato; el resto
// se revisa cada 15 min con el compresor en marcha (y al arrancarlo), para no mover el motor de mas.
void planifica() {
  if (fase != NORMAL) { objetivo = 0; return; }
  if (fallo[2]) { objetivo = quiereAbierta ? 1 : 0; return; }          // sin sonda de nevera: ciclo aprendido
  float e = temp[2] - consR();
  if (e <= -HIS_R) { objetivo = 0; rPrevOk = false; return; }
  if (!compOn) return;
  if (!decideYa && millis() - tDecide < DECIDE_T) return;
  bool reciente = rPrevOk && millis() - tDecide <= DECIDE_T + 60000UL;
  float v = reciente ? temp[2] - rPrev : 0.0;   // cambio de la nevera en los ultimos 15 min (no tras una parada larga)
  decideYa = false; tDecide = millis(); rPrev = temp[2]; rPrevOk = true;
  bool pideF = !fallo[0] && temp[0] > consF();  // el congelador aun quiere frio
  byte o = objetivo;
  if (e >= 2.0 || v >= 0.75 || adel) o = 1;   // lejos de consigna o calentandose deprisa (puerta)
  else if (e > HIS_R) o = pideF ? 2 : 1;      // algo alta: media si el frio lo pide el congelador; si solo la nevera, abierta
  else if (e <= 0.0 && pideF) o = 0;           // en consigna y el congelador cargado: no enfriar la nevera de mas
  objetivo = o;
}

void actualizaQuiere() {
  bool q = quiereAbierta;
  if (fallo[2]) q = ((unsigned int)cTot % 30) < (unsigned int)fracAb * 30 / 100;      // sin sonda: ciclo aprendido
  else if (temp[2] > consR() + HIS_R - (adel ? ADEL_C : 0.0)) q = true;
  else if (temp[2] < consR() - HIS_R) q = false;
  if (q != quiereAbierta) { quiereAbierta = q; contra = 0; }
}

void decide(byte c) {
  if (c == 0) return;
  if (c == 1) hielo = false;
  else if (pos == 1 && !fallo[0] && temp[0] < setF + 4.0) hielo = true;   // enfriaba y ya no, con el congelador frio
  // Las paradas ya no se aprenden: la ventana solo sirve para el aviso de hielo.
}

void evalTarea() {
  bool cond = compOn && fase == NORMAL && dEst == D_QUIETO && enObjetivo() && posConocida && !fallo[2] && !puertaAb;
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
unsigned int sigSeq(unsigned int s) { s++; if (s == 0xFFFF) s = 0; return s; }   // 0xFFFF marca hueco vacio

void logInicia() {                             // busca el final del anillo sin gastar una celda de cabecera
  unsigned int ult, prev, s;
  EEPROM.get(EE_LOG + (LOG_N - 1) * 8, ult);
  prev = ult; logCnt = 0; logHead = 0;
  bool h = false;
  for (byte i = 0; i < LOG_N; i++) {
    EEPROM.get(EE_LOG + (int)i * 8, s);
    if (s == 0xFFFF) { if (!h) { logHead = i; h = true; } }
    else {
      logCnt++;
      if (!h && (i > 0 || ult != 0xFFFF) && s != sigSeq(prev)) { logHead = i; h = true; }
    }
    prev = s;
  }
  seq = 0;
  if (logCnt) { EEPROM.get(EE_LOG + (int)((logHead + LOG_N - 1) % LOG_N) * 8, s); seq = sigSeq(s); }
}

void pMedio(int8_t h) { if (h == -128) Serial.print(F("NA")); else pCent(h * 50L); Serial.print(','); }

void imprimeReg(const Reg& g) {
  Serial.print(F("LOG,")); Serial.print(g.seq); Serial.print(',');
  pMedio(g.f);
  pMedio(g.e);
  pMedio(g.r);
  Serial.print(g.flags & 1); Serial.print(',');                 // compresor
  Serial.print((g.flags >> 1) & 1); Serial.print(',');          // desescarche
  Serial.print((g.flags >> 2) & 3); Serial.print(',');          // parada
  Serial.print((g.flags >> 5) & 3); Serial.print(',');          // clase 0/1/2
  Serial.print((g.flags >> 4) & 1); Serial.print(',');          // quiere abierta
  Serial.print(g.marcha & 63); Serial.print(',');               // min de compresor en el intervalo
  Serial.print(g.marcha >> 6); Serial.print(',');               // arranques en el intervalo (maximo 3)
  Serial.print(g.mov & 15); Serial.print(',');                  // movimientos de compuerta
  Serial.print((g.flags >> 7) & 1); Serial.print(',');          // algun fallo
  Serial.println((g.mov >> 7) & 1);                             // 1 = primer dato tras un arranque
}

void guardaReg() {
  Reg g;
  g.seq = seq; seq = sigSeq(seq);
  g.f = medio(0); g.e = medio(1); g.r = medio(2);
  bool hayFallo = errores & graves();
  g.flags = (compOn ? 1 : 0) | (fase != NORMAL ? 2 : 0) | (pos << 2) | (quiereAbierta ? 16 : 0) | (clase[pos] << 5) | (hayFallo ? 128 : 0);
  g.marcha = (marchaInt > 63 ? 63 : marchaInt) | (arrInt << 6);
  g.mov = movInt | (falloDamp ? 0x40 : 0) | (primerReg ? 0x80 : 0);
  EEPROM.put(EE_LOG + (int)logHead * 8, g);
  logHead = (logHead + 1) % LOG_N;
  if (logCnt < LOG_N) logCnt++;
  imprimeReg(g);
  marchaInt = 0; arrInt = 0; movInt = 0; primerReg = false;
}

void vuelcaLog() {
  Serial.println(F("VOLCADO"));               // columnas: seq,F,E,R,comp,desc,parada,clase,abrir,minComp,arranques,movComp,fallo,arranqueArduino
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
  for (byte i = 0; i < 3; i++) { if (fallo[i]) pMedio(-128); else { pTemp(temp[i]); Serial.print(','); } }
  Serial.print(compOn); Serial.print(','); Serial.print(fase); Serial.print(',');
  Serial.print(pos); Serial.print(','); Serial.print(clase[pos]); Serial.print(',');
  Serial.print(quiereAbierta); Serial.print(','); Serial.print(reedEstable); Serial.print(',');
  Serial.print(arranques); Serial.print(','); Serial.print(compMin); Serial.print(',');
  Serial.print(puertaAb); Serial.print(','); Serial.println(alNivel);
}

void configSerie() {                           // CFG,nevera,congelador,ofs0,ofs1,ofs2,descCada,dias,usoBase,uso30,%abierta,encendidos,horas,minComp,fallos,marchaUsual
  Serial.print(F("CFG"));
  const long v[] = {setR, setF, ofs[0], ofs[1], ofs[2], (long)descCada, (long)dias, usoBase, usoMedia(), fracAb, (long)nEnc, (long)hTot, (long)cTot, (long)errores, (long)marchaUsual};
  for (byte i = 0; i < 15; i++) { Serial.print(','); Serial.print(v[i]); }
  Serial.println();
}

// ---------- Estadistica ----------
byte usoMedia() {                              // media del % diario de compresor (hasta 30 dias)
  byte n = dias < USO_N ? dias : USO_N;
  if (!n) return 0;
  unsigned int s = 0;
  for (byte i = 0; i < n; i++) s += EEPROM.read(EE_USO + i);
  return s / n;
}

void mmReset(byte i) { mnF[i] = mnR[i] = 127; mxF[i] = mxR[i] = -128; }

void mmActualiza() {
  int8_t v = medio(0);
  if (v != -128) { if (v < mnF[hIdx]) mnF[hIdx] = v; if (v > mxF[hIdx]) mxF[hIdx] = v; }
  v = medio(2);
  if (v != -128) { if (v < mnR[hIdx]) mnR[hIdx] = v; if (v > mxR[hIdx]) mxR[hIdx] = v; }
}

void horaTarea() {
  hIdx = (hIdx + 1) % 24; mmReset(hIdx);
  hTot++;
  if (horasDesc < 60000U) horasDesc++;
  if (paros && (unsigned int)hTot - hParo >= PARO_H) paros = 0;   // un dia sin repetirse: el aviso de compresor parado caduca
  if (puertaVista && sinAbrir < 60000U) sinAbrir++;
  if (hTot % 3 == 0) {                         // contadores a la EEPROM cada 3 h, para alargar su vida
    EEPROM.put(EE_COMPMIN, compMin); EEPROM.put(EE_HTOT, hTot); EEPROM.put(EE_CTOT, cTot); EEPROM.put(EE_SINABRIR, sinAbrir); EEPROM.put(EE_HDESC, horasDesc);
  }
  if (puertaVista && sinAbrir >= VAC_H && !vacaciones) { vacaciones = true; evt(F("vacaciones: inicio")); }
  if (alNivel) {
    if (alHoras) alHoras--;
    for (byte i = 0; i < sizeof(CORTE_REPITE); i++)
      if (CORTE_HORAS - alHoras == pgm_read_byte(&CORTE_REPITE[i])) { zRest = 0; bip(6, 100, 400); evt(F("corte: recuerdo")); }
    if (!alHoras) { alNivel = 0; EEPROM.update(EE_ALNIV, 0); evt(F("alarma de corte caducada")); }
    EEPROM.update(EE_ALHORAS, alHoras);
  }
}

void diaTarea() {
  byte uso = (unsigned long)compDia * 100 / 1440;
  byte head = EEPROM.read(EE_USOHEAD); if (head >= USO_N) head = 0;
  EEPROM.update(EE_USO + head, uso);
  EEPROM.update(EE_USOHEAD, (head + 1) % USO_N);
  dias++; EEPROM.put(EE_DIAS, dias);
  if (dias % USO_N == 0) {                     // mes completo: se compara con el anterior y pasa a ser la referencia
    byte m = usoMedia();
    avisoRend = m >= USO_TOPE || (usoBase > 0 && (unsigned int)m * 100 > (unsigned int)usoBase * 125 && m >= usoBase + 8);
    usoBase = m;
    EEPROM.update(EE_BASE, usoBase); EEPROM.update(EE_AVISO, avisoRend);
  }
  if (onMin >= 120) { fracAb = (fracAb * 3 + (unsigned long)abMin * 100 / onMin) / 4; if (fracAb < 10) fracAb = 10; EEPROM.update(EE_FRAC, fracAb); }
  if (dias % 2 == 0) {
    if (movDia == 0 && posConocida && dEst == D_QUIETO && objetivo == 0 && pos == 0) { vueltaMant = true; evt(F("compuerta: mantenimiento")); }
    movDia = 0;
  }
  Serial.print(F("EVT,")); Serial.print(millis() / 1000); Serial.print(F(",dia ")); Serial.print(dias);
  Serial.print(F(" uso ")); Serial.print(uso); Serial.print(F(" % media ")); Serial.print(usoMedia());
  Serial.print(F(" base ")); Serial.println(usoBase);
  compDia = 0; onMin = 0; abMin = 0;
}

void paroTarea() {                             // cada minuto
  if (!compOn || fase != NORMAL || fallo[0] || fallo[1] || puertaAb) { pMin = 0; pN = 0; return; }
  if (++pMin < 5) return;
  pMin = 0;                                    // cada 5 min de marcha seguida: muestra, y desde la tercera, juicio
  int e = temp[1] * 10, f = temp[0] * 10;
  if (pN >= 2 && e - pE[0] >= PARO_E && f - pF[0] >= PARO_F && e > pE[1] && f > pF[1]) {
    evt(F("compresor parado"));
    setComp(false);                            // tras el reposo minimo (MIN_OFF) el control lo vuelve a arrancar
    if (paros == 1) { paros = 2; errores &= ~BIT(ER_NOENF); ackMask &= ~BIT(ER_NOENF); }   // entra como fallo nuevo: historial y pitidos
    else if (!paros) paros = 1;
    hParo = hTot; pN = 0;
    return;
  }
  // Puerta del congelador: una hora por encima de -10 C y, con el compresor en marcha y la nevera bien, el congelador
  // no ha bajado nada en 10 min. (Una carga caliente tambien dispara la alarma, pero a la hora ya va bajando.)
  // Se mira tras media hora de marcha y no justo despues de un desescarche. Al saltar entra como fallo nuevo (pitidos
  // e historial aunque la alarma ya estuviera confirmada); se retira si el congelador baja medio grado en 10 min.
  if (pN >= 2 && altaTemp && altaMin >= ALTA_MIN * 2 && minDesc >= ALTA_TRAS_DESC && millis() - tCompCambio >= 1800000UL) {
    if (f <= pF[0] - 5) pCong = false;
    else if (!pCong && f >= pF[0] && !fallo[2] && temp[2] <= consR() + 2.0) { pCong = true; errores &= ~BIT(ER_ALTA); ackMask &= ~BIT(ER_ALTA); }
  }
  pE[0] = pE[1]; pF[0] = pF[1]; pE[1] = e; pF[1] = f;
  if (pN < 2) pN++;
}

void minutoTarea() {
  minutos++;
  paroTarea();
  if (digitalRead(PIN_DESC)) rTot++;           // minutos de resistencia, para el consumo (se guardan al acabar el desescarche)
  if (fase == NORMAL && minDesc < 1000) minDesc++;
  unsigned int mc = (millis() - tCompCambio) / 60000UL;            // minutos en el estado actual del compresor
  if (!altaTemp) pCong = false;
  // Los minutos de carga (pasada 1 h de lo habitual) no cuentan para el desescarche, hasta 6 h por intervalo.
  // En el preenfriado cuentan siempre: esa marcha es larga a proposito.
  carga = compOn && !preenf && !pCong && !hielo && mc > marchaUsual + CARGA_MAS && cargaMin < CARGA_TOPE;
  if (preenf) preMin++; else preMin = 0;
  if (compOn) {
    if (carga) cargaMin++; else if (compMin < 60000U) compMin++;
    cTot++; if (marchaInt < 63) marchaInt++; compDia++;
    if (!fallo[2]) { onMin++; if (quiereAbierta) abMin++; }
  }
  if (!fallo[0] && temp[0] > ALTA_TEMP) {
    if (fase == NORMAL && minutos > ALTA_GRACIA && minDesc >= ALTA_TRAS_DESC && altaMin < 60000U) altaMin++;
    if (altaMin >= ALTA_MIN) {
      altaTemp = true;
      int8_t t = (int8_t)round(temp[0]);
      if (t > maxAl) maxAl = t;
    }
  } else if (fallo[0] || temp[0] < ALTA_TEMP - 2.0) { if (altaTemp) huboAlta = true; altaMin = 0; altaTemp = false; }
  float lim = consR() + NEV_CAL;               // con 6 C salta a 10; en vacaciones (8 C), a 12
  if (!fallo[2] && temp[2] > lim) {
    if (fase == NORMAL && minutos > ALTA_GRACIA && nevMin < 60000U) nevMin++;
    if (nevMin >= NEV_CAL_MIN) nevCal = true;
  } else if (fallo[2] || temp[2] < lim - 2.0) { nevMin = 0; nevCal = false; }
  if (altaTemp || nevCal || paros == 2) {      // temperatura alta o compresor que se para: pitido cada hora hasta confirmarlo
    if ((errores & ~ackMask & (BIT(ER_ALTA) | BIT(ER_NEV) | (paros == 2 ? BIT(ER_NOENF) : 0))) && altaBip % 60 == 0) { zRest = 0; bip(3); }
    altaBip++;
  } else altaBip = 0;
  if (!fallo[2] && temp[2] < 0.0) { if (nevFrioMin < 250) nevFrioMin++; if (nevFrioMin >= NEV_FRIA_MIN) nevFria = true; }
  else if (fallo[2] || temp[2] > 1.0) { nevFrioMin = 0; nevFria = false; }
  marchaLarga = compOn && mc >= MARCHA_MAX;
  if (compOn || fallo[0] || temp[0] > setF - 6.0) relePeg = false;
  else if (mc >= RELE_MIN && temp[0] < setF - 8.0) relePeg = true;
  if (minutos % 60 == 0) horaTarea();
  if (minutos % 1440 == 0) diaTarea();
}

// ---------- Fallos ----------
unsigned int errPrueba = 0;                    // orden E mascara del puerto serie: fallos simulados (pruebas de pantalla)
void erroresTarea() {                          // cada 2 s: reune los fallos activos y avisa de los cambios
  if (compOn && !fallo[1] && eArrOk) {         // el evaporador tiene que bajar con el compresor en marcha
    if (temp[1] < -10.0 || temp[1] < eArr - 3.0) noEnfria = false;
    else if (millis() - tCompCambio >= 1800000UL) noEnfria = true;
  }
  unsigned int e = 0;
  if (fallo[0]) e |= BIT(ER_SF);
  if (fallo[2]) e |= BIT(ER_SR);
  if (fallo[1]) e |= BIT(ER_SE);
  if (falloDamp) e |= BIT(ER_DAMP);
  if (altaTemp) e |= BIT(ER_ALTA);
  if (nevCal) e |= BIT(ER_NEV);
  if (avisoDesc) e |= BIT(ER_RES);
  if (noEnfria || paros) e |= BIT(ER_NOENF);
  if (relePeg) e |= BIT(ER_RELE);
  if (nevFria) e |= BIT(ER_NFRIA);
  if (hielo) e |= BIT(ER_HIELO);
  if (avisoRend) e |= BIT(ER_REND);
  if (marchaLarga) e |= BIT(ER_MARCHA);
  if (huboAlta) e |= BIT(ER_HUBO);
  if (puertaAb && millis() - tPuerta >= PUERTA_PITA) e |= BIT(ER_PUERTA);
  e |= errPrueba;
  unsigned int cambio = e ^ errores, nuevos = e & ~errores & ~(BIT(ER_HUBO) | BIT(ER_PUERTA));
  char b[ERR_LEN];
  for (byte i = 0; i < ER_N; i++) if (cambio >> i & 1) {
    errNombre(b, i, false);
    Serial.print(F("EVT,")); Serial.print(millis() / 1000);
    Serial.print((e >> i & 1) ? F(",FALLO: ") : F(",fin: ")); Serial.println(b);
    if (nuevos >> i & 1) {                     // historial: el mas reciente primero
      for (int a = EE_HIST + HIST_N * 3 - 1; a >= EE_HIST + 3; a--) EEPROM.update(a, EEPROM.read(a - 3));
      EEPROM.update(EE_HIST, i); EEPROM.put(EE_HIST + 1, (unsigned int)hTot);
    }
  }
  if (nuevos & graves()) bip(2);                // solo pitan los fallos graves; los avisos, en pantalla e historial
  errores = e; ackMask &= e;
}

// ---------- Puerta y luz ----------
bool luzFija = false;                          // orden B 1 del puerto serie: luz de la pantalla siempre encendida (pruebas)
void puertaTarea() {                           // se llama cada 50 ms
  bool ab = digitalRead(PIN_PUERTA) == PUERTA_ABIERTA;
  if (ab == puertaUlt) { if (puertaCnt < 3) puertaCnt++; } else { puertaCnt = 0; puertaUlt = ab; }
  if (puertaCnt >= 3 && ab != puertaAb) {
    if (ab) { salVacaciones(); if (!puertaVista) { puertaVista = true; EEPROM.update(EE_PVISTA, 1); } }
    else if (millis() - tPuerta >= ADEL_ABIERTA) { adel = true; tAdel = millis(); }
    puertaAb = ab; tPuerta = millis(); proxPito = PUERTA_PITA; tLuzLcd = millis();
    evt(ab ? F("puerta abierta") : F("puerta cerrada"));
    if (ab && (errores & graves() & ~ackMask)) bip(2);   // fallo grave sin confirmar: avisa a quien abre
  }
  unsigned long d = millis() - tPuerta;
  digitalWrite(PIN_LUZ, (puertaAb && d < PUERTA_LUZ) ? HIGH : LOW);
  if (puertaAb) {
    tLuzLcd = millis();
    if (d >= proxPito) {                       // 1 pitido a los 2 min, 2 a los 3... y 5 cada minuto desde el sexto
      byte n = proxPito / 60000UL - 1;
      zRest = 0; bip(n > 5 ? 5 : n); proxPito += 60000UL;
    }
  }
  bool luz = luzFija || millis() - tLuzLcd < LCD_LUZ_T;
  if (errores & graves() & ~ackMask) {         // fallo grave sin confirmar: la luz parpadea 6 s cada minuto;
    unsigned long m = millis();                // con la puerta abierta, 3 s al abrirla y 3 s cada minuto
    if ((m % 60000UL < (puertaAb ? 3000U : 6000U) || (puertaAb && d < 3000)) && (m / 300) % 2 == 0) luz = !luz;
  }
  digitalWrite(PIN_LCD_LUZ, luz ? LCD_LUZ_ON : !LCD_LUZ_ON);
}

// ---------- Boton ----------
void guardaConsignas() {
  EEPROM.update(EE_SETR, (byte)setR); EEPROM.update(EE_SETF, (byte)setF);
  Serial.print(F("EVT,")); Serial.print(millis() / 1000); Serial.print(F(",consignas nevera "));
  Serial.print(setR); Serial.print(F(" congelador ")); Serial.println(setF);
}

bool enAlarma() { return alNivel && pagina == P_MAIN && !verTemps; }

void pulsaCorta() {
  tLuzLcd = millis(); tUI = millis();          // cada toque enciende la luz y pasa a la pagina siguiente
  if (pagina == P_AJ_R) { setR++; if (setR > 9) setR = 4; }       // nevera de 4 a 9 C
  else if (pagina == P_AJ_F) { setF -= 2; if (setF < -22) setF = -16; }
  else if (pagina == P_AJ_H) ajRes = !ajRes;
  else if (enAlarma()) { verTemps = true; tVer = millis(); }
  else pagina = pagina >= P_INFO2 ? P_MAIN : pagina + 1;
}

void pulsaLarga() {                            // 1,5 s: anula la alarma de corte o confirma los fallos
  tLuzLcd = millis(); tUI = millis();
  largaActuo = true;
  if (enAlarma()) { alNivel = 0; EEPROM.update(EE_ALNIV, 0); evt(F("corte anulado")); bip(1); }
  else if (pagina <= P_ERR && (huboAlta || (errores & graves() & ~ackMask))) {   // confirma los fallos y borra la maxima
    ackMask |= errores; huboAlta = false; maxAl = -128; evt(F("fallos confirmados")); bip(1);
  }
  else largaActuo = false;
}

void guardaAjuste() {
  guardaConsignas();
  if (ajRes == sinRes) {                       // cambiado a mano en el ajuste "Resistencia"
    sinRes = !ajRes; nFallaRes = 0; guardaRes(); if (!sinRes) compMin = 0;
    evt(sinRes ? F("resistencia NO (ajuste)") : F("resistencia SI (ajuste)"));
  }
  pagina = P_MAIN; bip(2);
}

void pulsaCinco() {                            // 5 s: entra en el ajuste; dentro, pasa al parametro siguiente y al final guarda
  tLuzLcd = millis(); tUI = millis();
  if (pagina < P_AJ_R) { pagina = P_AJ_R; ajRes = !sinRes; bip(1); }
  else if (pagina < P_AJ_H) { pagina++; bip(1); }
  else guardaAjuste();
}

void botonTarea() {                            // se llama cada 50 ms
  bool p = digitalRead(PIN_BOTON) == LOW;
  unsigned long a = millis();
  if (bootAuto) {                              // pantallas de arranque: 5 s cada una, o hasta que se toque el boton
    if (p) bootAuto = false;
    else if (a - tUI >= 5000) { tUI = a; if (pagina == P_INFO1) pagina = P_INFO2; else { pagina = P_MAIN; bootAuto = false; } }
  }
  if (p && !pulsado) { salVacaciones(); pulsado = true; tPulsa = a; largaHecha = false; cincoHecha = false; muyLargaHecha = false; largaActuo = false; }
  else if (p && pulsado) {
    if (!largaHecha && a - tPulsa >= 1500) { largaHecha = true; if (pagina < P_AJ_R) pulsaLarga(); }
    if (!cincoHecha && a - tPulsa >= 5000) { cincoHecha = true; if (!largaActuo) pulsaCinco(); }
    if (!muyLargaHecha && a - tPulsa >= 20000) {
      muyLargaHecha = true;
      setR = (int8_t)EEPROM.read(EE_SETR); setF = (int8_t)EEPROM.read(EE_SETF);   // se descarta el ajuste a medias
      pagina = P_MAIN;
      if (fase == NORMAL) { descForzado = true; evt(F("desesc forzado")); bip(3); }
    }
  }
  else if (!p && pulsado) {
    pulsado = false;
    if (!largaHecha && a - tPulsa >= 50) pulsaCorta();
  }
  if (pagina >= P_AJ_R && !pulsado && a - tUI >= 30000) guardaAjuste();   // ajuste olvidado 30 s: guarda y sale
  if (!bootAuto && pagina >= P_MINMAX && pagina <= P_INFO2 && a - tUI >= 15000) pagina = P_MAIN;
  if (verTemps && a - tVer >= 15000) verTemps = false;
}

// ---------- Pantalla ----------
void glifo(byte x, byte y, char c, byte esc, bool tinta) {
  if (c < 0x20 || c > 0x7E) c = '?';
  for (byte col = 0; col < 5; col++) {
    byte bits = pgm_read_byte(&ASCII[c - 0x20][col]);
    for (byte fil = 0; fil < 8; fil++) {
      if (!(bits & (1 << fil))) continue;
      for (byte i = 0; i < esc; i++) for (byte j = 0; j < esc; j++) {
        byte px = x + col * esc + i, py = y + fil * esc + j;
        if (px < 84 && py < 48) lcd.setPixel(px, py, tinta);
      }
    }
  }
}

void barra(byte y, byte h) {                   // franja negra de lado a lado (sustituye a writeRect de la libreria)
  for (byte x = 0; x < 84; x++) for (byte j = 0; j < h; j++) lcd.setPixel(x, y + j, true);
}

void texto(byte x, byte y, const char* s, byte esc = 1, bool tinta = true) {
  for (; *s; s++, x += 6 * esc) glifo(x, y, *s, esc, tinta);
}

void textoP(byte x, byte y, PGM_P s, bool tinta = true) {
  char b[16];
  strncpy_P(b, s, 15); b[15] = 0;
  texto(x, y, b, 1, tinta);
}

void centrado(byte y, const char* s, byte esc) { texto((84 - strlen(s) * 6 * esc + esc) / 2, y, s, esc); }

void fTemp(char* d, byte i, bool decimal) {    // texto de la temperatura de la sonda i
  if (fallo[i]) { strcpy_P(d, PSTR("--")); return; }
  int t10 = (int)round(temp[i] * 10.0);
  if (decimal && t10 >= 0 && t10 < 100) snprintf_P(d, 6, PSTR("%d.%d"), t10 / 10, t10 % 10);
  else snprintf_P(d, 6, PSTR("%d"), (int)round(temp[i]));
}

void fMedio(char* d, int8_t h) {               // medios grados a texto con un decimal
  int v = h * 5;
  if (abs(v) >= 100) snprintf_P(d, 7, PSTR("%d"), v / 10);          // de 10 grados en adelante, sin decimal: cabe en la linea
  else snprintf_P(d, 7, PSTR("%s%d.%d"), v < 0 ? "-" : "", abs(v) / 10, abs(v) % 10);
}

void pintaMain() {
  char b[16];
  textoP(0, 0, PSTR("Nevera")); textoP(46, 0, PSTR("Congel"));
  fTemp(b, 2, true); texto(19 - strlen(b) * 6, 11, b, 2);     // cada numero, centrado bajo su rotulo
  fTemp(b, 0, false); texto(65 - strlen(b) * 6, 11, b, 2);
  barra(29, 1);
  unsigned int m = (millis() - tCompCambio) / 60000UL; if (m > 999) m = 999;
  if (fase == D_GOTEO) strcpy_P(b, PSTR("Goteo"));
  else if (fase != NORMAL) strcpy_P(b, PSTR("Descongelando"));
  else if (preenf && compOn) strcpy_P(b, PSTR("Preenfriando"));
  else if (compOn) snprintf_P(b, 15, carga ? PSTR("Carga %um") : PSTR("Enfriando %um"), m);   // "Carga": marcha mucho mas larga de lo habitual, sus minutos no cuentan
  else if (quiereComp) {                       // cuenta atras del bloqueo de rearranque
    unsigned long d = millis() - tCompCambio;
    unsigned int r = d < MIN_OFF ? (MIN_OFF - d) / 1000UL : 0;
    snprintf_P(b, 15, PSTR("Espera %u:%02u"), r / 60, r % 60);
  }
  else snprintf_P(b, 15, PSTR("Reposo %um"), m);
  texto(0, 32, b);
  if (errores) {                               // fallos graves en franja negra, avisos en texto normal; el texto largo pasa letra a letra
    static byte ord = 0, mqPos = 0, mqEsp = 0;
    char e[ERR_LEN];
    byte n = 0, i;
    for (i = 0; i < ER_N; i++) if (errores >> i & 1) n++;
    if (ord >= n) { ord = 0; mqPos = 0; mqEsp = 0; }
    byte k = ord;
    for (i = 0; i < ER_N; i++) if (errores >> i & 1) { if (!k) break; k--; }
    errNombre(e, i);
    byte len = strlen(e), fin = len > 14 ? len - 14 : 0;
    if (mqPos > fin) mqPos = fin;
    if (mqPos + 14 < ERR_LEN) e[mqPos + 14] = 0;
    bool grave = graves() >> i & 1;
    if (grave) barra(39, 9);
    texto(grave, 40, e + mqPos, 1, !grave);
    if (mqPos == 0 && mqEsp < 5) mqEsp++;      // pausa al principio (1,5 s)
    else if (mqPos < fin) mqPos++;             // avanza una letra en cada refresco
    else if (mqEsp < 10) mqEsp++;              // pausa al final
    else { mqPos = 0; mqEsp = 0; ord++; }      // siguiente fallo
    return;
  }
  unsigned long a = millis();
  if (descLargo && !puertaAb && !vacaciones && (a >> 13 & 1)) {   // informativo: 8 s si y 8 no, alternando con la linea del aire
    char e[ERR_LEN];
    errNombre(e, ER_DLARGO);                   // "Desescarche N horas" no cabe: pasa letra a letra
    unsigned int t = a & 8191;
    byte fin = strlen(e) - 14, p = t < 2400 ? 0 : (t - 2400) / 300;
    if (p > fin) p = fin;
    e[p + 14] = 0;
    texto(0, 40, e + p);
    return;
  }
  PGM_P n;
  if (puertaAb) n = PSTR("Puerta abierta");
  else if (vacaciones) n = PSTR("Vacaciones");
  else if (!posConocida) n = PSTR("Aire: buscando");
  else n = pos == 1 ? PSTR("Aire abierto") : (pos >= 2 ? PSTR("Aire a medias") : PSTR("Aire cerrado"));
  textoP(0, 40, n);
}

void pintaAlarma() {
  char b[16];
  barra(0, 9);
  snprintf_P(b, 15, PSTR("CORTE LUZ %ud"), (alHoras + 23) / 24);
  texto((84 - strlen(b) * 6) / 2, 1, b, 1, false);
  textoP(3, 11, PSTR("Congelador a:"));
  snprintf_P(b, 8, PSTR("%+dC"), alTemp);
  centrado(21, b, 2);
  byte k = (millis() / 2000) % 3;              // la ultima linea alterna el aviso y como anularlo
  if (k == 0) textoP(0, 40, alNivel >= 2 ? PSTR("Comida dudosa!") : PSTR("Revisar comida"));
  else textoP(3, 40, k == 1 ? PSTR("Pulsac. larga") : PSTR(" para anular"));
}

void caja(byte x, byte y, bool llena) {        // recuadro de 10 x 5, hueco o relleno
  for (byte i = 0; i < 10; i++) for (byte j = 0; j < 5; j++)
    if (llena || i == 0 || i == 9 || j == 0 || j == 4) lcd.setPixel(x + i, y + j, true);
}

void pintaAjuste() {
  char b[8];
  textoP(3, 0, pagina == P_AJ_R ? PSTR("Ajuste nevera") : (pagina == P_AJ_F ? PSTR("Ajuste congel") : PSTR(" Resistencia")));
  if (pagina == P_AJ_H) strcpy_P(b, ajRes ? PSTR("SI") : PSTR("NO"));
  else snprintf_P(b, 8, PSTR("%dC"), pagina == P_AJ_R ? setR : setF);
  centrado(9, b, 3);
  // un recuadro por valor posible, relleno el elegido: nevera 4..9, congelador -16..-22, resistencia SI/NO
  byte n = pagina == P_AJ_R ? 6 : (pagina == P_AJ_F ? 4 : 2);
  byte sel = pagina == P_AJ_R ? setR - 4 : (pagina == P_AJ_F ? (-16 - setF) / 2 : !ajRes);
  for (byte i = 0; i < n; i++) caja(43 - n * 6 + i * 12, 32, i == sel);
  textoP(0, 40, pagina == P_AJ_H ? PSTR(" 5 s: guardar") : PSTR("5 s: siguiente"));
}

void pintaMinMax() {
  char b[16], x[8], y[8];
  int8_t a = 127, c = -128, d = 127, e = -128;
  for (byte i = 0; i < 24; i++) {
    if (mnR[i] < a) a = mnR[i]; if (mxR[i] > c) c = mxR[i];
    if (mnF[i] < d) d = mnF[i]; if (mxF[i] > e) e = mxF[i];
  }
  textoP(0, 0, PSTR("Min/Max 24 h"));
  if (a <= c) { fMedio(x, a); fMedio(y, c); snprintf_P(b, 15, PSTR("Nev %s a %s"), x, y); texto(0, 8, b); }
  if (d <= e) { snprintf_P(b, 15, PSTR("Con %d a %d"), d >= 0 ? (d + 1) / 2 : (d - 1) / 2, e >= 0 ? (e + 1) / 2 : (e - 1) / 2); texto(0, 16, b); }   // redondeo, no truncado
  snprintf_P(b, 15, PSTR("Cons %d / %d"), (int)consR(), (int)consF()); texto(0, 24, b);
  if (sinRes) strcpy_P(b, PSTR("Desc SIN resis")); else snprintf_P(b, 15, PSTR("Desc %um b%u"), descCada, descBase);   // intervalo y referencia sin hielo, en minutos
  texto(0, 32, b);
  snprintf_P(b, 15, PSTR("Uso %u%% ant %u"), usoMedia(), usoBase); texto(0, 40, b);
}

void titulo(PGM_P s) {                         // barra negra con el texto centrado en blanco
  barra(0, 9);
  textoP((84 - strlen_P(s) * 6) / 2, 1, s, false);
}

void textoPartido(byte y, char* s) {           // escribe s en lineas de 14 letras, cortando por los espacios
  while (*s) {
    byte n = strlen(s);
    if (n > 14) { n = 14; while (n && s[n] != ' ') n--; if (!n) n = 14; }
    char c = s[n]; s[n] = 0; texto(0, y, s); s[n] = c;
    s += n; if (*s == ' ') s++;
    y += 8;
  }
}

void cabecera(PGM_P f, byte a, byte b) {       // titulo en negativo con dos numeros
  char t[16];
  snprintf_P(t, 15, f, a, b);
  barra(0, 9);
  texto((84 - strlen(t) * 6) / 2, 1, t, 1, false);
}

void pintaErr() {                              // un fallo por pantalla, texto completo; alterna cada 3 s
  char b[ERR_LEN];
  byte n = 0, i;
  for (i = 0; i < ER_N; i++) if (errores >> i & 1) n++;
  if (!n) { cabecera(PSTR("FALLOS: %u"), 0, 0); textoP(12, 22, PSTR("Sin fallos")); return; }
  byte k = (millis() / 3000) % n;
  cabecera(PSTR("FALLO %u de %u"), k + 1, n);
  for (i = 0; i < ER_N; i++) if (errores >> i & 1) { if (!k) break; k--; }
  errNombre(b, i);
  textoPartido(12, b);
}

void pintaHist() {                             // los 3 ultimos fallos, uno por pantalla, y cuanto hace de cada uno
  char b[ERR_LEN];
  byte n = 0;
  while (n < HIST_N && EEPROM.read(EE_HIST + n * 3) < ER_N) n++;
  if (!n) { cabecera(PSTR("ANTERIORES: %u"), 0, 0); textoP(3, 22, PSTR("Sin historial")); return; }
  byte k = (millis() / 3000) % n;
  cabecera(PSTR("ANTERIOR %u/%u"), k + 1, n);
  unsigned int h; EEPROM.get(EE_HIST + k * 3 + 1, h);
  errNombre(b, EEPROM.read(EE_HIST + k * 3), false);
  textoPartido(12, b);
  unsigned int d = (unsigned int)hTot - h;
  snprintf_P(b, 15, d < 48 ? PSTR("hace %u h") : PSTR("hace %u d"), d < 48 ? d : d / 24);
  texto(0, 40, b);
}

void pintaInfo1() {                            // datos generales
  char b[16];
  titulo(PSTR("NEVERA v1.5"));
  const char* f = __DATE__;                    // "Mmm dd aaaa" -> dd/mm/aaaa
  byte mes;
  char m3[4] = {f[0], f[1], f[2], 0};
  PGM_P meses = PSTR("JanFebMarAprMayJunJulAugSepOctNovDec");
  for (mes = 0; mes < 12; mes++) if (!strncmp_P(m3, meses + mes * 3, 3)) break;
  snprintf_P(b, 15, PSTR("Prg %c%c/%02u/%s"), f[4] == ' ' ? '0' : f[4], f[5], mes + 1, f + 7); texto(0, 10, b);
  snprintf_P(b, 15, PSTR("Encendidos %u"), nEnc); texto(0, 18, b);
  snprintf_P(b, 15, PSTR("Total %lu h"), hTot); texto(0, 26, b);
  snprintf_P(b, 15, PSTR("  = %lu dias"), hTot / 24); texto(0, 34, b);
  snprintf_P(b, 15, PSTR("Ahora %lu h"), minutos / 60); texto(0, 41, b);   // en 42 la ultima fila de puntos caia fuera de la pantalla (visto en la nevera el 17/12)
}

void kwh(PGM_P et, unsigned long d, byte y) {  // linea "etiqueta N.N kWh" a partir de decimas de kWh
  char b[16];
  snprintf_P(b, 15, PSTR("%S %lu.%lu kWh"), et, d / 10, d % 10); texto(0, y, b);
}

void pintaInfo2() {                            // datos del compresor
  char b[16];
  titulo(PSTR("COMPRESOR"));
  unsigned long wh = (cTot * POT_COMP_W + rTot * POT_RES_W) / 60;   // compresor + resistencia de desescarche
  snprintf_P(b, 15, PSTR("Horas %lu"), cTot / 60); texto(0, 10, b);
  snprintf_P(b, 15, PSTR("Uso %lu %%"), hTot ? cTot * 10 / (hTot * 6) : 0); texto(0, 18, b);
  unsigned long d10 = wh / 100;                                     // decimas de kWh: con kWh enteros marcaba 0 las primeras 9 h de compresor
  kwh(d10 < 1000 ? PSTR("Gasto") : PSTR("Tot"), d10, 26);           // de 100 kWh en adelante "Gasto" con decimal ya no cabe
  kwh(PSTR("Dia"), hTot ? wh * 24 / hTot / 100 : 0, 34);            // al dia, estimado desde la primera hora
  snprintf_P(b, 15, PSTR("Desescarch %u"), nDesc); texto(0, 41, b);   // en 42 la ultima fila de puntos caia fuera de la pantalla (visto en la nevera el 17/12)
}

void pinta() {
  lcd.clear(false);
  if (pagina >= P_AJ_R) pintaAjuste();
  else if (pagina == P_MINMAX) pintaMinMax();
  else if (pagina == P_ERR) pintaErr();
  else if (pagina == P_HIST) pintaHist();
  else if (pagina == P_INFO1) pintaInfo1();
  else if (pagina == P_INFO2) pintaInfo2();
  else if (enAlarma()) pintaAlarma();
  else pintaMain();
  lcd.renderAll();
}

// ---------- Puerto serie ----------
void serieTarea() {
  if (!Serial.available()) return;
  char c = Serial.read();
  if (c == 'L' || c == 'l') vuelcaLog();
  else if (c == '?') configSerie();
  else if (c == 'Z' || c == 'z') {              // prueba de sonidos: 1 corte de luz, 2 temperatura alta, 3 puerta, 4 fallo nuevo
    long v = Serial.parseInt();
    zRest = 0;
    if (v == 1) bip(6, 100, 400); else if (v == 2) bip(3); else bip(2);
  }
  else if (c == 'E' || c == 'e') errPrueba = Serial.parseInt(); // pruebas: E mascara simula fallos, E 0 los quita
  else if (c == 'H' || c == 'h') {              // H 1 hay resistencia, H 0 modo sin resistencia
    sinRes = !Serial.parseInt(); nFallaRes = 0; guardaRes(); if (!sinRes) compMin = 0;
    descBase = 0;                               // resistencia nueva o cambiada: la referencia se aprende otra vez
    evt(sinRes ? F("resistencia NO") : F("resistencia SI"));
  }
  else if (c == 'B' || c == 'b') luzFija = Serial.parseInt();   // pruebas: B 1 luz fija, B 0 normal
  else if (c == 'P' || c == 'p') pulsaCorta();                  // pruebas: como una pulsacion corta
  else if (c == 'G' || c == 'g') pulsaLarga();                  // pruebas: como una pulsacion larga
  else if (c == 'K' || c == 'k') {
    long i = Serial.parseInt(), v = Serial.parseInt();
    if (i >= 0 && i <= 2 && v >= -50 && v <= 50) {
      ofs[i] = v; EEPROM.update(EE_OFS + i, (byte)ofs[i]); iniciado[i] = false;
      configSerie();
    } else Serial.println(F("ERR"));
  }
}

// ---------- Arranque ----------
// La marca se guarda dos veces (direcciones 0 y 880). Un reinicio con la alimentacion inestable puede leer mal o
// estropear la direccion 0 (21/12/2026: asi se borro todo en la nevera); los datos solo se dan por nuevos si faltan
// las DOS marcas tras varias lecturas. Si falta una, se repone y los datos se conservan.
bool marcaOk(int dir) { unsigned int m; EEPROM.get(dir, m); return m == MAGIC; }

void cargaEeprom() {
  bool m1 = false, m2 = false;
  for (byte i = 0; i < 5 && !(m1 && m2); i++) {
    delay(i ? 60 : 300);                       // deja asentarse los 5 V antes de leer y entre lecturas
    if (marcaOk(EE_MAGIC)) m1 = true;
    if (marcaOk(EE_MAGIC2)) m2 = true;
  }
  if (m1 != m2) evt(F("EEPROM: marca repuesta"));
  if (!m1 && !m2) {
    for (byte i = 0; i < LOG_N; i++) EEPROM.put(EE_LOG + (int)i * 8, (unsigned int)0xFFFF);
    for (byte i = 0; i < USO_N; i++) EEPROM.update(EE_USO + i, 0);
    EEPROM.put(EE_COMPMIN, (unsigned int)0); EEPROM.put(EE_NDESC, (unsigned int)0);
    EEPROM.update(EE_SETR, (byte)(int8_t)6); EEPROM.update(EE_SETF, (byte)(int8_t) - 18);
    for (byte i = 0; i < 3; i++) EEPROM.update(EE_OFS + i, 0);
    EEPROM.update(EE_ALNIV, 0); EEPROM.update(EE_ALTEMP, 0); EEPROM.update(EE_ALHORAS, 0);
    EEPROM.put(EE_DESCCADA, DESC_INI); EEPROM.put(EE_DIAS, (unsigned int)0);
    EEPROM.put(EE_HTOT, (unsigned long)0); EEPROM.put(EE_CTOT, (unsigned long)0); EEPROM.put(EE_NENC, (unsigned int)0);
    EEPROM.update(EE_BASE, 0); EEPROM.update(EE_AVISO, 0); EEPROM.update(EE_FRAC, 40); EEPROM.update(EE_USOHEAD, 0);
    for (byte i = 0; i < HIST_N * 3; i++) EEPROM.update(EE_HIST + i, 0xFF);
    EEPROM.update(EE_SUBIDA, 0); EEPROM.update(EE_SINRES, 0); EEPROM.put(EE_HDESC, (unsigned int)0); EEPROM.put(EE_SINABRIR, (unsigned int)0); EEPROM.update(EE_PVISTA, 0);
  }
  if (!m1) EEPROM.put(EE_MAGIC, MAGIC);
  if (!m2) EEPROM.put(EE_MAGIC2, MAGIC);
  EEPROM.get(EE_COMPMIN, compMin); EEPROM.get(EE_NDESC, nDesc);
  EEPROM.get(EE_DESCCADA, descCada); EEPROM.get(EE_DIAS, dias);
  setR = (int8_t)EEPROM.read(EE_SETR); setF = (int8_t)EEPROM.read(EE_SETF);
  for (byte i = 0; i < 3; i++) { ofs[i] = (int8_t)EEPROM.read(EE_OFS + i); if (ofs[i] < -50 || ofs[i] > 50) ofs[i] = 0; }
  alNivel = EEPROM.read(EE_ALNIV); alTemp = (int8_t)EEPROM.read(EE_ALTEMP); alHoras = EEPROM.read(EE_ALHORAS);
  usoBase = EEPROM.read(EE_BASE); avisoRend = EEPROM.read(EE_AVISO) == 1; fracAb = EEPROM.read(EE_FRAC);
  EEPROM.get(EE_HTOT, hTot); EEPROM.get(EE_CTOT, cTot); EEPROM.get(EE_NENC, nEnc);
  EEPROM.get(EE_RTOT, rTot); if (rTot > cTot) rTot = 0;           // celdas sin estrenar (0xFF) o datos reiniciados (cTot a cero): empieza de cero
  nEnc++; EEPROM.put(EE_NENC, nEnc);
  if (setR < 4 || setR > 9) setR = 6;
  if (setF < -22 || setF > -16) setF = -18;
  if (descCada < DESC_MIN || descCada > DESC_TOPE) descCada = DESC_INI;
  EEPROM.get(EE_SINABRIR, sinAbrir); puertaVista = EEPROM.read(EE_PVISTA) == 1;
  if (sinAbrir > 60000U) sinAbrir = 0;
  vacaciones = puertaVista && sinAbrir >= VAC_H;
  subUsual = EEPROM.read(EE_SUBIDA); if (subUsual > 60) subUsual = 0;
  descBase = EEPROM.read(EE_DBASE); if (descBase > DESC_MAX_MIN) descBase = 0;   // celda sin estrenar (0xFF): sin referencia
  nFallaRes = EEPROM.read(EE_SINRES); if (nFallaRes > 2) nFallaRes = 0;
  sinRes = nFallaRes == 2; if (sinRes) nFallaRes = 0;
  avisoDesc = sinRes || nFallaRes;
  EEPROM.get(EE_HDESC, horasDesc); if (horasDesc > 1000) horasDesc = 0;
  if (compMin > 3000) compMin = 0;
  if (alNivel > 2 || alHoras > CORTE_HORAS || !alHoras) alNivel = 0;
  if (fracAb < 10 || fracAb > 100) fracAb = 40;
  logInicia();
}

void compruebaCorte() {                        // compara el congelador con el ultimo dato guardado antes del apagado
  if (fallo[0] || !logCnt) return;
  Reg g;
  EEPROM.get(EE_LOG + (int)((logHead + LOG_N - 1) % LOG_N) * 8, g);
  if (g.f == -128 || g.f / 2 > CORTE_ANTES) return;              // antes no estaba frio: no es un corte
  int8_t t = (int8_t)round(temp[0]);
  byte nivel = t >= CORTE_GRAVE ? 2 : (t >= CORTE_AVISO ? 1 : 0);
  if (!nivel) return;
  if (alNivel && alTemp >= t) nivel = max(nivel, alNivel); else alTemp = t;   // se conserva el peor dato
  alNivel = nivel; alHoras = CORTE_HORAS;
  EEPROM.update(EE_ALNIV, alNivel); EEPROM.update(EE_ALTEMP, (byte)alTemp); EEPROM.update(EE_ALHORAS, alHoras);
  Serial.print(F("EVT,0,ALARMA corte de luz: congelador a ")); Serial.print(t);
  Serial.print(F(" C, antes ")); Serial.println(g.f / 2);
}

void setup() {
  const byte salidas[5] = {PIN_COMP, PIN_DESC, PIN_DAMP, PIN_LUZ, PIN_ZUMB};
  for (byte i = 0; i < 5; i++) { digitalWrite(salidas[i], LOW); pinMode(salidas[i], OUTPUT); }
  pinMode(PIN_REED, INPUT_PULLUP); pinMode(PIN_PUERTA, INPUT_PULLUP); pinMode(PIN_BOTON, INPUT_PULLUP);
  digitalWrite(PIN_LCD_LUZ, LCD_LUZ_ON); pinMode(PIN_LCD_LUZ, OUTPUT);
  Serial.begin(9600); Serial.setTimeout(300);
  lcd.begin();
  lcd.clear(false); textoP(9, 16, PSTR("Nevera v1.5")); lcd.renderAll();

  cargaEeprom();
  for (byte i = 0; i < 24; i++) mmReset(i);
  delay(800);
  leerSensores();
  bool yaHabia = alNivel;
  compruebaCorte();
  if (alNivel && (!yaHabia || alHoras == CORTE_HORAS)) bip(6, 100, 400);      // 3 s de pitidos suaves
  else bip(1);

  reedUlt = reedEstable = digitalRead(PIN_REED);
  tCompCambio = millis(); tDampFin = millis(); tLuzLcd = millis(); evalReset();
  pagina = P_INFO1; tUI = millis();            // pantallas de arranque
  Serial.print(F("ARRANQUE v1.5, datos: ")); Serial.println(logCnt);
  configSerie();
  wdt_enable(WDTO_2S);
}

void loop() {
  wdt_reset();
  static unsigned long t2s = 0, t50 = 0, tPinta = 0, tMin = 0, tLog = 0, tEst = 0;
  unsigned long ahora = millis();

  leerReed();
  dampTarea();
  zumbTarea();

  // seguridad resistencia: nunca con el compresor, nunca fuera de su fase, nunca mas del maximo aunque falle la logica
  static bool segAvisada = false;              // salvaguarda de la resistencia; se anota una vez por arranque
  if (digitalRead(PIN_DESC) && (compOn || fase != D_CALOR || millis() - tResOn > DESC_MAX + 5000UL)) {
    digitalWrite(PIN_DESC, LOW);
    if (!segAvisada) { segAvisada = true; evt(F("SEGURIDAD: resistencia cortada")); }
  }

  serieTarea();

  if (ahora - t50 >= 50) { t50 = ahora; botonTarea(); puertaTarea(); }
  if (ahora - t2s >= 2000) {
    t2s = ahora;
    leerSensores();
    mmActualiza();
    actualizaQuiere();
    descTarea();
    controlComp();
    evalTarea();
    erroresTarea();
    planifica();
  }
  if (ahora - tPinta >= 300) { tPinta = ahora; pinta(); }
  if (ahora - tMin >= 60000UL) { tMin += 60000UL; minutoTarea(); }
  if (ahora - tEst >= 10000UL) { tEst = ahora; estadoSerie(); }
  if (ahora - tLog >= 1800000UL || (primerReg && ahora > 20000UL)) { tLog = ahora; guardaReg(); }
}
