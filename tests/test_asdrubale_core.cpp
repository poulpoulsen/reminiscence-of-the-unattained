// test_asdrubale_core.cpp – Standalone-Tests für FreqShiftCore.hpp
//
// Bauen und starten (ohne Rack-SDK):
//   g++ -std=c++11 -O2 -Wall -Wextra -I../src test_asdrubale_core.cpp -o test_asdrubale_core
//   ./test_asdrubale_core
//
// Liegt bewusst in tests/ (nicht src/), weil das Makefile alles unter
// src/*.cpp ins Plugin linkt.

#include "FreqShiftCore.hpp"
#include <cassert>
#include <complex>
#include <cstdio>
#include <cmath>
#include <vector>

using namespace asdrubale;

static const float FS = 88200.f;   // interne Rate bei 44,1 kHz Host + 2x Oversampling

// Pegel einer Frequenz im Signal (Goertzel, Amplitude in V)
static double toneLevel(const std::vector<float>& x, double freq, double fs) {
	double w = 2.0 * PI_D * freq / fs;
	double c = 2.0 * std::cos(w);
	double s1 = 0, s2 = 0;
	for (float v : x) {
		double s0 = v + c * s1 - s2;
		s2 = s1;
		s1 = s0;
	}
	double re = s1 - s2 * std::cos(w);
	double im = s2 * std::sin(w);
	return 2.0 * std::sqrt(re * re + im * im) / x.size();
}

static double db(double a, double b) { return 20.0 * std::log10(a / b); }

// Frequenzgang-Phase einer Kette (digital) bei Frequenz f
static double chainPhase(const Allpass1* ap, int n, double f, double fs) {
	std::complex<double> z = std::polar(1.0, -2.0 * PI_D * f / fs);
	double ph = 0.0;
	for (int i = 0; i < n; i++) {
		double a = ap[i].a;
		ph += std::arg((a + z) / (1.0 + a * z));
	}
	return ph;
}

static double analogPhase(const float* poles, int n, double f) {
	double ph = 0.0;
	for (int i = 0; i < n; i++) ph += -2.0 * std::atan(f / poles[i]);
	return ph;
}

static double wrapDeg(double rad) {
	double d = rad * 180.0 / PI_D;
	while (d > 180.0) d -= 360.0;
	while (d < -180.0) d += 360.0;
	return d;
}

// --- Test 1: Phasendifferenz der Netzwerke --------------------------------
static void testPhaseNetworks() {
	DomePair dp;
	double maxDevAnalog = 0, maxErrAnalog = 0, maxErrIdeal = 0;

	dp.configure(PHASE_ANALOG, FS);
	for (double f = 20; f <= 20000; f *= 1.02) {
		double dig = wrapDeg(chainPhase(dp.chainB, dp.nB, f, FS) - chainPhase(dp.chainA, dp.nA, f, FS));
		double ana = wrapDeg(analogPhase(ANALOG_POLES_B, ANALOG_N_B, f) - analogPhase(ANALOG_POLES_A, ANALOG_N_A, f));
		maxDevAnalog = std::fmax(maxDevAnalog, std::fabs(dig - ana));
		maxErrAnalog = std::fmax(maxErrAnalog, std::fabs(dig - 90.0));
	}
	dp.configure(PHASE_IDEAL, FS);
	for (double f = 5; f <= 20000; f *= 1.02) {
		double dig = wrapDeg(chainPhase(dp.chainB, dp.nB, f, FS) - chainPhase(dp.chainA, dp.nA, f, FS));
		maxErrIdeal = std::fmax(maxErrIdeal, std::fabs(dig - 90.0));
	}
	std::printf("Test 1: Analog: Abweichung zum Original max %.2f°, Fehler zu 90° max %.2f°\n", maxDevAnalog, maxErrAnalog);
	std::printf("        Ideal:  Fehler zu 90° max %.3f° (5 Hz – 20 kHz)\n", maxErrIdeal);
	assert(maxDevAnalog < 2.5);    // digital bleibt nah am analogen Original
	assert(maxErrAnalog < 11.0);   // Original: ca. ±9,7°
	assert(maxErrIdeal < 0.1);
}

// Hilfsfunktion: Frequenzschieber laufen lassen, SUM und DIFF aufzeichnen
static void runShifter(PhaseMode mode, bool tz, float sigHz, float knob, float ctrlV, float ctrlAtt,
                       std::vector<float>& sum, std::vector<float>& diff) {
	AsdrubaleCore core;
	core.throughZero = tz;
	core.setSampleRate(FS);
	core.setPhaseMode(mode);
	FsInput fi; FsOutput fo; BmInput bi; BmOutput bo;
	fi.freqKnob = knob;
	fi.ctrlV = ctrlV;
	fi.ctrlAtt = ctrlAtt;
	int settle = (int) FS, n = (int) FS;   // 1 s einschwingen, 1 s messen
	sum.clear(); diff.clear();
	for (int i = 0; i < settle + n; i++) {
		fi.sig = 5.f * std::sin(2.f * PI_F * sigHz * (float)((double) i / FS));
		core.process(fi, fo, bi, bo);
		if (i >= settle) { sum.push_back(fo.sum); diff.push_back(fo.diff); }
	}
}

// --- Test 2: Seitenbandunterdrückung (1 kHz Sinus, Verschiebung 100 Hz) ------
static void testSideband() {
	const float knob100 = 2.f / 3.f;    // 1000^(2/3) = 100 Hz
	std::vector<float> sum, diff;
	for (int m = 0; m < 2; m++) {
		PhaseMode mode = m ? PHASE_IDEAL : PHASE_ANALOG;
		runShifter(mode, false, 1000.f, knob100, 0.f, 0.f, sum, diff);
		double sUp = toneLevel(sum, 1100, FS), sDn = toneLevel(sum, 900, FS);
		double dUp = toneLevel(diff, 1100, FS), dDn = toneLevel(diff, 900, FS);
		std::printf("Test 2 (%s): SUM 1100 Hz %.3f V / 900 Hz %.4f V -> %.1f dB;  DIFF 900 Hz %.3f V / 1100 Hz %.4f V -> %.1f dB\n",
		            m ? "Ideal " : "Analog", sUp, sDn, db(sUp, sDn), dDn, dUp, db(dDn, dUp));
		assert(sUp > 4.5 && sUp < 5.5);       // 5 V x 5 V / 5 V = 5 V
		assert(dDn > 4.5 && dDn < 5.5);
		double minDb = m ? 60.0 : 15.0;
		assert(db(sUp, sDn) > minDb);
		assert(db(dDn, dUp) > minDb);
	}
}

// --- Test 3: Through-Zero kehrt die Richtung um ----------------------------
static void testThroughZero() {
	// Regler auf 1 Hz, CTRL -1,01 V bei Att +1 -> f = 1 - 101 = -100 Hz
	std::vector<float> sum, diff;
	runShifter(PHASE_IDEAL, true, 1000.f, 0.f, -1.01f, 1.f, sum, diff);
	double up = toneLevel(sum, 1100, FS), dn = toneLevel(sum, 900, FS);
	std::printf("Test 3: Through-Zero, f = -100 Hz: SUM 900 Hz %.3f V / 1100 Hz %.4f V\n", dn, up);
	assert(dn > 4.5 && db(dn, up) > 60.0);

	// ohne Through-Zero: Untergrenze 1 Hz
	AsdrubaleCore core;
	core.setSampleRate(FS);
	FsInput fi; FsOutput fo; BmInput bi; BmOutput bo;
	fi.freqKnob = 0.f; fi.ctrlV = -10.f; fi.ctrlAtt = 1.f;
	core.process(fi, fo, bi, bo);
	assert(std::fabs(fo.refFreq - 1.f) < 1e-4f);

	// gleiche Konfiguration im Analog-Modus mit TZ: Richtung ebenfalls umgekehrt
	runShifter(PHASE_ANALOG, true, 1000.f, 0.f, -1.01f, 1.f, sum, diff);
	up = toneLevel(sum, 1100, FS); dn = toneLevel(sum, 900, FS);
	std::printf("        Analog + TZ: SUM 900 Hz %.3f V / 1100 Hz %.4f V -> %.1f dB\n", dn, up, db(dn, up));
	assert(db(dn, up) > 15.0);
	std::printf("Test 3: Untergrenze ohne Through-Zero ok\n");
}

// --- Test 4: exponentieller Regler -------------------------------------------
static void testKnob() {
	AsdrubaleCore core;
	core.setSampleRate(FS);
	FsInput fi; FsOutput fo; BmInput bi; BmOutput bo;
	const float knobs[3] = {0.f, 0.5f, 1.f};
	const float expect[3] = {1.f, 31.6228f, 1000.f};
	for (int i = 0; i < 3; i++) {
		fi.freqKnob = knobs[i];
		core.process(fi, fo, bi, bo);
		assert(std::fabs(fo.refFreq - expect[i]) < 0.01f * expect[i]);
	}
	// CTRL: +2 V bei Att +1 auf 100 Hz -> 300 Hz
	fi.freqKnob = 2.f / 3.f; fi.ctrlV = 2.f; fi.ctrlAtt = 1.f;
	core.process(fi, fo, bi, bo);
	assert(std::fabs(fo.refFreq - 300.f) < 0.5f);
	std::printf("Test 4: Regler 1 Hz / 31,6 Hz / 1 kHz und CTRL 100 Hz/V ok\n");
}

// --- Test 5: FM wechselspannungsgekoppelt ----------------------------------
static void testFmAcCoupling() {
	AsdrubaleCore core;
	core.setSampleRate(FS);
	FsInput fi; FsOutput fo; BmInput bi; BmOutput bo;
	fi.freqKnob = 2.f / 3.f; fi.fmDepth = 1.f; fi.modV = 2.f;   // Gleichspannung
	core.process(fi, fo, bi, bo);
	float first = fo.refFreq;
	for (int i = 0; i < (int)(3 * FS); i++) core.process(fi, fo, bi, bo);
	std::printf("Test 5: FM-Gleichspannung: Sprung auf %.1f Hz, nach 3 s %.2f Hz\n", first, fo.refFreq);
	assert(first > 450.f);                          // 100 + 2 V * 200 Hz/V
	assert(std::fabs(fo.refFreq - 100.f) < 1.f);    // Gleichanteil ist abgeklungen
}

// --- Test 6: Balanced Modulator ---------------------------------------------
static void testBalancedModulator() {
	AsdrubaleCore core;
	core.setSampleRate(FS);
	FsInput fi; FsOutput fo; BmInput bi; BmOutput bo;

	// RING = sig * ref / 5
	bi.refPatched = true; bi.sig = 3.f; bi.refExt = -2.f;
	core.process(fi, fo, bi, bo);
	assert(std::fabs(bo.ring - (-1.2f)) < 1e-5f);

	// VAR nach Einschwingen: amount 0 -> Signal, amount 1 -> Ring
	bi.amount = 0.f;
	for (int i = 0; i < (int) FS; i++) core.process(fi, fo, bi, bo);
	assert(std::fabs(bo.var - bi.sig) < 1e-3f);
	bi.amount = 1.f;
	for (int i = 0; i < (int) FS; i++) core.process(fi, fo, bi, bo);
	assert(std::fabs(bo.var - bo.ring) < 1e-3f);

	// CTRL: 10 V bei MODULATION +1 und amount 0 -> voll Ring
	bi.amount = 0.f; bi.ctrlV = 10.f; bi.ctrlAtt = 1.f;
	for (int i = 0; i < (int) FS; i++) core.process(fi, fo, bi, bo);
	assert(std::fabs(bo.var - bo.ring) < 1e-3f);

	// Vactrol-Trägheit: Umschalten auf Ring ist schnell, zurück langsam
	bi.ctrlV = 0.f;
	for (int i = 0; i < (int)(0.010f * FS); i++) core.process(fi, fo, bi, bo);
	assert(std::fabs(bo.var - bi.sig) > 0.1f);      // nach 10 ms noch nicht zurück

	// Weg A: BM REF leer -> interner Oszillator
	core = AsdrubaleCore();
	core.setSampleRate(FS);
	bi = BmInput(); bi.sig = 5.f; fi.freqKnob = 2.f / 3.f;
	core.process(fi, fo, bi, bo);
	assert(std::fabs(bo.ring - fo.refOut) < 1e-5f);
	core.bmNormalled = false;
	core.process(fi, fo, bi, bo);
	assert(bo.ring == 0.f);
	std::printf("Test 6: Ring, VAR-Endpunkte, CTRL, Vactrol-Trägheit, Normalisierung ok\n");
}

// --- Test 7: interne Rate ---------------------------------------------------
static void testOversampling() {
	assert(internalOversampling(44100.f) == 2);
	assert(internalOversampling(48000.f) == 2);
	assert(internalOversampling(96000.f) == 1);
	assert(internalOversampling(192000.f) == 1);
	assert(internalOversampling(22050.f) == 4);
	std::printf("Test 7: Oversampling-Faktoren ok\n");
}

int main() {
	testPhaseNetworks();
	testSideband();
	testThroughZero();
	testKnob();
	testFmAcCoupling();
	testBalancedModulator();
	testOversampling();
	std::printf("Alle Tests bestanden.\n");
	return 0;
}
