// Host-Test fuer send_aussetzer.h (Issue #11).
// Aufruf: g++ -std=c++11 -Wall -Wextra -o /tmp/send_aussetzer_test tests/send_aussetzer_test.cpp && /tmp/send_aussetzer_test
// (aus airrohr-firmware/)
#include <cstdio>
#include <string>
#include "../send_aussetzer.h"

static int fehler = 0;

static void pruefe(const char* name, int ist, int soll)
{
	if (ist != soll) {
		std::printf("  FEHL %-60s ist %d, soll %d\n", name, ist, soll);
		fehler++;
	} else {
		std::printf("  ok   %s\n", name);
	}
}

// Ein Zyklus mit `pushes` Pushes an dasselbe Ziel (sensor.community: einer
// je Sensor). erreichbar: Antwortet das Ziel? Rueckgabe: Zahl der Versuche.
static int zyklus(SendAussetzer &z, int pushes, bool erreichbar)
{
	aussetzer_zyklus_beginn(z);
	int versuche = 0;
	for (int i = 0; i < pushes; ++i) {
		if (!aussetzer_versuchen(z)) {
			continue;
		}
		versuche++;
		aussetzer_ergebnis(z, erreichbar);
	}
	return versuche;
}

int main()
{
	SendAussetzer z;
	aussetzer_reset(z);

	pruefe("erreichbar: alle drei Pushes im Zyklus", zyklus(z, 3, true), 3);
	pruefe("unerreichbar: nach dem ersten Fehlschlag kein zweiter Versuch", zyklus(z, 3, false), 1);
	pruefe("ein Fehlzyklus: naechster Zyklus versucht wieder", zyklus(z, 1, false), 1);
	// Jetzt zwei Fehlzyklen in Folge: 1 Zyklus aussetzen.
	pruefe("nach zwei Fehlzyklen: 1 Zyklus Pause", zyklus(z, 1, false), 0);
	pruefe("danach wieder ein Versuch (scheitert)", zyklus(z, 1, false), 1);
	pruefe("dritter Fehlschlag: Pause 2 Zyklen (1)", zyklus(z, 1, false), 0);
	pruefe("dritter Fehlschlag: Pause 2 Zyklen (2)", zyklus(z, 1, false), 0);

	// Folge der Pausen bei Dauerausfall: 1, 2, 4, 8, 8, 8 ...
	aussetzer_reset(z);
	std::string muster;
	for (int i = 0; i < 40; ++i) {
		muster += zyklus(z, 1, false) ? 'V' : '.';
	}
	pruefe("Dauerausfall: Muster V V . V .. V .... V ........ V ........ V",
		   muster == "VV.V..V....V........V........V........V." ? 1 : 0, 1);
	if (muster != "VV.V..V....V........V........V........V.") {
		std::printf("       Muster ist %s\n", muster.c_str());
	}

	// Eine Antwort setzt die Serie zurueck, auch nach langer Pause.
	aussetzer_reset(z);
	for (int i = 0; i < 12; ++i) {
		zyklus(z, 1, false);
	}
	int versucht = 0;
	for (int i = 0; i < 9 && !versucht; ++i) {
		aussetzer_zyklus_beginn(z);
		if (aussetzer_versuchen(z)) {
			versucht = 1;
			aussetzer_ergebnis(z, true);
		}
	}
	pruefe("nach langer Pause kommt spaetestens im 9. Zyklus ein Versuch", versucht, 1);
	pruefe("Antwort: Serie auf 0", z.fehlserie, 0);
	pruefe("Antwort: naechster Zyklus sendet", zyklus(z, 2, true), 2);

	// Ein einzelner Fehlzyklus zwischen Erfolgen fuehrt nie zu einer Pause.
	aussetzer_reset(z);
	int pausen = 0;
	for (int i = 0; i < 20; ++i) {
		pausen += zyklus(z, 1, i % 2 == 0) == 0 ? 1 : 0;
	}
	pruefe("abwechselnd erreichbar und nicht: keine Pause", pausen, 0);

	// Fehlserie laeuft nicht ueber.
	aussetzer_reset(z);
	for (int i = 0; i < 3000; ++i) {
		zyklus(z, 1, false);
	}
	pruefe("Fehlserie bleibt bei 255", z.fehlserie, 255);
	pruefe("Pause bleibt hoechstens 8", z.aussetzen <= AUSSETZER_MAX_ZYKLEN ? 1 : 0, 1);

	// Reset (WLAN neu verbunden) hebt die Pause sofort auf.
	aussetzer_reset(z);
	zyklus(z, 1, false);
	zyklus(z, 1, false);
	aussetzer_reset(z);
	pruefe("nach Reset sofort wieder ein Versuch", zyklus(z, 1, true), 1);

	std::printf("%s (%d Fehler)\n", fehler ? "FEHLGESCHLAGEN" : "alles gut", fehler);
	return fehler ? 1 : 0;
}
