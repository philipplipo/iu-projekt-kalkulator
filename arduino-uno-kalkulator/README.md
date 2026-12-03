# UNO-R3-Kalkulator
Der PC erfasst zwei Zahlen und eine Rechenart. Der über USB angeschlossene Arduino UNO R3 (ATmega328P, 16 MHz) prüft den Ausdruck und antwortet über UART.

## PC-Anwendung starten
In Qt Creator `pc/CMakeLists.txt` öffnen. Ein Qt-6-Desktop-Kit mit C++17-Compiler, CMake, Qt Widgets und Qt Serial Port wählen. Unter Windows wurde der Projektstand mit Qt 6.12.1 und MinGW gebaut. Konfigurieren, bauen und starten.

## Firmware
AVR-GCC mit AVR-Libc, avr-objcopy und AVRDUDE installieren. Im Ordner firmware ausführen:
```sh
avr-gcc -std=c11 -Os -Wall -Wextra -mmcu=atmega328p -DF_CPU=16000000UL main.c calculator.c -Wl,-u,vfprintf -lprintf_flt -lm -o kalkulator.elf
avr-objcopy -O ihex -R .eeprom kalkulator.elf kalkulator.hex
avrdude -p m328p -c arduino -P COM3 -b 115200 -U flash:w:kalkulator.hex:i
```
COM3 durch den tatsächlichen Board-Port ersetzen. Serielle Monitore und die Qt-Verbindung vor dem Flashen schließen. Die 115200 Baud sind für den UNO-Bootloader. Die laufende Anwendung kommuniziert mit 9600 Baud.

## Funktionstest am UNO R3
1. UNO mit einem USB-Datenkabel anschließen. Den seriellen Monitor schließen, damit Qt den COM-Port öffnen kann.
2. In Qt „Ports suchen“, den Port des UNO auswählen und „Verbinden“ anklicken. Die Startpause abwarten.
3. Über den Ziffernblock die erste Zahl eingeben, den Operator und anschließend die zweite Zahl wählen. Mit „Berechnen“ senden. Zum Ändern das Zahlenfeld anklicken und die Rücktaste verwenden.
4. Die folgenden Rechnungen der Reihe nach eingeben. Die Antwort jeweils mit dem Sollwert vergleichen.

| Eingabe | Erwartete Antwort |
| --- | --- |
| 15 + 27 | OK 42 |
| 5 - 12 | OK -7 |
| 3.5 × 2 | OK 7 |
| -3.5 × -2 | OK 7 |
| 1 ÷ 3 | OK 0.333333 |
| 12 ÷ 0 | ERR DIV0 |
| 34 × 72 | OK 2448 |
| 999999 + 1 | OK 1000000 |
| 1000000 + 1 | ERR RANGE |

5. Über „Protokoll speichern“ in eine neue Textdatei exportieren. Der Originalexport vom 01.12.2026 liegt unter `Rechnungen.txt`. TX bezeichnet die gesendete Anfrage, RX die empfangene Antwort. `tests/nachweise/uno-com3.png` zeigt die Qt-Oberfläche mit geöffnetem COM3.

## Hosttest des unveränderten C-Rechenkerns
Im Projektstamm mit einem C11-Compiler ausführen:
```sh
gcc -std=c11 -Wall -Wextra -Werror -pedantic tests/test.c firmware/calculator.c -lm -o hosttest
./hosttest
```
tests/host-result.txt enthält das Ergebnis des ausgeführten Hosttests. Das Testprogramm verwendet LF/CRLF und prüft den Rückgabewert und die vollständige Antwort jeder Zeile.

## Protokoll und Grenzen
ASCII, eine Anfrage pro Zeile, maximal 63 Nutzzeichen. Leerzeichen sind erlaubt. Dezimalzahlen haben mindestens eine Ziffer vor dem Punkt und bei vorhandenem Punkt mindestens eine danach. Beide Operanden und das Ergebnis sind betragsmäßig auf 1 000 000 begrenzt. Als Rechentyp dient float. Die Ausgabe rundet auf bis zu sechs Nachkommastellen. Sehr kleine Beträge können dadurch als 0 erscheinen. Fehlercodes: SYNTAX (ungültiger Ausdruck), DIV0, RANGE (Zahlenbereich), LEN (Zeile zu lang). Das Ergebnis zeigt den beim Senden gespeicherten Ausdruck, auch wenn inzwischen andere Zahlen eingegeben wurden. Nach einer Zeitüberschreitung neu verbinden.

