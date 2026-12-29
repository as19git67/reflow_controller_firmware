# Reflow-Controller

Firmware für einen Reflow-Ofen mit ATmega32 (4 MHz), zwei Thermofühlern am MAX31855 und SH1106-Display.

## Bauen

Unter Windows mit Atmel Studio über `reflow_controller_firmware.atsln`. Unter macOS oder Linux mit `avr-gcc`:

```sh
brew tap osx-cross/avr && brew install avr-gcc   # macOS
sudo apt install gcc-avr avr-libc make           # Debian/Ubuntu
make
```

Das Ergebnis ist `build/reflow_controller_firmware.hex`.

GitHub Actions baut die Datei ebenfalls bei jedem Pull Request und jedem Push auf `main`. Sie liegt als Artefakt
`reflow_controller_firmware` (Zip) beim jeweiligen Lauf unter „Actions“.

## Flashen

Über JTAG mit [avrdude](https://github.com/avrdudes/avrdude) und einem JTAGICE3.
Zuerst den alten Stand sichern:

```sh
avrdude -c jtag3 -p m32 -U flash:r:alt.hex:i -U lfuse:r:lfuse.txt:h -U hfuse:r:hfuse.txt:h
avrdude -c jtag3 -p m32 -U flash:w:build/reflow_controller_firmware.hex:i
```

Die Fuses bleiben unverändert. Mit einem PICkit 4 heißt der Programmer `pickit4_mplab` (avrdude ab Version 8),
im AVR-Modus `pickit4`.

## Profil „Nachlöten“

Lötet einzelne Teile mit Sn63Pb37 auf Platinen nach, die schon bleifrei bestückt sind. Die Spitze liegt bei 205 °C,
damit das bleifreie Lot (Schmelzpunkt etwa 217 °C) fest bleibt. Die Werte sind Startwerte und am Ofen noch nicht erprobt:
erst mit einer Schrottplatine fahren und die serielle Ausgabe (9600 Baud) mitschreiben. Kein Fühler sollte über 212 °C kommen.

Spalten der seriellen Ausgabe, eine Zeile je Sekunde: Sekunden, Sollwert, Fühler 1, Fühler 2, Stellwert (ab 1000 volle Leistung).

## Start über die serielle Schnittstelle

`start1` bis `start6` starten ein Profil, `stop` bricht ab:
1 Bleifrei, 2 Bleihaltig, 3 Nachlöten, 4 Pizza, 5 Test, 6 Toast.
