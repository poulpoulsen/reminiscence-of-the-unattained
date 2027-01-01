// test_panneggio_folds.cpp – Standalone-Tests für die einzeln geregelten
// Faltungen (Expander Pieghe), PanneggioCore.hpp
//
// Bauen und starten (ohne Rack-SDK), im Verzeichnis tests/:
//   g++ -std=c++11 -O2 -Wall -Wextra -I../src test_panneggio_folds.cpp -o test_panneggio_folds
//   ./test_panneggio_folds

#undef NDEBUG
#include "PanneggioCore.hpp"
#include <cassert>
#include <cmath>
#include <cstdio>
#include <vector>

using namespace panneggio;

static const double PI = 3.14159265358979323846;
static const int N = FOLD_STAGES;

static unsigned seed = 1;
static float rnd() { seed = seed * 1664525u + 1013904223u; return (float) (seed >> 8) / 16777216.f; }

// Streckenzug durch die Umkehrpunkte
static double curveAt(const FoldPointsT<float>& p, double x) {
	double ax = std::fabs(x), x0 = 0, y0 = 0, y = 0;
	for (int k = 0; k <= N; k++) {
		double x1 = k < N ? p.pos[k] : FOLD_END;
		double y1 = k < N ? p.height[k] : foldStatic(FOLD_END);
		y = y0 + (ax - x0) * (y1 - y0) / (x1 - x0);
		if (ax <= x1) break;
		if (k < N) { x0 = x1; y0 = y1; }
	}
	return x < 0 ? -y : y;
}

// --- 1: Grundstellung ist die Originalkurve
static void testNeutral() {
	FoldPointsT<float> p = foldPoints(FoldInput());
	double maxErr = 0;
	for (double x = -12; x <= 12; x += 0.001)
		maxErr = std::fmax(maxErr, std::fabs(curveAt(p, x) - foldStatic((float) x)));
	std::printf("Test 1: Grundstellung gegen Originalkurve: %.1e V\n", maxErr);
	assert(maxErr < 5e-5);   // nur float-Rundung
}

// --- 2: Stärke 0 legt den Punkt auf die Gerade zwischen den Nachbarn
static void testAmountZero() {
	double maxErr = 0;
	for (int n = 0; n < 20000; n++) {
		FoldInput f;
		for (int k = 0; k < N; k++) { f.position[k] = 2.f * rnd() - 1.f; f.amount[k] = rnd() < 0.3f ? 0.f : rnd(); }
		int k = n % N;
		f.amount[k] = 0.f;
		FoldPointsT<float> p = foldPoints(f);
		double xl = k ? p.pos[k - 1] : 0, yl = k ? p.height[k - 1] : 0;
		double xr = k < N - 1 ? p.pos[k + 1] : FOLD_END, yr = k < N - 1 ? p.height[k + 1] : foldStatic(FOLD_END);
		maxErr = std::fmax(maxErr, std::fabs(p.height[k] - (yl + (yr - yl) * (p.pos[k] - xl) / (xr - xl))));
	}
	std::printf("Test 2: Staerke 0 = gerade Linie: Abweichung %.1e V\n", maxErr);
	assert(maxErr < 1e-5);
}

// --- 3: Reihenfolge, Mindestabstand und Höhe bleiben immer im Rahmen
static void testBounds() {
	double gap = 1e9, high = 0;
	for (int n = 0; n < 200000; n++) {
		FoldInput f;
		for (int k = 0; k < N; k++) {
			f.setPosition(k, 2.f * rnd() - 1.f, 40.f * rnd() - 20.f, 2.f * rnd() - 1.f);
			f.setAmount(k, rnd(), 40.f * rnd() - 20.f, 2.f * rnd() - 1.f);
		}
		FoldPointsT<float> p = foldPoints(f);
		for (int k = 0; k < N; k++) {
			gap = std::fmin(gap, p.pos[k] - (k ? p.pos[k - 1] : 0.f));
			high = std::fmax(high, std::fabs(p.height[k]));
		}
	}
	std::printf("Test 3: kleinster Abstand %.3f V, groesste Hoehe %.3f V\n", gap, high);
	assert(gap > 0.199);
	assert(high < 3.41);
}

// --- 4: CV-Bereiche
static void testCv() {
	FoldInput f;
	f.setPosition(0, 0.f, 5.f, 1.f);    assert(f.position[0] == 1.f);
	f.setPosition(0, 0.f, 5.f, -1.f);   assert(f.position[0] == -1.f);
	f.setPosition(0, 0.5f, -5.f, 0.5f); assert(f.position[0] == 0.f);
	f.setPosition(0, 1.f, 5.f, 1.f);    assert(f.position[0] == 1.f);
	f.setAmount(0, 0.f, 10.f, 1.f);     assert(f.amount[0] == 1.f);
	f.setAmount(0, 1.f, 10.f, -1.f);    assert(f.amount[0] == 0.f);
	f.setAmount(0, 0.f, 5.f, 1.f);      assert(f.amount[0] == 0.5f);
	std::printf("Test 4: CV-Bereiche und Anschlaege in Ordnung\n");
}

// --- 5: ganzer Kanal, Expander in Grundstellung gegen ohne Expander
static void testVoiceNeutral() {
	const FoldInput neutral;
	double worst = 0;
	for (int stage = 0; stage < 2; stage++)
		for (int mode = OS_NONE; mode <= OS_8X; mode++)
			for (int plug = 1; plug < 4; plug++) {
				Voice a, b;
				a.configure(48000.f, (OversamplingMode) mode, (OutputStage) stage);
				b.configure(48000.f, (OversamplingMode) mode, (OutputStage) stage);
				a.inConnected = b.inConnected = plug & 1;
				a.triConnected = b.triConnected = (plug & 2) != 0;
				for (int i = 0; i < 24000; i++) {
					Input in;
					in.sig = (float) (7.0 * std::sin(2 * PI * 331.0 * i / 48000));
					double ph = std::fmod(i * 97.0 / 48000, 1.0);
					in.tri = (float) (5.0 * (4.0 * std::fabs(ph - 0.5) - 1.0));
					in.timbre = i / 24000.f;
					in.symmetry = (float) std::sin(2 * PI * 3.0 * i / 48000);
					in.order = 0.4f;
					worst = std::fmax(worst, std::fabs(a.process(in) - b.process(in, &neutral)));
				}
			}
	std::printf("Test 5: Kanal mit Expander in Grundstellung gegen ohne: max. %.1e V\n", worst);
	assert(worst < 2e-3);
}

// --- 6: ADAA mit verschobenen Punkten ist der Mittelwert der Kurve
static void testAdaa() {
	double worst = 0;
	for (int n = 0; n < 200; n++) {
		FoldInput f;
		for (int k = 0; k < N; k++) { f.position[k] = 2.f * rnd() - 1.f; f.amount[k] = rnd(); }
		FoldPointsT<float> p = foldPoints(f);
		Folder folder;
		float a = 14.f * rnd() - 7.f, b = 14.f * rnd() - 7.f;
		folder.process(a, p);
		float y = folder.process(b, p);
		double mean = 0;
		const int M = 20000;
		for (int i = 0; i < M; i++) mean += curveAt(p, a + ((double) b - a) * (i + 0.5) / M);
		worst = std::fmax(worst, std::fabs(y - mean / M));
	}
	std::printf("Test 6: ADAA gegen numerischen Mittelwert: max. %.1e V\n", worst);
	assert(worst < 1e-3);
}

// --- 7: Fold-CV und Signal kommen zugleich am Falter an. Sprung beider Werte
// im selben Sample: Das hochgetastete Signal hat dann gerade die halbe Höhe.
static void testLatency() {
	for (int s = 0; s <= 3; s++) {
		Voice v;
		v.configure(48000.f, (OversamplingMode) (OS_NONE + s));
		const int n = 1 << s;
		double sum = 0, moment = 0;
		for (int i = 0; i < 100; i++) {
			float buf[8] = {i == 0 ? 1.f : 0.f};
			v.upsample(v.up, buf);
			for (int j = 0; j < n; j++) { sum += buf[j]; moment += buf[j] * (i + (double) j / n); }
		}
		const double signal = moment / sum;
		// Sprung der Position: Zeitpunkt, zu dem die Verzögerungsleitung ihn ausgibt
		Voice w;
		w.configure(48000.f, (OversamplingMode) (OS_NONE + s));
		FoldInput f0, f1;
		f1.position[0] = 1.f;
		w.delayedFolds(f0);
		int at = -1;
		for (int i = 0; i < 40 && at < 0; i++)
			if (w.delayedFolds(f1).pos[0] > 0.9f) at = i;
		std::printf("Test 7: %d-fach: Signal %.2f, Fold-CV %d Samples\n", n, signal, at);
		assert(std::fabs(signal - at) <= 0.6);
	}
}

// --- 8: Rauschen an allen Eingängen, dazu An- und Abdocken im Betrieb
static void testRobust() {
	double peak = 0;
	for (int stage = 0; stage < 2; stage++) {
		Voice v;
		v.configure(48000.f, OS_4X, (OutputStage) stage);
		v.triConnected = true;
		for (int i = 0; i < 200000; i++) {
			Input in;
			in.sig = 24.f * rnd() - 12.f;
			in.tri = 10.f * rnd() - 5.f;
			in.timbre = rnd();
			in.order = 0.f;
			FoldInput f;
			for (int k = 0; k < N; k++) { f.position[k] = 2.f * rnd() - 1.f; f.amount[k] = rnd(); }
			float y = v.process(in, (i / 5000) % 2 ? &f : nullptr);
			assert(std::isfinite(y));
			peak = std::fmax(peak, std::fabs(y));
		}
	}
	std::printf("Test 8: Rauschen ueberall, an- und abdocken: endlich, Spitze %.1f V\n", peak);
	assert(peak < 12.0);
}

int main() {
	std::setvbuf(stdout, nullptr, _IONBF, 0);
	testNeutral();
	testAmountZero();
	testBounds();
	testCv();
	testVoiceNeutral();
	testAdaa();
	testLatency();
	testRobust();
	std::printf("Alle Tests bestanden.\n");
	return 0;
}
