#pragma once
// AzzardoHold.hpp - Teil 2 der Engine fuer das Modul Azzardo
// "Sample & Hold" und "Integrator"
//
// Ohne Rack-Abhaengigkeit, C++11. Test: tests/test_azzardo_hold.cpp
// Alle Klassen gelten fuer einen Kanal; das Modul legt je 16 davon an.

#include <cmath>

namespace azzardo {

// ---------------------------------------------------------------------------
// Sample & Hold mit zwei Speichern
// ---------------------------------------------------------------------------
// Jeder Puls schaltet zwischen Speicher A und B um und tastet den Eingang ab.
//   Ausgang A, B:       halten ihren Wert ueber zwei Pulse
//   Ausgang ALL:        folgt dem zuletzt beschriebenen Speicher
//   PULSE A, PULSE B:   der Eingangspuls, abwechselnd verteilt, gleiche Laenge
//
// Der Speicher folgt dem Eingang nach dem Puls noch fuer die Dauer "window"
// und haelt dann. Dadurch kommt ein Zufallswert, den derselbe Puls ausloest,
// noch rechtzeitig an (Kabel verzoegern in Rack um ein Sample).
struct SampleHold {
	// 1 MOhm x 10 nF, Schaltschwelle bei halber Versorgung
	static float windowOriginal() { return 0.0069f; }
	// Fuer Audio als Eingang oder sehr schnelle Pulse
	static float windowShort() { return 0.0001f; }

	float a = 0.f;
	float b = 0.f;
	bool selectB = true;   // der erste Puls geht damit an A

	// true: ein beim Laden schon anliegendes Gate loest nicht aus
	bool lastGate = true;
	bool pulseActive = false;
	float remaining = 0.f; // Restzeit des Abtastfensters in Sekunden

	void reset() {
		*this = SampleHold();
	}

	// gate: Pulseingang, bereits durch einen Schmitt-Trigger geschickt
	void process(float in, bool gate, float dt, float window) {
		bool start = gate && !lastGate;
		lastGate = gate;
		if (start) {
			selectB = !selectB;
			pulseActive = true;
			// Laeuft das Fenster noch, wird es nicht verlaengert (wie
			// Vorlage). Bei sehr schnellen Pulsen folgt ALL daher zeitweise
			// dem Eingang; dafuer gibt es das kurze Fenster.
			if (remaining <= 0.f)
				remaining = window;
		}
		if (!gate)
			pulseActive = false;

		// Im Sample des Pulses wird immer abgetastet
		if (start || remaining > 0.f) {
			if (selectB)
				b = in;
			else
				a = in;
			remaining -= dt;
		}
	}

	float outAll() const { return selectB ? b : a; }
	bool pulseA() const { return pulseActive && !selectB; }
	bool pulseB() const { return pulseActive && selectB; }
};

// ---------------------------------------------------------------------------
// Integrator (Slew mit steuerbarer Zeit)
// ---------------------------------------------------------------------------
//   dOut/dt = S * tanh((in - out) / KNEE)
// Grosse Spruenge laufen mit fester Geschwindigkeit S (gerade Rampe),
// die letzten ca. 0,6 V laufen weich aus.
struct Integrator {
	// Zeit fuer 10 V Weg, exponentiell ueber 0..10 V Steuerspannung
	static double timeMin() { return 0.010; }  // Sekunden bei 0 V
	static double timeMax() { return 10.0; }   // Sekunden bei 10 V
	// 2 x 26 mV Differenzpaar, Eingangsteiler 1:11
	static double knee() { return 0.572; }

	// double: bei langen Zeiten sind die Schritte pro Sample fuer float
	// zu klein
	double out = 0.0;

	void reset() {
		*this = Integrator();
	}

	// Regler + CV in Volt -> Zeit in Sekunden (auch fuer den Tooltip)
	static double timeFromVoltage(float v) {
		double x = v < 0.f ? 0.0 : (v > 10.f ? 10.0 : double(v));
		return timeMin() * std::pow(timeMax() / timeMin(), x / 10.0);
	}

	void process(float in, float timeVoltage, float dt) {
		if (timeVoltage != lastVoltage) {
			lastVoltage = timeVoltage;
			slew = 10.0 / timeFromVoltage(timeVoltage);
		}
		double diff = double(in) - out;
		double step = slew * double(dt) * std::tanh(diff / knee());
		// Sicherung gegen Ueberschwingen bei sehr grossem dt
		if (std::fabs(step) > std::fabs(diff))
			step = diff;
		out += step;
	}

private:
	float lastVoltage = 0.f;
	double slew = 10.0 / timeMin();
};

}  // namespace azzardo
