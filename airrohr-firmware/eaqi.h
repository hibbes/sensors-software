// European Air Quality Index (EAQI) der EEA fuer Feinstaub, Stufen 1 bis 6.
//
// Baender in µg/m³ nach airindex.eea.europa.eu (Revision 2024, an den
// WHO-Leitwerten 2021 ausgerichtet; abgerufen 03.12.2026):
//
//   Stufe  Bezeichnung      PM2.5      PM10
//   1      Good             0-5        0-15
//   2      Fair             6-15       16-45
//   3      Moderate         16-50      46-120
//   4      Poor             51-90      121-195
//   5      Very poor        91-140     196-270
//   6      Extremely poor   >140       >270
//
// Die EEA rechnet mit Stundenmitteln; die Station zeigt den Wert der letzten
// Messperiode. Die Anzeige ist also ein Anhaltspunkt, kein amtlicher Index.
// Massgeblich ist der schlechtere der beiden Schadstoffe. Ohne gueltigen Wert
// (negativ, wie die Firmware "kein Messwert" kodiert) liefert die Funktion 0.
//
// Bewusst ohne Arduino-Abhaengigkeit, damit tests/eaqi_test.cpp sie auf dem
// Rechner pruefen kann (Issue #14).
#ifndef EAQI_H
#define EAQI_H

#include <stdint.h>

static inline uint8_t eaqi_stufe_einzeln(float wert, const float* grenzen)
{
	if (!(wert >= 0.0f)) {	// faengt auch NaN ab
		return 0;
	}
	for (uint8_t i = 0; i < 5; i++) {
		// Grenzen sind die Obergrenzen der Stufen 1 bis 5, ganzzahlig wie in
		// der EEA-Tabelle. Werte dazwischen (z. B. 5.4) zaehlen wie gerundet.
		if (wert < grenzen[i] + 0.5f) {
			return i + 1;
		}
	}
	return 6;
}

static inline uint8_t eaqi_stufe(float pm25, float pm10)
{
	static const float GRENZEN_PM25[5] = {5, 15, 50, 90, 140};
	static const float GRENZEN_PM10[5] = {15, 45, 120, 195, 270};
	uint8_t a = eaqi_stufe_einzeln(pm25, GRENZEN_PM25);
	uint8_t b = eaqi_stufe_einzeln(pm10, GRENZEN_PM10);
	return a > b ? a : b;
}

// Kurzbezeichnung fuer die Displayzeile (passt mit "EAQI: " und "(6)" in die
// 21 Zeichen des 128-px-OLED). Englisch wie die uebrigen Displayzeilen.
static inline const char* eaqi_bezeichnung(uint8_t stufe)
{
	switch (stufe) {
	case 1: return "Good";
	case 2: return "Fair";
	case 3: return "Moderate";
	case 4: return "Poor";
	case 5: return "Very poor";
	case 6: return "Extr. poor";
	default: return "-";
	}
}

#endif
