// Host-Test fuer eaqi.h (Issue #14).
// Aufruf: g++ -std=c++11 -Wall -Wextra -o /tmp/eaqi_test tests/eaqi_test.cpp && /tmp/eaqi_test
// (aus airrohr-firmware/)
#include <cmath>
#include <cstdio>
#include <cstring>
#include "../eaqi.h"

static int fehler = 0;

static void pruefe(const char* name, int ist, int soll)
{
	if (ist != soll) {
		std::printf("  FEHL %-50s ist %d, soll %d\n", name, ist, soll);
		fehler++;
	} else {
		std::printf("  ok   %s\n", name);
	}
}

int main()
{
	pruefe("sauber", eaqi_stufe(3.0f, 8.0f), 1);
	pruefe("PM2.5 genau 5 ist noch Good", eaqi_stufe(5.0f, 0.0f), 1);
	pruefe("PM2.5 5.4 zaehlt wie 5", eaqi_stufe(5.4f, 0.0f), 1);
	pruefe("PM2.5 5.5 zaehlt wie 6, also Fair", eaqi_stufe(5.5f, 0.0f), 2);
	pruefe("PM2.5 50 Moderate", eaqi_stufe(50.0f, 0.0f), 3);
	pruefe("PM2.5 51 Poor", eaqi_stufe(51.0f, 0.0f), 4);
	pruefe("PM2.5 140 Very poor", eaqi_stufe(140.0f, 0.0f), 5);
	pruefe("PM2.5 141 Extremely poor", eaqi_stufe(141.0f, 0.0f), 6);
	pruefe("PM10 genau 45 ist Fair", eaqi_stufe(0.0f, 45.0f), 2);
	pruefe("PM10 46 Moderate", eaqi_stufe(0.0f, 46.0f), 3);
	pruefe("PM10 271 Extremely poor", eaqi_stufe(0.0f, 271.0f), 6);
	pruefe("schlechterer Schadstoff zaehlt (PM10)", eaqi_stufe(3.0f, 130.0f), 4);
	pruefe("schlechterer Schadstoff zaehlt (PM2.5)", eaqi_stufe(60.0f, 10.0f), 4);
	pruefe("nur PM10 gemessen", eaqi_stufe(-1.0f, 20.0f), 2);
	pruefe("kein Messwert", eaqi_stufe(-1.0f, -1.0f), 0);
	pruefe("NaN", eaqi_stufe(std::nanf(""), std::nanf("")), 0);
	pruefe("Bezeichnung 4", std::strcmp(eaqi_bezeichnung(4), "Poor"), 0);
	pruefe("Bezeichnung ohne Wert", std::strcmp(eaqi_bezeichnung(0), "-"), 0);
	pruefe("laengste Zeile passt in 21 Zeichen",
	       (int)(std::strlen("EAQI: ") + std::strlen(eaqi_bezeichnung(6)) + std::strlen(" (6)")) <= 21, 1);
	if (fehler) {
		std::printf("ERGEBNIS: %d Pruefung(en) fehlgeschlagen\n", fehler);
		return 1;
	}
	std::printf("ERGEBNIS: alle Pruefungen bestanden\n");
	return 0;
}
