// test_asdrubale_core.cpp – Standalone-Tests für FreqShiftCore.hpp
//
// Bauen und starten (ohne Rack-SDK), im Verzeichnis tests/:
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

static const float FS_INT = 88200.f;   // interne Rate bei 44,1 kHz Host + 2x Oversampling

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

// --- Test 1: Phasendifferenz der Netzwerke (interne Rate) -------------------
static void testPhaseNetworks() {
	DomePair dp;
	double maxDevAnalog = 0, maxErrAnalog = 0, maxErrIdeal = 0;

	dp.configure(PHASE_ANALOG, FS_INT);
	for (double f = 20; f <= 20000; f *= 1.02) {
		double dig = wrapDeg(chainPhase(dp.chainB, dp.nB, f, FS_INT) - chainPhase(dp.chainA, dp.nA, f, FS_INT));
		double ana = wrapDeg(analogPhase(ANALOG_POLES_B, ANALOG_N_B, f) - analogPhase(ANALOG_POLES_A, ANALOG_N_A, f));
		maxDevAnalog = std::fmax(maxDevAnalog, std::fabs(dig - ana));
		maxErrAnalog = std::fmax(maxErrAnalog, std::fabs(dig - 90.0));
	}
	dp.configure(PHASE_IDEAL, FS_INT);
	for (double f = 5; f <= 20000; f *= 1.02) {
		double dig = wrapDeg(chainPhase(dp.chainB, dp.nB, f, FS_INT) - chainPhase(dp.chainA, dp.nA, f, FS_INT));
		maxErrIdeal = std::fmax(maxErrIdeal, std::fabs(dig - 90.0));
	}
	std::printf("Test 1: Analog: Abweichung zum Original max %.2f°, Fehler zu 90° max %.2f°\n", maxDevAnalog, maxErrAnalog);
	std::printf("        Ideal:  Fehler zu 90° max %.3f° (5 Hz – 20 kHz)\n", maxErrIdeal);
	assert(maxDevAnalog < 2.5);    // digital bleibt nah am analogen Original
	assert(maxErrAnalog < 11.0);   // Original: ca. ±9,7°
	assert(maxErrIdeal < 0.1);
}

// Kompletten Kanal (Basisrate inkl. Oversampling) laufen lassen,
// SUM und DIFF aufzeichnen (1 s einschwingen, 1 s messen)
static void runShifter(float baseRate, PhaseMode mode, bool tz, float sigHz, float knob, float ctrlV, float ctrlAtt,
                       std::vector<float>& sum, std::vector<float>& diff) {
	AsdrubaleVoice v;
	v.core.throughZero = tz;
	v.core.mode = mode;
	v.setSampleRate(baseRate);
	FsInput fi; FsOutput fo; BmInput bi; BmOutput bo;
	fi.freqKnob = knob;
	fi.ctrlV = ctrlV;
	fi.ctrlAtt = ctrlAtt;
	int n = (int) baseRate;
	sum.clear(); diff.clear();
	for (int i = 0; i < 2 * n; i++) {
		fi.sig = 5.f * (float) std::sin(2.0 * PI_D * sigHz * i / baseRate);
		v.process(fi, fo, bi, bo);
		if (i >= n) { sum.push_back(fo.sum); diff.push_back(fo.diff); }
	}
}

// --- Test 2: Seitenbandunterdrückung (Sinus, Verschiebung 100 Hz) ----------
static void testSideband() {
	const float knob100 = 2.f / 3.f;    // 1000^(2/3) = 100 Hz
	const float rates[2] = {44100.f, 96000.f};
	std::vector<float> sum, diff;
	for (int r = 0; r < 2; r++) {
		for (int m = 0; m < 2; m++) {
			PhaseMode mode = m ? PHASE_IDEAL : PHASE_ANALOG;
			runShifter(rates[r], mode, false, 1000.f, knob100, 0.f, 0.f, sum, diff);
			double sUp = toneLevel(sum, 1100, rates[r]), sDn = toneLevel(sum, 900, rates[r]);
			double dUp = toneLevel(diff, 1100, rates[r]), dDn = toneLevel(diff, 900, rates[r]);
			std::printf("Test 2 (%5.1f kHz, %s): SUM %.3f V, Rest %.1f dB;  DIFF %.3f V, Rest %.1f dB\n",
			            rates[r] / 1000.f, m ? "Ideal " : "Analog", sUp, db(sUp, sDn), dDn, db(dDn, dUp));
			assert(sUp > 4.5 && sUp < 5.5);       // 5 V x 5 V / 5 V = 5 V
			assert(dDn > 4.5 && dDn < 5.5);
			double minDb = m ? 60.0 : 15.0;
			assert(db(sUp, sDn) > minDb);
			assert(db(dDn, dUp) > minDb);
		}
	}
	// hohe Frequenz: 15 kHz um 100 Hz, Ideal bei 44,1 kHz
	runShifter(44100.f, PHASE_IDEAL, false, 15000.f, knob100, 0.f, 0.f, sum, diff);
	double up = toneLevel(sum, 15100, 44100), dn = toneLevel(sum, 14900, 44100);
	std::printf("Test 2 (15 kHz, Ideal, 44,1 kHz): SUM %.3f V, Rest %.1f dB\n", up, db(up, dn));
	assert(up > 4.5 && db(up, dn) > 60.0);
}

// --- Test 3: Through-Zero kehrt die Richtung um ----------------------------
static void testThroughZero() {
	// Regler auf 1 Hz, CTRL -1,01 V bei Att +1 -> f = 1 - 101 = -100 Hz
	std::vector<float> sum, diff;
	runShifter(44100.f, PHASE_IDEAL, true, 1000.f, 0.f, -1.01f, 1.f, sum, diff);
	double up = toneLevel(sum, 1100, 44100), dn = toneLevel(sum, 900, 44100);
	std::printf("Test 3: Through-Zero, f = -100 Hz, Ideal: SUM 900 Hz %.3f V, Rest %.1f dB\n", dn, db(dn, up));
	assert(dn > 4.5 && db(dn, up) > 60.0);

	runShifter(44100.f, PHASE_ANALOG, true, 1000.f, 0.f, -1.01f, 1.f, sum, diff);
	up = toneLevel(sum, 1100, 44100); dn = toneLevel(sum, 900, 44100);
	std::printf("        Analog: SUM 900 Hz %.3f V, Rest %.1f dB\n", dn, db(dn, up));
	assert(db(dn, up) > 15.0);

	// ohne Through-Zero: Untergrenze 1 Hz
	AsdrubaleCore core;
	core.setSampleRate(FS_INT);
	FsInput fi; FsOutput fo;
	fi.freqKnob = 0.f; fi.ctrlV = -10.f; fi.ctrlAtt = 1.f;
	core.process(fi, fo);
	assert(std::fabs(fo.refFreq - 1.f) < 1e-4f);
	std::printf("Test 3: Untergrenze ohne Through-Zero ok\n");
}

// --- Test 4: exponentieller Regler -------------------------------------------
static void testKnob() {
	AsdrubaleCore core;
	core.setSampleRate(FS_INT);
	FsInput fi; FsOutput fo;
	const float knobs[3] = {0.f, 0.5f, 1.f};
	const float expect[3] = {1.f, 31.6228f, 1000.f};
	for (int i = 0; i < 3; i++) {
		fi.freqKnob = knobs[i];
		core.process(fi, fo);
		assert(std::fabs(fo.refFreq - expect[i]) < 0.01f * expect[i]);
	}
	// CTRL: +2 V bei Att +1 auf 100 Hz -> 300 Hz
	fi.freqKnob = 2.f / 3.f; fi.ctrlV = 2.f; fi.ctrlAtt = 1.f;
	core.process(fi, fo);
	assert(std::fabs(fo.refFreq - 300.f) < 0.5f);
	std::printf("Test 4: Regler 1 Hz / 31,6 Hz / 1 kHz und CTRL 100 Hz/V ok\n");
}

// --- Test 5: MOD gleichspannungsgekoppelt (seit 2026-12-06) ----------------
// Die kubische Formung macht das Modul; die Engine addiert fmDirectHz direkt
// und ohne Hochpass: eine konstante Verschiebung bleibt stehen.
static void testFmDcCoupling() {
	AsdrubaleCore core;
	core.setSampleRate(FS_INT);
	FsInput fi; FsOutput fo;
	fi.freqKnob = 2.f / 3.f; fi.fmDirectHz = 125.f;   // entspricht 2,5 V bei FM 100 %
	core.process(fi, fo);
	float first = fo.refFreq;
	for (int i = 0; i < (int)(3 * FS_INT); i++) core.process(fi, fo);
	std::printf("Test 5: MOD-Gleichspannung: %.1f Hz, nach 3 s %.2f Hz\n", first, fo.refFreq);
	assert(std::fabs(first - 225.f) < 0.5f);          // 100 Hz + 125 Hz
	assert(std::fabs(fo.refFreq - 225.f) < 0.5f);     // bleibt stehen
}

// --- Test 6: Balanced Modulator ---------------------------------------------
static void testBalancedModulator() {
	const float FS = 44100.f;
	BalancedMod bm;
	bm.setSampleRate(FS);
	BmInput bi; BmOutput bo;

	// RING = sig * ref / 5
	bi.refPatched = true; bi.sig = 3.f; bi.refExt = -2.f;
	bm.process(bi, 0.f, bo);
	assert(std::fabs(bo.ring - (-1.2f)) < 1e-5f);

	// VAR nach Einschwingen: amount 0 -> Signal, amount 1 -> Ring
	bi.amount = 0.f;
	for (int i = 0; i < (int) FS; i++) bm.process(bi, 0.f, bo);
	assert(std::fabs(bo.var - bi.sig) < 1e-3f);
	bi.amount = 1.f;
	for (int i = 0; i < (int) FS; i++) bm.process(bi, 0.f, bo);
	assert(std::fabs(bo.var - bo.ring) < 1e-3f);

	// CTRL: 10 V bei MODULATION +1 und amount 0 -> voll Ring
	bi.amount = 0.f; bi.ctrlV = 10.f; bi.ctrlAtt = 1.f;
	for (int i = 0; i < (int) FS; i++) bm.process(bi, 0.f, bo);
	assert(std::fabs(bo.var - bo.ring) < 1e-3f);

	// Vactrol-Trägheit: zurück zum Signal ist langsam (tfall 50 ms)
	bi.ctrlV = 0.f;
	for (int i = 0; i < (int)(0.010f * FS); i++) bm.process(bi, 0.f, bo);
	assert(std::fabs(bo.var - bi.sig) > 0.1f);      // nach 10 ms noch nicht zurück

	// Weg A: BM REF leer -> interner Oszillator (über den kompletten Kanal)
	AsdrubaleVoice v;
	v.setSampleRate(FS);
	FsInput fi; FsOutput fo;
	fi.freqKnob = 2.f / 3.f;
	bi = BmInput(); bi.sig = 5.f;
	v.process(fi, fo, bi, bo);
	assert(std::fabs(bo.ring - fo.refOut) < 1e-5f);
	v.bm.normalled = false;
	v.process(fi, fo, bi, bo);
	assert(bo.ring == 0.f);
	std::printf("Test 6: Ring, VAR-Endpunkte, CTRL, Vactrol-Trägheit, Normalisierung ok\n");
}

// --- Test 7: Oversampling ----------------------------------------------------
static void testOversampling() {
	assert(internalOversampling(44100.f) == 2);
	assert(internalOversampling(48000.f) == 2);
	assert(internalOversampling(88200.f) == 1);
	assert(internalOversampling(96000.f) == 1);

	// Hoch- und wieder Heruntertasten: Pegel bleibt, keine Spiegelfrequenz
	const float FS = 44100.f;
	Upsampler2 up; Decimator2 dn;
	std::vector<float> outBase, outInt;
	for (int i = 0; i < 2 * (int) FS; i++) {
		float x = 5.f * (float) std::sin(2.0 * PI_D * 10000.0 * i / FS);
		float a, b;
		up.process(x, a, b);
		float y = dn.process(a, b);
		if (i >= (int) FS) {
			outBase.push_back(y);
			outInt.push_back(a);
			outInt.push_back(b);
		}
	}
	double lvl = toneLevel(outBase, 10000, FS);
	double img = toneLevel(outInt, FS - 10000, 2 * FS);   // Spiegel bei 34,1 kHz
	double sig = toneLevel(outInt, 10000, 2 * FS);
	std::printf("Test 7: 10 kHz hoch/runter %.4f V, Spiegelfrequenz 34,1 kHz %.1f dB\n", lvl, db(img, sig));
	assert(std::fabs(lvl - 5.0) < 0.01);
	assert(db(img, sig) < -60.0);
	std::printf("Test 7: Oversampling ok\n");
}

int main() {
	setvbuf(stdout, NULL, _IONBF, 0);   // Ausgabe sofort, auch wenn ein assert abbricht
	testPhaseNetworks();
	testSideband();
	testThroughZero();
	testKnob();
	testFmDcCoupling();
	testBalancedModulator();
	testOversampling();
	std::printf("Alle Tests bestanden.\n");
	return 0;
}
