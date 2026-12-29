# Mensajes y avisos del programa del Nano

Corresponde a `nevera_nano` v1.5 (17/12/2026). Pantalla Nokia 5110, un botón y un zumbador.

La v1.5 está cargada en el Nano y probada en el banco: arranque, pantalla, fallos de sondas y de compuerta (sin nada conectado) y sonidos de prueba. El resto de condiciones no se han provocado todavía en la nevera real.

## Alarma a pantalla completa

| Mensaje | Qué lo causa | Sonido | Cómo se quita |
|---|---|---|---|
| **CORTE LUZ** + temperatura + "Revisar comida" | Al encender, el congelador está a −9 °C o más, y el último dato guardado antes del apagón era de −12 °C o menos | 6 pitidos suaves al volver la luz, y de nuevo a las 1, 13, 37, 47, 53, 83, 97, 106, 126, 137 y 154 horas | Pulsación larga, o sola al cabo de una semana |
| Igual, con **"Comida dudosa!"** | Lo mismo, pero el congelador llegó a +1 °C o más | Igual | Igual |

La última línea alterna el aviso con "Pulsac. larga" y "para anular". Si hay otro corte dentro de la semana, vuelve a sonar y se conserva la temperatura más alta.

## Fallos graves

Se muestran en la última línea, en una franja negra. Si el texto no cabe en las 14 letras de la línea, pasa letra a letra (unas 3 por segundo, con una pausa al principio y al final). Al aparecer suenan 2 pitidos cortos y **la luz de la pantalla parpadea 6 segundos cada minuto** (con la puerta abierta, 3 segundos al abrirla y 3 cada minuto) hasta confirmarlos con una pulsación larga. Mientras estén sin confirmar, además, **suenan 2 pitidos cada vez que se abre la puerta**. Confirmar no borra el mensaje: sigue visible mientras dure la causa. Si el fallo desaparece y vuelve, avisa de nuevo.

| Mensaje | Qué lo causa | Cuándo desaparece |
|---|---|---|
| **Error sonda congelador** | Sonda del congelador abierta, en corto o fuera de rango (5 lecturas malas seguidas). El compresor pasa a 20 min sí / 20 no | Al volver a leer bien |
| **Error sonda nevera** | Lo mismo en la sonda de la nevera. La compuerta repite el ciclo aprendido | Al volver a leer bien |
| **Error sonda evaporador** | Lo mismo en la sonda del evaporador. El desescarche pasa a tiempo fijo | Al volver a leer bien |
| **Error compuerta** | El motor de la compuerta gira 30 s y no llega el pulso del reed. Reintenta cada 5 minutos | Al recibir un pulso |
| **Congelador >-10C** | Congelador por encima de −10 °C durante media hora. No cuenta durante el desescarche, los 45 minutos siguientes ni las 6 horas tras un encendido. Además pita 3 veces cada hora hasta confirmarlo | Al bajar de −12 °C |
| **Puerta congelador abierta** | Es el mismo fallo "Congelador >-10C" con otro nombre: lleva una hora por encima de −10 °C y, con el compresor en marcha y la nevera en su temperatura (hasta 2 °C sobre la consigna), el congelador no ha bajado nada en 10 minutos (se mira tras media hora de marcha seguida, y no en los 45 minutos siguientes a un desescarche). Si el frío llega a la nevera pero el congelador no baja, lo más probable es su puerta mal cerrada; también puede ser la junta o falta de gas. Una carga grande de comida caliente dispara "Congelador >-10C", pero a la hora ya va bajando y no cambia de nombre. Al cambiar de nombre entra como fallo nuevo: 2 pitidos, 3 cada hora hasta confirmarlo y anotación en el historial, aunque "Congelador >-10C" ya estuviera confirmado. En el historial y en el puerto serie figura siempre como "Congelador >-10C". Mientras dura, no se aplica nada de lo de "Carga" | Vuelve a "Congelador >-10C" si el congelador baja medio grado en 10 minutos; desaparece al bajar de −12 °C |
| **Nevera caliente** | Nevera 4 °C por encima de su consigna durante dos horas (con la consigna de 6 °C, por encima de 10 °C; tampoco en las 6 horas tras un encendido). Pita 3 veces cada hora hasta confirmarlo | Al bajar 2 °C de ese límite |
| **Error resistencia desescarche** | El desescarche acaba por tiempo máximo (52 minutos) y el evaporador ha subido menos de la mitad de lo habitual (o, si aún no hay referencia, de lo que le faltaba hasta +15 °C). A la segunda vez seguida entra en **modo sin resistencia**: no hace más desescarches automáticos y el fallo se queda fijo | Tras un desescarche (también forzado) que caliente; o a mano en el ajuste "Resistencia" o con la orden `H 1` |
| **Compresor no enfria** | 30 minutos de compresor en marcha y el evaporador ni ha bajado 3 °C ni está por debajo de −10 °C. También cuando el compresor se para por segunda vez en 24 horas con su salida activa (ver el aviso "Compresor se paro 1 vez"); en ese caso pita además 3 veces cada hora hasta confirmarlo | Cuando el evaporador baja; en el caso del paro repetido, a las 24 horas sin repetirse |
| **Rele compresor pegado** | Compresor ordenado a paro desde hace 20 minutos y el congelador 8 °C por debajo de la consigna: sigue enfriando | Al arrancar el compresor o subir la temperatura |

## Avisos (no graves)

Salen en la última línea en texto normal, sin franja negra, para que no se confundan con un fallo. No pitan ni parpadean (desde el 21/12; antes daban 2 pitidos al aparecer): solo pitan los fallos graves, la puerta abierta y las alarmas.

| Mensaje | Qué lo causa | Cuándo desaparece |
|---|---|---|
| **Compresor se paro 1 vez** | Con el compresor en marcha (salida activa), en 10 minutos han subido a la vez el evaporador (1 °C o más) y el congelador (0,5 °C o más): el compresor no está girando, normalmente porque ha saltado su protector térmico tras un microcorte del relé. El programa corta, espera los 10 minutos de reposo y lo rearranca. Se mira cada 5 minutos de marcha seguida, desde el minuto 15, con la puerta cerrada. Si se repite antes de 24 horas pasa a fallo grave "Compresor no enfria" | A las 24 horas sin repetirse |
| **Nevera <0C** | Nevera bajo cero durante media hora. El programa ya impide arrancar el compresor en ese caso | Al subir de 1 °C |
| **Posible hielo en evaporador** | Con la compuerta abierta del todo, el compresor en marcha y el congelador frío, la nevera no baja en 8 minutos de medida: el aire no pasa | Cuando vuelve a enfriar, o tras un desescarche completo |
| **Rendimiento bajo** | Al cerrar un mes, el compresor ha trabajado un 25 % más que el mes anterior (y al menos 8 puntos más), o más del 85 % del tiempo | En la siguiente comparación mensual |
| **Compresor 8 h sin parar** | 8 horas de compresor sin parar | Al parar el compresor |
| **Hubo temperatura alta** | Hubo alarma de temperatura alta en el congelador y ya pasó. El texto incluye la máxima alcanzada ("…, max -6C") | Pulsación larga (borra también la máxima) |
| **Puerta abierta** | Puerta abierta más de 2 minutos. 1 pitido a los 2 minutos, 2 a los 3, 3 a los 4, 4 a los 5 y 5 pitidos cada minuto desde el sexto | Al cerrar |

Si hay varios mensajes a la vez, la franja los muestra uno tras otro. La página FALLOS enseña cada fallo completo y fijo, partido en líneas, uno por pantalla ("FALLO 1 de 3"), alternando cada 3 segundos. La página de historial hace lo mismo con los tres últimos fallos y el tiempo transcurrido ("hace 5 h", "hace 3 d"); el historial sobrevive a los apagones.

## Mensajes de estado (no son fallos)

| Línea | Mensaje | Significado |
|---|---|---|
| Estado | Enfriando N m | Compresor en marcha desde hace N minutos |
| Estado | Carga N m | Lo mismo, cuando la marcha dura ya una hora más de lo habitual: el programa entiende que se ha metido comida o bebida caliente (el hielo alarga las marchas poco a poco, no de golpe). Esos minutos de más no cuentan para el desescarche, hasta 6 horas en total entre dos desescarches; agotadas, vuelve a poner "Enfriando" y cuentan otra vez. No se aplica durante el preenfriado, con el aviso "Posible hielo en evaporador" ni con "Puerta congelador abierta". Lo habitual es la media de las marchas que acaban solas; se vuelve a aprender tras un apagón (parte de 60 minutos) |
| Estado | Reposo N m | Compresor parado, no hace falta frío |
| Estado | Espera M:SS | Hace falta frío; cuenta atrás de los 10 minutos mínimos de parada |
| Última línea | Vacaciones | 15 días sin abrir la puerta: nevera a 8 °C (o a su consigna, si es más alta) y congelador a −18 °C hasta que se abra la puerta o se toque el botón. Solo si el interruptor de puerta ha funcionado alguna vez. Mientras dura, "Nevera caliente" salta a 12 °C |
| Estado | Preenfriando | Antes de cada desescarche automático: el congelador baja 3 °C por debajo de la consigna (90 minutos como mucho). Si la nevera o el congelador están más de 2 °C por encima de su consigna (carga recién metida), el desescarche espera antes a que se enfríen, 6 horas como mucho (no espera con "Posible hielo en evaporador" ni con "Puerta congelador abierta") |
| Estado | Descongelando | Resistencia de desescarche activa |
| Estado | Goteo | Los 5 minutos tras el desescarche |
| Última | Aire: buscando | Aún no ha encontrado el pulso del reed: no sabe si la compuerta está abierta o cerrada |
| Última | Aire abierto / Aire a medias / Aire cerrado | Posición de la compuerta: abierta del todo, media (~50 %) o cerrada |
| Última | Puerta abierta | Puerta abierta, antes de los 2 minutos |
| Última | Desescarche N horas | El último desescarche acabó por tiempo máximo (52 minutos) con el evaporador todavía por debajo de +5 °C aunque la resistencia sí calienta: quedaba hielo, y el intervalo se ha acortado 2 horas. (Si acaba por tiempo ya por encima de +5 °C no quedaba hielo, solo faltaba potencia para llegar a +15 °C: el intervalo no se toca y este mensaje no sale.) N son las horas de compresor entre desescarches ya ajustadas (de 6 a 24). Es solo informativo (hasta el 23/12 era el aviso "Desescarche largo" y tapaba los demás mensajes): alterna cada 8 segundos con la línea del aire, pasando letra a letra porque no cabe; no se muestra con la puerta abierta, en vacaciones ni si hay algún fallo o aviso, y no entra en la página FALLOS ni en el historial. Se quita tras un desescarche que termine por temperatura |
| Sondas | -- | En lugar de la temperatura, si esa sonda falla |

## Otros sonidos

| Sonido | Motivo |
|---|---|
| 1 pitido | Arranque normal; alarma anulada; fallos confirmados; entrada en el ajuste y paso al parámetro siguiente |
| 2 pitidos | Ajuste guardado (además de fallo grave nuevo, y al abrir la puerta con uno sin confirmar) |
| 3 pitidos | Desescarche forzado (botón 20 s) |

## Botón

| Pulsación | Qué hace |
|---|---|
| Corta | Enciende la luz y pasa a la página siguiente. En el ajuste, cambia el valor |
| 1,5 s | Anula la alarma de corte de luz o confirma los fallos graves |
| 5 s | Entra en el ajuste. Dentro, pasa al parámetro siguiente: nevera → congelador → resistencia SI/NO → guarda y sale. Si se deja 30 s sin tocar, guarda y sale |
| 20 s | Desescarche forzado |

Consignas: nevera de 4 a 9 °C (6 °C por defecto; 8 °C hasta el 26/12) y congelador de −16 a −22 °C de 2 en 2 (−18 °C por defecto). En el ajuste, cada pulsación corta sube la nevera un grado o baja el congelador dos, y al pasar del último valor vuelve al primero.

En cada pantalla de ajuste, una fila de recuadros muestra los valores posibles, con el elegido relleno (6 para la nevera, 4 para el congelador, 2 para la resistencia).

## Páginas con pulsaciones cortas

Temperaturas → mínimas y máximas de 24 h → fallos → historial → datos generales → datos del compresor → temperaturas.

## Puerto serie

Cada cambio queda anotado con el tiempo desde el arranque: `FALLO: <mensaje>` al aparecer y `fin: <mensaje>` al desaparecer. La orden `Z n` prueba los sonidos (1 corte de luz, 2 temperatura alta; cualquier otro número, los 2 pitidos de fallo grave nuevo). `H 1` indica que hay resistencia de desescarche y `H 0` pone el modo sin resistencia. Cualquiera de las dos borra además la referencia aprendida del desescarche sin hielo. Para pruebas en el banco: `B 1` deja fija la luz de la pantalla (`B 0` la devuelve a lo normal), `P` equivale a una pulsación corta, `G` a una larga y `E n` simula los fallos cuyos bits forman el número n (`E 0` los quita). La orden `?` devuelve una línea `CFG` con, por este orden: consigna de nevera, consigna de congelador, correcciones de las tres sondas, minutos entre desescarches, días, uso del mes anterior, uso de los últimos 30 días, % de compuerta abierta, encendidos, horas totales, minutos de compresor, fallos activos (número cuyos bits siguen el orden de las tablas de arriba) y duración habitual de una marcha del compresor en minutos. Desde el 24/12 ya no se anotan los movimientos de la compuerta ni las ventanas de medida, y el volcado `L` sale sin la fila de nombres de columna (están en un comentario del programa): hacía falta la memoria.

Los textos van sin acentos ni símbolo de grado porque la fuente de la pantalla no los tiene.

## Pendiente de ajustar

- Ajuste del intervalo de desescarche: usa una referencia aprendida (el desescarche más corto que empezó con el evaporador a −18 °C o menos y acabó por temperatura). La página de datos la muestra en "Desc NNNm bNN": intervalo y referencia en minutos, b0 si aún no la tiene. Si se queda en b0 tras varios desescarches, es que el evaporador no llega a −18 °C al empezar y hay que subir ese umbral. Las fracciones del margen (alarga por debajo de 5/8, acorta por encima de 7/8) son valores de partida.
- Los umbrales de la carga (una hora más de lo habitual, 6 horas como mucho, 2 °C sobre la consigna para esperar), los +5 °C que separan "quedaba hielo" de "faltaba potencia" y el criterio de "Puerta congelador abierta" son estimaciones del 24/12/2026, sin datos reales.

- El criterio de "Error resistencia desescarche" (subida del evaporador menor que la mitad de la habitual) está sin calibrar. Sin calor las sondas suben solas unos 0,4 °C por minuto al parar el ventilador (medido el 13/12/2026), así que en 52 minutos la subida natural puede acercarse a ese 50 %. Hay que revisarlo, junto con el ajuste automático del intervalo, con los primeros desescarches reales de la resistencia de 150 W.
- La posición media de la compuerta (3,3 s y 5,8 s de motor tras el pulso) está estimada a partir de las medidas del 16/12; conviene comprobarla a la vista. Los umbrales de la compuerta (2 °C, 0,75 °C en 15 minutos) y los del preenfriado y el adelanto por puerta son valores de partida.
- "Rele compresor pegado" puede saltar un rato si se sube mucho la consigna del congelador de golpe (de −22 a −16 °C).
