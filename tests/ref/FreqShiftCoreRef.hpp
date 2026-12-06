// FreqShiftCore.hpp – Engine für Asdrubale (Frequenzschieber + Balanced Modulator)
//
// Rack-frei (nur C++11-Standardbibliothek), damit die Engine in tests/ ohne
// Rack-SDK geprüft werden kann. Ein Objekt AsdrubaleCore = ein Polyphonie-Kanal.
//
// Abtastrate: Die Engine erwartet eine interne Rate von mindestens ca. 88 kHz.
// Bei 44,1/48 kHz läuft das Modul daher mit 2-fachem Oversampling
// (siehe internalOversampling()). Grund: Die analogen Allpass-Ketten haben Pole
// bis 48 kHz; bei 44,1 kHz Abtastrate verbiegt die bilineare Abbildung die
// Phase im oberen Hörbereich um bis zu 45°, bei 88,2 kHz bleibt die
// Abweichung zum analogen Original unter ca. 2°.

#pragma once
#include <cmath>

namespace asdrubale_ref {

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
// ---------------------------------------------------------------------------
struct Allpass1 {
	float a = 0.f;
	float x1 = 0.f, y1 = 0.f;

	void reset() { x1 = y1 = 0.f; }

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

	float process(float x) {
		float y = a * x + x1 - a * y1;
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
struct DomePair {
	static const int MAX_STAGES = 11;
	Allpass1 chainA[MAX_STAGES];
	Allpass1 chainB[MAX_STAGES];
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

	void process(float x, float& outI, float& outQ) {
		float q = x;
		for (int i = 0; i < nA; i++) q = chainA[i].process(q);
		float in = x;
		for (int i = 0; i < nB; i++) in = chainB[i].process(in);
		outI = in;
		outQ = q;
	}
};

// Phasenfehler eines Netzwerks für einen stationären Sinus der Frequenz f
// (analoge Formel): Abweichung der Phasendifferenz B - A von 90°, in rad.
// Wird nur bei "Through zero" gebraucht (siehe AsdrubaleCore).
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
struct DcBlock1 {
	float r = 0.9999f;
	float x1 = 0.f, y1 = 0.f;
	void setCutoff(float hz, float fs) { r = std::exp(-TWO_PI_F * hz / fs); }
	void reset() { x1 = y1 = 0.f; }
	float process(float x) {
		float y = x - x1 + r * y1;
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
struct VactrolLag {
	static constexpr float T_RISE = 0.0024f;
	static constexpr float T_FALL = 0.050f;
	float fs = 44100.f;
	float x1 = 0.f, g = 0.f;
	bool valid = false;
	void setSampleRate(float rate) { fs = rate; }
	float process(float target) {
		if (!valid) { x1 = target; g = target; valid = true; return g; }
		// (Kopie in lokale Variable: in C++11 darf eine static constexpr nicht als
		// lvalue im ?:-Operator stehen, sonst fehlt beim Linken die Definition)
		const float tRise = T_RISE, tFall = T_FALL;
		float t = (target > g) ? tRise : tFall;
		float k1 = 1.f / (1.f + 2.f * fs * t);
		float k2 = k1 * (2.f * fs * t - 1.f);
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

// Hochtasten 1 -> 2 Samples
struct Upsampler2 {
	float hist[HalfbandCoefs::NE] = {};   // x[n], x[n-1], ...
	int pos = 0;
	void reset() { for (float& v : hist) v = 0.f; pos = 0; }
	void process(float x, float& out0, float& out1) {
		const HalfbandCoefs& c = HalfbandCoefs::get();
		const int N = HalfbandCoefs::NE;
		pos = (pos + N - 1) % N;
		hist[pos] = x;
		float acc = 0.f;
		for (int k = 0; k < N; k++) acc += c.even[k] * hist[(pos + k) % N];
		out0 = 2.f * acc;
		// ungerade Phase: nur der Mittel-Koeffizient, Verzoegerung (C-1)/2 = 11
		out1 = 2.f * c.center * hist[(pos + (HalfbandCoefs::C - 1) / 2) % N];
	}
};

// Heruntertasten 2 -> 1 Sample
struct Decimator2 {
	float histE[HalfbandCoefs::NE] = {};  // gerade Samples v[2n], v[2n-2], ...
	float histO[HalfbandCoefs::NE] = {};  // ungerade Samples v[2n+1], ...
	int pos = 0;
	void reset() { for (int i = 0; i < HalfbandCoefs::NE; i++) histE[i] = histO[i] = 0.f; pos = 0; }
	float process(float in0, float in1) {
		const HalfbandCoefs& c = HalfbandCoefs::get();
		const int N = HalfbandCoefs::NE;
		pos = (pos + N - 1) % N;
		histE[pos] = in0;
		histO[pos] = in1;
		float acc = 0.f;
		for (int k = 0; k < N; k++) acc += c.even[k] * histE[(pos + k) % N];
		// ungerade Phase: v[2n-23] = ungerades Sample von vor 12 Basis-Samples
		acc += c.center * histO[(pos + (HalfbandCoefs::C + 1) / 2) % N];
		return acc;
	}
};

// ---------------------------------------------------------------------------
// Ein Kanal Asdrubale
// ---------------------------------------------------------------------------
struct FsInput {
	float sig = 0.f;          // FS SIG [V]
	float refExt = 0.f;       // FS REF [V]
	bool useExtRef = false;   // Schalter INT/EXT (EXT ohne Kabel = Stille, wie Original)
	float freqKnob = 0.5f;    // REFERENCE 0..1, exponentiell 1 Hz..1 kHz
	float ctrlV = 0.f;        // FS CTRL [V]
	float ctrlAtt = 0.f;      // -1..+1
	float modV = 0.f;         // FS MOD [V]
	float fmDepth = 0.f;      // 0..1
};

struct FsOutput {
	float sum = 0.f, diff = 0.f, refOut = 0.f;
	float refFreq = 0.f;      // aktuelle Oszillatorfrequenz [Hz] (fuer Tests/Anzeige)
};

struct BmInput {
	float sig = 0.f;          // BM SIG [V]
	float refExt = 0.f;       // BM REF [V]
	bool refPatched = false;
	float amount = 0.f;       // amplitude zero..ring, 0..1
	float ctrlV = 0.f;        // BM CTRL [V]
	float ctrlAtt = 0.f;      // MODULATION -1..+1
};

struct BmOutput {
	float ring = 0.f, var = 0.f;
};

// Frequenzschieber eines Kanals auf der INTERNEN Rate (ein Aufruf = ein
// internes Sample). Der Balanced Modulator laeuft auf der Basisrate, siehe
// AsdrubaleVoice.
struct AsdrubaleCore {
	// Skalierungen (Konzept, Abschnitt 1 + 4)
	static constexpr float F_MIN = 1.f;           // Hz
	static constexpr float F_KNOB_RATIO = 1000.f; // 1 Hz .. 1 kHz
	static constexpr float CTRL_HZ_PER_V = 100.f; // FS CTRL: 1 V = 100 Hz
	static constexpr float FM_HZ_PER_V = 200.f;   // FS MOD bei "max": 1 V = 200 Hz
	static constexpr float FM_HP_HZ = 1.f;        // Koppelkondensator FM-Eingang
	static constexpr float IN_HP_HZ = 1.f;        // Koppelkondensatoren Signal/Ref
	static constexpr float LEVEL = 5.f;           // Referenz-Amplitude / Multiplizierer-Skala

	float fs = 88200.f;
	PhaseMode mode = PHASE_ANALOG;
	bool throughZero = false;

	DomePair sigDome, refDome;
	DcBlock1 sigHp, refHp, fmHp;
	double phase = 0.0;           // Oszillatorphase 0..1 (double: kein Drift bei 1 Hz)
	float tzError = 0.f;          // Phasenfehler fuer Through-Zero-Quadratur
	int tzCounter = 0;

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

	float oscFrequency(const FsInput& in) {
		float f = F_MIN * std::pow(F_KNOB_RATIO, in.freqKnob);
		f += in.ctrlV * in.ctrlAtt * CTRL_HZ_PER_V;
		f += fmHp.process(in.modV) * in.fmDepth * FM_HZ_PER_V;
		if (!throughZero && f < F_MIN) f = F_MIN;
		// Obergrenze: weit unter Nyquist der internen Rate
		float fMax = 0.25f * fs;
		if (f > fMax) f = fMax;
		if (f < -fMax) f = -fMax;
		return f;
	}

	void process(const FsInput& fi, FsOutput& fo) {
		// --- Oszillator ---
		float f = oscFrequency(fi);
		phase += (double) f / fs;
		phase -= std::floor(phase);
		float th = (float)(2.0 * PI_D * phase);
		float s = LEVEL * std::sin(th);
		fo.refOut = s;
		fo.refFreq = f;

		// --- Frequenzschieber ---
		float iS, qS;
		sigDome.process(sigHp.process(fi.sig), iS, qS);

		float iR, qR;
		if (fi.useExtRef) {
			refDome.process(refHp.process(fi.refExt), iR, qR);
		}
		else if (!throughZero) {
			// wie Original: interner Sinus laeuft durch das eigene Dome-Netzwerk
			refDome.process(s, iR, qR);
		}
		else {
			// Through-Zero: Quadratur direkt aus der Phase, damit sich die
			// Richtung bei negativer Frequenz umkehrt. Der stationaere
			// Phasenfehler d des gewaehlten Netzwerks wird nachgebildet:
			// stationaer gilt I = cos(th + phB), Q = sin(th + phB - d).
			if (tzCounter-- <= 0) {
				tzCounter = 32;
				tzError = domePhaseError(mode, f);
			}
			iR = LEVEL * std::cos(th);
			qR = LEVEL * std::sin(th - tzError);
		}
		fo.sum = (iS * iR - qS * qR) / LEVEL;
		fo.diff = (iS * iR + qS * qR) / LEVEL;
	}
};

// Balanced Modulator eines Kanals auf der Basisrate (keine Phasennetzwerke,
// kein Oversampling noetig).
struct BalancedMod {
	bool normalled = true;      // BM REF leer -> interner Oszillator (Weg A)
	VactrolLag vacRing, vacDry; // zwei gegenlaeufige Vactrols

	void setSampleRate(float rate) {
		vacRing.setSampleRate(rate);
		vacDry.setSampleRate(rate);
	}

	void process(const BmInput& bi, float internalRef, BmOutput& bo) {
		float ref = bi.refPatched ? bi.refExt : (normalled ? internalRef : 0.f);
		bo.ring = bi.sig * ref / AsdrubaleCore::LEVEL;
		float m = bi.amount + bi.ctrlV * bi.ctrlAtt / 10.f;
		if (m < 0.f) m = 0.f;
		if (m > 1.f) m = 1.f;
		float gRing = vacRing.process(m);
		float gDry = vacDry.process(1.f - m);
		bo.var = gDry * bi.sig + gRing * bo.ring;
	}
};

// Kompletter Kanal auf der Basisrate: Oversampling des Frequenzschiebers
// (Signal und externe Referenz hoch, SUM/DIFF wieder herunter) plus
// Balanced Modulator. Das ist die Einheit, die das Modul pro Kanal nutzt.
struct AsdrubaleVoice {
	AsdrubaleCore core;
	BalancedMod bm;
	Upsampler2 upSig, upRef;
	Decimator2 dnSum, dnDiff;
	int os = 2;

	void setSampleRate(float baseRate) {
		os = internalOversampling(baseRate);
		core.setSampleRate(baseRate * os);
		bm.setSampleRate(baseRate);
		upSig.reset(); upRef.reset(); dnSum.reset(); dnDiff.reset();
	}

	void process(const FsInput& fiBase, FsOutput& fo, const BmInput& bi, BmOutput& bo) {
		if (os == 1) {
			core.process(fiBase, fo);
		}
		else {
			float s0, s1, r0 = 0.f, r1 = 0.f;
			upSig.process(fiBase.sig, s0, s1);
			if (fiBase.useExtRef) upRef.process(fiBase.refExt, r0, r1);
			FsInput fi = fiBase;
			FsOutput o0, o1;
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

} // namespace asdrubale_ref
