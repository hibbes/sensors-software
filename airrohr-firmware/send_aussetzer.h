// Aussetzer fuer Push-Ziele (Issue #11, -ofg6).
//
// Ein Ziel, das nicht antwortet (Verbindungsfehler, Timeout, keine
// HTTP-Antwort), kostet je Push bis zu 15 s und bremst damit alle
// nachfolgenden Ziele im Zyklus. Echtes paralleles Senden (ESPAsyncTCP) geht
// auf dem ESP8266-Core 3.x fuer HTTPS nicht: Die axTLS-Bibliothek, auf die
// ESPAsyncTCP fuer TLS baut, ist dort entfernt, und fuer zwei
// BearSSL-Verbindungen gleichzeitig reicht der Heap nicht. Dieser Zustand
// begrenzt stattdessen, wie oft ein unerreichbares Ziel Zeit kostet:
//
// - Im selben Zyklus wird ein Ziel nach dem ersten Fehlschlag nicht noch
//   einmal versucht (sensor.community bekommt je Sensor einen eigenen Push).
// - War ein Ziel AUSSETZER_AB_FEHLSERIE Zyklen in Folge unerreichbar, setzt
//   es 1, 2, 4, dann hoechstens AUSSETZER_MAX_ZYKLEN Zyklen aus.
// - Eine HTTP-Antwort, auch 4xx/5xx, zaehlt als erreichbar: Sie kommt schnell
//   und kann einen einzelnen Datensatz betreffen.
//
// Rein und ohne Arduino-Abhaengigkeit, Host-Test: tests/send_aussetzer_test.cpp
#ifndef SEND_AUSSETZER_H
#define SEND_AUSSETZER_H

#include <stdint.h>

static const uint8_t AUSSETZER_AB_FEHLSERIE = 2;
static const uint8_t AUSSETZER_MAX_ZYKLEN = 8;

struct SendAussetzer {
	uint8_t fehlserie;          // Zyklen in Folge ohne Antwort
	uint8_t aussetzen;          // noch auszusetzende Zyklen nach diesem
	bool fehl_im_zyklus;        // in diesem Zyklus schon ohne Antwort
	bool ausgesetzt_im_zyklus;  // dieser Zyklus ist ein Aussetz-Zyklus
};

inline void aussetzer_reset(SendAussetzer &z)
{
	z.fehlserie = 0;
	z.aussetzen = 0;
	z.fehl_im_zyklus = false;
	z.ausgesetzt_im_zyklus = false;
}

// Zu Beginn jedes Sendezyklus, fuer jedes Ziel.
inline void aussetzer_zyklus_beginn(SendAussetzer &z)
{
	z.fehl_im_zyklus = false;
	z.ausgesetzt_im_zyklus = z.aussetzen > 0;
	if (z.aussetzen > 0) {
		z.aussetzen--;
	}
}

// Vor jedem Push: false heisst, diesmal nicht senden.
inline bool aussetzer_versuchen(const SendAussetzer &z)
{
	return !z.ausgesetzt_im_zyklus && !z.fehl_im_zyklus;
}

// Nach jedem Push. erreichbar: Es kam eine HTTP-Antwort (Statuscode > 0).
inline void aussetzer_ergebnis(SendAussetzer &z, bool erreichbar)
{
	if (erreichbar) {
		z.fehlserie = 0;
		return;
	}
	z.fehl_im_zyklus = true;
	if (z.fehlserie < 255) {
		z.fehlserie++;
	}
	if (z.fehlserie >= AUSSETZER_AB_FEHLSERIE) {
		const uint8_t stufe = z.fehlserie - AUSSETZER_AB_FEHLSERIE;
		z.aussetzen = stufe >= 3 ? AUSSETZER_MAX_ZYKLEN : (uint8_t)(1u << stufe);
		if (z.aussetzen > AUSSETZER_MAX_ZYKLEN) {
			z.aussetzen = AUSSETZER_MAX_ZYKLEN;
		}
	}
}

#endif
