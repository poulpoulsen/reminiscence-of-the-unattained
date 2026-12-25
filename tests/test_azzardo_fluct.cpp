// Test fuer src/AzzardoFluct.hpp (ohne Rack)
//
// Aufruf aus dem Plugin-Ordner:
//   g++ -std=c++11 -O2 -Wall -Wextra -Isrc tests/test_azzardo_fluct.cpp -o /tmp/test_azzardo_fluct
//   /tmp/test_azzardo_fluct

#undef NDEBUG
#include <cassert>
#include <cstdio>
#include <vector>

#include "AzzardoFluct.hpp"

using namespace azzardo;

static bool near(double a, double b, double tol) {
	return std::fabs(a - b) <= tol;
}

// Betrag des Frequenzgangs in dB aus der Impulsantwort
static double gainDb(const std::vector<double>& h, double f, double fs) {
	double re = 0, im = 0;
	for (size_t i = 0; i < h.size(); i++) {
		double p = 2.0 * AZ_PI * f * double(i) / fs;
		re += h[i] * std::cos(p);
		im -= h[i] * std::sin(p);
	}
	return 10.0 * std::log10(re * re + im * im);
}

static void testNoiseSpectrum() {
	const double rates[3] = {44100.0, 48000.0, 96000.0};
	for (int r = 0; r < 3; r++) {
		double fs = rates[r];
		NoiseCoeffs c;
		c.setSampleRate(fs);
		NoiseChannel n;
		std::vector<double> hp, hd;
		for (int i = 0; i < int(fs); i++) {
			n.process(c, i == 0 ? 1.0 : 0.0);
			hp.push_back(n.pink);
			hd.push_back(n.dark);
		}
		// Rosa: von 20 Hz bis 10 kHz hoechstens 1 dB neben der Geraden
		double ref = gainDb(hp, 1000.0, fs), worst = 0.0;
		for (double f = 20.0; f <= 10500.0; f *= std::pow(2.0, 1.0 / 3.0)) {
			double e = gainDb(hp, f, fs) - ref + 10.0 * std::log10(f / 1000.0);
			worst = std::fmax(worst, std::fabs(e));
		}
		assert(worst < 1.0);
		// Dunkel: 6 dB pro Oktave, hoechster Punkt bei 14 Hz
		assert(near(gainDb(hd, 200, fs) - gainDb(hd, 400, fs), 6.0, 0.2));
		assert(near(gainDb(hd, 1000, fs) - gainDb(hd, 2000, fs), 6.0, 0.2));
		assert(gainDb(hd, 14, fs) > gainDb(hd, 7, fs) + 6.0);
		assert(gainDb(hd, 14, fs) > gainDb(hd, 28, fs) + 6.0);
		std::printf("ok  Noise %5.0f Hz: rosa hoechstens %.2f dB daneben\n", fs, worst);
	}
}

static void testNoiseLevel() {
	const double rates[3] = {44100.0, 48000.0, 192000.0};
	for (int r = 0; r < 3; r++) {
		NoiseCoeffs c;
		c.setSampleRate(rates[r]);
		NoiseChannel n;
		Rng rng;
		rng.seed(1);
		int N = int(rates[r]) * 60;
		double sw = 0, sp = 0, sd = 0;
		for (int i = 0; i < N; i++) {
			n.process(c, rng);
			sw += n.white * n.white;
			sp += n.pink * n.pink;
			sd += n.dark * n.dark;
		}
		double w = std::sqrt(sw / N), p = std::sqrt(sp / N), d = std::sqrt(sd / N);
		std::printf("    Effektivwerte bei %6.0f Hz: %.2f / %.2f / %.2f\n", rates[r], w, p, d);
		assert(near(w, 1.0, 0.01) && near(p, 1.0, 0.12) && near(d, 1.0, 0.12));
	}
	std::printf("ok  Noise: gleiche Pegel, unabhaengig von der Abtastrate\n");
}

static void testRates() {
	assert(near(Fluctuating::rateFromVoltage(0.0), 0.05, 1e-9));
	assert(near(Fluctuating::rateFromVoltage(10.0), 50.0, 1e-9));
	assert(near(Fluctuating::rateFromVoltage(-1.0), 0.05, 1e-9));
	assert(near(Fluctuating::rateFromVoltage(11.0), 50.0, 1e-9));
	double last = 0.0;
	for (double v = 0.0; v <= 10.0; v += 0.01) {
		double f = Fluctuating::cutoffFromRate(Fluctuating::rateFromVoltage(v));
		assert(f > last && f < last * 1.05 + 0.005);  // stetig steigend
		last = f;
	}
	std::printf("ok  Fluctuating: 0,05 ... 50 Hz, Filter folgt\n");
}

struct Bench {
	NoiseCoeffs c;
	NoiseChannel n;
	NoisyTriangle t;
	Fluctuating f1, f2;
	Rng rng;
	double dt;

	Bench(double fs, uint64_t seed) : dt(1.0 / fs) {
		c.setSampleRate(fs);
		rng.seed(seed);
		f1.reset(0.5, 0.0);
		f2.reset(0.5, 0.5);
	}
	void step(double v1, double v2, double prob) {
		n.process(c, rng);
		t.process(n.dark, dt);
		f1.process(t.pos, v1, prob, dt, rng);
		f2.process(t.pos, v2, prob, dt, rng);
	}
};

static double correlation(const std::vector<double>& a, const std::vector<double>& b) {
	double ma = 0, mb = 0, sab = 0, saa = 0, sbb = 0;
	size_t N = a.size();
	for (size_t i = 0; i < N; i++) {
		ma += a[i] / double(N);
		mb += b[i] / double(N);
	}
	for (size_t i = 0; i < N; i++) {
		sab += (a[i] - ma) * (b[i] - mb);
		saa += (a[i] - ma) * (a[i] - ma);
		sbb += (b[i] - mb) * (b[i] - mb);
	}
	return sab / std::sqrt(saa * sbb);
}

static void testSource() {
	// Das Dreieck, 25-mal pro Sekunde abgetastet
	Bench b(48000.0, 7);
	std::vector<double> x;
	int hist[10] = {0};
	const int S = 20000;
	for (int s = 0; s < S; s++) {
		for (int i = 0; i < 1920; i++) {
			b.n.process(b.c, b.rng);
			b.t.process(b.n.dark, b.dt);
		}
		x.push_back(b.t.pos);
		int k = int(b.t.pos * 10.0);
		hist[k > 9 ? 9 : k]++;
	}
	for (int k = 0; k < 10; k++)
		assert(hist[k] > S / 10 * 0.85 && hist[k] < S / 10 * 1.15);
	std::vector<double> a(x.begin(), x.end() - 1), c(x.begin() + 1, x.end());
	double r = correlation(a, c);
	std::printf("ok  Quelle: gleichverteilt, Zusammenhang aufeinander folgender Werte %.3f\n", r);
	assert(std::fabs(r) < 0.05);
}

static void testOutput() {
	const double volts[3] = {5.0, 8.0, 10.0};
	for (int v = 0; v < 3; v++) {
		Bench b(48000.0, 11);
		std::vector<double> o1, o2;
		double maxStep = 0, last = b.f1.out(), sum = 0, sq = 0, lo = 10, hi = 0;
		int N = 48000 * 300, pulses = 0;
		for (int i = 0; i < N; i++) {
			b.step(volts[v], volts[v], 1.0);
			double y = b.f1.out();
			assert(y >= 0.0 && y <= 10.0);
			maxStep = std::fmax(maxStep, std::fabs(y - last));
			last = y;
			sum += y;
			sq += y * y;
			lo = std::fmin(lo, y);
			hi = std::fmax(hi, y);
			pulses += b.f1.pulse;
			if (i % 480 == 0) {
				o1.push_back(y);
				o2.push_back(b.f2.out());
			}
		}
		double mean = sum / N, dev = std::sqrt(sq / N - mean * mean);
		double rate = Fluctuating::rateFromVoltage(volts[v]);
		double r = correlation(o1, o2);
		std::printf("    RATE %5.2f Hz: %.1f ... %.1f V, Streuung %.2f V, Kanal 1/2 %.2f\n",
			rate, lo, hi, dev, r);
		assert(near(pulses, rate * 300.0, 1.5));
		assert(near(mean, 5.0, 0.4));
		assert(dev > 1.0 && dev < 3.2);
		assert(maxStep < 0.05);  // gleitet, keine Spruenge
		assert(std::fabs(r) < 0.15);
	}
	std::printf("ok  Fluctuating: gleitend, 0 ... 10 V, zwei verschiedene Kanaele\n");
}

static void testProbability() {
	const double probs[5] = {0.0, 0.25, 0.5, 0.75, 1.0};
	for (int p = 0; p < 5; p++) {
		Rng rng;
		rng.seed(3);
		Fluctuating f;
		f.reset(0.5, 0.0);
		int pulses = 0;
		const int N = 48000 * 200;  // 10000 Takte bei 50 Hz
		for (int i = 0; i < N; i++) {
			f.process(0.5, 10.0, probs[p], 1.0 / 48000.0, rng);
			pulses += f.pulse;
		}
		assert(near(pulses / 10000.0, probs[p], 0.02));
		if (p == 0)
			assert(pulses == 0);
		if (p == 4)
			assert(near(pulses, 10000, 1));
	}
	std::printf("ok  PROB: 0 / 25 / 50 / 75 / 100 %%\n");
}

static void testSlowPrecision() {
	// Langsamster Takt bei hoher Abtastrate: 20 s pro Puls
	Rng rng;
	Fluctuating f;
	f.reset(0.5, 0.0);
	int first = 0;
	for (int i = 1; i <= 192000 * 21 && !first; i++) {
		f.process(0.5, 0.0, 1.0, 1.0 / 192000.0, rng);
		if (f.pulse)
			first = i;
	}
	assert(near(first / 192000.0, 20.0, 0.001));
	std::printf("ok  Langsamster Takt genau (20 s bei 192 kHz)\n");
}

int main() {
	testNoiseSpectrum();
	testNoiseLevel();
	testRates();
	testSource();
	testOutput();
	testProbability();
	testSlowPrecision();
	std::printf("Alle Tests bestanden.\n");
	return 0;
}
