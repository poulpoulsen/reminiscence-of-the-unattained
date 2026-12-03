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

namespace asdrubale {

static constexpr float PI_F = 3.14159265358979f;
static constexpr float TWO_PI_F = 6.28318530717959f;
// M_PI ist im C++-Standard nicht garantiert (Projektregel) – eigene Konstanten
static constexpr double PI_D = 3.14159265358979323846;

// Mindest-Rate, mit der die Phasennetzwerke laufen sollen
static constexpr float MIN_INTERNAL_RATE = 88000.f;

// Oversampling-Faktor, den das Modul für eine Host-Rate wählen soll
inline int internalOversampling(float hostRate) {
	int n = (int) std::ceil(MIN_INTERNAL_RATE / hostRate - 1e-3f);
	return n < 1 ? 1 : n;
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

// Vactrol-Näherung: asymmetrischer Tiefpass (schnell an, langsam aus).
// Platzhalter – soll später durch das Vactrol-Modell aus Anna-Maria ersetzt
// werden, sobald dessen Code vorliegt.
struct VactrolLag {
	float coefOn = 0.f, coefOff = 0.f;
	float g = 0.f;
	void setTimes(float onSec, float offSec, float fs) {
		coefOn = 1.f - std::exp(-1.f / (onSec * fs));
		coefOff = 1.f - std::exp(-1.f / (offSec * fs));
	}
	float process(float target) {
		float c = (target > g) ? coefOn : coefOff;
		g += c * (target - g);
		return g;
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
	float refFreq = 0.f;      // aktuelle Oszillatorfrequenz [Hz] (für Tests/Anzeige)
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
	bool bmNormalled = true;

	DomePair sigDome, refDome;
	DcBlock1 sigHp, refHp, fmHp;
	float phase = 0.f;            // Oszillatorphase 0..1
	float tzError = 0.f;          // Phasenfehler für Through-Zero-Quadratur
	int tzCounter = 0;
	VactrolLag vacRing, vacDry;   // zwei gegenläufige Vactrols

	void setSampleRate(float rate) {
		fs = rate;
		sigDome.configure(mode, fs);
		refDome.configure(mode, fs);
		sigHp.setCutoff(IN_HP_HZ, fs);
		refHp.setCutoff(IN_HP_HZ, fs);
		fmHp.setCutoff(FM_HP_HZ, fs);
		// VTL-Typ: ca. 2,5 ms an, ca. 35 ms aus (Datenblattgrößenordnung)
		vacRing.setTimes(0.0025f, 0.035f, fs);
		vacDry.setTimes(0.0025f, 0.035f, fs);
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

	// Ein Sample beider Sektionen. Der Oszillator gehört zum Frequenzschieber,
	// der Balanced Modulator nutzt ihn bei leerem BM REF (Weg A).
	void process(const FsInput& fi, FsOutput& fo, const BmInput& bi, BmOutput& bo) {
		// --- Oszillator ---
		float f = oscFrequency(fi);
		phase += f / fs;
		phase -= std::floor(phase);
		float s = LEVEL * std::sin(TWO_PI_F * phase);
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
			// wie Original: interner Sinus läuft durch das eigene Dome-Netzwerk
			refDome.process(s, iR, qR);
		}
		else {
			// Through-Zero: Quadratur direkt aus der Phase, damit sich die
			// Richtung bei negativer Frequenz umkehrt. Der stationäre
			// Phasenfehler d des gewählten Netzwerks wird nachgebildet:
			// stationär gilt I = cos(th + phB), Q = sin(th + phB - d).
			if (tzCounter-- <= 0) {
				tzCounter = 32;
				tzError = domePhaseError(mode, f);
			}
			float th = TWO_PI_F * phase;
			iR = LEVEL * std::cos(th);
			qR = LEVEL * std::sin(th - tzError);
		}
		fo.sum = (iS * iR - qS * qR) / LEVEL;
		fo.diff = (iS * iR + qS * qR) / LEVEL;

		// --- Balanced Modulator ---
		float ref = bi.refPatched ? bi.refExt : (bmNormalled ? s : 0.f);
		bo.ring = bi.sig * ref / LEVEL;
		float m = bi.amount + bi.ctrlV * bi.ctrlAtt / 10.f;
		if (m < 0.f) m = 0.f;
		if (m > 1.f) m = 1.f;
		float gRing = vacRing.process(m);
		float gDry = vacDry.process(1.f - m);
		bo.var = gDry * bi.sig + gRing * bo.ring;
	}
};

} // namespace asdrubale
