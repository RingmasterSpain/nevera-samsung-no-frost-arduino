# Hacer más inteligente una nevera con Arduino (Samsung no-frost SR-L3916B)

Reparación de una nevera combi Samsung no-frost **SR-L3916B** (BOM SL39WJ2/XES, compresor
DK4A1Q-L1U, placa **DA41-00022A**) sustituyendo el
microcontrolador averiado por un Arduino. Se conservan de la placa original los relés, el
driver IC04 y la fuente de 12 V; el Arduino lee las sondas y manda los relés.

> **Aviso:** la placa trabaja a 230 V. La zona de relés y los conectores CN70/CN71 están a
> tensión de red. Esto documenta una reparación concreta, no es una guía de uso general.

## Contenido

| Carpeta o archivo | Qué es |
|---|---|
| `nevera_control/` | Control preliminar para **Arduino Uno + LCD Keypad Shield** (v0.6). Se usó durante las pruebas, hasta instalar el Nano. |
| `nevera_nano/` | Versión definitiva para **Arduino Nano + pantalla Nokia 5110 + un botón** (v1.5). Es la que controla la nevera. |
| `MENSAJES_Y_AVISOS.md` | Mensajes, alarmas, sonidos, botón y órdenes del puerto serie del Nano. |
| `nevera_test/` | Programa de prueba de cableado (relés, sondas, reed, puerta). |
| `registro_serie.ps1` | Guarda el puerto serie en un CSV y envía al Arduino las órdenes escritas en `orden.txt`. |
| `Esquema_cableado_Arduino.svg` | Conexiones entre la placa, el Arduino y el conector de sondas CN30. |
| `Esquema_pines_Nano.svg` | Pines del Nano usados por el programa definitivo. |
| `Esquema_bootloader_Mega_Nano.svg` | Conexiones para grabar el bootloader del Nano con un Mega 2560. |
| `Esquema_protecciones_Nano.svg` | Protecciones contra picos junto al Nano: alimentación de 5 V, reed, interruptor de puerta y salida de la luz. |
| `Propuesta_pantallas.html` | Diseño de las pantallas (Nokia 5110 frente a OLED). |
| `fotos_placa/` | Fotos de la placa y de las modificaciones. |
| `RESUMEN_PROYECTO_NEVERA.md` | El proyecto en resumen (pasos, cableado, lecciones) y el diario técnico completo. |
| `CHANGELOG.md` | Cambios entre versiones de los programas. |

## Compilar

Con `arduino-cli`, núcleo `arduino:avr`:

- `nevera_control` y `nevera_test`: placa `arduino:avr:uno`, librería `LiquidCrystal`.
- `nevera_nano`: placa **`arduino:avr:uno`** (los Nano llevan Optiboot grabado como Uno, ver abajo). La librería de la pantalla Nokia 5110 (`PCD8544_SPI`) va copiada en la carpeta del programa.

### Bootloader de los Nano

Los dos Nano llevan Optiboot grabado con la configuración del Uno (17/12/2026), con un Mega 2560 como programador (ArduinoISP). Ocupa 0,5 kB, deja 32 256 bytes al programa y no se queda en bucle tras un reinicio del watchdog. Por eso se cargan eligiendo la placa "Arduino Uno". Conexiones en `Esquema_bootloader_Mega_Nano.svg`; por el conector ICSP: patillas 1, 2, 3, 4 y 6 a las mismas del Mega, y la 5 (reset) del Nano al pin D10 del Mega.

## Estado (29/12/2026)

- El **Nano (v1.5)** está instalado en la nevera desde el 17/12/2026 y es el que la controla.
- **Última versión probada en la nevera: la del 22/12** (commit `36a5e63`). Los cambios posteriores (23 al 26/12) compilan,
  pero todavía no se han probado en la nevera: ajuste del desescarche con referencia aprendida, detección de cargas de
  comida caliente, aviso «Puerta congelador abierta», consumo con la resistencia, nevera a 6 °C por defecto y a 8 °C en
  modo vacaciones. Detalle en `CHANGELOG.md`.
- Los reinicios al parar el compresor se atribuyen a picos de los relés; desde el 22/12 lleva las protecciones de
  `Esquema_protecciones_Nano.svg`. Falta confirmar a largo plazo que han desaparecido.
- Los tiempos del desescarche con la resistencia de 150 W y la posición media de la compuerta son estimaciones, pendientes
  de ajustar con datos reales.
- Las sondas usan la tabla 502AT del manual de servicio.

## Licencia

GPL-3.0 (ver `LICENSE`). La librería de la pantalla (`nevera_nano/PCD8544_SPI*`) es de Arthur Liberman y conserva su licencia BSD (`PCD8544_SPI_license.txt`); la copia incluida tiene cambiados los pines D/C y CE.
