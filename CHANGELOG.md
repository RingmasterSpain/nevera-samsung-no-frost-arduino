# Cambios entre versiones

Fechas de 2026. Cada versión corresponde a un commit del repositorio.

## nevera_control (Uno + LCD Keypad Shield)

### v0.6 — 16/12, cargada en la nevera
- Resistencia nueva de 150 W: desescarche hasta +15 °C o 45 minutos (25 sin sonda de evaporador). Desescarche automático activado con `H 1` el 16/12.
- Compuerta con dos posiciones medidas a la vista con el panel quitado: cerrada en el pulso del reed y abierta 4,3 s de motor después. Deja de aprender qué parada enfría.
- Modo manual de la compuerta para medirla: `M 1` / `M 0`, `J n` mueve el motor n ms y `J 0` hasta el pulso.
- Interruptor de puerta en A5: avisa por el puerto serie y enciende la luz interior (5 minutos como mucho).
- Orden `T n`: prueba de la resistencia n minutos aunque el evaporador esté caliente (corta a +35 °C).

### v0.5 — 13/12, cargada a las 21:06
- Resistencia de desescarche cortada (medida: 4,6 MΩ; con el relé cerrado la nevera solo consume 30 W). Mientras llega la nueva, el desescarche automático queda anulado.
- Orden `H 1` / `H 0`: hay o no hay resistencia (guardado en EEPROM). `D` sigue activando el relé para probar la resistencia nueva.
- `compMin` deja de ponerse a cero sin resistencia: cuenta los minutos de compresor sin desescarchar.
- Avisos `AVISO` por el puerto serie: cada 24 h de compresor sin desescarche y cuando una parada de la compuerta que enfriaba deja de enfriar con el congelador frío (posible hielo).

### v0.4 — 13/12, cargada a las 15:08
- Temperatura de las sondas según la tabla 502AT del manual de servicio, en lugar de la curva B=3324, que marcaba de más (−20 °C reales se leían −17,8 °C).
- La comprobación de "la resistencia no calienta" mide la subida desde el mínimo, porque la sonda del evaporador baja unos 2,5 °C al pararse el ventilador.

### v0.3 — 13/12, cargada a las 13:55
- Órdenes por puerto serie: `D` desescarche forzado, `X` cortarlo, `R n` y `F n` consignas (guardadas en EEPROM), `?` configuración.
- Salvaguardas del desescarche: fin a +10 °C con cualquiera de las dos sondas del congelador, corte si a los 8 minutos ninguna sube 2 °C, corte si fallan las dos, y tope de tiempo comprobado también en `loop()`.
- Las consignas dejan de ser constantes.

### v0.2 — 13/12
- El fallo de compuerta ya no queda enclavado: se reintenta a los 5 minutos y se borra al ver un pulso del reed.

### v0.1 — 13/12
- Primera versión: compresor por congelador y nevera con tiempos mínimos, compuerta de 4 paradas que aprende cuál enfría, desescarche cada 8 h de compresor, registro en EEPROM y por puerto serie.

## nevera_nano (Nano + Nokia 5110 + un botón)

### v1.5 — 15 a 17/12 (cargada en el Nano el 17/12; probada en el banco, sin probar en la nevera)
- Modo sin resistencia automático: si en dos desescarches seguidos el evaporador sube menos de la mitad de lo habitual, deja de hacer desescarches automáticos y mantiene "Error resistencia desescarche". La subida habitual se aprende de los desescarches que terminan por temperatura. Se quita solo cuando un desescarche forzado calienta, o a mano (ajuste "Resistencia" u orden `H 1`).
- Botón: cada pulsación corta enciende la luz y pasa página (antes la primera solo encendía). Ajuste con 5 s (antes 1,5 s) y 5 s para pasar al parámetro siguiente: nevera → congelador → resistencia SI/NO → guardar. Desescarche forzado con 20 s (antes 8 s). La confirmación de fallos y la anulación de la alarma siguen en 1,5 s.
- El ajuste ya no se guarda solo a los 5 s sin tocar, sino a los 30 s.
- Parpadeo de aviso por fallo grave: 6 segundos cada minuto en vez de 3 destellos; con la puerta abierta, 3 segundos al abrirla y 3 cada minuto.
- Preenfriado antes de cada desescarche automático: el congelador baja 3 °C por debajo de la consigna, o como mucho 90 minutos, para que los alimentos empiecen con margen. En pantalla, "Preenfriando". El desescarche forzado no lo hace.
- Modo vacaciones automático: tras 15 días sin abrir la puerta, nevera a 10 °C y congelador a −18 °C; vuelve a lo normal al abrir la puerta o tocar el botón. Solo se activa si el interruptor de puerta ha funcionado alguna vez. En pantalla, "Vacaciones"; la alarma de nevera caliente salta a 14 °C mientras dura (consigna + 4).
- Adelanto por apertura de puerta: al cerrarla tras 20 s o más abierta, durante 15 minutos la nevera pide frío 1,5 °C antes (compresor y compuerta).
- Fin del desescarche a +15 °C en vez de +10 °C: la resistencia nueva pasa junto al tubo donde va la sonda del evaporador y esta llegaría a la temperatura antes que el resto.
- Nevera a 8 °C por defecto (antes 3 °C; con 3–5 °C se llegaban a helar latas) y ajuste de 4 a 9 °C. La alarma "Nevera >10C" pasa a ser "Nevera caliente": 4 °C por encima de la consigna durante dos horas.
- Revisión del código (17/12):
  - Contadores (horas, compresor, minutos hasta el desescarche, días sin abrir) a la EEPROM cada 3 horas en vez de cada hora. Un corte de luz puede perder hasta 3 horas de esos contadores.
  - Franja de fallo: protección contra escribir fuera del búfer del texto (no ocurría con los textos actuales, pero quedaba sin margen).
  - "Compresor no enfria" ya no se juzga en un ciclo que empezó con la sonda del evaporador averiada (la referencia de arranque no era válida).
  - Sondas: la media de las 32 lecturas se hace con decimales; algo más de resolución y menos saltos.
  - Mínimas/máximas del congelador redondeadas en lugar de truncadas (−17,5 se muestra como −18, no −17).
  - Registro serie: aviso propio cuando el desescarche se corta por fallar las dos sondas del congelador, y "SEGURIDAD: resistencia cortada" (una vez por arranque) si la salvaguarda del bucle principal llega a apagar la resistencia.
- Compuerta con posiciones medidas a la vista (16/12/2026, con el panel quitado): cerrada en el pulso del reed y abierta 4,3 s de motor después, perpendicular. Antes usaba cuatro paradas y aprendía cuáles enfriaban; la de media vuelta dejaba la compuerta a medio cerrar (le faltaban unos 35°). La ventana de medida queda solo para el aviso de hielo. La vuelta de mantenimiento cada dos días es una vuelta completa desde cerrada.
- Compuerta con tres posiciones: cerrada, abierta (4,3 s de motor tras el pulso) y media (~50 %, estimada), que puede estar a 3,3 s (abriéndose) o a 5,8 s (pasada la perpendicular): el motor gira en un solo sentido y se elige la que queda de camino, así que de abierta a media basta con avanzar 1,5 s en vez de dar la vuelta. Con el compresor en marcha se revisa al arrancarlo y cada 15 minutos: abierta si la nevera está 2 °C o más por encima de su consigna, sube 0,75 °C o más en 15 minutos (puerta) o es la única que pide frío; media si está algo alta (+1 a +2 °C) y el frío lo pide el congelador; cerrada si está en consigna o por debajo y el congelador sigue pidiendo. Por debajo de consigna − 1 °C, y en el desescarche, se cierra al momento. En pantalla, "Aire a medias".
- Desescarche espaciado hasta 3 días: el intervalo va de 6 a 24 h de compresor (antes 12 h como máximo) y, si el anterior tardó menos de 20 minutos (poco hielo), el siguiente se aleja 2 h de compresor (antes 1 h). Además se hace como mucho cada 3 días de reloj, aunque el compresor trabaje poco. Las horas desde el último desescarche se guardan en la EEPROM.
- Pantalla y avisos (18/12, cargado en el Nano el 20/12):
  - Los avisos no graves ("Desescarche largo", "Rendimiento bajo"…) salen en texto normal; la franja negra queda solo para los fallos graves.
  - Temperaturas de la pantalla principal centradas bajo su rótulo, tengan los dígitos que tengan.
  - Ajuste: fila de recuadros con los valores posibles y el elegido relleno.
  - Con un fallo grave sin confirmar, 2 pitidos cada vez que se abre la puerta.
  - Páginas de datos generales y del compresor: la última línea sube un punto; su fila inferior quedaba fuera de la pantalla (visto en un vídeo de la nevera del 17/12).
- 21/12: los avisos no graves ("Nevera <0C", "Desescarche largo", "Posible hielo en evaporador", "Rendimiento bajo") ya no pitan al aparecer; los 2 pitidos quedan solo para los fallos graves. Compilado, sin cargar en el Nano.
- 21/12: la marca que dice que la EEPROM tiene datos se guarda dos veces (direcciones 0 y 880) y al arrancar se lee hasta 5 veces, tras 0,3 s de espera. Los datos solo se inician de cero si faltan las dos; si falta una, se repone y se conservan. Motivo: el 21/12 un reinicio del Nano en la nevera (al parar el compresor) arrancó con todo borrado; la única vía de borrado del programa era leer mal esa marca en la dirección 0. Compilado (30 954 bytes), sin cargar ni probar en el Nano.
- 21/12: protección de compresor parado. Si con la salida del compresor activa suben a la vez el evaporador (1 °C) y el congelador (0,5 °C) en 10 minutos, el programa corta, reposa 10 minutos y rearranca. La primera vez es un aviso sin pitido ("Compresor se paro 1 vez"); si se repite en 24 horas pasa a fallo grave ("Compresor no enfria": 2 pitidos, parpadeo, pitido cada hora y al abrir la puerta). Umbrales sacados del registro del 13/12 (único episodio real: lo detecta a los 15 minutos; sin falsas alarmas en el resto del día). Memoria: 98 % (31 698 bytes). Compilado, sin cargar ni probar en el Nano.
- 22/12: cargadas en el Nano las tres mejoras del 21/12 (31 698 bytes); los datos de la EEPROM se conservaron. El mismo día se añadieron protecciones contra picos junto al Nano (`Esquema_protecciones_Nano.svg`): zener de 5,6 V, 330 µF y 100 nF entre 5 V y masa, y en el reed y el interruptor de puerta una resistencia a 5 V en el lado del cable, otra en serie hacia la patilla y un condensador a masa, como llevaba la placa original. Motivo: reinicios del Nano al parar el compresor, que aparecieron al pasar del Uno al Nano (menos desacoplo y cables largos junto a los de 230 V). Falta confirmar con el contador "Encendidos" que los reinicios han desaparecido.
- 23/12: "Desescarche largo" deja de ser un aviso y pasa a mensaje informativo, con el texto "Desescarche N horas" (N = horas de compresor entre desescarches, ya ajustadas). Antes, mientras estaba activo, ocupaba la última línea y tapaba "Puerta abierta", "Vacaciones" y la posición del aire; ahora alterna cada 8 segundos con la línea del aire y cede ante cualquier otro mensaje. Ya no entra en la página FALLOS ni en el historial. Los pitidos de puerta se han repasado sin encontrar error (1 pitido a los 2 minutos, 2 a los 3…); no se han cambiado. Tras 10 horas con las protecciones del 22/12, sin reinicios ni pitidos sin motivo. Memoria: 31 894 bytes (98 %). Compilado, sin cargar en el Nano.
- 23/12: el consumo de la página del compresor ("Gasto" y "Dia") suma la resistencia de desescarche: 150 W por cada minuto con su salida activa, además de los 110 W del compresor. Los minutos de resistencia se cuentan desde esta versión (los desescarches anteriores no entran) y se guardan en la EEPROM al acabar cada desescarche (dirección 882, sin cambiar el formato: los datos guardados se conservan). Sigue sin contar el consumo fijo de la placa y el Arduino (unos vatios). Memoria: 32 050 bytes (99 %, quedan 206). Compilado, sin cargar en el Nano.
- 23/12: tope del desescarche de 45 a 52 minutos. Con la resistencia original de 310 W el tope era de 25 minutos; a igual energía, a la de 150 W le corresponden 25 × 310 / 150 ≈ 52. Sigue cortando antes si alguna sonda del congelador llega a +15 °C. Los umbrales del ajuste automático suben en la misma proporción: más de 41 minutos (antes 36) acorta el intervalo 1 h y menos de 23 (antes 20) lo alarga 2 h. Sin sonda de evaporador sigue en 25 minutos. Compilado, sin cargar en el Nano.
- 23/12: "Gasto" y "Dia" marcaban 0 las primeras horas. No era un fallo de cálculo: "Gasto" se mostraba en kWh enteros (hacen falta unas 9 horas de compresor para llegar a 1) y "Dia" no se calculaba hasta llevar 24 horas encendido. Ahora "Gasto" lleva un decimal (pasa a "Tot N.N kWh" desde 100 kWh, que con "Gasto" no cabe) y "Dia" se estima desde la primera hora. Memoria: 32 092 bytes (99 %, quedan 164). Compilado, sin cargar en el Nano.
- 24/12: desescarches adelantados por una carga. Al meter 16 bebidas calientes el compresor trabajó horas seguidas, llenó el contador y saltó un desescarche que no hacía falta, además con la nevera aún caliente. El programa no mide el hielo: cuenta minutos de compresor. Cambios:
  - Carga: se recuerda lo que dura normalmente una marcha (media de las que acaban solas). El hielo las alarga poco a poco; si una dura de golpe una hora más, es carga: la pantalla pone "Carga N m" y esos minutos no cuentan para el desescarche (6 h como mucho entre dos desescarches).
  - Si toca desescarche con la nevera o el congelador 2 °C por encima de su consigna, espera a que se enfríen (6 h como mucho) y después hace el preenfriado normal.
  - Un desescarche que acaba por tiempo con el evaporador ya por encima de +5 °C no se toma por "mucho hielo" (con hielo la sonda se queda cerca de 0 °C): el intervalo no se acorta ni sale "Desescarche N horas". Con la resistencia de 150 W el tope se alcanzaba con facilidad y el intervalo se quedaba en el mínimo de 6 h.
  - Si acaba muy rápido, el intervalo se alarga 4 h en vez de 2.
  - Se quita el desescarche forzado a las 4 h de compresor tras cada encendido: el contador ya se guarda cada 3 h.
  - "Puerta congelador abierta": nuevo nombre del fallo "Congelador >-10C" cuando, a la hora, el congelador sigue sin bajar con el compresor en marcha y la nevera bien. Entra como fallo nuevo (pitidos e historial).
  - No se añaden pausas en las marchas largas: lo que desgasta al compresor son los arranques, no la marcha continua.
  - Para hacer sitio se quitan del puerto serie las anotaciones de la compuerta y de las ventanas de medida y la fila de nombres del volcado. La orden `?` añade la duración habitual de la marcha. Con la sonda de nevera averiada, el ciclo de la compuerta usa los minutos totales de compresor.
  - Una revisión independiente del código encontró y se corrigieron: el tope de 6 h de carga se renovaba en cada arranque, la puerta del congelador abierta se trataba como carga, y el cambio de nombre del fallo no pitaba si la alarma ya estaba confirmada.
  - Los umbrales son estimaciones sin datos reales. Memoria: 32 126 bytes (99 %, quedan 130). Compilado, sin cargar en el Nano ni probar.
- 24/12: umbrales del ajuste del desescarche recalculados para la resistencia de 150 W. La pantalla marcaba "Desc 360m n4": en 4 desescarches el intervalo había bajado de 8 h al mínimo de 6 h. Estimación de lo que tarda sin hielo de −22 a +15 °C: entre 20 y 40 minutos. Sale de la prueba del 16/12 (a temperatura ambiente y sin panel la sonda subía de 1 a 2 °C por minuto) más la pérdida de calor hacia el congelador; con esa potencia, +15 °C queda cerca de la temperatura a la que la sonda se estabilizaría, y por eso el tiempo varía tanto. Cada 100 g de escarcha suman unos 8 a 20 minutos. Con los umbrales anteriores (alargar por debajo de 23 minutos, acortar por encima de 41) el intervalo no podía subir nunca. Ahora: menos de 36 minutos alarga 2 h (4 h si menos de 30) y más de 46 acorta 1 h; el tope sigue en 52. Siguen siendo estimaciones: hay que contrastarlas con la duración real de los desescarches. Memoria: 32 126 bytes (sin cambio). Compilado, sin cargar en el Nano.
- 24/12: el ajuste del intervalo de desescarche pasa de umbrales fijos a una referencia aprendida, porque el cálculo no da más precisión que "entre 20 y 40 minutos sin hielo". La referencia es el desescarche más corto visto que empezó en frío (evaporador a −18 °C o menos) y acabó por temperatura; se guarda en la EEPROM (dirección 886) y se ve en la página de datos: "Desc 360m b32" (intervalo y referencia en minutos; b0 = aún sin aprender; el número de desescarches sigue en la página del compresor). Lo que un desescarche tarda de más sobre la referencia es hielo, y se compara con el margen que queda hasta el tope de 52 minutos: si gasta menos de 5/8 del margen, el intervalo se alarga 2 h (4 h si gasta menos de 1/4); si pasa de 7/8, se acorta 1 h. El criterio es no desescarchar de más: un poco de hielo hace menos daño que un calentamiento innecesario. Simulado con varios supuestos, el intervalo sube desde 6 h y se estabiliza con desescarches de 39 a 50 minutos. La orden `H` borra la referencia (resistencia cambiada). Para hacer sitio se acortan más textos del puerto serie. Memoria: 32 152 bytes (99 %, quedan 104). Compilado, sin cargar en el Nano ni probar.
- 26/12: consigna de la nevera por defecto a 6 °C (antes 8), que es el valor en uso; el ajuste sigue de 4 a 9 °C. El valor por defecto solo se aplica con la memoria vacía: el Nano conserva el que tenga guardado. "Nevera caliente" pasa a saltar 6 °C por encima de la consigna (antes 4), durante dos horas: con 6 °C avisa por encima de 12 °C, igual que antes con la consigna de 8, para que no salte con facilidad. Modo vacaciones: nevera a 8 °C (antes 10), y el aviso sigue en 14 °C; si la consigna es más alta que 8 °C, se mantiene la consigna. Memoria: 32 156 bytes (99 %, quedan 100). Compilado, sin cargar en el Nano.
- Bootloader Optiboot grabado en los dos Nano con la configuración del Uno: el programa se compila y carga como `arduino:avr:uno`. Memoria: 92 % de 32 256 bytes (era 97 % de 30 720).

### v1.4 — 14/12 (cargada en el Nano, en el banco; sin probar en la nevera)
- Primera carga y prueba en el Nano (14/12) con una cámara USB mirando la pantalla: pantallas de arranque, franja de fallo con texto deslizante, páginas de fallos e historial y parpadeo de la luz comprobados.
- Franja de fallo: el texto empieza un punto más a la derecha (la primera letra se confundía con el borde).
- Mínimas/máximas: de 10 °C en adelante se muestran sin decimal para que la línea quepa.
- Órdenes de prueba por el puerto serie: `B` luz fija, `P` y `G` pulsaciones, `E` fallos simulados.
- Datos guardados reiniciados (MAGIC 0x4E35) para borrar los fallos de prueba del historial.
- Puerta abierta: 1 pitido a los 2 minutos, 2 a los 3… hasta 5 pitidos cada minuto.
- Fallos graves: la luz de la pantalla parpadea 3 veces cada minuto hasta confirmarlos con una pulsación larga.
- Avisos nuevos: nevera bajo cero, relé pegado, marcha de 8 h sin parar y "Hubo T. alta" con la máxima del congelador guardada.
- Historial de los 3 últimos fallos en la EEPROM, con su página.
- "Espera M:SS": cuenta atrás del bloqueo de rearranque.
- Tiempos de desescarche para la resistencia nueva de 150 W (la original era de 310 W): tope de 45 minutos en vez de 25 (25 sin sonda de evaporador) y umbrales del ajuste automático en 20 y 36 minutos. Estimaciones a revisar con el primer desescarche real.
- Desescarche fallido: se decide al final (fin por tiempo con el evaporador bajo cero), porque sin resistencia las sondas suben solas unos 0,4 °C/min.
- Textos de fallo completos ("Error resistencia desescarche", "Congelador >-10C"…): en la pantalla principal pasan letra a letra por la franja negra; en las páginas de fallos e historial salen fijos, partidos en líneas, uno por pantalla. Las tres sondas comparten "Error sonda"; se quita "Boton atascado".
- Memoria: 89 %, algo menos que antes pese a todo lo añadido. Se elimina la segunda copia de la fuente de letras, se sustituyen el rectángulo de la librería y la impresión de decimales por versiones propias, y se acortan los textos del puerto serie (la línea `CFG` pasa a ser solo valores).
- La EEPROM cambia de formato (se reinicia al cargar esta versión).

### v1.3 — 13/12
- Pantallas de arranque con la luz encendida, 5 s cada una: versión, fecha del programa, encendidos y horas totales; después horas de compresor, % de uso, consumo (110 W con el compresor en marcha) y desescarches. También se llega a ellas con pulsaciones cortas.
- Totales guardados cada hora en la EEPROM: horas encendido, minutos de compresor y número de encendidos.
- Un mensaje por cada fallo (13): tres sondas, compuerta/reed, congelador por encima de −10 °C, nevera por encima de 10 °C dos horas, resistencia de desescarche, desescarche largo, compresor que no enfría, posible hielo, rendimiento bajo, puerta abierta y botón atascado.
- Con varios fallos a la vez, la última línea los alterna en negativo y la página FALLOS los lista. Dos pitidos cortos al aparecer uno nuevo; cada cambio se anota por el puerto serie.
- La EEPROM cambia de formato (se reinicia al cargar esta versión).
- Pines de la pantalla según el cableado real: CE en D8 y DC en D10. La librería PCD8544_SPI va copiada en la carpeta del sketch con ese cambio.
- Luz de fondo: enciende con nivel alto (comprobado), patilla LED a A0 con 220 Ω.
- Orden `Z n` por el puerto serie para probar los sonidos.
- Alarma de corte de luz: el pitido se repite a las 1, 13, 37, 47, 53, 83, 97, 106, 126, 137 y 154 horas de volver la corriente, hasta anularla; la pantalla alterna el aviso con "Pulsac. larga para anular".
- Puerta abierta: pita a los 4 minutos y después cada 5 hasta que se cierre.
- Temperatura alta (congelador o nevera): pitido cada hora mientras dure, anulable con una pulsación larga.
- Cargada en el Nano (COM8, bootloader antiguo) el 13/12 por la noche.

### v1.2 — 13/12
- Tabla 502AT del manual de servicio.
- Primer desescarche tras un apagado a las 4 h de compresor como mucho.
- Fin del desescarche con cualquiera de las dos sondas del congelador; tope de tiempo también en `loop()`.
- Aviso "Rev. desescar." si a los 10 minutos ninguna sonda sube 3 °C desde su mínimo (avisa, no corta).

### v1.1 — 13/12
- Vuelta de mantenimiento de la compuerta cada 2 días sin moverse, en lugar de cada día.
- Alarma de congelador por encima de −10 °C a la media hora, en lugar de 2 h; no cuenta el desescarche ni los 45 minutos siguientes.
- Rendimiento comparado mes contra mes anterior, con tope absoluto del 85 % de marcha del compresor.

### v1.0 — 13/12
- Primera versión, a partir de nevera_control v0.2: pantalla Nokia 5110, botón único con ajuste de consignas, alarma de corte de luz largo, alarmas de temperatura alta y de puerta, compuerta cerrada en el desescarche, desescarche adaptativo, vigilancia de rendimiento, mínimas y máximas de 24 h, corrección de sondas por puerto serie y registro cada 30 minutos sin gastar celdas de cabecera.

## registro_serie.ps1
- 13/12 (con v0.3): envía al Arduino lo que se escriba en `orden.txt` y borra el archivo.
- 13/12: primera versión.
