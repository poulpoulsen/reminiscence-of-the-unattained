// test_asdrubale_tz.cpp – Knacken bei Through-Zero (2026-12-06)
//
// Bauen und starten (aus dem Plugin-Ordner):
//   g++ -std=c++11 -O2 -Wall -Wextra -Isrc tests/test_asdrubale_tz.cpp -o /tmp/test_asdrubale_tz && /tmp/test_asdrubale_tz
//
// Prueft:
//   1. Die Tabelle des Phasenfehlers stimmt mit domePhaseError() ueberein,
//      gewichtet mit dem Ausblenden unter 3 Hz (w = x/(1+x), x = (f/3 Hz)^2).
//   2. Kein Knacken beim Durchgang durch 0 Hz: langsamer und schneller LFO an
//      MOD, beide Phasennetzwerke, kompletter Kanal mit Oversampling bei
//      44,1 kHz. Knack-Mass = groesste zweite Differenz von SUM und DIFF.
//      Ein sauberer Sinus von 2 kHz mit 5 V hat bei 44,1 kHz eine zweite
//      Differenz von ca. 0,41 V; Grenze 0,5 V. Die alte Engine (Fehler alle
//      32 Samples) lag hier bei mehreren Volt.
//   3. Stationaer: bei konstanter Frequenz laeuft der geglaettete Fehler
//      auf den Tabellenwert (bei 100 Hz praktisch domePhaseError()).
//   4. Feineres Knack-Mass (Rack-Test 2026-12-06: Knacken leiser, aber noch
//      hoerbar; Ursache Knick des Fehlers bei 0 Hz): Energie oberhalb 8 kHz
//      (Hochpass 8. Ordnung) in 5-ms-Fenstern nahe 0 Hz. Das Signal reicht
//      bis 2 kHz, oberhalb 8 kHz liegt nur, was beim Nulldurchgang entsteht.
//      Analog: Grenze -70 dBV, vorher -50 ... -66 dBV, jetzt -74 ... -98 dBV
//      (der Rest bei 20 Hz entsteht, weil der Analog-Fehler mit der Frequenz
//      mitwandert). Ideal: Grenze -85 dBV, vorher -51 ... -73 dBV, jetzt
//      -90 ... -110 dBV.
#include <cassert>
#include <cmath>
#include <cstdio>
#include "FreqShiftCore.hpp"

using namespace asdrubale;

// 1. Tabelle gegen die direkte Formel
static void testTabelle() {
	for (int m = 0; m < 2; m++) {
		PhaseMode mode = (PhaseMode) m;
		double maxAbw = 0.0;
		for (int i = 0; i <= 2000; i++) {
			// 0,01 Hz .. 40 kHz logarithmisch
			float f = (float) std::pow(10.0, -2.0 + 6.6 * i / 2000.0);
			double a = DomeErrorTable::get(mode).lookup(f);
			double x = (f / 3.0) * (f / 3.0);
			double b = domePhaseError(mode, f) * x / (1.0 + x);
			double d = a - b;
			while (d > PI_D) d -= 2.0 * PI_D;     // gleicher Winkel, nur gefaltet
			while (d < -PI_D) d += 2.0 * PI_D;
			maxAbw = std::fmax(maxAbw, std::fabs(d));
			// Vorzeichen der Frequenz darf keine Rolle spielen
			assert(DomeErrorTable::get(mode).lookup(-f) == DomeErrorTable::get(mode).lookup(f));
		}
		printf("1. Tabelle %-6s: max. Abweichung %.5f rad (%.3f°)\n",
		       m == 0 ? "Analog" : "Ideal", maxAbw, maxAbw * 180.0 / PI_D);
		assert(maxAbw < 0.002);   // < 0,12°
	}
}

// 2. Knack-Mass beim Nulldurchgang
static double knackMass(PhaseMode mode, float lfoHz) {
	const float fs = 44100.f;
	AsdrubaleVoice v;
	v.core.mode = mode;
	v.core.throughZero = true;
	v.setSampleRate(fs);
	v.core.setPhaseMode(mode);
	FsInput fi;
	fi.freqKnob = 0.f;   // REFERENCE 1 Hz, MOD fuehrt durch null
	BmInput bi;
	float pS[2] = {0.f, 0.f}, pD[2] = {0.f, 0.f};
	double mx = 0.0;
	const int N = (int) fs;
	for (int n = 0; n < N; n++) {
		double t = n / (double) fs;
		fi.sig = 5.f * (float) std::sin(2.0 * PI_D * 1000.0 * t);
		// LFO +-5 V an MOD, FM-Regler 100 %: 1 kHz * (V / 5 V)^3
		float x = (float) std::sin(2.0 * PI_D * lfoHz * t);
		fi.fmDirectHz = 1000.f * x * x * x;
		FsOutput fo;
		BmOutput bo;
		v.process(fi, fo, bi, bo);
		if (n > (int)(0.1f * fs)) {   // Einschwingen von Hochpass und Netzwerk
			mx = std::fmax(mx, std::fabs(fo.sum - 2.f * pS[0] + pS[1]));
			mx = std::fmax(mx, std::fabs(fo.diff - 2.f * pD[0] + pD[1]));
		}
		pS[1] = pS[0]; pS[0] = fo.sum;
		pD[1] = pD[0]; pD[0] = fo.diff;
	}
	return mx;
}

static void testKnacken() {
	const float lfos[] = {0.5f, 2.f, 20.f, 50.f, 200.f, 1000.f};
	for (int m = 0; m < 2; m++) {
		for (float lf : lfos) {
			double k = knackMass((PhaseMode) m, lf);
			printf("2. %-6s LFO %6.1f Hz: groesste 2. Differenz %.3f V\n",
			       m == 0 ? "Analog" : "Ideal", lf, k);
			assert(k < 0.5);
		}
	}
}

// 3. Stationaer: Glaettung laeuft auf den Tabellenwert
static void testStationaer() {
	for (int m = 0; m < 2; m++) {
		PhaseMode mode = (PhaseMode) m;
		AsdrubaleCore c;
		c.mode = mode;
		c.throughZero = true;
		c.setSampleRate(88200.f);
		FsInput fi;
		fi.freqKnob = 0.f;
		fi.fmDirectHz = -101.f;   // 1 Hz + (-101 Hz) = -100 Hz
		FsOutput fo;
		for (int n = 0; n < 8820; n++) c.process(fi, fo);   // 0,1 s = 100 Zeitkonstanten
		double x = (100.0 / 3.0) * (100.0 / 3.0);
		double soll = domePhaseError(mode, -100.f) * x / (1.0 + x);
		double d = c.tzD[0] - soll;
		printf("3. %-6s -100 Hz: Fehler %.5f rad, Soll %.5f rad\n",
		       m == 0 ? "Analog" : "Ideal", (double) c.tzD[0], soll);
		assert(std::fabs(d) < 0.002);
	}
}

// Hochpass zweiter Ordnung (fuer Test 4)
struct Hochpass2 {
	double b0, b1, b2, a1, a2, x1 = 0, x2 = 0, y1 = 0, y2 = 0;
	Hochpass2(double fc, double fs, double q) {
		double w = 2.0 * PI_D * fc / fs, c = std::cos(w), al = std::sin(w) / (2.0 * q), a0 = 1.0 + al;
		b0 = (1.0 + c) / 2.0 / a0; b1 = -(1.0 + c) / a0; b2 = b0;
		a1 = -2.0 * c / a0; a2 = (1.0 - al) / a0;
	}
	double process(double x) {
		double y = b0 * x + b1 * x1 + b2 * x2 - a1 * y1 - a2 * y2;
		x2 = x1; x1 = x; y2 = y1; y1 = y;
		return y;
	}
};

// 4. Hohe Frequenzen beim Nulldurchgang (langsame bis mittlere LFOs; bei
//    schneller FM erzeugt die Modulation selbst Anteile ueber 8 kHz)
static void testObertoene() {
	const float lfos[] = {0.5f, 2.f, 20.f};
	for (int m = 0; m < 2; m++) {
		for (float lf : lfos) {
			const float fs = 44100.f;
			AsdrubaleVoice v;
			v.core.mode = (PhaseMode) m;
			v.core.throughZero = true;
			v.setSampleRate(fs);
			FsInput fi;
			fi.freqKnob = 0.f;
			BmInput bi;
			// Butterworth 8. Ordnung = 4 Stufen mit diesen Guetewerten
			Hochpass2 h1(8000, fs, 0.510), h2(8000, fs, 0.601), h3(8000, fs, 0.900), h4(8000, fs, 2.563);
			const int W = 220;   // 5 ms
			double acc = 0.0, spitze = 0.0;
			const int N = (int)(4.f * fs);
			for (int n = 0; n < N; n++) {
				double t = n / (double) fs;
				fi.sig = 5.f * (float) std::sin(2.0 * PI_D * 1000.0 * t);
				float x = (float) std::sin(2.0 * PI_D * lf * t);
				fi.fmDirectHz = 1000.f * x * x * x;
				FsOutput fo;
				BmOutput bo;
				v.process(fi, fo, bi, bo);
				double y = h4.process(h3.process(h2.process(h1.process(fo.sum))));
				if (n > (int)(0.5f * fs)) {
					acc += y * y;
					if (n % W == 0) {
						if (std::fabs(fo.refFreq) < 50.f) spitze = std::fmax(spitze, acc / W);
						acc = 0.0;
					}
				}
			}
			double dbv = 10.0 * std::log10(spitze + 1e-30);
			printf("4. %-6s LFO %5.1f Hz: Energie ueber 8 kHz nahe 0 Hz %.1f dBV\n",
			       m == 0 ? "Analog" : "Ideal", lf, dbv);
			assert(dbv < (m == 0 ? -70.0 : -85.0));
		}
	}
}

int main() {
	setvbuf(stdout, NULL, _IONBF, 0);   // Ausgabe sofort, auch wenn ein assert abbricht
	testTabelle();
	testKnacken();
	testStationaer();
	testObertoene();
	printf("Alle Through-Zero-Tests bestanden.\n");
	return 0;
}
