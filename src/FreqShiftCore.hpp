// FreqShiftCore.hpp – Engine für Asdrubale (Frequenzschieber + Balanced Modulator)
//
// Rack-frei (nur C++11-Standardbibliothek), damit die Engine in tests/ ohne
// Rack-SDK geprüft werden kann.
//
// SIMD (2026-12-05): Alle Bausteine sind Templates über den Rechentyp T.
//   T = float              -> ein Polyphonie-Kanal (Referenz, Tests, alte Namen
//                             wie AsdrubaleVoice bleiben als typedef erhalten)
//   T = rack::simd::float_4 -> vier Kanäle gleichzeitig (Modul)
// Die Engine braucht von T nur die Rechenoperatoren (+ - * /), Vergleiche
// (< > liefern bei float_4 eine Bitmaske) und die Bitoperatoren ^ und & fuer
// vselect(). Einzelne Kanaele ("Lanes") werden ueber T::s[i] gelesen und
// geschrieben (Lanes<T>), so wie Racks float_4 sie anbietet.
//
// Bewusst NICHT vektorisiert: der Oszillator. Seine Phase bleibt double (kein
// Drift bei 1 Hz) und wird pro Lane skalar weitergezaehlt, ebenso Sinus und
// Through-Zero-Quadratur. Die teuren Teile (Allpass-Ketten, Halbband-FIR,
// Hochpaesse, Vactrols, Multiplizierer) laufen vektoriell.
//
// Abtastrate: Die Engine erwartet eine interne Rate von mindestens ca. 88 kHz.
// Bei 44,1/48 kHz läuft das Modul daher mit 2-fachem Oversampling
// (siehe internalOversampling()). Grund: Die analogen Allpass-Ketten haben Pole
// bis 48 kHz; bei 44,1 kHz Abtastrate verbiegt die bilineare Abbildung die
// Phase im oberen Hörbereich um bis zu 45°, bei 88,2 kHz bleibt die
// Abweichung zum analogen Original unter ca. 2°.

#pragma once
#include <cmath>

namespace asdrubale {

static constexpr float PI_F = 3.14159265358979f;
static constexpr float TWO_PI_F = 6.28318530717959f;
// M_PI ist im C++-Standard nicht garantiert (Projektregel) – eigene Konstanten
static constexpr double PI_D = 3.14159265358979323846;

// Mindest-Rate, mit der die Phasennetzwerke laufen sollen
static constexpr float MIN_INTERNAL_RATE = 88000.f;

// Oversampling-Faktor fuer eine Host-Rate: 2 unterhalb von 88 kHz, sonst 1.
// (Mehr als 2-fach wird nicht unterstuetzt; Host-Raten unter 44,1 kHz
// laufen ebenfalls mit 2-fach, die Genauigkeit nimmt dort leicht ab.)
inline int internalOversampling(float hostRate) {
	return (hostRate < MIN_INTERNAL_RATE) ? 2 : 1;
}

// ---------------------------------------------------------------------------
// SIMD-Hilfen
// ---------------------------------------------------------------------------

// Zugriff auf einzelne Lanes. Allgemeiner Fall: Vektortyp mit Member s[]
// (Racks float_4), Spezialisierung fuer den skalaren Fall.
template <typename T>
struct Lanes {
	static const int N = sizeof(T) / sizeof(float);
	static float get(const T& x, int i) { return x.s[i]; }
	static void set(T& x, int i, float v) { x.s[i] = v; }
};
template <>
struct Lanes<float> {
	static const int N = 1;
	static float get(float x, int) { return x; }
	static void set(float& x, int, float v) { x = v; }
};

// Typ einer Bedingung pro Lane: bool beim Skalar, Bitmaske beim Vektor
template <typename T> struct MaskOf { typedef T type; };
template <> struct MaskOf<float> { typedef bool type; };

// Auswahl pro Lane: m ? a : b. Vektorfall bitgenau ueber XOR/AND
// (b ^ ((a ^ b) & m)), braucht nur die Operatoren von T, keine Rack-Funktion.
template <typename T>
inline T vselect(const T& m, const T& a, const T& b) {
	return b ^ ((a ^ b) & m);
}
inline float vselect(bool m, float a, float b) {
	return m ? a : b;
}

// ---------------------------------------------------------------------------
// Polfrequenzen der beiden Allpass-Ketten
// ---------------------------------------------------------------------------

// Analog: aus dem Schaltplan abgelesen (f = 1 / (2*pi*R*C)).
// Kette A: 6 feste Stufen, Kette B: 5 abgeglichene Stufen.
static const int ANALOG_N_A = 6;
static const int ANALOG_N_B = 5;
static const float ANALOG_POLES_A[ANALOG_N_A] = {
	0.23405f,  // 680k  / 1 µF
	3.1895f,   // 49,9k / 1 µF
	31.895f,   // 49,9k / 0,1 µF
	318.95f,   // 49,9k / 0,01 µF
	3504.9f,   // 49,9k / 910 pF
	48229.f    // 15k   / 220 pF
};
static const float ANALOG_POLES_B[ANALOG_N_B] = {
	1.1f, 11.f, 110.f, 1100.f, 11000.f   // Abgleichpunkte laut Plan
};

// Präzise ("Ideal"): eigene Auslegung, 2 x 11 Stufen, optimiert auf 90°
// zwischen 2 Hz und 25 kHz im "verzerrten" Frequenzbereich der bilinearen
// Abbildung. Ergebnis bei jeder internen Rate ab 88 kHz: 90° ± 0,03° von
// 5 Hz bis 20 kHz, also ca. 72 dB Seitenbandunterdrückung.
static const int IDEAL_N = 11;
static const float IDEAL_POLES_A[IDEAL_N] = {
	0.524538f, 3.34774f, 9.55739f, 26.5387f, 77.8539f, 230.613f,
	652.218f, 1619.82f, 3944.73f, 10433.5f, 34001.6f
};
static const float IDEAL_POLES_B[IDEAL_N] = {
	1.71525f, 5.77761f, 15.7923f, 45.2748f, 134.178f, 392.344f,
	1044.54f, 2504.98f, 6339.43f, 17839.7f, 108842.f
};

enum PhaseMode { PHASE_ANALOG = 0, PHASE_IDEAL = 1 };

// ---------------------------------------------------------------------------
// Allpass erster Ordnung: H(z) = (a + z^-1) / (1 + a z^-1)
// Entspricht dem analogen (1 - s/w) / (1 + s/w) – Phase 0° bei DC, -180° oben.
// Koeffizient a gilt fuer alle Lanes gleich (feste Pole), Zustand pro Lane.
// ---------------------------------------------------------------------------
template <typename T>
struct Allpass1T {
	float a = 0.f;
	T x1 = T(0.f), y1 = T(0.f);

	void reset() { x1 = y1 = T(0.f); }

	// Analog-Modus: Vorverzerrung auf die Polfrequenz, aber höchstens auf
	// 0,1 * fs. Pole darüber (z.B. 48 kHz) werden so an einer tieferen
	// Frequenz angepasst und bleiben im Hörbereich nah am Original.
	void setAnalog(float poleHz, float fs) {
		float fm = std::fmin(poleHz, 0.1f * fs);
		float c = (poleHz / fm) * std::tan(PI_F * fm / fs);
		a = (c - 1.f) / (c + 1.f);
	}

	// Präzisions-Modus: bilineare Abbildung ohne Vorverzerrung –
	// die Pole sind bereits für den verzerrten Frequenzbereich ausgelegt.
	void setWarped(float poleHz, float fs) {
		float c = PI_F * poleHz / fs;
		a = (c - 1.f) / (c + 1.f);
	}

	T process(T x) {
		T y = a * x + x1 - a * y1;
		x1 = x;
		y1 = y;
		return y;
	}
};

// ---------------------------------------------------------------------------
// Dome-Netzwerk: zwei parallele Allpass-Ketten.
// Kette B liefert "I" (Kosinus-Zweig), Kette A eilt um ca. 90° nach und
// liefert "Q" (Sinus-Zweig). Mit I/Q von Signal und Referenz gilt:
//   SUM  = I_s*I_r - Q_s*Q_r  (Frequenzen addiert)
//   DIFF = I_s*I_r + Q_s*Q_r  (Frequenzen subtrahiert)
// ---------------------------------------------------------------------------
template <typename T>
struct DomePairT {
	static const int MAX_STAGES = 11;
	Allpass1T<T> chainA[MAX_STAGES];
	Allpass1T<T> chainB[MAX_STAGES];
	int nA = 0, nB = 0;

	void configure(PhaseMode mode, float fs) {
		if (mode == PHASE_ANALOG) {
			nA = ANALOG_N_A;
			nB = ANALOG_N_B;
			for (int i = 0; i < nA; i++) chainA[i].setAnalog(ANALOG_POLES_A[i], fs);
			for (int i = 0; i < nB; i++) chainB[i].setAnalog(ANALOG_POLES_B[i], fs);
		}
		else {
			nA = nB = IDEAL_N;
			for (int i = 0; i < nA; i++) chainA[i].setWarped(IDEAL_POLES_A[i], fs);
			for (int i = 0; i < nB; i++) chainB[i].setWarped(IDEAL_POLES_B[i], fs);
		}
		reset();
	}

	void reset() {
		for (int i = 0; i < MAX_STAGES; i++) {
			chainA[i].reset();
			chainB[i].reset();
		}
	}

	void process(T x, T& outI, T& outQ) {
		T q = x;
		for (int i = 0; i < nA; i++) q = chainA[i].process(q);
		T in = x;
		for (int i = 0; i < nB; i++) in = chainB[i].process(in);
		outI = in;
		outQ = q;
	}
};

// Phasenfehler eines Netzwerks für einen stationären Sinus der Frequenz f
// (analoge Formel): Abweichung der Phasendifferenz B - A von 90°, in rad.
// Wird nur bei "Through zero" gebraucht (siehe AsdrubaleCoreT).
inline float domePhaseError(PhaseMode mode, float f) {
	f = std::fabs(f);
	if (f < 1e-3f) f = 1e-3f;
	double phA = 0.0, phB = 0.0;
	if (mode == PHASE_ANALOG) {
		for (int i = 0; i < ANALOG_N_A; i++) phA += -2.0 * std::atan(f / ANALOG_POLES_A[i]);
		for (int i = 0; i < ANALOG_N_B; i++) phB += -2.0 * std::atan(f / ANALOG_POLES_B[i]);
	}
	else {
		for (int i = 0; i < IDEAL_N; i++) phA += -2.0 * std::atan(f / IDEAL_POLES_A[i]);
		for (int i = 0; i < IDEAL_N; i++) phB += -2.0 * std::atan(f / IDEAL_POLES_B[i]);
	}
	// Soll: phB - phA = +90°; zurückgegeben wird die Abweichung davon
	double d = (phB - phA) - 0.5 * PI_D;
	// auf -pi..pi falten
	while (d > PI_D) d -= 2.0 * PI_D;
	while (d < -PI_D) d += 2.0 * PI_D;
	return (float) d;
}

// Einfacher Hochpass erster Ordnung (Koppelkondensator)
template <typename T>
struct DcBlock1T {
	float r = 0.9999f;
	T x1 = T(0.f), y1 = T(0.f);
	void setCutoff(float hz, float fs) { r = std::exp(-TWO_PI_F * hz / fs); }
	void reset() { x1 = y1 = T(0.f); }
	T process(T x) {
		T y = x - x1 + r * y1;
		x1 = x;
		y1 = y;
		return y;
	}
};

// Vactrol-Naeherung fuer den Ausgang VAR: Trapezintegration mit
// richtungsabhaengiger Zeitkonstante wie in AnnaMariaLpg.hpp (dort
// trise = 2,4 ms, tfall = 50 ms, Richtung nach Zustand). Angewendet auf den
// normierten Leitwert 0..1, nicht auf den Widerstand: die genaue Schaltung
// um die beiden Vactrols ist aus dem Plan nicht sicher abzuleiten (Annahme).
// SIMD: Die beiden Koeffizientensaetze (steigend/fallend) werden bei
// setSampleRate() vorberechnet und pro Lane ausgewaehlt – gleiche Formel und
// gleiche Rundung wie vorher die Berechnung in jedem Sample.
template <typename T>
struct VactrolLagT {
	static constexpr float T_RISE = 0.0024f;
	static constexpr float T_FALL = 0.050f;
	float fs = 44100.f;
	float k1Rise = 0.f, k2Rise = 0.f, k1Fall = 0.f, k2Fall = 0.f;
	T x1 = T(0.f), g = T(0.f);
	bool valid = false;

	VactrolLagT() { setSampleRate(44100.f); }

	void setSampleRate(float rate) {
		fs = rate;
		// (Kopie in lokale Variable: in C++11 darf eine static constexpr nicht
		// per Referenz benutzt werden, sonst fehlt beim Linken die Definition)
		const float tRise = T_RISE, tFall = T_FALL;
		k1Rise = 1.f / (1.f + 2.f * fs * tRise);
		k2Rise = k1Rise * (2.f * fs * tRise - 1.f);
		k1Fall = 1.f / (1.f + 2.f * fs * tFall);
		k2Fall = k1Fall * (2.f * fs * tFall - 1.f);
	}

	T process(T target) {
		if (!valid) { x1 = target; g = target; valid = true; return g; }
		typename MaskOf<T>::type rising = target > g;
		T k1 = vselect(rising, T(k1Rise), T(k1Fall));
		T k2 = vselect(rising, T(k2Rise), T(k2Fall));
		g = k1 * (target + x1) + k2 * g;
		x1 = target;
		return g;
	}
};

// ---------------------------------------------------------------------------
// Halbband-FIR fuer 2-fach Oversampling (47 Taps, Kaiser beta = 6):
// flach bis 18 kHz (Abweichung < 0,01 dB bei 44,1 kHz), Spiegelfrequenzen
// ab 26 kHz um mindestens 62 dB gedaempft. Polyphasen-Form: jeder zweite
// Koeffizient ist 0, daher 24 Multiplikationen pro Basis-Sample und Richtung.
// ---------------------------------------------------------------------------
struct HalfbandCoefs {
	static const int L = 47;
	static const int C = 23;        // Mitte (ungerade, wichtig fuer die Polyphasen-Zerlegung)
	static const int NE = 24;       // Anzahl gerader Koeffizienten h[0], h[2], ... h[46]
	float even[NE];                 // h[2k]
	float center;                   // h[C]

	static double besselI0(double x) {
		double sum = 1.0, term = 1.0;
		for (int k = 1; k < 30; k++) {
			term *= (x / (2.0 * k)) * (x / (2.0 * k));
			sum += term;
		}
		return sum;
	}

	HalfbandCoefs() {
		const double beta = 6.0;
		double h[L];
		double total = 0.0;
		for (int n = 0; n < L; n++) {
			double t = n - C;
			double sinc = (t == 0.0) ? 1.0 : std::sin(0.5 * PI_D * t) / (0.5 * PI_D * t);
			double r = 2.0 * n / (L - 1) - 1.0;
			double w = besselI0(beta * std::sqrt(1.0 - r * r)) / besselI0(beta);
			h[n] = 0.5 * sinc * w;
			total += h[n];
		}
		for (int n = 0; n < L; n++) h[n] /= total;   // Gleichspannungsverstaerkung 1
		for (int k = 0; k < NE; k++) even[k] = (float) h[2 * k];
		center = (float) h[C];
	}

	static const HalfbandCoefs& get() {
		static const HalfbandCoefs c;
		return c;
	}
};

// Ringpuffer mit doppelter Laenge: jedes Sample steht an pos und pos + N,
// damit die FIR-Schleife ohne Modulo durchlaufen kann (hist[pos + k]).
// Gleiche Werte in gleicher Reihenfolge wie vorher -> gleiches Ergebnis.

// Hochtasten 1 -> 2 Samples
template <typename T>
struct Upsampler2T {
	static const int N = HalfbandCoefs::NE;
	T hist[2 * N];   // x[n], x[n-1], ... (doppelt abgelegt)
	int pos = 0;
	Upsampler2T() { reset(); }
	void reset() { for (int i = 0; i < 2 * N; i++) hist[i] = T(0.f); pos = 0; }
	void process(T x, T& out0, T& out1) {
		const HalfbandCoefs& c = HalfbandCoefs::get();
		pos = (pos + N - 1) % N;
		hist[pos] = x;
		hist[pos + N] = x;
		const T* h = hist + pos;
		T acc = T(0.f);
		for (int k = 0; k < N; k++) acc += c.even[k] * h[k];
		out0 = 2.f * acc;
		// ungerade Phase: nur der Mittel-Koeffizient, Verzoegerung (C-1)/2 = 11
		out1 = 2.f * c.center * h[(HalfbandCoefs::C - 1) / 2];
	}
};

// Heruntertasten 2 -> 1 Sample
template <typename T>
struct Decimator2T {
	static const int N = HalfbandCoefs::NE;
	T histE[2 * N];  // gerade Samples v[2n], v[2n-2], ...
	T histO[2 * N];  // ungerade Samples v[2n+1], ...
	int pos = 0;
	Decimator2T() { reset(); }
	void reset() { for (int i = 0; i < 2 * N; i++) histE[i] = histO[i] = T(0.f); pos = 0; }
	T process(T in0, T in1) {
		const HalfbandCoefs& c = HalfbandCoefs::get();
		pos = (pos + N - 1) % N;
		histE[pos] = in0;
		histE[pos + N] = in0;
		histO[pos] = in1;
		histO[pos + N] = in1;
		const T* e = histE + pos;
		T acc = T(0.f);
		for (int k = 0; k < N; k++) acc += c.even[k] * e[k];
		// ungerade Phase: v[2n-23] = ungerades Sample von vor 12 Basis-Samples
		acc += c.center * histO[pos + (HalfbandCoefs::C + 1) / 2];
		return acc;
	}
};

// ---------------------------------------------------------------------------
// Ein Kanal (T = float) bzw. vier Kanaele (T = float_4) Asdrubale
// ---------------------------------------------------------------------------
template <typename T>
struct FsInputT {
	typedef typename MaskOf<T>::type Mask;
	T sig = T(0.f);           // FS SIG [V]
	T refExt = T(0.f);        // FS REF [V]
	Mask useExtRef = Mask(0); // Schalter INT/EXT pro Lane (EXT ohne Kabel = Stille, wie Original)
	T freqKnob = T(0.5f);     // REFERENCE 0..1, exponentiell 1 Hz..1 kHz
	T ctrlV = T(0.f);         // FS CTRL [V]
	T ctrlAtt = T(0.f);       // -1..+1
	T modV = T(0.f);          // FS MOD [V]
	T fmDepth = T(0.f);       // 0..1
};

template <typename T>
struct FsOutputT {
	T sum = T(0.f), diff = T(0.f), refOut = T(0.f);
	T refFreq = T(0.f);       // aktuelle Oszillatorfrequenz [Hz] (fuer Tests/Anzeige)
};

template <typename T>
struct BmInputT {
	T sig = T(0.f);           // BM SIG [V]
	T refExt = T(0.f);        // BM REF [V]
	bool refPatched = false;  // gilt fuer das ganze Kabel, nicht pro Lane
	T amount = T(0.f);        // amplitude zero..ring, 0..1
	T ctrlV = T(0.f);         // BM CTRL [V]
	T ctrlAtt = T(0.f);       // MODULATION -1..+1
};

template <typename T>
struct BmOutputT {
	T ring = T(0.f), var = T(0.f);
};

// Skalierungen (Konzept, Abschnitt 1 + 4). Eigene Nicht-Template-Basis, damit
// AsdrubaleCore::LEVEL usw. wie bisher erreichbar bleiben.
struct CoreConst {
	static constexpr float F_MIN = 1.f;           // Hz
	static constexpr float F_KNOB_RATIO = 1000.f; // 1 Hz .. 1 kHz
	static constexpr float CTRL_HZ_PER_V = 100.f; // FS CTRL: 1 V = 100 Hz
	static constexpr float FM_HZ_PER_V = 200.f;   // FS MOD bei "max": 1 V = 200 Hz
	static constexpr float FM_HP_HZ = 1.f;        // Koppelkondensator FM-Eingang
	static constexpr float IN_HP_HZ = 1.f;        // Koppelkondensatoren Signal/Ref
	static constexpr float LEVEL = 5.f;           // Referenz-Amplitude / Multiplizierer-Skala
};

// Frequenzschieber auf der INTERNEN Rate (ein Aufruf = ein internes Sample).
// Der Balanced Modulator laeuft auf der Basisrate, siehe AsdrubaleVoiceT.
template <typename T>
struct AsdrubaleCoreT : CoreConst {
	static const int NL = Lanes<T>::N;

	float fs = 88200.f;
	PhaseMode mode = PHASE_ANALOG;
	bool throughZero = false;

	DomePairT<T> sigDome, refDome;
	DcBlock1T<T> sigHp, refHp, fmHp;
	double phase[NL];             // Oszillatorphase 0..1 pro Lane (double: kein Drift bei 1 Hz)
	float tzError[NL];            // Phasenfehler fuer Through-Zero-Quadratur pro Lane
	int tzCounter = 0;
	// pow() nur neu rechnen, wenn sich der REFERENCE-Regler bewegt
	float lastKnob[NL];
	float knobHz[NL];

	AsdrubaleCoreT() {
		for (int i = 0; i < NL; i++) {
			phase[i] = 0.0;
			tzError[i] = 0.f;
			lastKnob[i] = -1.f;   // erzwingt Berechnung im ersten Sample
			knobHz[i] = F_MIN;
		}
	}

	void setSampleRate(float rate) {
		fs = rate;
		sigDome.configure(mode, fs);
		refDome.configure(mode, fs);
		sigHp.setCutoff(IN_HP_HZ, fs);
		refHp.setCutoff(IN_HP_HZ, fs);
		fmHp.setCutoff(FM_HP_HZ, fs);
	}

	void setPhaseMode(PhaseMode m) {
		if (m == mode) return;
		mode = m;
		sigDome.configure(mode, fs);
		refDome.configure(mode, fs);
	}

	// Oszillatorfrequenz einer Lane (gleiche Rechenreihenfolge wie die
	// fruehere skalare Fassung)
	float laneFrequency(int i, const FsInputT<T>& in, const T& fmHpOut) {
		typedef Lanes<T> L;
		float knob = L::get(in.freqKnob, i);
		if (knob != lastKnob[i]) {
			lastKnob[i] = knob;
			knobHz[i] = F_MIN * std::pow(F_KNOB_RATIO, knob);
		}
		float f = knobHz[i];
		f += L::get(in.ctrlV, i) * L::get(in.ctrlAtt, i) * CTRL_HZ_PER_V;
		f += L::get(fmHpOut, i) * L::get(in.fmDepth, i) * FM_HZ_PER_V;
		if (!throughZero && f < F_MIN) f = F_MIN;
		// Obergrenze: weit unter Nyquist der internen Rate
		float fMax = 0.25f * fs;
		if (f > fMax) f = fMax;
		if (f < -fMax) f = -fMax;
		return f;
	}

	void process(const FsInputT<T>& fi, FsOutputT<T>& fo) {
		typedef Lanes<T> L;

		// --- Oszillator (skalar pro Lane) ---
		T fmHpOut = fmHp.process(fi.modV);
		T s = T(0.f), fVec = T(0.f), iTz = T(0.f), qTz = T(0.f);
		const bool tzUpdate = throughZero && (tzCounter-- <= 0);
		if (tzUpdate) tzCounter = 32;
		for (int i = 0; i < NL; i++) {
			float f = laneFrequency(i, fi, fmHpOut);
			phase[i] += (double) f / fs;
			phase[i] -= std::floor(phase[i]);
			float th = (float)(2.0 * PI_D * phase[i]);
			L::set(s, i, LEVEL * std::sin(th));
			L::set(fVec, i, f);
			if (throughZero) {
				// Through-Zero: Quadratur direkt aus der Phase, damit sich die
				// Richtung bei negativer Frequenz umkehrt. Der stationaere
				// Phasenfehler d des gewaehlten Netzwerks wird nachgebildet:
				// stationaer gilt I = cos(th + phB), Q = sin(th + phB - d).
				if (tzUpdate) tzError[i] = domePhaseError(mode, f);
				L::set(iTz, i, LEVEL * std::cos(th));
				L::set(qTz, i, LEVEL * std::sin(th - tzError[i]));
			}
		}
		fo.refOut = s;
		fo.refFreq = fVec;

		// --- Frequenzschieber (vektoriell) ---
		T iS, qS;
		sigDome.process(sigHp.process(fi.sig), iS, qS);

		// Referenz: EXT -> externe Buchse, INT -> interner Sinus, jeweils durch
		// das eigene Dome-Netzwerk (wie Original). Die Lanes koennen
		// unterschiedlich geschaltet sein, daher laufen Hochpass und Netzwerk
		// immer und es wird pro Lane ausgewaehlt.
		T iR, qR;
		refDome.process(vselect(fi.useExtRef, refHp.process(fi.refExt), s), iR, qR);
		if (throughZero) {
			iR = vselect(fi.useExtRef, iR, iTz);
			qR = vselect(fi.useExtRef, qR, qTz);
		}
		fo.sum = (iS * iR - qS * qR) / LEVEL;
		fo.diff = (iS * iR + qS * qR) / LEVEL;
	}
};

// Balanced Modulator auf der Basisrate (keine Phasennetzwerke,
// kein Oversampling noetig).
template <typename T>
struct BalancedModT {
	bool normalled = true;          // BM REF leer -> interner Oszillator (Weg A)
	VactrolLagT<T> vacRing, vacDry; // zwei gegenlaeufige Vactrols

	void setSampleRate(float rate) {
		vacRing.setSampleRate(rate);
		vacDry.setSampleRate(rate);
	}

	void process(const BmInputT<T>& bi, const T& internalRef, BmOutputT<T>& bo) {
		T ref = bi.refPatched ? bi.refExt : (normalled ? internalRef : T(0.f));
		bo.ring = bi.sig * ref / CoreConst::LEVEL;
		T m = bi.amount + bi.ctrlV * bi.ctrlAtt / 10.f;
		m = vselect(m < T(0.f), T(0.f), m);
		m = vselect(m > T(1.f), T(1.f), m);
		T gRing = vacRing.process(m);
		T gDry = vacDry.process(1.f - m);
		bo.var = gDry * bi.sig + gRing * bo.ring;
	}
};

// Kompletter Kanal (bzw. 4 Kanaele) auf der Basisrate: Oversampling des
// Frequenzschiebers (Signal und externe Referenz hoch, SUM/DIFF wieder
// herunter) plus Balanced Modulator. Das Modul nutzt 4 x AsdrubaleVoiceT<float_4>.
template <typename T>
struct AsdrubaleVoiceT {
	AsdrubaleCoreT<T> core;
	BalancedModT<T> bm;
	Upsampler2T<T> upSig, upRef;
	Decimator2T<T> dnSum, dnDiff;
	int os = 2;

	void setSampleRate(float baseRate) {
		os = internalOversampling(baseRate);
		core.setSampleRate(baseRate * os);
		bm.setSampleRate(baseRate);
		upSig.reset(); upRef.reset(); dnSum.reset(); dnDiff.reset();
	}

	void process(const FsInputT<T>& fiBase, FsOutputT<T>& fo, const BmInputT<T>& bi, BmOutputT<T>& bo) {
		if (os == 1) {
			core.process(fiBase, fo);
		}
		else {
			T s0, s1, r0, r1;
			upSig.process(fiBase.sig, s0, s1);
			// Externe Referenz immer hochtasten (Lanes koennen verschieden
			// geschaltet sein; nicht genutzte Lanes werden im Core verworfen)
			upRef.process(fiBase.refExt, r0, r1);
			FsInputT<T> fi = fiBase;
			FsOutputT<T> o0, o1;
			fi.sig = s0; fi.refExt = r0;
			core.process(fi, o0);
			fi.sig = s1; fi.refExt = r1;
			core.process(fi, o1);
			fo.sum = dnSum.process(o0.sum, o1.sum);
			fo.diff = dnDiff.process(o0.diff, o1.diff);
			fo.refOut = o1.refOut;     // Sinus <= 1 kHz: einfaches Weglassen genuegt
			fo.refFreq = o1.refFreq;
		}
		bm.process(bi, fo.refOut, bo);
	}
};

// Alte Namen (skalar, ein Kanal) – fuer bestehende Tests
typedef Allpass1T<float> Allpass1;
typedef DomePairT<float> DomePair;
typedef DcBlock1T<float> DcBlock1;
typedef VactrolLagT<float> VactrolLag;
typedef Upsampler2T<float> Upsampler2;
typedef Decimator2T<float> Decimator2;
typedef FsInputT<float> FsInput;
typedef FsOutputT<float> FsOutput;
typedef BmInputT<float> BmInput;
typedef BmOutputT<float> BmOutput;
typedef AsdrubaleCoreT<float> AsdrubaleCore;
typedef BalancedModT<float> BalancedMod;
typedef AsdrubaleVoiceT<float> AsdrubaleVoice;

} // namespace asdrubale
