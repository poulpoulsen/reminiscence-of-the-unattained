// test_asdrubale_simd.cpp – Gleichheits- und Lasttest der SIMD-Engine
//
// Vergleicht drei Fassungen ueber 16 Kanaele mit unterschiedlichen Einstellungen:
//   REF    = alte skalare Engine (tests/ref/FreqShiftCoreRef.hpp, Stand vor SIMD)
//   SKALAR = neue Engine mit T = float      (16 Voices)
//   SIMD   = neue Engine mit T = float_4    (4 Voice-Gruppen)
// und misst die Rechenzeit von REF gegen SIMD.
//
// REF<->SKALAR wird nur ohne MOD und ohne Through-Zero verglichen: Die alte
// Engine kennt weder die MOD-Kennlinie (2026-12-06) noch den knackfreien
// Through-Zero-Pfad (2026-12-06: Phasenfehler-Tabelle, 1 ms Glaettung,
// Ausblenden unter 3 Hz, siehe tests/test_asdrubale_tz.cpp). SKALAR<->SIMD
// bleibt in allen Kombinationen bitgleich.
//
// Bauen (braucht nur die Header aus dem Rack-SDK, nichts wird gelinkt),
// eine Zeile, aus dem Plugin-Ordner aufrufen:
//   g++ -std=c++11 -O3 -march=nehalem -I src -I tests
//       -I ~/vcvrack-sdk/Rack-SDK/include -I ~/vcvrack-sdk/Rack-SDK/dep/include
//       tests/test_asdrubale_simd.cpp -o build/test_asdrubale_simd
//
// Erwartung: alle drei Fassungen BITGLEICH (Abweichung 0). Deshalb hier ohne
// -funsafe-math-optimizations: Mit dieser Rack-Option ordnet der Compiler
// Rechnungen je nach Umgebung leicht anders, die Oszillatorfrequenz weicht
// dann im letzten Bit ab (ca. 1e-7 relativ) und die Phase driftet langsam
// auseinander – auch die alte Engine gegen sich selbst (einige mV nach 1 s,
// unhoerbar). Fuer die Lastmessung kann die Option dazu (-DTOL=0.02 setzt
// dann eine passende Toleranz).

#include <cstdio>
#include <cmath>
#include <chrono>
#include <string>
#include <simd/Vector.hpp>
#include "FreqShiftCore.hpp"
#include "ref/FreqShiftCoreRef.hpp"

using rack::simd::float_4;
namespace A = asdrubale;
namespace R = asdrubale_ref;

static const int NCH = 16;
static const double TWO_PI = 6.283185307179586;
#ifndef TOL
#define TOL 0.0   // bitgleich
#endif

// Einstellungen und Eingangssignale pro Kanal
struct ChanSetup {
	float freqKnob, ctrlAtt, fmDepth, bmAmount, bmCtrlAtt;
	bool useExt;
	float fSig, fRef, fCtrl, fMod, fBmSig, fBmRef, fBmCtrl;   // Hz
};

static ChanSetup setupFor(int c) {
	ChanSetup s;
	s.freqKnob = 0.05f + 0.06f * c;               // ca. 1,4 Hz .. 500 Hz
	s.ctrlAtt = (c % 3 == 0) ? 0.f : ((c % 2) ? 0.7f : -0.5f);
	s.fmDepth = (c % 4) * 0.3f;
	s.bmAmount = (c % 5) * 0.25f;
	s.bmCtrlAtt = (c % 2) ? 1.f : -1.f;
	s.useExt = (c % 3 == 1);
	s.fSig = 220.f + 97.f * c;
	s.fRef = 33.f + 41.f * c;
	s.fCtrl = 0.3f + 0.1f * c;
	s.fMod = 3.f + 1.7f * c;
	s.fBmSig = 440.f + 13.f * c;
	s.fBmRef = 70.f + 9.f * c;
	s.fBmCtrl = 1.f + 0.5f * c;
	return s;
}

struct Global {
	A::PhaseMode mode;
	bool throughZero, normalled, bmRefPatched;
	bool withMod;   // MOD (fmDirectHz) aktiv: dann nur SKALAR<->SIMD, die alte
	                // Engine kennt die neue MOD-Kennlinie nicht (2026-12-06)
};

// Vergleich mit der alten Engine sinnvoll? Nicht mit MOD und nicht mit
// Through-Zero (dort rechnet die neue Engine seit 2026-12-06 bewusst anders).
static bool refComparable(const Global& g) {
	return !g.withMod && !g.throughZero;
}

// Eingangswerte eines Kanals zum Zeitpunkt n (skalar). knobJump: REFERENCE
// springt nach der Haelfte, um den pow()-Zwischenspeicher zu pruefen.
static void inputsAt(int c, long n, float rate, long nTotal,
                     A::FsInput& fi, A::BmInput& bi, bool bmRefPatched, bool withMod) {
	ChanSetup s = setupFor(c);
	double t = n / (double) rate;
	fi.sig = (float)(5.0 * std::sin(TWO_PI * s.fSig * t));
	fi.refExt = (float)(5.0 * std::sin(TWO_PI * s.fRef * t));
	fi.useExtRef = s.useExt;
	fi.freqKnob = (n < nTotal / 2) ? s.freqKnob : 1.f - s.freqKnob;
	fi.ctrlV = (float)(3.0 * std::sin(TWO_PI * s.fCtrl * t));
	fi.ctrlAtt = s.ctrlAtt;
	// wie im Modul: 1 kHz * (V / 5 V)^3 * Regler^3
	float x = (float)(std::sin(TWO_PI * s.fMod * t));
	fi.fmDirectHz = withMod ? 1000.f * x * x * x * (s.fmDepth * s.fmDepth * s.fmDepth) : 0.f;
	bi.sig = (float)(5.0 * std::sin(TWO_PI * s.fBmSig * t));
	bi.refExt = (float)(5.0 * std::sin(TWO_PI * s.fBmRef * t));
	bi.refPatched = bmRefPatched;
	bi.amount = s.bmAmount;
	bi.ctrlV = (float)(5.0 + 5.0 * std::sin(TWO_PI * s.fBmCtrl * t));
	bi.ctrlAtt = s.bmCtrlAtt;
}

template <typename Dst>
static void copyIn(const A::FsInput& a, const A::BmInput& b, Dst& fi, R::BmInput& bi) {
	fi.sig = a.sig; fi.refExt = a.refExt; fi.useExtRef = a.useExtRef; fi.freqKnob = a.freqKnob;
	fi.ctrlV = a.ctrlV; fi.ctrlAtt = a.ctrlAtt; fi.modV = 0.f; fi.fmDepth = 0.f;   // alte Engine ohne MOD
	bi.sig = b.sig; bi.refExt = b.refExt; bi.refPatched = b.refPatched; bi.amount = b.amount;
	bi.ctrlV = b.ctrlV; bi.ctrlAtt = b.ctrlAtt;
}

// Ergebnis: groesste Abweichung REF<->SKALAR und SKALAR<->SIMD ueber alle
// Ausgaenge, Kanaele und Samples
struct Diff { double refScalar = 0.0, scalarSimd = 0.0, peak = 0.0; };

static Diff compare(float rate, const Global& g, long nSamples) {
	R::AsdrubaleVoice ref[NCH];
	A::AsdrubaleVoice sca[NCH];
	A::AsdrubaleVoiceT<float_4> vec[NCH / 4];
	for (int c = 0; c < NCH; c++) {
		ref[c].core.mode = (R::PhaseMode) g.mode;
		ref[c].core.throughZero = g.throughZero;
		ref[c].bm.normalled = g.normalled;
		ref[c].setSampleRate(rate);
		sca[c].core.mode = g.mode;
		sca[c].core.throughZero = g.throughZero;
		sca[c].bm.normalled = g.normalled;
		sca[c].setSampleRate(rate);
	}
	for (int k = 0; k < NCH / 4; k++) {
		vec[k].core.mode = g.mode;
		vec[k].core.throughZero = g.throughZero;
		vec[k].bm.normalled = g.normalled;
		vec[k].setSampleRate(rate);
	}

	Diff d;
	for (long n = 0; n < nSamples; n++) {
		float outRef[NCH][5], outSca[NCH][5];
		A::FsInputT<float_4> fv[NCH / 4];
		A::BmInputT<float_4> bv[NCH / 4];
		for (int c = 0; c < NCH; c++) {
			A::FsInput fi; A::BmInput bi;
			inputsAt(c, n, rate, nSamples, fi, bi, g.bmRefPatched, g.withMod);

			R::FsInput rfi; R::BmInput rbi; R::FsOutput rfo; R::BmOutput rbo;
			copyIn(fi, bi, rfi, rbi);
			ref[c].process(rfi, rfo, rbi, rbo);
			float r5[5] = {rfo.diff, rfo.sum, rfo.refOut, rbo.ring, rbo.var};

			A::FsOutput fo; A::BmOutput bo;
			sca[c].process(fi, fo, bi, bo);
			float s5[5] = {fo.diff, fo.sum, fo.refOut, bo.ring, bo.var};
			for (int o = 0; o < 5; o++) { outRef[c][o] = r5[o]; outSca[c][o] = s5[o]; }

			// in die Vektor-Eingaenge einsortieren
			int k = c / 4, l = c % 4;
			fv[k].sig.s[l] = fi.sig; fv[k].refExt.s[l] = fi.refExt;
			fv[k].freqKnob.s[l] = fi.freqKnob; fv[k].ctrlV.s[l] = fi.ctrlV;
			fv[k].ctrlAtt.s[l] = fi.ctrlAtt; fv[k].fmDirectHz.s[l] = fi.fmDirectHz;
			bv[k].sig.s[l] = bi.sig; bv[k].refExt.s[l] = bi.refExt; bv[k].refPatched = bi.refPatched;
			bv[k].amount.s[l] = bi.amount; bv[k].ctrlV.s[l] = bi.ctrlV; bv[k].ctrlAtt.s[l] = bi.ctrlAtt;
		}
		for (int k = 0; k < NCH / 4; k++) {
			// Maske wie im Modul: Vergleich liefert alle Bits gesetzt / keins
			float_4 sw(setupFor(4 * k).useExt ? 1.f : 0.f, setupFor(4 * k + 1).useExt ? 1.f : 0.f,
			           setupFor(4 * k + 2).useExt ? 1.f : 0.f, setupFor(4 * k + 3).useExt ? 1.f : 0.f);
			fv[k].useExtRef = sw > float_4(0.5f);
			A::FsOutputT<float_4> fo; A::BmOutputT<float_4> bo;
			vec[k].process(fv[k], fo, bv[k], bo);
			for (int l = 0; l < 4; l++) {
				int c = 4 * k + l;
				float v5[5] = {fo.diff.s[l], fo.sum.s[l], fo.refOut.s[l], bo.ring.s[l], bo.var.s[l]};
				for (int o = 0; o < 5; o++) {
					d.refScalar = std::fmax(d.refScalar, std::fabs(outRef[c][o] - outSca[c][o]));
					d.scalarSimd = std::fmax(d.scalarSimd, std::fabs(outSca[c][o] - v5[o]));
					d.peak = std::fmax(d.peak, std::fabs(outRef[c][o]));
				}
			}
		}
	}
	return d;
}

// Rechenzeit fuer 16 Kanaele, Sekunden pro Sekunde Audio
template <typename Fn>
static double timeIt(Fn fn, float rate, long nSamples) {
	auto t0 = std::chrono::steady_clock::now();
	fn(nSamples);
	auto t1 = std::chrono::steady_clock::now();
	double sec = std::chrono::duration<double>(t1 - t0).count();
	return sec / (nSamples / (double) rate);
}

static volatile float sink;

static std::string string_f(double v) {
	char b[32];
	std::snprintf(b, sizeof(b), "%.2e", v);
	return b;
}

int main() {
	int fails = 0;
	const float rates[2] = {44100.f, 96000.f};
	printf("Gleichheit (max. Abweichung in V, 16 Kanaele, 1 s Audio):\n");
	for (float rate : rates) {
		for (int mode = 0; mode < 2; mode++)
		for (int tz = 0; tz < 2; tz++)
		for (int norm = 0; norm < 2; norm++)
		for (int patched = 0; patched < 2; patched++)
		for (int mod = 0; mod < 2; mod++) {
			Global g = {(A::PhaseMode) mode, tz != 0, norm != 0, patched != 0, mod != 0};
			Diff d = compare(rate, g, (long) rate);
			const bool withRef = refComparable(g);
			bool ok = (!withRef || d.refScalar <= TOL) && d.scalarSimd <= TOL;
			if (!ok) fails++;
			printf("  %6.0f Hz %-6s TZ %d norm %d bmRef %d MOD %d: REF-SKALAR %s  SKALAR-SIMD %.2e  (Spitze %.2f V) %s\n",
			       rate, mode ? "Ideal" : "Analog", tz, norm, patched, mod,
			       withRef ? string_f(d.refScalar).c_str() : "   (entf.)", d.scalarSimd, d.peak, ok ? "ok" : "FEHLER");
		}
	}

	printf("\nRechenzeit 16 Kanaele (Anteil eines Kerns):\n");
	for (float rate : rates)
	for (int mode = 0; mode < 2; mode++) {
		long N = (long) rate * 5;
		R::AsdrubaleVoice ref[NCH];
		A::AsdrubaleVoiceT<float_4> vec[NCH / 4];
		for (int c = 0; c < NCH; c++) { ref[c].core.mode = (R::PhaseMode) mode; ref[c].setSampleRate(rate); }
		for (int k = 0; k < NCH / 4; k++) { vec[k].core.mode = (A::PhaseMode) mode; vec[k].setSampleRate(rate); }
		double tRef = timeIt([&](long n) {
			R::FsInput fi; R::BmInput bi; R::FsOutput fo; R::BmOutput bo;
			float acc = 0.f;
			for (long i = 0; i < n; i++) {
				fi.sig = (float)((i % 200) - 100) * 0.05f;
				bi.sig = fi.sig;
				for (int c = 0; c < NCH; c++) { ref[c].process(fi, fo, bi, bo); acc += fo.sum + bo.var; }
			}
			sink = acc;
		}, rate, N);
		double tVec = timeIt([&](long n) {
			A::FsInputT<float_4> fi; A::BmInputT<float_4> bi; A::FsOutputT<float_4> fo; A::BmOutputT<float_4> bo;
			float_4 acc = 0.f;
			for (long i = 0; i < n; i++) {
				fi.sig = (float)((i % 200) - 100) * 0.05f;
				bi.sig = fi.sig;
				for (int k = 0; k < NCH / 4; k++) { vec[k].process(fi, fo, bi, bo); acc += fo.sum + bo.var; }
			}
			sink = acc.s[0];
		}, rate, N);
		printf("  %6.0f Hz %-6s: REF %5.1f %%   SIMD %5.1f %%   Faktor %.1f\n",
		       rate, mode ? "Ideal" : "Analog", 100.0 * tRef, 100.0 * tVec, tRef / tVec);
	}

	printf("\n%s\n", fails ? "FEHLER" : "Alle Gleichheitstests bestanden.");
	return fails ? 1 : 0;
}
