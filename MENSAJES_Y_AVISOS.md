# Mensajes y avisos del programa del Nano

Corresponde a `nevera_nano` v1.3 (13/12/2026). Pantalla Nokia 5110, un botón y un zumbador.

En el banco solo se han comprobado el arranque, la pantalla, el fallo de compuerta y los sonidos de prueba. El resto de condiciones no se han provocado todavía en la nevera real.

## Alarma a pantalla completa

| Mensaje | Qué lo causa | Sonido | Cómo se quita |
|---|---|---|---|
| **CORTE LUZ** + temperatura + "Revisar comida" | Al encender, el congelador está a −9 °C o más, y el último dato guardado antes del apagón era de −12 °C o menos | 6 pitidos suaves al volver la luz, y de nuevo a las 1, 13, 37, 47, 53, 83, 97, 106, 126, 137 y 154 horas | Pulsación larga, o sola al cabo de una semana |
| Igual, con **"Comida dudosa!"** | Lo mismo, pero el congelador llegó a +1 °C o más | Igual | Igual |

La última línea alterna el aviso con "Pulsac. larga" y "para anular". Si hay otro corte dentro de la semana, vuelve a sonar y se conserva la temperatura más alta.

## Fallos (última línea de la pantalla, en negativo)

Al aparecer cualquiera suenan 2 pitidos cortos, una vez, salvo donde se indica otra cosa.

| Mensaje | Qué lo causa | Cuándo desaparece |
|---|---|---|
| **Sonda congel.** | Sonda del congelador abierta, en corto o fuera de rango (5 lecturas malas seguidas) | Al volver a leer bien |
| **Sonda nevera** | Lo mismo en la sonda de la nevera | Al volver a leer bien |
| **Sonda evapor.** | Lo mismo en la sonda del evaporador | Al volver a leer bien |
| **Compuerta/reed** | El motor de la compuerta gira 30 s y no llega el pulso del reed. Reintenta cada 5 minutos | Al recibir un pulso |
| **Congel. >-10C** | Congelador por encima de −10 °C durante media hora. No cuenta durante el desescarche, los 45 minutos siguientes ni las 6 horas tras un encendido. Además pita 3 veces cada hora | Al bajar de −12 °C |
| **Nevera >10C** | Nevera por encima de 10 °C durante dos horas (tampoco en las 6 horas tras un encendido). Pita 3 veces cada hora | Al bajar de 8 °C |
| **Resist.desesc.** | A los 10 minutos de desescarche ninguna sonda ha subido 3 °C: la resistencia no calienta | Tras un desescarche que termine por temperatura |
| **Desesc. largo** | El desescarche acabó por tiempo máximo (25 minutos) sin llegar a +10 °C, aunque sí calentaba: mucho hielo o resistencia floja | Tras un desescarche que termine por temperatura |
| **Compr.no enfr.** | 30 minutos de compresor en marcha y el evaporador ni ha bajado 3 °C ni está por debajo de −10 °C | Cuando el evaporador baja |
| **Posible hielo** | Una posición de la compuerta que antes enfriaba la nevera deja de enfriarla, con el congelador frío | Cuando vuelve a enfriar, o tras un desescarche completo |
| **Rendim. bajo** | Al cerrar un mes, el compresor ha trabajado un 25 % más que el mes anterior (y al menos 8 puntos más), o más del 85 % del tiempo | En la siguiente comparación mensual |
| **Puerta abierta** | Puerta abierta más de 4 minutos. Pita 2 veces a los 4 minutos y luego cada 5 | Al cerrar |
| **Boton atascado** | Botón pulsado más de 1 minuto seguido. Sin sonido | Al soltarlo |

Si hay varios a la vez, la línea los alterna cada 2,5 segundos, y la página FALLOS (con pulsaciones cortas) los lista todos. La pulsación larga silencia los pitidos horarios de temperatura alta, pero el mensaje sigue hasta que la temperatura se recupera; si vuelve a subir más adelante, la alarma se rearma.

## Mensajes de estado (no son fallos)

| Línea | Mensaje | Significado |
|---|---|---|
| Estado | Enfriando N m | Compresor en marcha desde hace N minutos |
| Estado | Reposo N m | Compresor parado, no hace falta frío |
| Estado | Espera N m | Hace falta frío, pero cumple los 10 minutos mínimos de parada |
| Estado | Descongelando | Resistencia de desescarche activa |
| Estado | Goteo | Los 5 minutos tras el desescarche |
| Última | Aire abierto / Aire cerrado | Posición de la compuerta de la nevera |
| Última | Aire: probando | Aún no sabe qué posición de la compuerta enfría |
| Última | Puerta abierta | Puerta abierta, antes de los 4 minutos |
| Sondas | -- | En lugar de la temperatura, si esa sonda falla |

## Otros sonidos

| Sonido | Motivo |
|---|---|
| 1 pitido | Arranque normal; alarma anulada; ajuste guardado |
| 3 pitidos | Desescarche forzado con pulsación muy larga (8 s) |

## Puerto serie

Cada cambio queda anotado con el tiempo desde el arranque: `FALLO: <mensaje>` al aparecer y `fin de fallo: <mensaje>` al desaparecer. La orden `Z n` prueba los sonidos (1 corte de luz, 2 temperatura alta, 3 puerta, 4 fallo nuevo) y `?` muestra, entre otros datos, los fallos activos en binario.
