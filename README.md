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
| `nevera_control/` | Control preliminar para **Arduino Uno + LCD Keypad Shield**. Es el que está funcionando en la nevera. |
| `nevera_nano/` | Versión definitiva para **Arduino Nano + pantalla Nokia 5110 + un botón**. Probada en el banco; pendiente de probar en la nevera. |
| `nevera_test/` | Programa de prueba de cableado (relés, sondas, reed, puerta). |
| `registro_serie.ps1` | Guarda el puerto serie en un CSV y envía al Arduino las órdenes escritas en `orden.txt`. |
| `Esquema_cableado_Arduino.svg` | Conexiones entre la placa, el Arduino y el conector de sondas CN30. |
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

## Estado

En pruebas. Las sondas usan la tabla 502AT del manual de servicio. Está sin confirmar que la
resistencia de desescarche caliente. No tiene licencia asignada todavía.
