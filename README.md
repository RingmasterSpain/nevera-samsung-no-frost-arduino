# Nevera Samsung no-frost con Arduino

Reparación de una nevera combi Samsung no-frost **SR-L3916B** (BOM SL39WJ2/XES, compresor
DK4A1Q-L1U, placa **DA41-00022A**) sustituyendo el
microcontrolador averiado por un Arduino. Se conservan de la placa original los relés, el
driver IC04 y la fuente de 12 V; el Arduino lee las sondas y manda los relés.

> **Aviso:** la placa trabaja a 230 V. La zona de relés y los conectores CN70/CN71 están a
> tensión de red. Esto documenta una reparación concreta, no es una guía de uso general.

## Contenido

| Carpeta o archivo | Qué es |
|---|---|
| `nevera_control/` | Control preliminar para **Arduino Uno + LCD Keypad Shield**. Es el que está funcionando en la nevera (v0.6; el repositorio guarda hasta la v0.5, la v0.6 está en la carpeta de trabajo de Dropbox). |
| `nevera_nano/` | Versión definitiva para **Arduino Nano + pantalla Nokia 5110 + un botón** (v1.5). Probada en el banco; pendiente de instalar en la nevera. |
| `MENSAJES_Y_AVISOS.md` | Mensajes, alarmas, sonidos, botón y órdenes del puerto serie del Nano. |
| `nevera_test/` | Programa de prueba de cableado (relés, sondas, reed, puerta). |
| `registro_serie.ps1` | Guarda el puerto serie en un CSV y envía al Arduino las órdenes escritas en `orden.txt`. |
| `Esquema_cableado_Arduino.svg` | Conexiones entre la placa, el Arduino y el conector de sondas CN30. |
| `Esquema_pines_Nano.svg` | Pines del Nano usados por el programa definitivo. |
| `Esquema_bootloader_Mega_Nano.svg` | Conexiones para grabar el bootloader del Nano con un Mega 2560. |
| `Propuesta_pantallas.html` | Diseño de las pantallas (Nokia 5110 frente a OLED). |
| `fotos_placa/` | Fotos de la placa y de las modificaciones. |
| `RESUMEN_PROYECTO_NEVERA.md` | Diario técnico completo: diagnóstico, medidas, decisiones y pruebas. |
| `CHANGELOG.md` | Cambios entre versiones de los programas. |

## Compilar

Con `arduino-cli`, núcleo `arduino:avr`:

- `nevera_control` y `nevera_test`: placa `arduino:avr:uno`, librería `LiquidCrystal`.
- `nevera_nano`: placa **`arduino:avr:uno`** (los Nano llevan Optiboot grabado como Uno, ver abajo). La librería de la pantalla Nokia 5110 (`PCD8544_SPI`) va copiada en la carpeta del programa.

### Bootloader de los Nano

Los dos Nano llevan Optiboot grabado con la configuración del Uno (17/12/2026), con un Mega 2560 como programador (ArduinoISP). Ocupa 0,5 kB, deja 32 256 bytes al programa y no se queda en bucle tras un reinicio del watchdog. Por eso se cargan eligiendo la placa "Arduino Uno". Conexiones en `Esquema_bootloader_Mega_Nano.svg`; por el conector ICSP: patillas 1, 2, 3, 4 y 6 a las mismas del Mega, y la 5 (reset) del Nano al pin D10 del Mega.

## Estado (17/12/2026)

- La nevera funciona con el **Uno (v0.6)**: compuerta con posiciones medidas a la vista, interruptor de puerta con luz
  interior y desescarche automático con la **resistencia nueva de 150 W** (silicona, bajo el evaporador), que se probó
  el 16/12: el evaporador subió de 15 a 20 °C en menos de 5 minutos.
- El **Nano (v1.5)** está cargado y probado en el banco, con Optiboot. Falta instalarlo en la nevera y ajustar con datos
  reales los tiempos del desescarche, el criterio de resistencia averiada y la posición media de la compuerta.
- Las sondas usan la tabla 502AT del manual de servicio.
- Sin licencia asignada todavía; el repositorio es local y no está publicado.
