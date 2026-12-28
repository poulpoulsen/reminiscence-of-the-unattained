// PanneggioCore.hpp – Engine für Panneggio (Wavefolder), Schritt 1:
// Falter mit TIMBRE und SYMMETRY. Der zweite Former und ORDER folgen in Schritt 2.
//
// Rack-frei (C++11), Tests: tests/test_panneggio_core.cpp und
// tests/test_panneggio_simd.cpp. Alle Bausteine sind Templates über den
// Rechentyp T (float oder rack::simd::float_4), wie in FreqShiftCore.hpp.
// Von dort kommen auch Halbband-FIR, Hochpass und vselect().
//
// Signalweg eines Kanals:
//
//   IN ─► x TIMBRE ─► + SYMMETRY ─► hoch ─► Falter ─► Tiefpass ─► Begrenzer
//                                                                   │
//                       OUT ◄─ x OUT_GAIN ◄─ Hochpass ◄─ herunter ◄─┘
//
// Zwischen "hoch" und "herunter" läuft alles in der hohen Rate (1- bis 8-fach).
// TIMBRE und SYMMETRY wirken davor auf der Basisrate: Sie multiplizieren und
// addieren nur, neue Frequenzen entstehen dabei höchstens als Summe aus Signal
// und CV (wie bei jedem VCA). Das spart zwei weitere Hochtast-Filter.

#pragma once
#include <cmath>
#include "FreqShiftCore.hpp"

namespace panneggio {

using asdrubale::vselect;
using asdrubale::PI_F;

// ---------------------------------------------------------------------------
// Konstanten
// ---------------------------------------------------------------------------
struct Const {
	// TIMBRE: Spitzenpegel am Falter bei ±5 V am Eingang, linear über den Regler
	static constexpr float IN_REF = 5.f;
	static constexpr float DRIVE_MIN = 0.37f;     // unter der ersten Schwelle: nichts gefaltet
	static constexpr float DRIVE_MAX = 6.f;
	static constexpr float TIMBRE_CV_FULL = 10.f; // 10 V = voller Reglerweg

	// SYMMETRY: Versatz am Falter bei Reglerstellung ±1
	static constexpr float SYM_NORMAL = 0.6f;     // V
	static constexpr float SYM_EXTENDED = 2.f;    // V, Kontextmenü "Extended"
	static constexpr float SYM_CV_FULL = 5.f;     // 5 V = halber Weg des bipolaren Reglers (Mitte bis Anschlag)

	static constexpr float LOWPASS_HZ = 1326.3f;  // 1 / (2*pi * 1,2M * 100p)
	static constexpr float COUPLING_HZ = 1.f;     // Koppelkondensator am Ausgang (Annahme)

	// Begrenzer: bis LIMIT_KNEE unverändert, darüber weich gegen
	// LIMIT_KNEE + LIMIT_RANGE. NÄHERUNG, nicht aus den Bauteilen gerechnet.
	// Das Knie liegt knapp über dem höchsten Faltpegel (3,41 V), der Begrenzer
	// greift also erst, wenn der Falter weit übersteuert wird.
	static constexpr float LIMIT_KNEE = 3.5f;
	static constexpr float LIMIT_RANGE = 0.8f;

	// Fester Faktor am Ausgang, hebt auf etwa ±5 V
	static constexpr float OUT_GAIN = 1.5f;
};

// ---------------------------------------------------------------------------
// Kennlinie des Falters, aus den Widerstandswerten gerechnet:
//   y = DIRECT * x + Summe SLOPE[k] * sgn(x) * max(|x| - THRESHOLD[k], 0)
// Jede Stufe schweigt, bis ihr Operationsverstärker an ±6 V stößt.
//   Schwelle = 6 V * Rein / 100k
//   Steigung = 1,2M * 100k / (Rein*100k + Rein*Raus + 100k*Raus)
// ---------------------------------------------------------------------------
static const int FOLD_STAGES = 5;
static const float FOLD_DIRECT = 5.f;             // 1,2M / 240k
static const float FOLD_THRESHOLD[FOLD_STAGES] = {
	0.6f,         // Rein 10k,   Raus 100k
	1.8f,         // Rein 30k,   Raus 68k
	2.994f,       // Rein 49,9k, Raus 43,2k
	4.08f,        // Rein 68k,   Raus 33k
	5.46f         // Rein 91k,   Raus 56k
};
static const float FOLD_SLOPE[FOLD_STAGES] = {
	-10.f, 10.135135f, -10.466016f, 9.721322f, -6.061831f
};

// Ohne Antialiasing, nur für Tests und eine mögliche Anzeige
inline float foldStatic(float x) {
	float ax = std::fabs(x);
	float y = FOLD_DIRECT * ax;
	for (int k = 0; k < FOLD_STAGES; k++)
		if (ax > FOLD_THRESHOLD[k]) y += FOLD_SLOPE[k] * (ax - FOLD_THRESHOLD[k]);
	return x < 0.f ? -y : y;
}

// ---------------------------------------------------------------------------
// Falter mit ADAA 1. Ordnung: Statt f(x) am Abtastpunkt wird der Mittelwert
// von f auf der geraden Strecke vom vorigen zum aktuellen Eingangswert gebildet.
//
// Üblich ist (F(x1) - F(x0)) / (x1 - x0) mit der Stammfunktion F. Bei kleinen
// Schritten ist das die Differenz fast gleicher Zahlen und braucht double oder
// eine Fallunterscheidung. Hier wird deshalb jeder Knick max(x - t, 0) einzeln
// gemittelt. Mit h = max(x - t, 0) an beiden Enden gilt exakt:
//   beide Enden über dem Knick:   (h0 + h1) / 2
//   Knick dazwischen:             hmax^2 / (2 * |x1 - x0|)
//   beide darunter:               0
// Im zweiten Fall ist hmax nie größer als |x1 - x0|. Es löscht sich nichts aus,
// float genügt.
//
// ADAA verzögert um ein halbes Sample der Rate, in der es läuft.
// ---------------------------------------------------------------------------
template <typename T>
struct FolderT {
	T x1 = T(0.f);

	void reset() { x1 = T(0.f); }

	static T positivePart(const T& v) { return vselect(v > T(0.f), v, T(0.f)); }

	// Mittelwert von max(x - t, 0); d0, d1 = Abstand der Enden zum Knick,
	// inv = 1 / (2 * |x1 - x0|)
	static T hingeMean(const T& d0, const T& d1, const T& inv) {
		T h0 = positivePart(d0), h1 = positivePart(d1);
		T lo = vselect(h0 < h1, h0, h1);
		T hi = vselect(h0 < h1, h1, h0);
		return vselect(lo > T(0.f), 0.5f * (h0 + h1), hi * hi * inv);
	}

	T process(T x) {
		T x0 = x1;
		x1 = x;
		T dx = x - x0;
		T dist = vselect(dx < T(0.f), T(0.f) - dx, dx);
		dist = vselect(dist > T(1e-12f), dist, T(1e-12f));   // nur gegen 0/0
		T inv = 0.5f / dist;

		T y = FOLD_DIRECT * 0.5f * (x0 + x);
		for (int k = 0; k < FOLD_STAGES; k++) {
			T t = T(FOLD_THRESHOLD[k]);
			// Knick bei +t und gespiegelt bei -t
			T up = hingeMean(x0 - t, x - t, inv);
			T dn = hingeMean(T(0.f) - x0 - t, T(0.f) - x - t, inv);
			y += FOLD_SLOPE[k] * (up - dn);
		}
		return y;
	}
};

// Tiefpass erster Ordnung (bilinear, auf die Grenzfrequenz vorverzerrt)
template <typename T>
struct Lowpass1T {
	float b = 1.f, a = 0.f;
	T x1 = T(0.f), y1 = T(0.f);

	void setCutoff(float hz, float fs) {
		float c = std::tan(PI_F * hz / fs);
		b = c / (1.f + c);
		a = (1.f - c) / (1.f + c);
	}
	void reset() { x1 = y1 = T(0.f); }
	T process(T x) {
		T y = b * (x + x1) + a * y1;
		x1 = x;
		y1 = y;
		return y;
	}
};

// Weicher Begrenzer, am Knie ohne Knick (Steigung 1)
template <typename T>
inline T softLimit(T x) {
	const float knee = Const::LIMIT_KNEE, range = Const::LIMIT_RANGE;   // lokale Kopien (C++11)
	T ax = vselect(x < T(0.f), T(0.f) - x, x);
	T over = ax - T(knee);
	over = vselect(over > T(0.f), over, T(0.f));
	T lim = T(knee) + over * range / (over + T(range));
	T y = vselect(ax > T(knee), lim, ax);
	return vselect(x < T(0.f), T(0.f) - y, y);
}

// ---------------------------------------------------------------------------
// Überabtastung: Auswahl im Kontextmenü (Zahlenwerte gehen ins JSON, daher
// nicht umsortieren)
// ---------------------------------------------------------------------------
enum OversamplingMode { OS_AUTO = 0, OS_NONE = 1, OS_2X = 2, OS_4X = 3, OS_8X = 4 };

// Anzahl der Verdopplungen (0..3) für eine Host-Rate
inline int oversamplingStages(OversamplingMode mode, float hostRate) {
	switch (mode) {
		case OS_NONE: return 0;
		case OS_2X: return 1;
		case OS_4X: return 2;
		case OS_8X: return 3;
		default: break;
	}
	if (hostRate < 88000.f) return 2;    // 44,1 / 48 kHz: 4-fach
	if (hostRate < 176000.f) return 1;   // 88,2 / 96 kHz: 2-fach
	return 0;
}

// ---------------------------------------------------------------------------
// Ein Kanal (T = float) bzw. vier Kanäle (T = float_4)
// ---------------------------------------------------------------------------
template <typename T>
struct InputT {
	T sig = T(0.f);          // IN [V]
	T timbre = T(0.f);       // Regler TIMBRE 0..1
	T timbreCv = T(0.f);     // [V]
	T timbreAtt = T(0.f);    // Attenuverter -1..+1
	T symmetry = T(0.f);     // Regler SYMMETRY -1..+1
	T symmetryCv = T(0.f);   // [V]
	T symmetryAtt = T(0.f);  // Attenuverter -1..+1
};

template <typename T>
struct VoiceT {
	static const int MAX_STAGES = 3;
	static const int MAX_FACTOR = 1 << MAX_STAGES;

	// Einstellungen des Kontextmenüs, dürfen jederzeit geändert werden
	bool lowpassOn = true;
	bool symmetryExtended = false;
	bool couplingOn = true;      // Hochpass am Ausgang; aus = gleichspannungsgekoppelt

	asdrubale::Upsampler2T<T> up[MAX_STAGES];
	asdrubale::Decimator2T<T> dn[MAX_STAGES];
	FolderT<T> folder;
	Lowpass1T<T> lowpass;
	asdrubale::DcBlock1T<T> coupling;
	int stages = 0;

	VoiceT() { configure(44100.f, OS_AUTO); }

	// Bei Wechsel von Abtastrate oder Überabtastung aufrufen (setzt zurück)
	void configure(float hostRate, OversamplingMode mode) {
		stages = oversamplingStages(mode, hostRate);
		lowpass.setCutoff(Const::LOWPASS_HZ, hostRate * (float) (1 << stages));
		coupling.setCutoff(Const::COUPLING_HZ, hostRate);
		reset();
	}

	void reset() {
		for (int i = 0; i < MAX_STAGES; i++) {
			up[i].reset();
			dn[i].reset();
		}
		folder.reset();
		lowpass.reset();
		coupling.reset();
	}

	int factor() const { return 1 << stages; }

	static T clampT(const T& v, float lo, float hi) {
		T y = vselect(v < T(lo), T(lo), v);
		return vselect(y > T(hi), T(hi), y);
	}

	// Spannung am Eingang des Falters
	T drive(const InputT<T>& in) const {
		const float dMin = Const::DRIVE_MIN, dMax = Const::DRIVE_MAX, inRef = Const::IN_REF;
		T tim = clampT(in.timbre + in.timbreCv * in.timbreAtt / Const::TIMBRE_CV_FULL, 0.f, 1.f);
		T sym = clampT(in.symmetry + in.symmetryCv * in.symmetryAtt / Const::SYM_CV_FULL, -1.f, 1.f);
		float symVolt = symmetryExtended ? Const::SYM_EXTENDED : Const::SYM_NORMAL;
		return in.sig * (T(dMin) + tim * (dMax - dMin)) / inRef + sym * symVolt;
	}

	T process(const InputT<T>& in) {
		T buf[MAX_FACTOR];
		buf[0] = drive(in);

		// Hochtasten, je Stufe eine Verdopplung
		for (int s = 0; s < stages; s++) {
			T tmp[MAX_FACTOR];
			int n = 1 << s;
			for (int i = 0; i < n; i++) up[s].process(buf[i], tmp[2 * i], tmp[2 * i + 1]);
			for (int i = 0; i < 2 * n; i++) buf[i] = tmp[i];
		}

		int n = 1 << stages;
		for (int i = 0; i < n; i++) {
			T y = folder.process(buf[i]);
			// Der Tiefpass läuft immer mit, damit das Umschalten nicht knallt
			T lp = lowpass.process(y);
			buf[i] = softLimit<T>(lowpassOn ? lp : y);
		}

		for (int s = stages - 1; s >= 0; s--) {
			int m = 1 << s;
			for (int i = 0; i < m; i++) buf[i] = dn[s].process(buf[2 * i], buf[2 * i + 1]);
		}
		// Läuft wie der Tiefpass immer mit, damit er beim Einschalten eingeschwungen ist
		T ac = coupling.process(buf[0]);
		return Const::OUT_GAIN * (couplingOn ? ac : buf[0]);
	}
};

// Skalare Namen (ein Kanal) für die Tests
typedef FolderT<float> Folder;
typedef InputT<float> Input;
typedef VoiceT<float> Voice;

} // namespace panneggio
