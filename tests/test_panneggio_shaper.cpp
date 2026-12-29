// test_panneggio_shaper.cpp – Tests für den zweiten Former, TRI und ORDER
// (PanneggioCore.hpp)
//
// Bauen und starten (ohne Rack-SDK), im Verzeichnis tests/:
//   g++ -std=c++11 -O2 -Wall -Wextra -I../src test_panneggio_shaper.cpp -o test_panneggio_shaper
//   ./test_panneggio_shaper

#include "PanneggioCore.hpp"
#include <cassert>
#include <cstdio>
#include <cmath>
#include <vector>

using namespace panneggio;

static const double PI = 3.14159265358979323846;

static double tone(const std::vector<float>& x, double hz, double fs) {
	double w = 2.0 * PI * hz / fs, c = 2.0 * std::cos(w), s1 = 0, s2 = 0;
	for (float v : x) { double s0 = v + c * s1 - s2; s2 = s1; s1 = s0; }
	double re = s1 - s2 * std::cos(w), im = s2 * std::sin(w);
	return 2.0 * std::sqrt(re * re + im * im) / x.size();
}

static double peak(const std::vector<float>& x) {
	double p = 0;
	for (float v : x) p = std::fmax(p, std::fabs(v));
	return p;
}

// Eine Sekunde bandbegrenztes Dreieck, beginnt bei 0 V und steigt
static std::vector<float> triangle(int hz, int fs, double amp, double limit) {
	std::vector<float> t(fs);
	for (int i = 0; i < fs; i++) {
		double y = 0;
		for (int k = 1; (double) k * hz < limit; k += 2)
			y += ((k / 2) % 2 ? -1.0 : 1.0) * std::sin(2.0 * PI * (((long long) k * hz * i) % fs) / fs) / ((double) k * k);
		t[i] = (float) (amp * 8.0 / (PI * PI) * y);
	}
	return t;
}

static std::vector<float> run(Voice& v, Input in, const std::vector<float>& tri) {
	std::vector<float> out;
	for (int pass = 0; pass < 2; pass++) for (float t : tri) {
		in.tri = t;
		float y = v.process(in);
		if (pass == 1) out.push_back(y);
	}
	return out;
}

static Voice triVoice(int fs, OversamplingMode mode = OS_AUTO, OutputStage stage = STAGE_CIRCUIT) {
	Voice v;
	v.inConnected = false;
	v.triConnected = true;
	v.configure((float) fs, mode, stage);
	return v;
}

// --- Test 1: Bauteilrechnung -----------------------------------------------------
static void testTables() {
	const ShaperTables& t = ShaperTables::get();
	double err = 0;
	for (double tri = 0.05; tri < 7.9; tri += 0.05) {
		double x = ShaperTables::lookup<float>(t.knee, (float) (tri / ShaperTables::KNEE_MAX * ShaperTables::SIZE));
		double load = x * (1.0 / 10e3 + 0.5 / 47e3 + 0.5 / 33e3);
		double diode = 0.0453 * std::log(load / 5e-9 + std::sqrt(std::pow(load / 5e-9, 2) + 1.0));
		err = std::fmax(err, std::fabs(x + diode - tri));
	}
	// ORDER gegen das Transistorpaar mit den beiden Vactrols
	double orderErr = 0;
	for (int k = 0; k <= 100; k++) {
		const double i0 = 14.3 / 4.7e3, vb = (5.0 - 0.1 * k) / 5.7;
		double lo = -i0, hi = i0;
		for (int n = 0; n < 80; n++) {
			double i = 0.5 * (lo + hi);
			if (220.0 * i + 0.0258 * std::log((i0 + i) / (i0 - i)) > vb) hi = i; else lo = i;
		}
		double r1 = 3.464 / std::pow(std::fmax(i0 + lo, 1e-12), 1.4) + 1136.2;
		double r2 = 3.464 / std::pow(std::fmax(i0 - lo, 1e-12), 1.4) + 1136.2;
		Input in;
		in.order = k * 0.01f;
		orderErr = std::fmax(orderErr, std::fabs(Voice::orderOf(in) - r1 / (r1 + r2)));
	}
	std::printf("Test 1: Diodenknoten auf %.1e V genau, ORDER-Kurve auf %.3f genau\n", err, orderErr);
	assert(err < 0.01 && orderErr < 0.025);
}

// --- Test 2: Belegung der Eingänge ------------------------------------------------
static void testRouting() {
	const int fs = 48000;
	std::vector<float> tri = triangle(220, fs, 5.0, 20000);
	// Nur IN: ORDER und TRI ohne Wirkung, bitgleich
	Voice a, b;
	a.configure(48000.f, OS_AUTO);
	b.configure(48000.f, OS_AUTO);
	for (int i = 0; i < 20000; i++) {
		Input p, q;
		p.sig = q.sig = (float) (5.0 * std::sin(0.03 * i));
		p.timbre = q.timbre = 0.7f;
		q.order = 1.f;
		q.tri = tri[i];
		assert(a.process(p) == b.process(q));
	}
	// Beide: ORDER 0 gibt nur IN weiter (3,5 Samples hoher Rate später), ORDER 1 nur TRI
	Voice both, only = triVoice(fs);
	both.triConnected = true;
	both.configure(48000.f, OS_AUTO);
	Input in;
	in.timbre = 0.6f;
	in.order = 1.f;
	std::vector<float> x, y;
	for (int i = 0; i < 2 * fs; i++) {
		in.tri = tri[i % fs];
		in.sig = (float) (5.0 * std::sin(2.0 * PI * 331.0 * i / fs));
		float u = both.process(in), v = only.process(in);
		if (i >= fs) { x.push_back(u); y.push_back(v); }
	}
	double diff = 0;
	for (size_t i = 0; i < x.size(); i++) diff = std::fmax(diff, std::fabs(x[i] - y[i]));
	assert(diff < 2e-3);
	Voice c;
	c.triConnected = true;
	c.configure(48000.f, OS_AUTO);
	in.order = 0.f;
	x.clear();
	for (int i = 0; i < 2 * fs; i++) {
		in.tri = tri[i % fs];
		in.sig = (float) (5.0 * std::sin(2.0 * PI * 331.0 * (i % fs) / fs));
		float u = c.process(in);
		if (i >= fs) x.push_back(u);
	}
	assert(tone(x, 331, fs) > 0.1 && tone(x, 220, fs) < 1e-3);
	std::printf("Test 2: Belegung IN / TRI / beide in Ordnung\n");
}

// --- Test 3: Klang und Pegel über TIMBRE und SYMMETRY ------------------------------
static void testSound() {
	const int fs = 48000, hz = 110;
	std::vector<float> tri = triangle(hz, fs, 5.0, 20000);
	for (float sym : {-1.f, -0.5f, 0.f, 0.5f, 1.f}) {
		std::printf("Test 3: SYMMETRY %+4.0f %%:", 100 * sym);
		for (float tim : {0.f, 0.25f, 0.5f, 0.75f, 1.f}) {
			Voice v = triVoice(fs);
			Input in;
			in.timbre = tim;
			in.symmetry = sym;
			in.order = 1.f;
			std::vector<float> y = run(v, in, tri);
			double odd = 0, even = 0;
			for (int n = 1; n < 100; n++) (n % 2 ? odd : even) += std::pow(tone(y, n * hz, fs), 2);
			double p = peak(y);
			std::printf("  %.1f V", p);
			assert(p > 4.0 && p < 6.0);
			// TIMBRE 0: Sinus. Mitte: nur ungerade, Anschlag bei vollem TIMBRE: fast nur gerade
			if (tim == 0.f) assert(std::sqrt(odd + even - std::pow(tone(y, hz, fs), 2)) < 0.01);
			if (sym == 0.f) assert(even < 1e-4 * odd);
			if (tim == 1.f && std::fabs(sym) == 1.f) assert(odd < 0.05 * even);
		}
		std::printf("\n");
	}
	// Kein Sprung im Klang beim Durchgang durch die Mitte
	Input in;
	in.timbre = 1.f;
	in.order = 1.f;
	Voice l = triVoice(fs), r = triVoice(fs);
	in.symmetry = -1e-4f;
	std::vector<float> a = run(l, in, tri);
	in.symmetry = 1e-4f;
	std::vector<float> b = run(r, in, tri);
	double d = 0;
	for (size_t i = 0; i < a.size(); i++) d = std::fmax(d, std::fabs(a[i] - b[i]));
	assert(d < 0.01);
}

// --- Test 4: beide Wege in Phase (nur TRI, TIMBRE 0) ------------------------------
static void testAlignment() {
	const int fs = 48000, hz = 1000;
	std::vector<float> tri = triangle(hz, fs, 5.0, 20000);
	std::printf("Test 4: Versatz Falter gegen zweiten Former in Samples:");
	for (int m = OS_NONE; m <= OS_8X; m++) {
		std::vector<float> y[2];
		for (int o = 0; o < 2; o++) {
			Voice v = triVoice(fs, (OversamplingMode) m, STAGE_CLEAN);
			v.lowpassOn = false;
			Input in;
			in.order = (float) o;
			y[o] = run(v, in, tri);
		}
		double ph[2];
		for (int o = 0; o < 2; o++) {
			double c = 0, s = 0;
			for (int i = 0; i < fs; i++) {
				c += y[o][i] * std::cos(2.0 * PI * hz * i / fs);
				s += y[o][i] * std::sin(2.0 * PI * hz * i / fs);
			}
			ph[o] = std::atan2(c, s);
		}
		double shift = (ph[0] - ph[1]) / (2.0 * PI) * fs / hz;
		std::printf("  %d-fach %.3f", 1 << (m - 1), shift);
		assert(std::fabs(shift) < 0.02);
	}
	std::printf("\n");
}

// --- Test 5: Aliasing des Formers in der hohen Rate -------------------------------
// Obertöne des Dreiecks nur bis 18 kHz. Alles, was kein Vielfaches ist, stört.
static void testAliasing() {
	for (int fs : {96000, 192000}) {
		std::printf("Test 5: %d kHz intern, Stoerungen bis 18 kHz:", fs / 1000);
		for (int hz : {500, 1000, 2000}) {
			// 7 Hz daneben, damit die Störungen nicht auf die Obertöne fallen
			const int f = hz + 7;
			std::vector<float> tri = triangle(f, fs, 5.0, 18000), y;
			TriShaperT<float> s;
			s.setRate((float) fs);
			for (int pass = 0; pass < 2; pass++) for (float t : tri) {
				float v = s.process(t, 1.f, 1.f);
				if (pass) y.push_back(v);
			}
			double harm = 0, noise = 0;
			for (int n = 1; n * f < 18000; n++) harm += std::pow(tone(y, n * f, fs), 2);
			for (int k = 1; k < 18000; k += 11) if (k % f) noise += 11.0 * std::pow(tone(y, k, fs), 2);
			double db = 10.0 * std::log10(noise / harm);
			std::printf("  %d Hz %.0f dB", f, db);
			assert(db < (fs > 100000 ? -65.0 : -45.0));
		}
		std::printf("\n");
	}
}

// --- Test 6: ORDER CV und Härtefälle ----------------------------------------------
static void testLimits() {
	Input in;
	in.orderCv = 10.f;
	in.orderAtt = 1.f;
	assert(std::fabs(Voice::orderOf(in) - 1.f) < 1e-6f);
	in.orderCv = 5.f;
	assert(std::fabs(Voice::orderOf(in) - 0.5f) < 1e-6f);
	in.order = 1.f;
	in.orderAtt = -1.f;
	in.orderCv = 20.f;
	assert(Voice::orderOf(in) == 0.f);

	unsigned seed = 1;
	double worst = 0;
	for (float rate : {44100.f, 96000.f, 768000.f}) for (int m = OS_NONE; m <= OS_8X; m++)
	for (int stage = 0; stage < 2; stage++) for (int kind = 0; kind < 4; kind++) {
		Voice v = triVoice(48000, OS_AUTO);
		v.inConnected = (kind % 2 == 1);
		v.symmetryExtended = true;
		v.configure(rate, (OversamplingMode) m, (OutputStage) stage);
		for (int i = 0; i < 8000; i++) {
			seed = seed * 1664525u + 1013904223u;
			float noise = ((seed >> 8) & 0xffff) / 32768.f - 1.f;
			Input q;
			q.tri = (kind < 2) ? 12.f * noise : ((i / 29) % 2 ? 12.f : -12.f);   // Rauschen, Rechteck
			q.sig = q.tri;
			q.timbre = (i / 500) % 2;
			q.timbreCv = 10.f * noise;
			q.timbreAtt = 1.f;
			q.symmetryCv = -8.f * noise;
			q.symmetryAtt = 1.f;
			q.order = 0.5f;
			q.orderCv = 5.f * noise;
			q.orderAtt = 1.f;
			float y = v.process(q);
			if (!(std::fabs(y) <= worst)) worst = std::fabs(y);
			assert(std::isfinite(y));
		}
	}
	// Konstante Spannung an TRI: kein Dauerrauschen, auch ohne Hochpass davor
	Voice v = triVoice(48000);
	v.triHighpassOn = false;
	Input q;
	q.tri = 3.f; q.timbre = 1.f; q.order = 1.f;
	float y = 1.f;
	for (int i = 0; i < 5 * 48000; i++) y = v.process(q);
	assert(std::fabs(y) < 1e-3f);
	std::printf("Test 6: Rauschen und Rechteck +-12 V an allen Eingaengen: endlich, Spitze %.0f V\n", worst);
	assert(worst < 40.0);
}

// --- Test 7: Hochpass vor TRI -----------------------------------------------------
static void testTriHighpass() {
	const int fs = 48000;
	std::vector<float> tri = triangle(110, fs, 5.0, 20000), shifted = tri;
	for (float& t : shifted) t += 5.f;
	double diff[2], droop = 0;
	for (int on = 0; on < 2; on++) {
		Voice a = triVoice(fs), b = triVoice(fs);
		a.triHighpassOn = b.triHighpassOn = (on == 1);
		Input in;
		in.order = 1.f;   // TIMBRE 0: Sinus, dort fällt ein Versatz am stärksten auf
		std::vector<float> x = run(a, in, tri), y;
		for (int pass = 0; pass < 3; pass++) y = run(b, in, shifted);
		diff[on] = 0;
		for (size_t i = 0; i < x.size(); i++) diff[on] = std::fmax(diff[on], std::fabs(x[i] - y[i]));
		if (on) droop = std::sqrt(std::pow(tone(x, 220, fs), 2) + std::pow(tone(x, 330, fs), 2)) / tone(x, 110, fs);
	}
	std::printf("Test 7: 0..10 V statt +-5 V an TRI: Abweichung ohne Hochpass %.2f V, mit %.4f V; Klirr %.3f %%\n", diff[0], diff[1], 100 * droop);
	assert(diff[0] > 3.0 && diff[1] < 0.01 && droop < 0.01);
}

int main() {
	setvbuf(stdout, NULL, _IONBF, 0);
	testTables();
	testRouting();
	testSound();
	testAlignment();
	testAliasing();
	testLimits();
	testTriHighpass();
	std::printf("Alle Tests bestanden.\n");
	return 0;
}
