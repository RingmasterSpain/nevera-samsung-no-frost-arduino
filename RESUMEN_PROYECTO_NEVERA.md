# Resumen del proyecto: nevera Samsung reparada con un Arduino

Actualizado el 29/12/2026. El proyecto explicado de un vistazo y, al final, el diario técnico completo de la reparación.

- **A.** El proyecto en un minuto
- **B.** Los pasos, en orden
- **C.** Cómo queda montado
- **D.** Qué hace el programa
- **E.** Lecciones aprendidas
- **F.** Pendiente
- **Anexo.** Diario técnico completo (12 a 24/12/2026)

---

## A. El proyecto en un minuto

Nevera combi no-frost Samsung **SR-L3916B**, de unos 17 años, que dejó de enfriar. Tenía **dos averías**: la placa de control cortaba y rearrancaba el compresor a destiempo, y la resistencia de desescarche estaba cortada. En vez de cambiar la placa entera se hizo un **híbrido**: de la original se aprovechan los relés, el driver y la fuente, y un **Arduino Nano** sustituye al microcontrolador. De paso, la nevera recupera el ajuste de temperatura, que no tenía, y gana pantalla, alarmas y un desescarche que se adapta.

| Dato | Valor |
|---|---|
| Nevera | Samsung SR-L3916B (BOM SL39WJ2/XES), compresor DK4A1Q-L1U |
| Placa | DA41-00022A, micro con etiqueta «COMBI SEMI» |
| Control nuevo | Arduino Nano (RobotDyn, CH340) + pantalla Nokia 5110 + un botón + zumbador |
| Resistencia nueva | Silicona flexible, 150 W y 4 m (la original era de 310 W) |
| Tiempo | Del 12 al 17/12/2026 hasta tener el Nano instalado; protecciones el 22/12; ajustes hasta hoy |
| Alternativa descartada | Placa nueva por 18,20 €, sin stock comprobado ni certeza de que fuera la misma variante |
| Código | https://github.com/RingmasterSpain/nevera-samsung-no-frost-arduino (GPL-3.0) |
| Entrada del blog | https://miqueridopinwino.blogspot.com/2026/12/reparacion-nevera-samsung-sr-l3916b-no.html |

**Estado.** La nevera funciona con el Nano desde el 17/12. La última versión probada en ella es la del 22/12; los cambios del 23 al 26/12 están compilados y publicados, pero **sin probar todavía en la nevera**.

## B. Los pasos, en orden

1. **Síntomas.** No enfriaba, clics de relé cada medio minuto, el compresor se paraba a los 1-3 minutos, la luz interior se apagaba sola y algunos arranques acababan en zumbido y «clack» del protector. Desenchufada 10 minutos, volvía a ir un rato.
2. **Lo típico primero.** Condensadores electrolíticos nuevos, soldaduras repasadas y reguladores 7812 y 7805 cambiados. No lo arregló.
3. **La prueba decisiva.** Un puente entre COM1 y COMP, saltándose el relé del compresor: 15 minutos seguidos enfriando. El compresor y el ventilador estaban bien; **la culpable era la placa**.
4. **La idea.** Conservar lo que funciona (relés, driver IC04, transformador y fuente) y sustituir solo al que manda.
5. **Desconectar el micro sin cortar pistas.** IC04 desoldado y puesto en un zócalo con las patillas de entrada (1 a 7) dobladas hacia fuera; ahí se sueldan los cables del Arduino. La luz va por el transistor Q702, al que se le levanta la pata de la base.
6. **Averiguar qué mueve cada cosa**, con el polímetro en continuidad y sin tensión: patilla 1 compuerta, 2 compresor y ventilador, 3 resistencia de desescarche.
7. **Unos días con un Arduino Uno de pruebas** (desde el 13/12), con el portátil al lado leyendo los datos. Sirvió para comprobar la idea y descubrir lo que sigue.
8. **Segunda avería.** Las sondas no subían en el primer desescarche. El medidor de enchufe lo delató: con el relé activado, 30 W en vez de los más de 300 esperables. La resistencia medía 4,6 MΩ (abierta); el fusible térmico estaba bien (1,1 Ω).
9. **Cambio de la resistencia (16/12).** La original salió doblando sus patillas de aluminio y tirando con cuidado. La nueva va en zigzag por delante del evaporador y por la bandeja, sujeta con bridas y en serie con el fusible térmico. Prueba: de 15,2 a 20,3 °C en 4 min 47 s.
10. **Compuerta medida a la vista (16/12).** El motor gira siempre en el mismo sentido y solo hay un pulso por vuelta, así que se midió qué apertura corresponde a cada segundo de motor. Antes se quedaba a medio cerrar.
11. **Versión definitiva.** Nano con pantalla Nokia 5110, un botón y zumbador. Bootloader Optiboot grabado con un Mega 2560, para ganar memoria y evitar que se quede en bucle si salta el watchdog.
12. **Montaje en la tira de mandos (17/12).** Ventana recortada en el hueco del antiguo botón de temperatura y todo fijado con cola caliente.
13. **Problemas de verdad (20 y 21/12).** Reinicios al parar el compresor, la memoria borrada en uno de ellos y un «Enfriando» con el compresor parado.
14. **Protecciones contra picos (22/12)** en los 5 V, el reed y la puerta, y versión del programa que no pierde los datos en un reinicio y detecta el compresor parado.
15. **Afinado con el uso (23 y 24/12).** Una carga de 16 bebidas calientes provocó un desescarche innecesario: ahora el programa distingue una carga del hielo y aprende cuánto tarda un desescarche sin hielo. Pendiente de cargar.

## C. Cómo queda montado

| Pin del Nano | Va a |
|---|---|
| D2 | IC04 patilla 2: compresor y ventilador (relé RY72) |
| D3 | IC04 patilla 3: resistencia de desescarche (RY71) |
| D4 | IC04 patilla 1: motor de la compuerta (RY73) |
| D5 | Base de Q702: luz interior (RY74) |
| D6 / D7 | Zumbador / botón a masa |
| D8, D9, D10, D11, D13 | Nokia 5110: CE, RST, DC, DIN, CLK (con resistencias en serie; la pantalla va a 3,3 V) |
| A0 | Luz de fondo de la pantalla, con unos 380 Ω |
| A1, A2, A3 | Sondas NTC 502AT de congelador, evaporador y nevera, cada una con 5 kΩ a 5 V |
| A4 / A5 | Reed de la compuerta / interruptor de puerta |
| 5V y GND | Salida del 7805 de la placa (al pin 5V, **no** a VIN) y masa de la placa |

**Protecciones.** Entre 5V y GND del Nano: zener de 5,6 V 1 W, electrolítico de 330 µF 25 V y 100 nF. En el reed y la puerta: 4,7 kΩ a 5 V **en el lado del cable**, 1 kΩ en serie hacia la patilla y 100 nF de la patilla a masa. En esta nevera se montaron resistencias de 5 kΩ, que eran las disponibles, y funciona; los valores correctos son los del esquema.

Esquemas: `Esquema_pines_Nano.svg`, `Esquema_protecciones_Nano.svg`, `Esquema_bootloader_Mega_Nano.svg`. (`Esquema_cableado_Arduino.svg` es el del Uno de pruebas: compuerta, luz y zumbador van a otros pines.)

## D. Qué hace el programa

- **Compresor:** según el congelador (consigna −18 °C, ±2) y también si la nevera se calienta (consigna 6 °C, ajustable de 4 a 9); siempre con 10 minutos mínimos de parada y de marcha. Es justo lo que no respetaba la placa averiada.
- **Compuerta de aire:** cerrada, a medias o abierta. Se decide al arrancar el compresor y cada 15 minutos.
- **Desescarche adaptativo:** cada 6 a 24 horas de compresor y como mucho cada 3 días. Antes enfría 3 °C de más; termina a +15 °C o por tiempo (45 minutos en la versión cargada, 52 en la nueva).
- **Alarmas:** corte de luz largo (compara con la temperatura guardada antes del apagón), temperatura alta, sondas, compuerta, resistencia, compresor que no enfría y puerta abierta. Solo pitan los fallos graves, la puerta abierta y el corte de luz.
- **Extras:** modo vacaciones a los 15 días sin abrir (nevera a 8 °C para ahorrar), mínimas y máximas de 24 h, historial de fallos, horas y consumo estimado.
- **Un solo botón:** toque, pasar página; 1,5 s, confirmar fallo; 5 s, ajustar; 20 s, forzar un desescarche.

Detalle de mensajes y sonidos en `MENSAJES_Y_AVISOS.md`; historia de versiones en `CHANGELOG.md`.

## E. Lecciones aprendidas

Sirven para cualquier otra nevera:

1. **Comprueba el compresor antes de comprar nada.** El puente del relé separó «placa» de «compresor» en 15 minutos.
2. **Puede haber más de una avería.** Con la placa resuelta, la nevera se habría llenado de hielo igualmente por la resistencia.
3. **Un relé que hace clic no demuestra que la carga funcione.** Lo demostró un medidor de enchufe.
4. **Copia lo que la placa original lleva en cada entrada.** Tenía 1 kΩ y 100 nF en las sondas y 4,7 kΩ en reed y puerta. Al saltarse el micro se quedaron fuera, y se echaron en falta.
5. **Lo que funciona en la encimera puede fallar instalado.** Cables largos junto a los de 230 V y menos condensadores: empezaron los reinicios.
6. **Las protecciones, antes de pegar nada.** Añadirlas con todo ya montado costó mucho más.
7. **Usa la tabla de la sonda, no la fórmula genérica.** A −20 °C la fórmula marcaba unos 2 °C de más.
8. **Mide las cosas a la vista cuando puedas.** El programa intentaba «aprender» las posiciones de la compuerta; mirarla y cronometrarla lo resolvió en un rato.
9. **Ten cuidado con lo que el programa da por supuesto.** Contaba minutos de compresor como si fueran hielo, y unas cervezas calientes lo engañaron.

---

## F. Pendiente

- Cargar y probar la versión del 26/12 (32 156 bytes, 99 % de la memoria; quedan 100 bytes).
- Confirmar que los reinicios han desaparecido, mirando «Encendidos».
- Ver la duración real de los desescarches. El 24/12 la pantalla marcaba «Desc 360m n4»: cuatro desescarches y el intervalo en el mínimo de 6 horas.
- Comprobar que el programa nuevo aprende su referencia (la «b» de la página de datos deja de ser 0).
- Mirar si queda hielo en la parte trasera de arriba del evaporador, la menos cubierta por la resistencia nueva.
- Comprobar a la vista la posición media de la compuerta, que está estimada.

---

# Anexo. Diario técnico

Notas tomadas durante la reparación, en orden y con lo que se sabía en cada momento. Lo que después cambió está marcado como **[Superado]**. Las referencias a «sección N» son a los apartados de este anexo.

### 1. La nevera

- Combi Samsung no-frost, unos 17 años.
- Placa principal: **DA41-00022A**, micro con etiqueta "COMBI SEMI".
- Diagrama pegado en la nevera: **DA68-00476C**.
- **Etiqueta de la nevera** (14/12/2026):
  - Modelo: **SR-L3916B**
  - BOM name: **SL39WJ2/XES**
  - Compresor: **DK4A1Q-L1U**
  - Alimentación: 230 V / 50 Hz
- Otros modelos que montan esa placa según tiendas: SR-L3916A, SR-L3928B, RL39SBSW, RL36SBSW.
- Le falta la placa de botones/luces ("PANEL PCB", conector CN50); funcionaba sin ella, sin regulación de temperatura.

### 2. Diagnóstico

Síntomas: no enfriaba, clics de relés cada 30 s aprox., paradas del compresor a los 1-3 min, luz interior que se apaga sola a los 10-30 s de abrir la puerta, y arranques fallidos del compresor (zumbido y "clack" del protector).

Hechos comprobados:

- Tras desenchufar 10 min, volvía a funcionar un rato. El fallo es aleatorio.
- Se cambiaron los electrolíticos (C101, C102, C103) y se repasaron soldaduras: no lo arregló.
- **Prueba decisiva:** con un puente entre COM1 y COMP (relé RY72 puenteado), el compresor y el ventilador funcionaron 15 min seguidos y enfriando.
- Conclusión: **compresor, PTC, protector y ventilador están bien. La culpable es la placa**, que corta y rearranca el compresor a destiempo; los bloqueos con "clack" eran por arrancar contra presión.
- El interruptor de puerta funciona (al pulsarlo la luz vuelve 10 s): es la placa la que corta la luz.

- **12/12/2026:** cambiados el 7812 y el 7805 por L7812CV y L7805CV. Sigue fallando: el motor se paró a los 5 s. Los reguladores quedan descartados.

Sin confirmar:

- Nunca se llegaron a medir los **12 V (salida del 7812) bajo carga**. No se sabe si el fallo es de alimentación o del micro.
- Hipótesis no verificada: entrada TEST/FAST del micro activada (tiempos acortados).
- Hipótesis no verificada: los clics periódicos podrían ser el relé de la compuerta (damper) reintentando.

### 3. Decisión tomada

Hacer un **híbrido**: conservar de la placa vieja la parte de relés y alimentación de 12 V, y sustituir el control por un Arduino.

- Hay placa nueva DA41-00022A a 18,20 EUR (repuestossamsung.es, samsungparts.eu), sin stock comprobado y sin confirmar que sea la variante "SEMI". Se descartó de momento en favor del Arduino, que además recupera la regulación de temperatura.

### 4. Cableado de la nevera (del diagrama DA68-00476C)

**CN71 (conector rojo, 230 V):**

| Pin | Cable | Serigrafía | Función | Relé |
|---|---|---|---|---|
| 1 | amarillo | DEF-HET | resistencias de desescarche (con fusible térmico en serie) | RY71 |
| 3 | azul celeste | COMP | compresor **y** ventilador (van en paralelo) | RY72 |
| 5 | gris | COM1 | fase común | - |
| 7 | blanco | GD-MOT | motor de la compuerta (damper) | RY73 |
| 9 | rosa | ROOM-LAMP | luz interior | RY74 |

**CN70 (conector blanco pequeño):** pines 5 y 7 (azules) = secundario del transformador, unos 17 VAC; pin 1 (rojo) = neutro (COM2), a 230 V.

**CN30 (sensores, baja tensión):**

| Pin | Cable | Función |
|---|---|---|
| 1 | azul | sensor congelador (F-ROOM) |
| 2 | rosa | sensor evaporador (F-EVAP) |
| 3 | amarillo | sensor nevera (R-ROOM) |
| 4 | naranja | reed de la compuerta |
| 5 | rojo | interruptor de puerta |
| 6 | marrón | común |

Sensores: NTC **502AT**, 5 kOhm a 25 °C (ref. DA32-10105B). Medido: 5,5 kOhm a temperatura ambiente. Curva supuesta B=3324 (aprox. 13,9 kOhm a 0 °C, 30-35 kOhm a -18 °C), pendiente de calibrar.

### 5. Diseño del híbrido

**Se conserva de la placa vieja:** los 4 relés, el driver IC04, la alimentación de 12 V (transformador, diodos D101-D104, 7812), CN70, CN71, varistor VAR01 y supresor SP71.

**IC04 = Samsung S1P2655A03** (equivalente al ULN2003A según mi conocimiento, no verificado con hoja de datos): patillas 1-7 entradas, 8 masa, 9 a +12 V, 10-16 salidas; cada entrada tiene su salida enfrente (1-16, 2-15 ... 7-10).

**Anular el micro original (IC01):** cortar las pistas que entran en las patillas 1-7 de IC04, o bien desoldar IC04, poner zócalo y montarlo con las patillas 1-7 dobladas hacia fuera.

**Pendiente de localizar con polímetro:** qué entrada de IC04 corresponde a cada relé (continuidad entre salidas 10-16 y bobinas de RY71-RY74).

**Arduino Uno + LCD Keypad Shield 16x2** (el shield ocupa D4-D10 y A0):

| Arduino | Va a |
|---|---|
| D2 | entrada IC04 de RY72 (compresor + ventilador) |
| D3 | entrada IC04 de RY71 (desescarche) |
| D11 | entrada IC04 de RY73 (compuerta) |
| D12 | entrada IC04 de RY74 (luz) |
| D13 | zumbador SFM-27 |
| A1 | azul CN30 (congelador), resistencia 4,7-5,1 kOhm a 5 V |
| A2 | rosa CN30 (evaporador), resistencia a 5 V |
| A3 | amarillo CN30 (nevera), resistencia a 5 V |
| A4 | naranja CN30 (reed compuerta), pull-up interno |
| A5 | rojo CN30 (puerta), pull-up interno |
| GND | marrón CN30 y masa de la placa vieja (patilla 8 de IC04) |

Alimentación del Arduino: cargador 230 VAC a 5 V 2 A. CN30 pasa del mazo al Arduino, ya no a la placa vieja.

### 6. Archivos generados

- `nevera_test.ino`: programa de **prueba de cableado** (no es el control definitivo). **Compila sin errores para Arduino Uno** (12/12/2026, core arduino:avr 1.8.8, LiquidCrystal 1.0.7). La copia de trabajo está en `Dropbox/Arduino/nevera_test/` (cada proyecto Arduino va en su carpeta dentro de `Dropbox/Arduino`). Muestra las 3 temperaturas, puerta y reed; ARRIBA/ABAJO eligen relé, SELECT lo conmuta. Protecciones: compresor bloqueado 7 min tras arrancar el Arduino y tras cada parada; desescarche máx. 60 s; compuerta máx. 120 s. `R_PULLUP` puesto a 5000 (resistencias de 5 kOhm, 13/12/2026).
- `Inventario_componentes.docx`: inventario de componentes por familias.

### 7. Componentes disponibles relevantes

- Arduino Uno, LCD Keypad Shield 16x2, zumbadores SFM-27, cargador 5 V 2 A, resistencias, portafusibles, bornas, caja.
- Reguladores **L7812CV** y **L7805CV** para sustituir los MC7812CT y MC7805ACT de la placa (el 7805 es opcional en el híbrido).
- Mini voltímetro digital de 3 cables (útil para vigilar los 12 V).
- Reserva: módulos de relés de 5 V y 10 A (2 de 2 canales, 1 de 1 canal), Nano, OLED I2C, reloj Tiny RTC, condensador X2 KNB1560 0,22 uF.

### 8. Pendientes, por orden

1. ~~Cambiar el 7812 y el 7805 por los L78xxCV.~~ Hecho; no resolvió el fallo.
2. Localizar las entradas de IC04 de cada relé y anular el micro.
3. Cablear el Arduino según la tabla.
4. Cargar `nevera_test.ino` (ya compila).
5. Con el programa de prueba, obtener los datos que faltan:
   - 12 V con los cuatro relés activados a la vez.
   - Calibración de sensores (agua con hielo = 0 °C, y congelador con termómetro).
   - Si la puerta marca 0 o 1 al abrirla.
   - Qué hace la compuerta al activar su relé y cuándo cambia el reed.
6. Escribir el programa definitivo.

### 9. Lógica prevista del programa definitivo

**[Superado]** Los valores actuales están en el apartado D y en la cabecera del programa.

- **Frío:** compresor ON si congelador > -17 °C aprox., OFF si < -21 °C aprox. (valores típicos, a afinar).
- **Protección:** mínimo 7-10 min de parada antes de rearrancar, también tras reinicio o corte de luz.
- **Desescarche:** cada 8-10 h acumuladas de compresor; resistencia hasta que el evaporador marque unos +10 °C o 30 min máx.; pausa de goteo 5-10 min.
- **Compuerta:** abrir si nevera > 5 °C aprox., cerrar si < 3 °C aprox. (comportamiento del motor y del reed por determinar; primera versión: dejarla fija).
- **Luz:** encendida con la puerta abierta. **Zumbador:** alarma de puerta abierta.
- **Seguridad:** relés en reposo al arrancar o colgarse, watchdog, tiempo máximo de resistencia, modo de emergencia por tiempos si falla un sensor, conservar el fusible térmico de las resistencias.

### 10. Seguridad

La zona de relés, CN71 y el pin rojo de CN70 están a 230 V. El lado de pistas de la placa queda con tensión al descubierto: montarla en su caja o sobre aislante, y desenchufar antes de tocar o soldar. Esperar 10 min antes de rearrancar el compresor tras una parada.

### 11. Esquema encontrado (manual de servicio de la familia SR-L39)

Fuente: manual de servicio Samsung SRL3928B(A) / SRL3916B(A), apartado 12-2 "SEMI ELECTRONIC MODEL", página 46:
https://www.manualslib.com/manual/1103038/Samsung-Srl3928b-A.html?page=46

**Aviso:** es el esquema de la familia, no está confirmado que sea exactamente la DA41-00022A. En el esquema no aparece el relé de compuerta RY73 ni se usa el pin 7 de CN71, y el driver figura como "KA2657", mientras que esta placa tiene RY73 e IC04 = S1P2655A03. Hay que contrastarlo con fotos de la placa o con el polímetro.

Lo que se lee en el esquema:

- Micro IC01: Toshiba **TMP87C846N**. Reset: IC02 KA7533. Cristal con dos condensadores de 30 pF.
- Fuente: D101-D104 (1N4007), C101 1000 uF/35 V, REG1 7812, C102 470 uF/25 V, REG2 7805, C103 100 uF/16 V. Varistor ZNR1 entre CN70-1 y la fase.
- **RY71 (desescarche):** micro patilla 12 (P03) -> driver entrada 3 -> salida 14 -> bobina.
- **RY72 (compresor + ventilador):** micro patilla 13 (P02) -> driver entrada 2 -> salida 15 -> bobina. Es un relé conmutado (VSB-12TB): el contacto NO va a COMP y, por lo que se ve, el NC alimenta el contacto de RY71, es decir, la resistencia solo puede recibir tensión con el compresor parado (enclavamiento).
- **RY74 (luz): NO pasa por el driver.** Micro patilla 15 (P01) -> transistor Q702 (R1005, con resistencias integradas) -> bobina, con diodo D703 (1N4007) en paralelo.
- Entrada 1 del driver (micro patilla 14): destino no legible; candidata a RY73 en esta placa.
- Sensores (CN30-1, 2, 3): resistencia de 10 k 1 % a Vcc (R301, R303, R305), 1 k en serie y condensador 104 a masa.
- CN30-4 (naranja) y CN30-5 (rojo, puerta): resistencias de 4,7 k a Vcc (R401, R403). **CN30-6 (marrón) es masa.**
- TEST / FAST OPTION: micro patilla 16 (P00), con R406 4,7 k a Vcc, R405 1 k y un pulsador "TEST S/W" a masa. Hay además una patilla 17 "TEST".
- Matriz de diodos D801-D815 "FUNCTION OPTION" (configuración de modelo) y un segundo driver IC03 para el panel.

Consecuencias para el híbrido:

- D12 (luz) probablemente no va a IC04 sino a la base de Q702 (la pista que viene de la patilla 15 del micro). Hay que cortar esa pista del micro igual que las de IC04.
- Probable asignación de IC04 a comprobar por continuidad: patilla 2 = compresor, patilla 3 = desescarche, patilla 1 = compuerta (sin confirmar).
- S1P2655A03: la hoja de datos de Samsung lo describe como 7 Darlington con resistencia de base en serie para TTL/CMOS a 5 V, igual que el ULN2003A; la serie A01-A05 calca la ULN2001-2005. Patillaje aún sin contrastar: comprobar que la 8 es masa y la 9 va a +12 V.

### 12. Fotos de la placa (12/12/2026, carpeta `fotos_placa/`)

Confirmado en las fotos:

- Placa DA41-00022A, micro con etiqueta "COMBI SEMI", soldado directamente (sin zócalo).
- IC04 = SAMSUNG S1P2655A03-D0 (DIP-16). En la cara de pistas, la patilla 8 y la 9 tienen cada una un pad doble.
- Cuatro relés: RY72 grande (VSB 12 V) y RY71, RY73, RY74 pequeños (F3AA012E, 12 V, 3 A 250 VAC).
- Existe Q702 (serigrafía E-C-B) junto a las patillas 15-20 del micro, y un único diodo de bobina, D703, junto a IC04. Encaja con el esquema: RY74 (luz) va por Q702 y los otros tres relés por IC04.
- IC03 = Toshiba TD62783AP (driver del panel), IC05 de 8 patillas, pulsador TEST junto a IC02, puente/pad "FAST" junto a R405-R406, BZ1 sin montar. De la matriz de diodos solo hay dos montados.
- Las 7 entradas de IC04 salen en un haz de pistas que rodea el integrado y va hacia el micro; las salidas van por el borde inferior hacia las bobinas. En las fotos no se distingue qué salida va a cada relé.
- **El puente de cable negro entre COMP y COM1 sigue soldado** en la cara de pistas. Mientras esté, compresor y ventilador funcionan siempre que haya tensión, mande lo que mande la placa. Hay que quitarlo antes de probar el híbrido.

Método elegido para anular el micro sin cortar pistas:

- IC04 en zócalo con las patillas 1-7 dobladas hacia fuera; los cables del Arduino se sueldan a esas patillas.
- Q702: levantar la pata de base (B) y soldar ahí el cable de D12.

Mediciones hechas por el usuario (12/12/2026, sin tensión, en continuidad):

- IC04 patilla 8 = masa. Confirmado.
- IC04 patilla 9 = salida del 7812 (+12 V). Confirmado. El S1P2655A03 tiene el patillaje del ULN2003A.
- **IC04 salida 16 -> RY73 (compuerta); entrada = patilla 1.**
- **IC04 salida 15 -> RY72 (compresor + ventilador); entrada = patilla 2.**
- **IC04 salida 14 -> RY71 (desescarche); entrada = patilla 3.**
- RY74 (luz): ninguna salida de IC04 llega a su bobina; el colector de Q702 sí da continuidad con ella. Va por Q702.
- Aislamiento: sin continuidad entre la masa (patilla 8) y CN70-1 / CN71. Confirmado.
- En la prueba del 12/12 (parada a los 5 s) el puente COMP-COM1 **estaba quitado**: fue la placa la que paró el motor. El diagnóstico se mantiene.

### 13. Cableado definitivo Arduino - placa

**[Superado]** Es el del Uno de pruebas. En el Nano la compuerta va a D4, la luz a D5 y el zumbador a D6 (apartado C).

| Arduino | Va a |
|---|---|
| D2 | IC04 patilla 2 (doblada fuera del zócalo) - RY72 compresor + ventilador |
| D3 | IC04 patilla 3 (doblada) - RY71 desescarche |
| D11 | IC04 patilla 1 (doblada) - RY73 compuerta |
| D12 | pata de base (B) de Q702, levantada de la placa - RY74 luz |
| GND | masa de la placa (patilla 8 de IC04 o negativo de C101) y marrón de CN30 |

Las patillas 4-7 de IC04 también se doblan y quedan al aire. El resto (D13, A1-A5) como en la sección 5. Coincide con `PIN_RELE = {2, 3, 11, 12}` del programa: no hay que cambiar el código.

Esquema gráfico de este cableado: `Esquema_cableado_Arduino.svg` (se abre con el navegador). **Alimentación del Arduino (decisión del usuario, 13/12/2026): salida del 7805 de la placa al pin 5V del Arduino, sin cargador.** El cable de +5 V lleva un conector para desenchufarlo al programar por USB (el usuario programa siempre con la placa sin tensión). Pendiente de vigilar en la primera prueba: temperatura del 7805 (no lleva disipador) y estabilidad de los 5 V. Esto sustituye a la línea "Alimentación del Arduino: cargador" de la sección 5.

### 14. Estado a 13/12/2026

- Montaje hecho: IC04 en zócalo con patillas 1-7 levantadas, base de Q702 levantada, resistencias de sensores de 5 kOhm (medidas: 5,04 / 5,05 / 5,01), Arduino alimentado de momento por USB con GND unido a la patilla 8 de IC04.
- `nevera_test.ino` cargado en el Uno (COM7). Añadidos: **modo banco** (arrancar con IZQUIERDA pulsado quita el bloqueo del compresor; B al final de la línea 1; solo con CN71 desenchufado) y descarte de la primera lectura al cambiar de sensor.
- **Etapa 1 (sin cargas, CN71 desenchufado): superada según el usuario.** Los cuatro relés hacen clic con la orden del Arduino y los 12 V aguantan con los cuatro activados (valor no anotado). El relé que soltó "al cabo de un rato" era uno de los que el programa apaga por tiempo.
- Pendiente: prueba de media hora con Luz y Comp en ON (no consta si se hizo) y etapa 2 con CN71 y CN30 conectados (sensores, puerta, compuerta/reed, compresor).

### 15. Programa preliminar de control en marcha (13/12/2026)

- **`nevera_control.ino` v0.2** cargado en el Uno (copia de trabajo en `Dropbox/Arduino/nevera_control/`, copia en esta carpeta). Sustituye al de prueba para dejar la nevera funcionando sola.
- Consignas fijas en el código: congelador -18 (marcha a -16, paro a -20), nevera 3 (abrir a 4, cerrar a 2); la nevera arranca el compresor por encima de 5. Mínimo 10 min parado y 10 min en marcha. **Los botones aún no cambian la temperatura** (pendiente para la siguiente versión; DERECHA muestra datos).
- Compuerta: prueba con CN71 conectado -> el reed está normalmente en 1 y da un pulso a 0 de unos 2 s cada 12 s con el motor girando. El programa usa 4 paradas (0 y 2 en el pulso, 1 y 3 media vuelta después) y aprende cuáles enfrían midiendo el cambio de la nevera en ventanas de 8 min con el compresor en marcha. Falta confirmar a la vista qué parada es "abierta".
- Desescarche: cada 480 min de compresor, fin a +10 C en evaporador o 25 min, goteo 5 min.
- Luz apagada: interruptor de puerta sin conectar (el usuario indica que cierra al abrir la puerta).
- Registro: EEPROM cada 10 min (126 datos; enviar `L` por serie para volcarlo) y `registro_nevera.csv` en esta carpeta, escrito por `registro_serie.ps1` desde el puerto COM7.
- Arduino alimentado por USB desde el ordenador. Sensores sin calibrar.
- Primer arranque real: 11:19 compuerta localizada por pulso; 11:23 compresor ON. Lecturas de partida: F 0,9 / E 0,8 / R 14,3.

### 16. Versión definitiva en preparación: Nano + Nokia 5110 (13/12/2026)

- **Decisión del usuario:** la versión definitiva irá en el RobotDyn Nano que ya tiene cableado a una pantalla Nokia 5110 (PCD8544, 84×48), con **un solo botón**. Se descarta la OLED (se quema con imagen fija). Hay una segunda Nokia de repuesto. Inventario actualizado.
- **Programa:** `Dropbox\Arduino\nevera_nano\nevera_nano.ino` (v1.0), copia en esta carpeta. Compila para `arduino:avr:nano:cpu=atmega328old` con la librería `Dropbox\Arduino\libraries\PCD8544_SPI` (22,9 kB de 30,7 kB; 1024 B de RAM). **Sin probar en la nevera**: el Uno sigue con `nevera_control` v0.2.
- **Pines del Nano:** D2 compresor, D3 desescarche, D4 compuerta, D5 luz (Q702), D6 zumbador, D7 botón a masa, D8 DC, D9 RST, D10 CE, D11 DIN, D13 CLK (los de la librería), A0 luz de fondo, A1–A3 NTC, A4 reed, A5 puerta. Ojo: compuerta, luz y zumbador cambian de pin respecto al Uno.
- **Añadido sobre v0.2:** consignas en EEPROM ajustables con el botón (nevera 2–6, congelador −16/−18/−20/−22); alarma de corte de luz largo (compara con el último dato guardado; ≥ −9 °C revisar, ≥ 1 °C comida dudosa; 3 s de pitidos y aviso una semana, se borra con pulsación larga); alarma de congelador > −10 °C más de 2 h; puerta (luz 5 min, pitido a los 2 min); compuerta cerrada en el desescarche; desescarche adaptativo (360–720 min de compresor); vigilancia de rendimiento con media de 30 días frente a la base de los primeros 30 (avisa solo desde el día 60, +25 %); ciclo de compuerta aprendido si falla la sonda de la nevera; vuelta diaria de compuerta; corrección de sondas por puerto serie (`K n v`); mínimas/máximas de 24 h; registro cada 30 min sin celdas de cabecera (para no gastar la EEPROM).
- **Pendiente antes de usarlo:** comprobar el cableado real Nokia–Nano contra los pines de la librería, el nivel que enciende la luz de fondo (`LCD_LUZ_ON`), tipo de zumbador, calibrar sondas, y prueba en banco con CN71 desenchufado.
- **v1.1 (13/12/2026, a petición del usuario):** vuelta de mantenimiento de la compuerta cada 2 días sin moverse (no cada día); alarma de congelador > −10 °C a la media hora (no 2 h), sin contar el desescarche ni los 45 min siguientes; rendimiento comparado mes contra mes anterior (se adapta a verano/invierno), con tope absoluto del 85 % de compresor para no dejar pasar una degradación lenta.

### 17. v0.3 en el Uno y primera prueba de desescarche (13/12/2026, 13:55)

- **v0.3 cargada en el Uno** (copia en esta carpeta): órdenes por puerto serie `D` (desescarche forzado), `X` (cortarlo), `R n`, `F n` (consignas, se guardan en EEPROM 10/11), `?`. `registro_serie.ps1` envía al Arduino lo que se escriba en `orden.txt` (y borra el archivo), sin soltar el puerto.
- **Salvaguardas añadidas al desescarche:** fin a +10 °C en cualquiera de las dos sondas del congelador; corte si a los 8 min ninguna ha subido 2 °C; corte si fallan las dos; tope de 25 min comprobado también en `loop()`.
- **Prueba (usuario en remoto):** resistencia ON 13:55:48, cortada por la salvaguarda a las 14:03:50. Sonda A2 ("evaporador"): −16,1 → mínimo −18,6 (min 3) → −16,3 (min 8). Sonda A1 ("congelador"): −19,2 → −18,1. Nevera 4,9 → 6,3. En los 5 min de goteo, ya sin resistencia, siguieron subiendo casi al mismo ritmo (A2 0,33 °C/min frente a 0,5 con resistencia; A1 0,25 frente a 0,22).
- **Conclusión provisional:** no hay señal clara de que la resistencia caliente. Pendiente de comprobar en persona: clic de RY71 con la orden `D`, consumo en el enchufe (+150–250 W), y resistencia/fusible térmico medidos en frío con la nevera desenchufada. Si el desescarche no funciona, el evaporador puede estar bloqueado de hielo, lo que explicaría que la nevera enfríe tan despacio (5 °C tras 2,5 h).
- **Fallo de diseño a corregir (también en nevera_nano):** la comprobación "sube 2 °C" debe medirse desde el mínimo, no desde el arranque, porque la sonda A2 baja ~2,5 °C al pararse el ventilador.
- **Reed:** vuelta completa por pulso medida en 12,2 s tras el reinicio (periodo 12 s). Correcto.

### 18. Datos del manual de servicio y versiones preparadas (13/12/2026)

- **Manual SR-L39 (ManualsLib, texto mal digitalizado):** resistencia de desescarche 310 W; desescarche cada 6 h 50 min a 19 h de compresor (4 h tras un corte de luz); solo calienta si el evaporador está por debajo de −5 °C; fin parece +12 °C (dudoso); ajustes normales nevera 4–4,5 °C, congelador −18 °C; error de compuerta si el reed no cambia en 1 min.
- **Tabla de la sonda 502AT (pág. 24):** −35 68150 Ω, −30 52840, −25 41190, −20 32430, −15 25650, −10 20408, −5 16430, 0 13290, 4 11250, 12 8166, (25 5000 nominal), 44 2593. La curva B=3324 usada hasta la v0.3 marcaba de más: −20 real se leía −17,8; 0 real, +1,0; 4 real, +4,8.
- **nevera_nano v1.2** (copia en esta carpeta, compila, sin probar): tabla del manual; primer desescarche tras un apagado a las 4 h como mucho; fin de desescarche con cualquiera de las dos sondas del congelador; tope de tiempo también en `loop()`; aviso "Rev. desescar." si a los 10 min ninguna sonda sube 3 °C desde su mínimo (avisa, no corta). La compuerta se sigue cerrando en el desescarche (el usuario descartó moverla como hace el original).
- **nevera_control v0.4** preparada en Dropbox y compilada, **NO cargada** (el Uno sigue con v0.3 y la copia de esta carpeta es la v0.3): tabla del manual y comprobación de "no calienta" medida desde el mínimo. Al cargarla, las consignas pasan a ser temperaturas reales: la nevera trabajará unos 2 °C menos fría en el congelador que ahora.
- **15:08 — v0.4 cargada en el Uno** (copia en esta carpeta actualizada). Desde aquí el registro da temperaturas reales según la tabla del manual; los datos anteriores a las 15:08 marcan unos 2 °C de más en el congelador y 0,8 °C de más en la nevera.

### 19. Repositorio git local (13/12/2026)

- Repositorio creado en esta carpeta (rama `main`, sin remoto; **no publicado**). Un commit por versión, reconstruidas desde el historial de la sesión: nevera_test, nevera_control v0.1 a v0.4, nevera_nano v1.0 a v1.2. Cambios en `CHANGELOG.md`.
- **Cambio de estructura:** los `.ino` ya no están sueltos en la raíz; van en `nevera_control/`, `nevera_nano/` y `nevera_test/` (formato de sketch de Arduino). La copia de trabajo sigue en `Dropbox\Arduino\<nombre>\`.
- Ignorados: `registro_nevera.csv`, `orden.txt`, `Inventario_componentes.docx`.
- Publicado en GitHub el 19/12/2026 con licencia GPL-3.0, sin datos personales en el historial.

### 20. Resistencia de desescarche averiada y sustituida (13 a 16/12/2026)

- **13/12:** con el relé de desescarche cerrado la nevera solo consumía 30 W. Con el panel del congelador quitado: la pieza del cable amarillo es una **sonda** (6,7 kΩ, baja al calentarse), el **fusible térmico está bien** (1,1 Ω) y la **resistencia original está abierta (4,6 MΩ)**. Va entretejida por delante y por detrás del evaporador y al principio se dio por imposible de cambiar. **[Superado]** El 16/12 se sacó cortando sus cables, doblando con alicates las patillas de aluminio que la sujetaban y tirando de ella.
- Mientras llegaba la nueva, el Uno (v0.5) funcionó sin desescarche automático.
- **Resistencia nueva:** silicona flexible de **150 W** (4 m; la original era de 310 W), montada en zigzag por la cara delantera del evaporador y por la bandeja de abajo (hueco de 25 × 7 cm), en serie con el fusible térmico. Cubre un 60 % del evaporador; la parte trasera de arriba queda menos cubierta. Pasa junto al tubo donde va la sonda del evaporador, por eso el desescarche termina a **+15 °C** en lugar de +10 °C.
- **16/12, prueba:** 4 min 47 s de resistencia con el evaporador sin hielo: de 15,2 a 20,3 °C, al final unos 2 °C/min. Desescarche automático activado (`H 1`).
- Pendiente: ver el primer desescarche real en el registro y, si se puede, mirar si queda hielo en la parte trasera de arriba. Si queda, mantener la resistencia unos minutos más tras llegar a +15 °C.

### 21. Compuerta medida a la vista (16/12/2026)

El motor gira siempre en el mismo sentido; el reed da un pulso por vuelta (~13,4 s con paradas). Medido con el Uno en modo manual y el panel quitado:

| ms de motor tras el pulso | Compuerta |
|---|---|
| 0 (pulso) | Cerrada |
| 1000 | 5° |
| 3000 | 40 % |
| 4000–5000 | Abierta del todo (perpendicular hacia 4300) |
| 5000 | 95°, todavía al 80 % |
| 6000 | Le faltan 35° para cerrar (la antigua parada de media vuelta) |
| ~7700 | Cerrada por el otro lado |
| 10 000 | Abierta del todo por el otro lado |
| 11 000 | Le falta un 35 % para cerrar |

- El Uno (v0.6) usa cerrada en el pulso y abierta a 4300 ms. El Nano (v1.5) añade una posición media (~50 %, estimada) a 3300 ms o a 5800 ms, la que quede de camino.
- La apertura se decide al arrancar el compresor y cada 15 minutos: abierta si la nevera está lejos de consigna, se calienta deprisa o solo ella pide frío; media si está algo alta y pide el congelador; cerrada si está en consigna y el congelador sigue pidiendo.
- Con la compuerta abriendo del todo y la consigna antigua (3 °C) se llegaban a helar latas: la consigna de la nevera pasa a 8 °C por defecto (ajuste de 4 a 9 °C). **[Superado]** Desde el 26/12, 6 °C.

### 22. Estado a 17/12/2026

- **En la nevera:** Uno con `nevera_control` v0.6 (compuerta medida, puerta y luz interior, desescarche automático con la resistencia de 150 W). El interruptor de puerta está provisionalmente suelto: el Uno cree que la puerta está abierta.
- **Nano:** `nevera_nano` v1.5 cargada y probada en el banco. Novedades desde la v1.4: modo sin resistencia automático, preenfriado antes del desescarche, modo vacaciones, adelanto de frío tras abrir la puerta, compuerta de tres posiciones, nuevas pulsaciones del botón, consignas por defecto 8 °C / −18 °C y revisión del código (EEPROM cada 3 h, entre otras). Detalle en `CHANGELOG.md` y `MENSAJES_Y_AVISOS.md`.
- **Bootloader:** los dos Nano llevan Optiboot grabado como Uno con un Mega 2560 (ArduinoISP); se cargan como "Arduino Uno". Memoria del programa: 94 %.
- **17/12, tarde:** Nano instalado en la nevera y funcionando. Desescarche espaciado hasta 24 h de compresor y como mucho cada 3 días de reloj (pendiente de cargar en el Nano).

### 23. Nano instalado, reinicios y protecciones (17 a 22/12/2026)

- **17/12, tarde:** Nano instalado en la tira de mandos y funcionando.
- **20/12:** cargada una versión nueva. Media hora después, al terminar de enfriar, dos pitidos y las pantallas de arranque: se había reiniciado.
- **21/12:** nuevo reinicio al parar el compresor, esta vez con toda la EEPROM borrada. El mismo día, al cerrar la puerta, pitó y siguió marcando «Enfriando» con el compresor parado hasta el ciclo siguiente.
- **Hipótesis:** picos al conmutar los relés, que entran por los 5 V y por los cables largos. Empezó al pasar del Uno al Nano. No está demostrado.
- **Programa:** marca de la EEPROM duplicada y releída, detección de compresor parado con la salida activa y pitidos solo para fallos graves.
- **22/12:** protecciones soldadas junto al Nano y programa cargado (31 698 bytes); los datos se conservaron. Con las dos resistencias de 5 kΩ seguidas en el lado de la patilla no detectaba ni puerta ni compuerta: la de 5 V tiene que ir en el lado del cable.
- **23/12:** 10 horas sin reinicios ni pitidos sin motivo.
- **Consumo estimado** con las primeras 63 horas (compresor al 50 %, 110 W supuestos): 1,3 kWh al día. Un modelo comercial de la misma familia, el RL39SBSW, declaraba 404 kWh al año (1,1 al día).

### 24. Desescarche: carga, tiempos y referencia aprendida (23 y 24/12/2026)

Todo compilado y guardado en el repositorio local; **sin cargar en el Nano**.

- **23/12:** «Desescarche largo» pasa a mensaje informativo («Desescarche N horas»). El consumo suma la resistencia. Tope de 45 a 52 minutos (25 × 310 / 150). «Gasto» con un decimal y «Dia» desde la primera hora.
- **24/12, el caso:** 8 botellas y 8 latas calientes, el compresor horas seguidas y un desescarche innecesario. El programa no mide el hielo, cuenta minutos de compresor; y cada desescarche que acababa por tiempo se tomaba por «mucho hielo» y acortaba el intervalo, que había bajado de 480 a 360 minutos.
- **24/12, los cambios:** una marcha una hora más larga de lo habitual es «Carga» y no cuenta para el desescarche (6 h como mucho); si toca desescarche con la nevera caliente, espera; fallo nuevo «Puerta congelador abierta»; y el intervalo se ajusta comparando cada desescarche con el más corto visto, que se toma como «sin hielo». Criterio: un poco de hielo hace menos daño que un calentamiento innecesario.
- **Estimación de tiempos:** entre 20 y 40 minutos sin hielo, de −22 a +15 °C, y de 8 a 20 más por cada 100 g de escarcha.
- **26/12:** nevera a 6 °C por defecto (el valor en uso) y a 8 °C en modo vacaciones (antes 10). También sin cargar.
