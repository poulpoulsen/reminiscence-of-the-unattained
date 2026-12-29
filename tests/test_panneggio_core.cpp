// test_panneggio_core.cpp – Standalone-Tests für PanneggioCore.hpp (Falter;
// der zweite Former steht in test_panneggio_shaper.cpp)
//
// Bauen und starten (ohne Rack-SDK), im Verzeichnis tests/:
//   g++ -std=c++11 -O2 -Wall -Wextra -I../src test_panneggio_core.cpp -o test_panneggio_core
//   ./test_panneggio_core
//
// Liegt bewusst in tests/ (nicht src/), weil das Makefile alles unter
// src/*.cpp ins Plugin linkt.

#include "PanneggioCore.hpp"
#include <cassert>
#include <complex>
#include <cstdio>
#include <cmath>
#include <vector>

using namespace panneggio;

static const double PI = 3.14159265358979323846;

static double db(double a, double b) { return 20.0 * std::log10(a / b); }

// Pegel einer Frequenz im Signal (Goertzel, Amplitude in V)
static double toneLevel(const std::vector<float>& x, double freq, double fs) {
	double w = 2.0 * PI * freq / fs;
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

static double peak(const std::vector<float>& x) {
	double p = 0;
	for (float v : x) p = std::fmax(p, std::fabs(v));
	return p;
}

// Sinus durch den ganzen Kanal: 1 s einschwingen, 1 s aufzeichnen. Mit ganzen
// Hertz passt genau eine ganze Zahl Perioden in die Aufzeichnung.
static std::vector<float> runSine(Voice& v, Input in, double hz, double amp, int fs) {
	std::vector<float> out;
	for (int i = 0; i < 2 * fs; i++) {
		in.sig = (float) (amp * std::sin(2.0 * PI * hz * (i % fs) / fs));
		float y = v.process(in);
		if (i >= fs) out.push_back(y);
	}
	return out;
}

// --- Test 1: Faltkurve gegen eine unabhängige Knotenrechnung ----------------
static double foldFromResistors(double x) {
	static const double RIN[5] = {10e3, 30e3, 49.9e3, 68e3, 91e3};
	static const double ROUT[5] = {100e3, 68e3, 43.2e3, 33e3, 56e3};
	static const double SIGN[5] = {-1, 1, -1, 1, -1};
	const double RFB = 100e3, RSUM = 1.2e6, SUPPLY = 6.0;
	double y = x * RSUM / 240e3;
	for (int k = 0; k < 5; k++) {
		double opAmp = -x * RFB / RIN[k];
		if (std::fabs(opAmp) <= SUPPLY) continue;   // Knoten bleibt virtuelle Masse
		opAmp = opAmp > 0 ? SUPPLY : -SUPPLY;
		double node = (x / RIN[k] + opAmp / RFB) / (1 / RIN[k] + 1 / RFB + 1 / ROUT[k]);
		y += SIGN[k] * node / ROUT[k] * RSUM;
	}
	return y;
}

static void testCurve() {
	double maxErr = 0, maxFold = 0;
	for (double x = -12; x <= 12; x += 0.001) {
		maxErr = std::fmax(maxErr, std::fabs(foldStatic((float) x) - foldFromResistors(x)));
		if (std::fabs(x) <= 6.0) maxFold = std::fmax(maxFold, std::fabs(foldFromResistors(x)));
	}
	std::printf("Test 1: Faltkurve gegen Bauteilrechnung: Abweichung max %.1e V, hoechster Faltpegel %.2f V\n", maxErr, maxFold);
	assert(maxErr < 1e-4);
	assert(maxFold < Const::LIMIT_KNEE);   // Begrenzer bleibt im Normalbereich aus dem Spiel
}

// --- Test 2: ADAA ist der exakte Mittelwert, auch bei winzigen Schritten ----
static void testAdaa() {
	double maxErr = 0;
	const double starts[] = {-7.3, -5.4601, -1.8, -0.6, 0.0, 0.5999, 2.0, 2.994, 4.0799, 6.0};
	const double steps[] = {1e-7, 1e-6, 1e-5, 1e-4, 1e-3, 0.02, 0.3, 2.0, 9.0};
	for (double a : starts) for (double st : steps) for (int sg = -1; sg <= 1; sg += 2) {
		float x0 = (float) a, x1 = (float) (a + sg * st);
		Folder f;
		f.process(x0);
		double got = f.process(x1);
		// Vergleichswert: Mittelpunktsregel mit 20000 Stützstellen
		double sum = 0;
		const int N = 20000;
		for (int i = 0; i < N; i++) sum += foldFromResistors(x0 + ((double) x1 - x0) * (i + 0.5) / N);
		maxErr = std::fmax(maxErr, std::fabs(got - sum / N));
	}
	// Gleichspannung (Schrittweite 0) muss die Kennlinie selbst liefern
	for (double x = -8; x <= 8; x += 0.01) {
		Folder f;
		f.process((float) x);
		maxErr = std::fmax(maxErr, std::fabs(f.process((float) x) - foldFromResistors((float) x)));
	}
	std::printf("Test 2: ADAA gegen numerischen Mittelwert: Abweichung max %.1e V\n", maxErr);
	assert(maxErr < 1e-4);
}

// --- Test 3: TIMBRE -----------------------------------------------------------
static void testTimbre() {
	Voice v;
	v.outputStage = STAGE_CLEAN;
	Input in;
	in.sig = 5.f;
	in.timbre = 0.f;  assert(std::fabs(v.drive(in) - 0.37f) < 1e-5f);
	in.timbre = 0.5f; assert(std::fabs(v.drive(in) - 3.185f) < 1e-5f);
	in.timbre = 1.f;  assert(std::fabs(v.drive(in) - 6.f) < 1e-5f);
	in.sig = 10.f;    assert(std::fabs(v.drive(in) - 12.f) < 1e-5f);   // lautere Signale dürfen darüber
	in.sig = 5.f;
	// CV: 10 V = voller Weg, additiv, Summe begrenzt
	in.timbre = 0.f; in.timbreCv = 10.f; in.timbreAtt = 1.f;
	assert(std::fabs(v.drive(in) - 6.f) < 1e-5f);
	in.timbre = 0.25f; in.timbreCv = 5.f; in.timbreAtt = 0.5f;
	assert(std::fabs(v.drive(in) - 3.185f) < 1e-5f);
	in.timbre = 1.f; in.timbreCv = 10.f; in.timbreAtt = 1.f;
	assert(std::fabs(v.drive(in) - 6.f) < 1e-5f);
	in.timbreAtt = -2.f;
	assert(std::fabs(v.drive(in) - 0.37f) < 1e-5f);

	// Minimum: Sinus bleibt sauber. Maximum: starke Obertöne.
	const int fs = 48000;
	double thd[2];
	for (int k = 0; k < 2; k++) {
		Voice w;
		w.outputStage = STAGE_CLEAN;
		w.lowpassOn = false;
		w.configure((float) fs, OS_AUTO, STAGE_CLEAN);
		Input i2;
		i2.timbre = (float) k;
		std::vector<float> y = runSine(w, i2, 220, 5.0, fs);
		double h = 0;
		for (int n = 2; n < 100; n++) h += std::pow(toneLevel(y, 220.0 * n, fs), 2);
		thd[k] = db(std::sqrt(h), toneLevel(y, 220, fs));
	}
	std::printf("Test 3: Obertoene gegen Grundton: TIMBRE 0 %% %.0f dB, 100 %% %.0f dB\n", thd[0], thd[1]);
	assert(thd[0] < -90.0);
	assert(thd[1] > 0.0);
}

// --- Test 4: SYMMETRY ----------------------------------------------------------
static void testSymmetry() {
	const int fs = 48000;
	Voice v;
	v.outputStage = STAGE_CLEAN;
	Input in;
	in.symmetry = 1.f;  assert(std::fabs(v.drive(in) - 0.6f) < 1e-6f);
	in.symmetry = -1.f; assert(std::fabs(v.drive(in) + 0.6f) < 1e-6f);
	in.symmetryCv = 5.f; in.symmetryAtt = 1.f; assert(std::fabs(v.drive(in)) < 1e-6f);
	v.symmetryExtended = true;
	in.symmetryCv = 0.f; assert(std::fabs(v.drive(in) + 2.f) < 1e-6f);

	const float syms[3] = {0.f, 0.5f, -0.5f};
	double even[3], dc[3];
	for (int k = 0; k < 3; k++) {
		Voice w;
		w.outputStage = STAGE_CLEAN;
		w.configure((float) fs, OS_AUTO, STAGE_CLEAN);
		Input i2;
		i2.timbre = 0.5f;
		i2.symmetry = syms[k];
		std::vector<float> y = runSine(w, i2, 220, 5.0, fs);
		double e = 0, mean = 0;
		for (int n = 2; n < 60; n += 2) e += std::pow(toneLevel(y, 220.0 * n, fs), 2);
		for (float s : y) mean += s;
		even[k] = std::sqrt(e);
		dc[k] = mean / y.size();
	}
	std::printf("Test 4: gerade Obertoene bei Mitte %.5f V, +50 %% %.3f V, -50 %% %.3f V; Gleichanteil max %.4f V\n",
	            even[0], even[1], even[2], std::fmax(std::fabs(dc[1]), std::fabs(dc[2])));
	assert(even[0] < 1e-3);
	assert(even[1] > 0.1);
	assert(std::fabs(even[1] - even[2]) < 1e-3);   // Vorzeichen ändert den Klang nicht
	assert(std::fabs(dc[1]) < 0.02 && std::fabs(dc[2]) < 0.02);
}

// --- Test 5: Tiefpass und Koppelkondensator -----------------------------------
static void testFilters() {
	const float rates[3] = {44100.f, 48000.f, 96000.f};
	for (float rate : rates) {
		// TIMBRE 0: der Falter ist linear (Faktor 5), übrig bleiben die Filter
		const int fs = (int) rate;
		const double ref = 0.37 * 5.0 * Const::OUT_GAIN;
		double lvl[4];
		const double hz[4] = {1326, 13263, 10000, 100};
		for (int k = 0; k < 4; k++) {
			Voice v;
			v.outputStage = STAGE_CLEAN;
			v.lowpassOn = (k != 2);
			v.configure(rate, OS_AUTO, STAGE_CLEAN);
			lvl[k] = db(toneLevel(runSine(v, Input(), hz[k], 5.0, fs), hz[k], fs), ref);
		}
		std::printf("Test 5 (%4.1f kHz): Tiefpass 100 Hz %.2f dB, 1326 Hz %.2f dB, 13,3 kHz %.2f dB;  aus: 10 kHz %.2f dB\n",
		            rate / 1000.f, lvl[3], lvl[0], lvl[1], lvl[2]);
		assert(std::fabs(lvl[3] + 0.02) < 0.05);
		assert(std::fabs(lvl[0] + 3.01) < 0.05);
		assert(std::fabs(lvl[1] + 20.04) < 1.0);
		// ADAA senkt hohe Frequenzen minimal ab (si-Funktion, bei 4-fach 0,15 dB bei 10 kHz)
		assert(std::fabs(lvl[2]) < 0.8);
	}
}

// --- Test 6: Begrenzer ----------------------------------------------------------
static void testLimiter() {
	const float knee = Const::LIMIT_KNEE, top = Const::LIMIT_KNEE + Const::LIMIT_RANGE;
	assert(softLimit(1.f) == 1.f && softLimit(-3.4f) == -3.4f);
	float last = 0.f;
	for (float x = 0.f; x < 200.f; x += 0.01f) {
		float y = softLimit(x);
		assert(y >= last && y <= top);
		assert(std::fabs(y + softLimit(-x)) < 1e-6f);
		last = y;
	}
	assert(std::fabs((softLimit(knee + 1e-3f) - knee) / 1e-3f - 1.f) < 0.01f);   // kein Knick am Knie

	// Sehr lauter Eingang (±12 V, TIMBRE offen, Extended): Ausgang bleibt beschränkt
	Voice v;
	v.outputStage = STAGE_CLEAN;
	v.symmetryExtended = true;
	v.lowpassOn = false;
	v.configure(48000.f, OS_AUTO, STAGE_CLEAN);
	Input in;
	in.timbre = 1.f;
	in.symmetry = 1.f;
	double p = peak(runSine(v, in, 55, 12.0, 48000));
	std::printf("Test 6: Begrenzer ok, Spitze bei +-12 V am Eingang: %.1f V\n", p);
	assert(p < 12.0);
}

// --- Test 7: Aliasing je Überabtastung (echte Filter, Sinus 6 V am Falter) ----
// Alles, was kein Vielfaches des Grundtons ist, zählt als Störung. Getrennt nach
// "bis 18 kHz" und "ganzes Band": Das Halbband-FIR sperrt erst ab 26 kHz (bei
// 44,1 kHz Host-Rate, bei 48 kHz ab 28,3 kHz) voll. Was knapp über der halben
// Host-Rate liegt, spiegelt es deshalb in den Bereich ab ca. 18 bzw. 20 kHz.
// Das hängt nicht von der Überabtastung ab und ist kaum hörbar.

// Einfache rekursive FFT für beliebige Längen (48000 = 2^7 * 3 * 5^3)
static void fft(std::vector<std::complex<double> >& x) {
	size_t n = x.size(), r = 2;
	if (n < 2) return;
	while (n % r) r++;
	size_t m = n / r;
	std::vector<std::vector<std::complex<double> > > part(r, std::vector<std::complex<double> >(m));
	for (size_t i = 0; i < n; i++) part[i % r][i / r] = x[i];
	for (size_t j = 0; j < r; j++) fft(part[j]);
	for (size_t k = 0; k < n; k++) {
		std::complex<double> sum = 0;
		for (size_t j = 0; j < r; j++) sum += part[j][k % m] * std::polar(1.0, -2.0 * PI * (double) (j * k % n) / n);
		x[k] = sum;
	}
}

struct Alias { double low, all; };   // dB gegen das Nutzsignal

static Alias aliasDb(OversamplingMode mode, int hz, int fs, bool lowpassOn) {
	Voice v;
	v.outputStage = STAGE_CLEAN;
	v.lowpassOn = lowpassOn;
	v.configure((float) fs, mode, STAGE_CLEAN);
	Input in;
	in.timbre = 1.f;
	std::vector<float> y = runSine(v, in, hz, 5.0, fs);
	std::vector<std::complex<double> > X(y.begin(), y.end());
	fft(X);
	double harm = 0, low = 0, all = 0;
	for (int f = 1; f < fs / 2; f++) {   // 1 s Aufzeichnung: Index = Hertz
		double p = std::norm(X[f]);
		if (f % hz == 0) { harm += p; continue; }
		all += p;
		if (f <= 18000) low += p;
	}
	Alias a = {10.0 * std::log10(low / harm), 10.0 * std::log10(all / harm)};
	return a;
}

static void testAliasing() {
	const OversamplingMode modes[4] = {OS_NONE, OS_2X, OS_4X, OS_8X};
	const int notes[3] = {261, 1047, 2093};
	const int rates[2] = {44100, 48000};
	for (int r = 0; r < 2; r++) for (int lp = 0; lp < 2; lp++) {
		Alias a[4][3];
		std::printf("Test 7: %.1f kHz, Tiefpass %s; Stoerungen bis 18 kHz (ganzes Band) in dB\n", rates[r] / 1000.0, lp ? "an" : "aus");
		for (int m = 0; m < 4; m++) {
			std::printf("        %d-fach:", 1 << m);
			for (int n = 0; n < 3; n++) {
				a[m][n] = aliasDb(modes[m], notes[n], rates[r], lp != 0);
				std::printf("  %4d Hz %4.0f (%4.0f)", notes[n], a[m][n].low, a[m][n].all);
			}
			std::printf("\n");
		}
		// Auto (4-fach) muss in den Mitten sauber sein, und jede Stufe hilft
		assert(a[2][0].low < -70.0 && a[2][1].low < -60.0 && a[2][2].low < -55.0);
		assert(a[1][1].low < a[0][1].low && a[2][1].low < a[1][1].low);
	}
}

// --- Test 8: Auswahl der Überabtastung und Laufzeit ----------------------------
static void testOversampling() {
	assert(oversamplingStages(OS_AUTO, 44100.f) == 2);
	assert(oversamplingStages(OS_AUTO, 48000.f) == 2);
	assert(oversamplingStages(OS_AUTO, 88200.f) == 1);
	assert(oversamplingStages(OS_AUTO, 96000.f) == 1);
	assert(oversamplingStages(OS_AUTO, 176400.f) == 0);
	assert(oversamplingStages(OS_AUTO, 192000.f) == 0);
	assert(oversamplingStages(OS_NONE, 44100.f) == 0);
	assert(oversamplingStages(OS_8X, 192000.f) == 3);

	// Laufzeit: Schwerpunkt der Impulsantwort im linearen Bereich
	std::printf("Test 8: Laufzeit in Samples:");
	const double expect[4] = {0.5, 23.25, 34.625, 40.3125};
	for (int m = 0; m < 4; m++) {
		Voice v;
		v.outputStage = STAGE_CLEAN;
		v.lowpassOn = false;
		v.configure(48000.f, (OversamplingMode) (m + 1), STAGE_CLEAN);
		v.coupling.r = 1.f;   // Hochpass aus, sonst verschiebt er den Schwerpunkt
		double sum = 0, mom = 0;
		for (int i = 0; i < 400; i++) {
			Input in;
			in.sig = (i == 0) ? 1.f : 0.f;
			double y = v.process(in);
			sum += y;
			mom += i * y;
		}
		std::printf(" %d-fach %.2f", 1 << m, mom / sum);
		assert(std::fabs(mom / sum - expect[m]) < 0.05);
	}
	std::printf("\n");
}

// --- Test 9: Ausgangspegel ueber TIMBRE (Spitze in V) ---------------------------
static void testLevels() {
	const int fs = 48000;
	double maxAll = 0;
	for (int lp = 1; lp >= 0; lp--) for (int hz : {55, 220, 880, 3520}) {
		std::printf("Test 9: Tiefpass %s, %4d Hz:", lp ? "an " : "aus", hz);
		for (int t = 0; t <= 4; t++) {
			Voice v;
			v.outputStage = STAGE_CLEAN;
			v.lowpassOn = lp != 0;
			v.configure((float) fs, OS_AUTO, STAGE_CLEAN);
			Input in;
			in.timbre = t * 0.25f;
			double p = peak(runSine(v, in, hz, 5.0, fs));
			maxAll = std::fmax(maxAll, p);
			std::printf("  %3d %% %.1f V", t * 25, p);
		}
		std::printf("\n");
	}
	assert(maxAll > 4.5 && maxAll < 6.5);
}

// --- Test 10: Hochpass am Ausgang abschaltbar --------------------------------
static void testCouplingSwitch() {
	// Konstante Spannung: mit Hochpass klingt sie ab, ohne bleibt sie stehen
	Input in;
	in.sig = 2.f;
	double level[2];
	for (int on = 0; on < 2; on++) {
		Voice v;
		v.outputStage = STAGE_CLEAN;
		v.configure(48000.f, OS_AUTO, STAGE_CLEAN);
		v.couplingOn = (on == 1);
		float y = 0.f;
		for (int i = 0; i < 5 * 48000; i++) y = v.process(in);
		level[on] = y;
	}
	double expected = Const::OUT_GAIN * foldStatic(2.f * Const::DRIVE_MIN / Const::IN_REF);
	assert(std::fabs(level[0] - expected) < 1e-3);
	assert(std::fabs(level[1]) < 1e-3);
	std::printf("Test 10: 2 V Gleichspannung am Eingang: ohne Hochpass %.3f V, mit Hochpass %.3f V\n", level[0], level[1]);
}

// --- Test 11: Ausgangsstufe nach der Schaltung ---------------------------------
static void testCircuitStage() {
	// Gegen die Differentialgleichung, in sehr feinen Schritten gerechnet
	const double fs = 192000.0, f = 440.0, tau = 1.0 / (2.0 * PI * Const::LOWPASS_HZ);
	const int sub = 120;
	CircuitStageT<float> c;
	c.setRate((float) fs);
	double v = 0.0, maxDiff = 0.0;
	for (int i = 0; i < (int) (0.05 * fs); i++) {
		if (i > 0) for (int k = 0; k < sub; k++) {
			double w = 2.0 * PI * f, t = (i - 1 + (k + 0.5) / sub) / fs, slope;
			double g = Bridge::current(std::fabs(v), slope);
			double u = 3.0 * std::sin(w * t) + tau * 1.25 * w * std::cos(w * t);
			v += (u - v - (v < 0.0 ? -g : g)) / (tau * fs * sub);
		}
		double a = 2.0 * PI * f * i / fs;
		double y = c.process((float) (3.0 * std::sin(a)), (float) (1.25 * std::sin(a)), true);
		if (i > fs * 0.01) maxDiff = std::fmax(maxDiff, std::fabs(y - v));
	}
	std::printf("Test 11: Schaltungsstufe gegen Feinrechnung: max. %.4f V\n", maxDiff);
	assert(maxDiff < 0.002);

	// TIMBRE 0: sauberer Sinus; Pegel über Tonhöhe und TIMBRE gleichmäßig um 5 V
	for (double hz : {55.0, 880.0, 3520.0}) {
		std::printf("Test 11: %4.0f Hz:", hz);
		for (float tim : {0.f, 0.25f, 0.5f, 0.75f, 1.f}) {
			Voice voice;
			voice.configure(48000.f, OS_AUTO, STAGE_CIRCUIT);
			Input in;
			in.timbre = tim;
			std::vector<float> y = runSine(voice, in, hz, 5.0, 48000);
			double p = peak(y), h1 = toneLevel(y, hz, 48000), h3 = toneLevel(y, 3.0 * hz, 48000);
			std::printf("  %3.0f %% %.2f V", 100 * tim, p);
			assert(p > 3.5 && p < 5.5);
			if (tim == 0.f) assert(h3 < 0.02 * h1);
		}
		std::printf("\n");
	}
	// Übersteuert und auf allen Raten: endlich und begrenzt, auch ohne Tiefpass
	for (float rate : {44100.f, 96000.f, 768000.f}) for (int mode = OS_NONE; mode <= OS_8X; mode++) for (int lp = 0; lp < 2; lp++) {
		Voice voice;
		voice.configure(rate, (OversamplingMode) mode, STAGE_CIRCUIT);
		voice.lowpassOn = (lp == 1);
		voice.symmetryExtended = true;
		Input in;
		in.timbre = 1.f;
		in.symmetry = 1.f;
		for (int i = 0; i < 20000; i++) {
			in.sig = (i / 37) % 2 ? 12.f : -12.f;
			float y = voice.process(in);
			assert(std::fabs(y) < 14.f);
		}
	}
}

int main() {
	setvbuf(stdout, NULL, _IONBF, 0);   // Ausgabe sofort, auch wenn ein assert abbricht
	testCurve();
	testAdaa();
	testTimbre();
	testSymmetry();
	testFilters();
	testLimiter();
	testAliasing();
	testOversampling();
	testLevels();
	testCouplingSwitch();
	testCircuitStage();
	std::printf("Alle Tests bestanden.\n");
	return 0;
}
