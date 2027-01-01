// Test fuer MIX, die Ueberblendung der drei Rauschfarben (AzzardoFluct.hpp)
//   g++ -std=c++11 -O2 -Wall -Wextra -Isrc tests/test_azzardo_mix.cpp -o /tmp/test_azzardo_mix
//   /tmp/test_azzardo_mix
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include "AzzardoFluct.hpp"

using namespace azzardo;

static double db(double x) {
	return 20.0 * std::log10(x);
}

// Berechnete Leistungen gegen die Summe ueber die Impulsantwort (exakt)
static void testPowers() {
	for (double fs : {44100.0, 48000.0, 88200.0, 96000.0, 192000.0, 768000.0}) {
		NoiseCoeffs c;
		c.setSampleRate(fs);
		NoiseChannel n;
		double pp = 0, dd = 0, wp = 0, wd = 0, pd = 0;
		for (long i = 0; i < long(2.0 * fs); i++) {
			n.process(c, i == 0 ? 1.0 : 0.0);
			pp += n.pink * n.pink;
			dd += n.dark * n.dark;
			pd += n.pink * n.dark;
			wp += n.white * n.pink;
			wd += n.white * n.dark;
		}
		assert(std::fabs(c.pp - pp) < 0.003);
		assert(std::fabs(c.dd - dd) < 0.003);
		assert(std::fabs(c.pd - pd) < 0.003);
		assert(std::fabs(c.wp - wp) < 1e-9);
		assert(std::fabs(c.wd - wd) < 1e-9);
	}
	std::printf("ok  Leistungen und Kovarianzen stimmen mit der Impulsantwort ueberein\n");
}

// Gemessener Pegel ueber den ganzen Weg, 21 Stellungen
static void testEqualPower() {
	for (double fs : {44100.0, 48000.0, 96000.0, 192000.0}) {
		NoiseCoeffs c;
		c.setSampleRate(fs);
		NoiseChannel n;
		Rng rng;
		rng.seed(11);
		NoiseMix m[21];
		double sum[21] = {}, plain[21] = {};
		for (int k = 0; k < 21; k++)
			m[k].set(c, k / 20.0);
		const long N = long(fs * 200);
		for (long i = 0; i < N; i++) {
			n.process(c, rng);
			for (int k = 0; k < 21; k++) {
				double y = m[k].process(n.white, n.pink, n.dark);
				sum[k] += y * y;
			}
		}
		double lo = 99, hi = -99, worst = 0;
		for (int k = 0; k < 21; k++) {
			double r = db(std::sqrt(sum[k] / N));
			lo = std::fmin(lo, r);
			hi = std::fmax(hi, r);
			// zum Vergleich: Ausgleich ohne Verwandtschaft der drei Farben
			plain[k] = r + db(1.0 / std::sqrt(m[k].w * m[k].w + m[k].p * m[k].p + m[k].d * m[k].d));
			worst = std::fmax(worst, plain[k]);
		}
		std::printf("ok  %6.0f Hz: Pegel %+.2f bis %+.2f dB (ohne Korrektur bis %+.2f dB)\n", fs, lo, hi, worst);
		assert(lo > -0.2 && hi < 0.2);
		assert(worst > 1.0);
	}
}

// Enden rein, Mitte 1:2:1, Anteile laufen gleichmaessig, Grenzen und NaN
static void testShares() {
	NoiseCoeffs c;
	NoiseMix m;
	m.set(c, 0.0);
	assert(m.w == 1.0 && m.p == 0.0 && m.d == 0.0);
	m.set(c, 1.0);
	assert(m.w == 0.0 && m.p == 0.0 && std::fabs(m.d - 1.0) < 0.02);
	m.set(c, 0.5);
	assert(std::fabs(m.p / m.w - 2.0) < 1e-9 && std::fabs(m.d / m.w - 1.0) < 1e-9);
	double lastW = 2.0, lastD = -1.0;
	for (int k = 0; k <= 1000; k++) {
		m.set(c, k / 1000.0);
		assert(m.w < lastW + 1e-12 && m.d > lastD - 1e-12);
		assert(k == 0 || k == 1000 || (m.w > 0 && m.p > 0 && m.d > 0));
		lastW = m.w;
		lastD = m.d;
	}
	NoiseMix a;
	a.set(c, -3.0);
	assert(a.w == 1.0 && a.d == 0.0);
	a.set(c, NAN);
	assert(a.w == 1.0 && a.d == 0.0);
	a.set(c, 7.0);
	assert(a.w == 0.0 && a.d == m.d);
	std::printf("ok  Enden rein, Mitte 1:2:1, WHITE faellt und DARK steigt ueber den ganzen Weg\n");
}

int main() {
	testPowers();
	testShares();
	testEqualPower();
	std::printf("Alle Tests bestanden.\n");
	return 0;
}
