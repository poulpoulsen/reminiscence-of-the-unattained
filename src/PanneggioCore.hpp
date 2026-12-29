// PanneggioCore.hpp – Engine für Panneggio (Wavefolder):
// Falter und zweiter Former mit TIMBRE, SYMMETRY und ORDER.
//
// Rack-frei (C++11), Tests: tests/test_panneggio_core.cpp und
// tests/test_panneggio_simd.cpp. Alle Bausteine sind Templates über den
// Rechentyp T (float oder rack::simd::float_4), wie in FreqShiftCore.hpp.
// Von dort kommen auch Halbband-FIR, Hochpass und vselect().
//
// Signalweg eines Kanals, wenn nur IN gesteckt ist:
//
//   IN ─► x TIMBRE ─► + SYMMETRY ─► hoch ─► Falter ─► Ausgangsstufe
//                                                          │
//              OUT ◄─ x Ausgangsfaktor ◄─ Hochpass ◄─ herunter
//
// Mit TRI kommt der zweite Former dazu (TriShaperT), ORDER blendet über:
//
//   IN (oder, ohne IN, ein aus TRI geformter Sinus) ─► Falter ─► herunter ─┐
//                                                                          ├─► ORDER ─► OUT
//   TRI ─► hoch ─► zweiter Former (mit TIMBRE und SYMMETRY) ─► herunter ───┘
//
// Zwei Ausgangsstufen stehen zur Wahl (Kontextmenü "Output stage"):
//   STAGE_CIRCUIT  Tiefpass und Begrenzer teilen sich eine Rückkopplung, dazu
//                  der Höhenausgleich direkt vom Eingang (siehe CircuitStageT)
//   STAGE_CLEAN    Tiefpass, danach ein Begrenzer, der nur bei Übersteuerung greift
//
// Mit dem Expander Pieghe lassen sich Position und Stärke der fünf Faltungen
// einzeln regeln (siehe foldPoints()). Ohne ihn rechnet der Falter unverändert
// mit der Originalkurve.
//
// Zwischen "hoch" und "herunter" läuft alles in der hohen Rate (1- bis 8-fach).
// TIMBRE und SYMMETRY wirken davor auf der Basisrate: Sie multiplizieren und
// addieren nur, neue Frequenzen entstehen dabei höchstens als Summe aus Signal
// und CV (wie bei jedem VCA). Das spart zwei weitere Hochtast-Filter.
// Mit TRI entstehen Sinus und zweiter Former erst in der hohen Rate, dann werden
// TIMBRE und SYMMETRY ebenfalls hochgetastet. ORDER mischt nach dem Heruntertasten.

#pragma once
#include <cmath>
#include <cstring>
#include <utility>
#include <vector>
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

	// --- Ausgangsstufe nach der Schaltung (STAGE_CIRCUIT) ---
	// ±5 V am Eingang entsprechen ±1,25 V in der Schaltung (dort stehen 2,5 V
	// Spitze-Spitze am Plan). OUT_GAIN_CIRCUIT hebt wieder um denselben Faktor an.
	static constexpr float CIRCUIT_SCALE = 0.25f;
	static constexpr float OUT_GAIN_CIRCUIT = 4.f;
	// TIMBRE zugedreht: 1,25 V * 3,3k / (68k + 3,3k) * (1 + 33k / 15k)
	static constexpr float DRIVE_MIN_CIRCUIT = 0.185f;

	// --- Zweiter Former ---
	static constexpr float TRI_REF = 5.f;         // ±5 V an TRI ...
	static constexpr float TRI_PEAK = 2.5f;       // ... sind ±2,5 V Dreieck in der Schaltung
	static constexpr float SINE_PEAK = 1.25f;     // Sinus in der Schaltung
	static constexpr float OUT_GAIN_SHAPER = 4.f; // ±1,25 V -> ±5 V, bei beiden Ausgangsstufen
	static constexpr float TURN_HYST = 0.05f;     // V an TRI: so weit muss das Dreieck zurücklaufen
	static constexpr float SUPPLY = 13.f;         // V, größte Ausgangsspannung der Verstärker
	static constexpr float TRI_HIGHPASS_HZ = 1.f; // entfernt einen Versatz an TRI
	static constexpr float ORDER_CV_FULL = 10.f;  // 10 V = voller Reglerweg
};

// Ausgangsstufe (Zahlenwerte gehen ins JSON, daher nicht umsortieren)
enum OutputStage { STAGE_CIRCUIT = 0, STAGE_CLEAN = 1 };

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
template <typename T> struct FoldPointsT;          // siehe unten
static const float FOLD_END = 9.5f;               // V, Stützpunkt hinter der letzten Faltung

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

	// Mit verschobenen Umkehrpunkten. Die Punkte dürfen sich von Sample zu
	// Sample ändern; gemittelt wird über die jeweils aktuelle Kurve.
	T process(T x, const FoldPointsT<T>& p) {
		static const float END_HEIGHT = foldStatic(FOLD_END);
		T x0 = x1;
		x1 = x;
		T dx = x - x0;
		T dist = vselect(dx < T(0.f), T(0.f) - dx, dx);
		dist = vselect(dist > T(1e-12f), dist, T(1e-12f));
		T inv = 0.5f / dist;

		T slope = p.height[0] / p.pos[0];
		T y = slope * 0.5f * (x0 + x);
		for (int k = 0; k < FOLD_STAGES; k++) {
			T t = p.pos[k];
			T nextPos = (k + 1 < FOLD_STAGES) ? p.pos[k + 1] : T(FOLD_END);
			T nextHeight = (k + 1 < FOLD_STAGES) ? p.height[k + 1] : T(END_HEIGHT);
			T nextSlope = (nextHeight - p.height[k]) / (nextPos - t);
			T up = hingeMean(x0 - t, x - t, inv);
			T dn = hingeMean(T(0.f) - x0 - t, T(0.f) - x - t, inv);
			y += (nextSlope - slope) * (up - dn);
			slope = nextSlope;
		}
		return y;
	}
};

// ---------------------------------------------------------------------------
// Einzeln geregelte Faltungen (Expander)
//
// Die Faltkurve ist ein Streckenzug durch fünf Umkehrpunkte. Position verschiebt
// einen Punkt waagerecht (die Schwelle), Stärke regelt seine Höhe:
//   100 %  Höhe des Originals
//     0 %  der Punkt liegt auf der geraden Linie zwischen seinen beiden
//          tatsächlichen Nachbarn, die Faltung ist weg
// Weil die Nachbarn selbst geregelt sein können, hängen die fünf Höhen
// zusammen (tridiagonales Gleichungssystem). Jede Höhe ist ein gewichteter
// Mittelwert aus Originalhöhe und Nachbarn, die Kurve wird also bis FOLD_END
// nie höher als im Original. Würde man stattdessen die Verstärkung einer Stufe
// ändern, liefe die Kurve dahinter bis auf 60 V davon.
//
// Hinter Punkt 5 liegt ein fester Stützpunkt bei FOLD_END auf der
// Originalkurve. Er ist der rechte Nachbar von Punkt 5; dahinter läuft die
// Kurve mit gleicher Steigung weiter.
// ---------------------------------------------------------------------------
static const float FOLD_POSITION_RANGE = 0.4f;    // V, Weg bei Position +-1. Kleinster Abstand zweier
                                                  // Punkte damit 0,286 V, sie überholen sich nie
static const float FOLD_POSITION_CV_FULL = 5.f;   // 5 V = von der Mitte bis zum Anschlag
static const float FOLD_AMOUNT_CV_FULL = 10.f;    // 10 V = voller Reglerweg

// Schwellen und Höhen der fünf Umkehrpunkte
template <typename T>
struct FoldPointsT {
	T pos[FOLD_STAGES], height[FOLD_STAGES];
};

// Reglerwerte samt CV: position -1..+1 (0 = Original), amount 0..1 (1 = Original)
template <typename T>
struct FoldInputT {
	T position[FOLD_STAGES], amount[FOLD_STAGES];
	FoldInputT() {
		for (int k = 0; k < FOLD_STAGES; k++) { position[k] = T(0.f); amount[k] = T(1.f); }
	}

	// Regler, CV und Attenuverter zusammengefasst, an den Anschlägen begrenzt
	static T limit(const T& v, float lo, float hi) {
		T y = vselect(v < T(lo), T(lo), v);
		return vselect(y > T(hi), T(hi), y);
	}
	void setPosition(int k, const T& knob, const T& cv, const T& att) {
		position[k] = limit(knob + cv * att / FOLD_POSITION_CV_FULL, -1.f, 1.f);
	}
	void setAmount(int k, const T& knob, const T& cv, const T& att) {
		amount[k] = limit(knob + cv * att / FOLD_AMOUNT_CV_FULL, 0.f, 1.f);
	}
};

template <typename T>
inline FoldPointsT<T> foldPoints(const FoldInputT<T>& in) {
	static const float END_HEIGHT = foldStatic(FOLD_END);
	static const float HEIGHT[FOLD_STAGES] = {
		foldStatic(FOLD_THRESHOLD[0]), foldStatic(FOLD_THRESHOLD[1]), foldStatic(FOLD_THRESHOLD[2]),
		foldStatic(FOLD_THRESHOLD[3]), foldStatic(FOLD_THRESHOLD[4])
	};
	FoldPointsT<T> p;
	for (int k = 0; k < FOLD_STAGES; k++)
		p.pos[k] = T(FOLD_THRESHOLD[k]) + FOLD_POSITION_RANGE * in.position[k];
	// Vorwärts: Höhe[k] = c[k] + q[k] * Höhe[k + 1]
	T c = T(0.f), q = T(0.f), left = T(0.f);
	T qs[FOLD_STAGES];
	for (int k = 0; k < FOLD_STAGES; k++) {
		T right = (k + 1 < FOLD_STAGES) ? p.pos[k + 1] : T(FOLD_END);
		T a = (p.pos[k] - left) / (right - left);       // Lage zwischen den Nachbarn
		T r = 1.f - in.amount[k];
		T rl = r * (1.f - a);
		T inv = 1.f / (1.f - rl * q);
		c = (in.amount[k] * HEIGHT[k] + rl * c) * inv;
		q = r * a * inv;
		p.height[k] = c;
		qs[k] = q;
		left = p.pos[k];
	}
	// Rückwärts einsetzen
	T next = T(END_HEIGHT);
	for (int k = FOLD_STAGES - 1; k >= 0; k--) {
		p.height[k] += qs[k] * next;
		next = p.height[k];
	}
	return p;
}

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
// Ausgangsstufe nach der Schaltung
//
// Der Verstärker wandelt den Strom der Faltstufen in eine Spannung. In seiner
// Rückkopplung liegen parallel: 1,2M, 100p und eine Diodenbrücke mit
// Zenerdiode. Tiefpass und Begrenzer sind also EIN Bauteil-Netz:
//
//   tau * dV/dt = u - V - g(V)         tau = 1,2M * 100p, u = Falterausgang
//
// g(V) ist der Brückenstrom mal 1,2M. Greift die Brücke, sinkt der wirksame
// Widerstand: Die Spitzen werden abgeflacht, und der Tiefpass gibt zugleich
// mehr Höhen frei. Der Strom läuft durch zwei Dioden und die Zenerdiode:
//
//   |V| = VZ + Vd(I) + Vd(I + IBIAS)   Vd(I) = NVT * ln(1 + I / IS)
//
// VZ: Zwei Widerstände (je 1M an ±15 V) schicken ständig rund 14 uA durch die
// Zenerdiode, ein Kondensator hält ihre Spannung fest. So weit unter dem
// Nennstrom (20 mA) liegt sie nicht bei 2,5 V, sondern deutlich tiefer. Das
// Datenblatt erlaubt etwa 0,75..1 V, die 2,2 V Spitze-Spitze am Plan sprechen
// für etwa 0,45 V. 0,65 V ist der Mittelweg (SCHÄTZUNG).
//
// Höhenausgleich: 100p führen das Eingangssignal am TIMBRE vorbei in dieselbe
// Summe, das ergibt u += tau * ds/dt. Bei zugedrehtem TIMBRE hebt das den
// Tiefpass fast genau auf, hohe Töne bleiben also laut.
// ---------------------------------------------------------------------------
struct Bridge {
	static constexpr double R = 1.2e6;       // Rückkopplung [Ohm]
	static constexpr double IS = 2.5e-9;     // Kleinsignal-Siliziumdiode
	static constexpr double NVT = 0.0453;    // V
	static constexpr double VZ = 0.65;       // V, siehe oben
	static constexpr double IBIAS = 1.4e-6;  // A, Differenz der beiden 1M-Zweige

	// g(V) = R * I(V) für V >= 0, dazu die Ableitung
	static double current(double v, double& slope) {
		const double nvt = NVT, is = IS, b = IBIAS / is;
		double e = std::exp((v - VZ) / nvt);
		slope = 0.0;
		if (e <= 1.0 + b) return 0.0;        // Brücke sperrt
		double root = std::sqrt(b * b + 4.0 * e);
		slope = R * is * e / (nvt * root);
		return R * is * (0.5 * (root - b) - 1.0);
	}
};

// Tabelle für die Umkehrung von  (1 + k) * V + k * g(V) = x  bzw.
// V + g(V) = x. Wird nur bei Wechsel der Abtastrate gerechnet.
struct BridgeTable {
	static const int SIZE = 4096;
	float v[SIZE + 1];
	float scale = 1.f;

	// Lösung von a * V + k * g(V) = x für x = 0 .. xMax
	void build(double a, double k, double xMax) {
		scale = (float) (SIZE / xMax);
		double y = 0.0;
		for (int i = 0; i <= SIZE; i++) {
			double x = xMax * i / SIZE;
			for (int n = 0; n < 30; n++) {
				double slope;
				double g = Bridge::current(y, slope);
				double step = (x - a * y - k * g) / (a + k * slope);
				y += step;
				if (std::fabs(step) < 1e-10) break;
			}
			v[i] = (float) y;
		}
	}

	float lookup(float x) const {
		float p = std::fabs(x) * scale;
		if (!(p < (float) SIZE)) p = (float) SIZE - 0.001f;
		int i = (int) p;
		float y = v[i] + (p - (float) i) * (v[i + 1] - v[i]);
		return x < 0.f ? -y : y;
	}
	// Alle Kanäle von T einzeln nachschlagen
	template <typename T>
	T lookupAll(const T& x) const {
		const int n = sizeof(T) / sizeof(float);
		float a[sizeof(T) / sizeof(float)];
		std::memcpy(a, &x, sizeof(T));
		for (int i = 0; i < n; i++) a[i] = lookup(a[i]);
		T y;
		std::memcpy(&y, a, sizeof(T));
		return y;
	}
};

template <typename T>
struct CircuitStageT {
	BridgeTable dynamicTable, staticTable;
	float k = 0.f;
	T v1 = T(0.f), q1 = T(0.f), s1 = T(0.f);

	// k = tan(pi * f / fs) wie in Lowpass1T, damit die Grenzfrequenz stimmt
	void setRate(float fs) {
		k = std::tan(PI_F * Const::LOWPASS_HZ / fs);
		dynamicTable.build(1.0 + k, k, 5.0 + 22.0 * k);
		staticTable.build(1.0, 1.0, 20.0);
	}
	void reset() { v1 = q1 = s1 = T(0.f); }

	// u = Falterausgang, s = Eingangssignal, beides in Volt der Schaltung.
	// Trapezregel; q = k * (u - V - g(V)) ergibt sich ohne erneutes g(V).
	T process(T u, T s, bool lowpassOn) {
		T c0 = v1 + q1 + s - s1;
		s1 = s;
		T v = dynamicTable.lookupAll(c0 + k * u);
		q1 = v - c0;
		v1 = v;
		// Ohne Kondensator bleibt nur die Kennlinie der Brücke
		return lowpassOn ? v : staticTable.lookupAll(u);
	}
};

// ---------------------------------------------------------------------------
// Zweiter Former: macht aus Dreieck und Laufrichtung eine Säge mit Absatz in
// der Mitte und überblendet sie mit dem Sinus.
//
//   X = Dreieck hinter zwei antiparallelen Dioden (tote Zone um 0 V)
//   S = +X, solange das Dreieck steigt, -X, solange es fällt, mal SAW_GAIN
//       -> Säge mit doppelter Frequenz, Sprung an jeder Dreieckspitze
//   W = S, aber eine Halbwelle des Dreiecks mal Faktor a (SYMMETRY)
//         a = +1: Säge bleibt, nur gerade Obertöne
//         a = -1: rechteckartig mit Kerbe, nur ungerade Obertöne
//   Ausgang = Überblendung Sinus -> W über ein Vactrol (TIMBRE)
// ---------------------------------------------------------------------------
struct ShaperTables {
	static const int SIZE = 1024;
	static constexpr float KNEE_MAX = 8.f;        // V, Ende der Tabelle für X
	// Verstärkung hinter den Dioden: steigend 1 + 47k/100k = 1,47, fallend
	// 47k/33k = 1,42. Hier der Mittelwert, damit die Mitte von SYMMETRY
	// wirklich symmetrisch ist.
	static constexpr float SAW_GAIN = 1.447f;

	float knee[SIZE + 1];     // X über |Dreieck|
	float conduct[SIZE + 1];  // u = 22k / Vactrolwiderstand, über TIMBRE
	float level[SIZE + 1];    // Pegelausgleich, über TIMBRE

	static const ShaperTables& get() {
		static const ShaperTables t;
		return t;
	}

	// Spannung hinter den Dioden: Diodenstrom = Strom durch die Last
	static double diodeNode(double t) {
		// Last 10k, dazu je nach Laufrichtung 47k oder 33k; Mittelwert
		const double load = 1.0 / (1.0 / 10e3 + 0.5 / 47e3 + 0.5 / 33e3);
		double lo = 0.0, hi = t;
		for (int i = 0; i < 60; i++) {
			double x = 0.5 * (lo + hi);
			double diode = 2.0 * 2.5e-9 * std::sinh((t - x) / 0.0453);
			if (x / load > diode) hi = x; else lo = x;
		}
		return 0.5 * (lo + hi);
	}

	ShaperTables() {
		for (int i = 0; i <= SIZE; i++) knee[i] = (float) diodeNode((double) KNEE_MAX * i / SIZE);
		const double sawPeak = SAW_GAIN * diodeNode(Const::TRI_PEAK);
		for (int i = 0; i <= SIZE; i++) {
			// LED-Strom bis 8,33 mA (15 V / 1,8k), linear über TIMBRE. Im
			// Vorbild beginnt er erst bei 17 % des Reglerwegs; hier wie beim
			// Falter ohne tote Zone. Widerstand: Datenblatt-Näherung wie in
			// AnnaMariaLpg.hpp. Der Vactrol-Typ steht nicht am Plan (ANNAHME).
			double cur = 15.0 / 1.8e3 * i / SIZE;
			double u = (i == 0) ? 0.0 : 22e3 / (3.464 / std::pow(cur, 1.4) + 1136.2);
			conduct[i] = (float) u;
			// Gleichstromfall: Ausgang = c * W + e * Sinus. Der Ausgleich hält
			// die Spitze bei 1,25 V (am Plan stehen 2,5 V Spitze-Spitze).
			double q = u / (1.0 + u);
			double c = MIX * (u / (u + 1.0 + q)) * q;
			double e = MIX * (q / (u + 1.0 + q) * q + 1.0 / (1.0 + u)) - (MIX - 1.0);
			level[i] = (float) (Const::SINE_PEAK / (c * sawPeak + std::fabs(e) * Const::SINE_PEAK));
		}
	}
	static constexpr double MIX = 1.0 + 12.0 / 22.0;   // Ausgangsverstärker, 12k und 22k

	// Alle Kanäle nachschlagen, pos = 0..SIZE
	template <typename T>
	static T lookup(const float* table, const T& pos) {
		T y = T(0.f);
		for (int l = 0; l < asdrubale::Lanes<T>::N; l++) {
			float p = asdrubale::Lanes<T>::get(pos, l);
			if (!(p > 0.f)) p = 0.f;
			if (p > (float) SIZE - 0.001f) p = (float) SIZE - 0.001f;
			int i = (int) p;
			asdrubale::Lanes<T>::set(y, l, table[i] + (p - (float) i) * (table[i + 1] - table[i]));
		}
		return y;
	}
};

// ---------------------------------------------------------------------------
// minBLEP: bandbegrenzter Sprung mit kleinster Verzögerung. Eigene Fassung,
// weil die aus dem Rack-SDK gegen Rack gelinkt werden müsste (Tests laufen ohne).
// ---------------------------------------------------------------------------
struct MinBlepTable {
	static const int ZERO = 16;               // Nulldurchgänge je Seite
	static const int OVER = 32;               // Stützstellen je Sample
	static const int LENGTH = 2 * ZERO;       // Samples
	float residual[LENGTH * OVER + 2];        // Sprungantwort minus 1

	static const MinBlepTable& get() {
		static const MinBlepTable t;
		return t;
	}

	static const int FFT_SIZE = 8192;
	static void fft(double* re, double* im, bool inverse) {
		const int n = FFT_SIZE;
		for (int i = 1, j = 0; i < n; i++) {
			int bit = n >> 1;
			for (; j & bit; bit >>= 1) j ^= bit;
			j ^= bit;
			if (i < j) { std::swap(re[i], re[j]); std::swap(im[i], im[j]); }
		}
		for (int len = 2; len <= n; len <<= 1) {
			double ang = (inverse ? 2.0 : -2.0) * asdrubale::PI_D / len;
			for (int k = 0; k < len / 2; k++) {
				double wr = std::cos(ang * k), wi = std::sin(ang * k);
				for (int i = k; i < n; i += len) {
					int j = i + len / 2;
					double xr = re[j] * wr - im[j] * wi, xi = re[j] * wi + im[j] * wr;
					re[j] = re[i] - xr; im[j] = im[i] - xi;
					re[i] += xr; im[i] += xi;
				}
			}
		}
		if (inverse) for (int i = 0; i < n; i++) { re[i] /= n; im[i] /= n; }
	}

	MinBlepTable() {
		const int n = LENGTH * OVER;
		std::vector<double> re(FFT_SIZE, 0.0), im(FFT_SIZE, 0.0);
		// sinc mit Blackman-Harris-Fenster
		for (int i = 0; i < n; i++) {
			double x = (double) (i - n / 2) / OVER * asdrubale::PI_D;
			double w = 2.0 * asdrubale::PI_D * i / n;
			double win = 0.35875 - 0.48829 * std::cos(w) + 0.14128 * std::cos(2.0 * w) - 0.01168 * std::cos(3.0 * w);
			re[i] = win * (i == n / 2 ? 1.0 : std::sin(x) / x);
		}
		// Minimalphasig über das reelle Cepstrum
		fft(re.data(), im.data(), false);
		for (int i = 0; i < FFT_SIZE; i++) {
			re[i] = std::log(std::fmax(std::sqrt(re[i] * re[i] + im[i] * im[i]), 1e-7));
			im[i] = 0.0;
		}
		fft(re.data(), im.data(), true);
		for (int i = 0; i < FFT_SIZE; i++) {
			im[i] = 0.0;
			if (i > 0 && i < FFT_SIZE / 2) re[i] *= 2.0;
			else if (i > FFT_SIZE / 2) re[i] = 0.0;
		}
		fft(re.data(), im.data(), false);
		for (int i = 0; i < FFT_SIZE; i++) {
			double m = std::exp(re[i]), ph = im[i];
			re[i] = m * std::cos(ph);
			im[i] = m * std::sin(ph);
		}
		fft(re.data(), im.data(), true);
		// Aufsummieren zum Sprung, Endwert 1
		double sum = 0.0, total = 0.0;
		for (int i = 0; i < n; i++) total += re[i];
		residual[0] = -1.f;
		for (int i = 0; i < n; i++) {
			sum += re[i];
			residual[i + 1] = (float) (sum / total - 1.0);
		}
		residual[n + 1] = 0.f;
	}
};

template <typename T>
struct MinBlepT {
	static const int LENGTH = MinBlepTable::LENGTH;
	T buf[LENGTH];
	int pos = 0;

	MinBlepT() { reset(); }
	void reset() {
		for (int i = 0; i < LENGTH; i++) buf[i] = T(0.f);
		pos = 0;
	}
	// Sprung der Höhe delta in Kanal lane, "ago" Samples (0..1) vor jetzt
	void insert(const MinBlepTable& table, int lane, float ago, float delta) {
		float p = ago * (float) MinBlepTable::OVER;
		int i0 = (int) p;
		float frac = p - (float) i0;
		for (int j = 0; j < LENGTH; j++) {
			int i = i0 + j * MinBlepTable::OVER;
			float a = table.residual[i];
			float b = (i + 1 <= LENGTH * MinBlepTable::OVER) ? table.residual[i + 1] : 0.f;
			T& cell = buf[(pos + j) % LENGTH];
			asdrubale::Lanes<T>::set(cell, lane, asdrubale::Lanes<T>::get(cell, lane) + delta * (a + frac * (b - a)));
		}
	}
	T next() {
		T y = buf[pos];
		buf[pos] = T(0.f);
		pos = (pos + 1) % LENGTH;
		return y;
	}
};

// Dreieck (±5 V) zu Sinus (±1). Lautere Dreiecke bleiben an der Spitze stehen,
// dort ist die Steigung 0, es gibt also keinen Knick.
template <typename T>
inline T triToSine(T tri) {
	const float ref = Const::TRI_REF;
	T u = tri / ref;
	u = vselect(u > T(1.f), T(1.f), u);
	u = vselect(u < T(-1.f), T(-1.f), u);
	T q = u * u;
	// sin(pi/2 * u), Taylor bis u^11, Fehler unter 1e-7
	return u * (1.5707963f + q * (-0.64596410f + q * (0.079692626f + q * (-0.0046817541f + q * (0.00016044118f + q * -3.5988432e-6f)))));
}

template <typename T>
struct TriShaperT {
	typedef asdrubale::Lanes<T> L;
	const ShaperTables* tables;
	const MinBlepTable* blepTable;
	MinBlepT<T> blep;
	float kFilter = 0.f;

	T x1, x2, x3;      // TRI, hohe Rate
	T next1, cur, prev, prev2;   // um ein halbes Sample versetztes TRI
	T dir;             // Laufrichtung: +1 steigt, -1 fällt
	T top;             // letzter Extremwert, in Laufrichtung gezählt
	T mid, midRate;    // Knoten am Kondensator (2n) und seine Änderung

	TriShaperT() : tables(&ShaperTables::get()), blepTable(&MinBlepTable::get()) { reset(); }

	void setRate(float fs) { kFilter = 0.5f / (fs * 22e3f * 2e-9f); }

	void reset() {
		x1 = x2 = x3 = next1 = cur = prev = prev2 = top = mid = midRate = T(0.f);
		dir = T(1.f);
		blep.reset();
	}

	// Faktor der beiden Dreieckhälften. In der Mitte -1/+1 (ungerade Obertöne),
	// an beiden Anschlägen Säge (gerade Obertöne), links und rechts gespiegelt.
	// Die leichte Krümmung kommt aus der Regelschleife des Vactrols. Dort reicht
	// a von +1,02 bis -1,17, hier auf genau +1 .. -1 gesetzt.
	static T symmetryFactor(const T& tri, const T& sym) {
		T q = vselect(sym < T(0.f), T(0.f) - sym, sym);
		T a = 2.f * q * (0.732f + 0.268f * q) - 1.f;
		T pos = vselect(sym > T(0.f), T(-1.f), a);
		T neg = vselect(sym > T(0.f), T(0.f) - a, T(1.f));
		return vselect(tri > T(0.f), pos, neg);
	}

	// Säge mit Absatz bei Dreieckwert tri [V an TRI] und Laufrichtung d
	T wave(const T& tri, const T& d, const T& sym) const {
		const float toCircuit = Const::TRI_PEAK / Const::TRI_REF;
		const float gain = ShaperTables::SAW_GAIN;
		const float perVolt = (float) ShaperTables::SIZE / ShaperTables::KNEE_MAX * toCircuit;
		T mag = vselect(tri < T(0.f), T(0.f) - tri, tri);
		T x = ShaperTables::lookup(tables->knee, mag * perVolt);
		x = vselect(tri < T(0.f), T(0.f) - x, x);
		return gain * d * x * symmetryFactor(tri, sym);
	}

	// Polynom vierten Grades durch fünf Nachbarwerte, 0 = mittlerer Wert
	struct Poly {
		float c0, c1, c2, c3, c4;
		Poly(float a, float b, float c, float d, float e) {
			c0 = c;
			c1 = (a - 8.f * b + 8.f * d - e) / 12.f;
			c2 = (16.f * (b + d) - a - e - 30.f * c) / 24.f;
			c3 = (e - 2.f * d + 2.f * b - a) / 12.f;
			c4 = (a + e - 4.f * (b + d) + 6.f * c) / 24.f;
		}
		float at(float t) const { return c0 + t * (c1 + t * (c2 + t * (c3 + t * c4))); }
		float slope(float t) const { return c1 + t * (2.f * c2 + t * (3.f * c3 + t * 4.f * c4)); }
	};

	// Umkehrpunkt in Kanal l prüfen. Das Dreieck hat gekippt, sobald es um
	// TURN_HYST vom Extremwert zurückgelaufen ist. Extremwert und Durchgang
	// liegen zwischen den Samples, beide kommen aus dem Polynom. Säße der
	// Sprung auf dem Abtastraster, würde er zittern und rauschen.
	void turn(int l, float next2, const T& sym, T& w) {
		const float d = L::get(dir, l);
		const float uc = d * L::get(cur, l);
		const Poly poly(d * L::get(prev2, l), d * L::get(prev, l), uc, d * L::get(next1, l), d * next2);
		float peak = L::get(top, l);         // enthält uc schon
		float lo = -1.f, hi = 0.f;
		if (poly.slope(-1.f) > 0.f && poly.slope(0.f) < 0.f) {
			// Spitze zwischen prev und cur: Nullstelle der Steigung. Liegt sie erst
			// hinter cur, ist der nächste Aufruf zuständig.
			float a = -1.f, b = 0.f;
			for (int i = 0; i < 16; i++) {
				float m = 0.5f * (a + b);
				if (poly.slope(m) > 0.f) a = m; else b = m;
			}
			lo = 0.5f * (a + b);
			peak = std::fmax(peak, poly.at(lo));
			L::set(top, l, peak);
		}
		const float thr = peak - Const::TURN_HYST;
		if (uc >= thr) return;
		for (int i = 0; i < 16; i++) {
			float m = 0.5f * (lo + hi);
			if (poly.at(m) > thr) lo = m; else hi = m;
		}
		// Beide Laufrichtungen liefern dort dieselbe Höhe mit anderem Vorzeichen
		const float s = L::get(sym, l);
		const float before = L::get(wave(T(d * thr), T(d), T(s)), l);
		blep.insert(*blepTable, l, -0.5f * (lo + hi), -2.f * before);
		L::set(dir, l, -d);
		L::set(top, l, -uc);
		L::set(w, l, L::get(wave(T(d * uc), T(-d), T(s)), l));
	}

	// Laufzeit: 3,5 Samples der hohen Rate (1,5 für das Zwischenwert-Filter, 2
	// für den Blick nach vorn). Der halbe Schritt passt zur ADAA des Falters.
	T process(T in, T timbre, T sym) {
		T next2 = (9.f * (x1 + x2) - (in + x3)) * 0.0625f;
		x3 = x2; x2 = x1; x1 = in;

		T w = wave(cur, dir, sym);
		// Alles in Laufrichtung gezählt, das Dreieck läuft also immer "nach oben"
		T up = dir * prev, uc = dir * cur, un = dir * next1;
		// Spitze bei cur oder prev, oder schon weit genug zurückgelaufen
		T up2 = dir * prev2;
		T event = vselect(uc > un, vselect(uc < up, T(0.f), T(1.f)), T(0.f));
		event = vselect(up > uc, vselect(up < up2, event, T(1.f)), event);
		event = vselect(uc < top - Const::TURN_HYST, T(1.f), event);
		top = vselect(uc > top, uc, top);
		for (int l = 0; l < L::N; l++)
			if (L::get(event, l) > 0.f) turn(l, L::get(next2, l), sym, w);

		// --- Signal bei cur
		w += blep.next();
		// Mehr geben die Verstärker nicht her. Greift nur, wenn sich bei Rauschen
		// an TRI viele Sprünge überlagern.
		const float rail = Const::SUPPLY;
		w = vselect(w > T(rail), T(rail), w);
		w = vselect(w < T(-rail), T(-rail), w);
		T sine = triToSine(cur) * 1.25f;
		prev2 = prev;
		prev = cur;
		cur = next1;
		next1 = next2;

		// --- Überblendung Sinus -> Säge
		// 22k * 2n * dM/dt = (W - M) * u - M - (M - Sinus) * u / (1 + u), Trapezregel
		T u = ShaperTables::lookup(tables->conduct, timbre * (float) ShaperTables::SIZE);
		T comp = ShaperTables::lookup(tables->level, timbre * (float) ShaperTables::SIZE);
		T q = u / (1.f + u);
		T drive = w * u + sine * q;
		T load = u + 1.f + q;
		mid = (mid + kFilter * (midRate + drive)) / (1.f + kFilter * load);
		midRate = drive - load * mid;
		const float mix = (float) ShaperTables::MIX;
		T node = (mid * u + sine) / (1.f + u);
		return comp * (mix * node - (mix - 1.f) * sine);
	}
};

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
	T tri = T(0.f);          // TRI [V]
	T order = T(0.f);        // Regler ORDER 0..1 (0 = Falter, 1 = zweiter Former)
	T orderCv = T(0.f);      // [V]
	T orderAtt = T(0.f);     // Attenuverter -1..+1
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

	// Nur für STAGE_CIRCUIT: Der Koppelkondensator sitzt dort VOR dem Begrenzer
	OutputStage outputStage = STAGE_CIRCUIT;
	asdrubale::Upsampler2T<T> upDirect[MAX_STAGES];
	asdrubale::DcBlock1T<T> couplingIn;
	CircuitStageT<T> circuit;

	// Belegung der Eingänge. Nur IN: reiner Falter, ORDER ohne Wirkung. Nur TRI:
	// ein Sinus aus TRI speist den Falter. Beide: zwei unabhängige Klänge.
	bool inConnected = true;
	bool triConnected = false;

	// Hochpass vor TRI. Ohne ihn fehlt bei Dreiecken mit Versatz (z.B. LFO mit
	// 0..10 V) die untere Hälfte. Unter etwa 5 Hz verbiegt er das Dreieck.
	bool triHighpassOn = true;

	// Nur mit TRI in Betrieb
	asdrubale::DcBlock1T<T> triHighpass;
	asdrubale::Upsampler2T<T> upTri[MAX_STAGES], upTimbre[MAX_STAGES], upSymmetry[MAX_STAGES];
	asdrubale::Decimator2T<T> dnShaper[MAX_STAGES];
	TriShaperT<T> shaper;
	static const int HOLD = 3;
	T sigHold[HOLD], directHold[HOLD], triHold[HOLD];   // gleicht die Laufzeit des zweiten Formers aus
	static const int ORDER_DELAY = 64;
	T orderLine[ORDER_DELAY];
	int orderPos = 0;
	bool triWasConnected = false;

	// Nur mit Expander: Umkehrpunkte, um die Laufzeit des Hochtastens verzögert,
	// damit die Fold-CV zugleich mit dem Signal am Falter ankommt
	static const int FOLD_DELAY = 32;
	FoldPointsT<T> foldLine[FOLD_DELAY];
	FoldPointsT<T> foldLast;     // Punkte des vorigen Samples (Basisrate)
	int foldPos = 0;
	bool foldsWereOn = false;

	VoiceT() { configure(44100.f, OS_AUTO); }

	// Bei Wechsel von Abtastrate, Überabtastung oder Ausgangsstufe aufrufen (setzt zurück)
	void configure(float hostRate, OversamplingMode mode, OutputStage stage = STAGE_CIRCUIT) {
		outputStage = stage;
		stages = oversamplingStages(mode, hostRate);
		lowpass.setCutoff(Const::LOWPASS_HZ, hostRate * (float) (1 << stages));
		coupling.setCutoff(Const::COUPLING_HZ, hostRate);
		couplingIn.setCutoff(Const::COUPLING_HZ, hostRate * (float) (1 << stages));
		circuit.setRate(hostRate * (float) (1 << stages));
		triHighpass.setCutoff(Const::TRI_HIGHPASS_HZ, hostRate);
		shaper.setRate(hostRate * (float) (1 << stages));
		reset();
	}

	void reset() {
		for (int i = 0; i < MAX_STAGES; i++) {
			up[i].reset();
			upDirect[i].reset();
			dn[i].reset();
		}
		folder.reset();
		lowpass.reset();
		coupling.reset();
		couplingIn.reset();
		circuit.reset();
		foldsWereOn = false;
		resetTri();
	}

	void resetTri() {
		for (int i = 0; i < MAX_STAGES; i++) {
			upTri[i].reset();
			upTimbre[i].reset();
			upSymmetry[i].reset();
			dnShaper[i].reset();
		}
		shaper.reset();
		triHighpass.reset();
		for (int i = 0; i < HOLD; i++) sigHold[i] = directHold[i] = triHold[i] = T(0.f);
		for (int i = 0; i < ORDER_DELAY; i++) orderLine[i] = T(0.f);
		orderPos = 0;
	}

	int factor() const { return 1 << stages; }

	static T clampT(const T& v, float lo, float hi) {
		T y = vselect(v < T(lo), T(lo), v);
		return vselect(y > T(hi), T(hi), y);
	}

	// Regler und CV zusammengefasst, an den Anschlägen begrenzt
	static T timbreOf(const InputT<T>& in) {
		return clampT(in.timbre + in.timbreCv * in.timbreAtt / Const::TIMBRE_CV_FULL, 0.f, 1.f);
	}
	static T symmetryOf(const InputT<T>& in) {
		return clampT(in.symmetry + in.symmetryCv * in.symmetryAtt / Const::SYM_CV_FULL, -1.f, 1.f);
	}
	// Anteil des zweiten Formers, 0..1. Im Vorbild teilen sich zwei Vactrols einen
	// festen Strom; die Rechnung aus den Bauteilen weicht höchstens 0,02 von
	// dieser S-Kurve ab.
	static T orderOf(const InputT<T>& in) {
		T o = clampT(in.order + in.orderCv * in.orderAtt / Const::ORDER_CV_FULL, 0.f, 1.f);
		return o * o * (3.f - 2.f * o);
	}

	// Spannung am Eingang des Falters
	T folderInput(const T& sig, const T& tim, const T& sym) const {
		const float dMin = (outputStage == STAGE_CIRCUIT) ? Const::DRIVE_MIN_CIRCUIT : Const::DRIVE_MIN;
		const float dMax = Const::DRIVE_MAX, inRef = Const::IN_REF;
		float symVolt = symmetryExtended ? Const::SYM_EXTENDED : Const::SYM_NORMAL;
		return sig * (T(dMin) + tim * (dMax - dMin)) / inRef + sym * symVolt;
	}
	T drive(const InputT<T>& in) const { return folderInput(in.sig, timbreOf(in), symmetryOf(in)); }

	// Hochtasten in buf (buf[0] = Eingangswert), je Stufe eine Verdopplung
	void upsample(asdrubale::Upsampler2T<T>* filters, T* buf) {
		for (int s = 0; s < stages; s++) {
			T tmp[MAX_FACTOR];
			int n = 1 << s;
			for (int i = 0; i < n; i++) filters[s].process(buf[i], tmp[2 * i], tmp[2 * i + 1]);
			for (int i = 0; i < 2 * n; i++) buf[i] = tmp[i];
		}
	}

	void downsample(asdrubale::Decimator2T<T>* filters, T* buf) {
		for (int s = stages - 1; s >= 0; s--) {
			int m = 1 << s;
			for (int i = 0; i < m; i++) buf[i] = filters[s].process(buf[2 * i], buf[2 * i + 1]);
		}
	}

	// HOLD Samples Verzögerung (hohe Rate)
	static T hold(T* line, const T& x) {
		T y = line[HOLD - 1];
		for (int i = HOLD - 1; i > 0; i--) line[i] = line[i - 1];
		line[0] = x;
		return y;
	}

	// Umkehrpunkte für dieses Sample aus der Verzögerungsleitung
	FoldPointsT<T> delayedFolds(const FoldInputT<T>& folds) {
		// Laufzeit des Hochtastens in Samples der Basisrate, mit TRI die 3,5
		// Samples des zweiten Formers dazu
		static const int LATENCY[2][MAX_STAGES + 1] = {{0, 12, 17, 20}, {3, 13, 18, 20}};
		FoldPointsT<T> now = foldPoints(folds);
		if (!foldsWereOn) {
			for (int i = 0; i < FOLD_DELAY; i++) foldLine[i] = now;
			foldLast = now;
			foldsWereOn = true;
		}
		foldLine[foldPos] = now;
		FoldPointsT<T> p = foldLine[(foldPos + FOLD_DELAY - LATENCY[triConnected ? 1 : 0][stages]) % FOLD_DELAY];
		foldPos = (foldPos + 1) % FOLD_DELAY;
		return p;
	}

	// Falter über alle Samples der hohen Rate; folds == nullptr: Originalkurve
	void fold(T* buf, int n, const FoldInputT<T>* folds) {
		if (!folds) {
			foldsWereOn = false;
			for (int i = 0; i < n; i++) buf[i] = folder.process(buf[i]);
			return;
		}
		FoldPointsT<T> target = delayedFolds(*folds);
		for (int i = 0; i < n; i++) {
			// Gerade von den alten zu den neuen Punkten, sonst gäbe es Stufen
			const float w = (float) (i + 1) / (float) n;
			FoldPointsT<T> p;
			for (int k = 0; k < FOLD_STAGES; k++) {
				p.pos[k] = foldLast.pos[k] + w * (target.pos[k] - foldLast.pos[k]);
				p.height[k] = foldLast.height[k] + w * (target.height[k] - foldLast.height[k]);
			}
			buf[i] = folder.process(buf[i], p);
		}
		foldLast = target;
	}

	// folds: Werte des Expanders oder nullptr (keiner angedockt)
	T process(const InputT<T>& in, const FoldInputT<T>* folds = nullptr) {
		const bool useCircuit = (outputStage == STAGE_CIRCUIT);
		const int n = 1 << stages;
		T buf[MAX_FACTOR], direct[MAX_FACTOR], second[MAX_FACTOR];

		// TRI neu gesteckt: nicht mit altem Filterinhalt beginnen
		if (triConnected && !triWasConnected) resetTri();
		triWasConnected = triConnected;

		if (inConnected || !triConnected) {
			buf[0] = drive(in);
			upsample(up, buf);
			if (useCircuit) {
				// Das Eingangssignal läuft durch gleiche Filter, damit es zeitgleich ankommt
				direct[0] = in.sig * Const::CIRCUIT_SCALE;
				upsample(upDirect, direct);
			}
		}
		if (triConnected) {
			T tri[MAX_FACTOR], tim[MAX_FACTOR], sym[MAX_FACTOR];
			// Läuft immer mit, damit er beim Einschalten eingeschwungen ist
			T triAc = triHighpass.process(in.tri);
			tri[0] = triHighpassOn ? triAc : in.tri;
			tim[0] = timbreOf(in);
			sym[0] = symmetryOf(in);
			upsample(upTri, tri);
			upsample(upTimbre, tim);
			upsample(upSymmetry, sym);
			for (int i = 0; i < n; i++) {
				// Das Filter schwingt bei Sprüngen der CV etwas über
				tim[i] = clampT(tim[i], 0.f, 1.f);
				sym[i] = clampT(sym[i], -1.f, 1.f);
				second[i] = shaper.process(tri[i], tim[i], sym[i]);
				T late = hold(triHold, tri[i]);
				if (inConnected) {
					buf[i] = hold(sigHold, buf[i]);
					if (useCircuit) direct[i] = hold(directHold, direct[i]);
				}
				else {
					const float inRef = Const::IN_REF;
					T sine = inRef * triToSine(late);
					buf[i] = folderInput(sine, tim[i], sym[i]);
					direct[i] = sine * Const::CIRCUIT_SCALE;
				}
			}
			downsample(dnShaper, second);
		}

		fold(buf, n, folds);
		if (useCircuit) {
			for (int i = 0; i < n; i++) {
				T y = buf[i];
				T ac = couplingIn.process(y);
				buf[i] = circuit.process(couplingOn ? ac : y, direct[i], lowpassOn);
			}
		}
		else {
			for (int i = 0; i < n; i++) {
				T y = buf[i];
				// Der Tiefpass läuft immer mit, damit das Umschalten nicht knallt
				T lp = lowpass.process(y);
				buf[i] = softLimit<T>(lowpassOn ? lp : y);
			}
		}
		downsample(dn, buf);

		const float gain = useCircuit ? Const::OUT_GAIN_CIRCUIT : Const::OUT_GAIN;
		if (triConnected) {
			// ORDER um die Laufzeit der Filter verzögert, damit es zugleich mit
			// TIMBRE und SYMMETRY wirkt
			static const int LATENCY[MAX_STAGES + 1] = {4, 25, 35, 41};
			orderLine[orderPos] = orderOf(in);
			T w = orderLine[(orderPos + ORDER_DELAY - LATENCY[stages]) % ORDER_DELAY];
			orderPos = (orderPos + 1) % ORDER_DELAY;
			// Auf den Pegel des Falters umgerechnet, damit ein Hochpass genügt
			const float level = Const::OUT_GAIN_SHAPER / gain;
			buf[0] += w * (second[0] * level - buf[0]);
		}
		// Läuft wie der Tiefpass immer mit, damit er beim Einschalten eingeschwungen ist
		T ac = coupling.process(buf[0]);
		return gain * (couplingOn ? ac : buf[0]);
	}
};

// Skalare Namen (ein Kanal) für die Tests
typedef FolderT<float> Folder;
typedef InputT<float> Input;
typedef VoiceT<float> Voice;
typedef FoldInputT<float> FoldInput;

} // namespace panneggio
