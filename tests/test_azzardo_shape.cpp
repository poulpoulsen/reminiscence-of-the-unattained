// Test fuer SHAPE von Fluctuating (AzzardoFluct.hpp)
//   g++ -std=c++11 -O2 -Wall -Wextra -Isrc tests/test_azzardo_shape.cpp -o /tmp/test_azzardo_shape
//   /tmp/test_azzardo_shape
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include "AzzardoFluct.hpp"

using namespace azzardo;

static const double DT = 1.0 / 48000.0;

// Ein Sprung von 0 auf 10 V: Zeit bis 98 % (Anteil am Takt) und Ueberschwingen
static void testStep() {
	std::printf("SHAPE   98 %% erreicht nach (Anteil am Takt)   Ueberschwingen\n");
	double before = 1e9;
	for (double s : {0.25, 0.5, 0.75, 1.0}) {
		const double v = 5.0, rate = Fluctuating::rateFromVoltage(v);
		Fluctuating f;
		Rng rng;
		f.reset(0.0, 0.999);
		long settled = 0, i = 0;
		double peak = 0.0;
		do {
			f.process(1.0, v, 1.0, DT, rng, s);
		} while (!f.pulse);
		for (; i < 48000L * 20; i++) {
			if (std::fabs(f.raw() - 10.0) > 0.2)
				settled = i + 1;
			peak = std::fmax(peak, f.raw());
			f.process(1.0, v, 1.0, DT, rng, s);
		}
		double part = settled * DT * rate;
		std::printf("%5.2f %20.3f %28.1f %%\n", s, part, 10.0 * (peak - 10.0));
		assert(part < before || part == 0.0);
		before = part;
		if (s >= 0.5) {
			assert(peak < 10.001);
			assert(part < 0.5);
		}
	}
	assert(before == 0.0);
	std::printf("ok  je weiter rechts, desto schneller; ab der Mitte ohne Ueberschwingen\n");
}

// Ganz rechts: OUT aendert sich nur mit dem Takt, im selben Sample wie PULSE
static void testHard() {
	NoiseCoeffs c;
	NoiseChannel n;
	NoisyTriangle t;
	Fluctuating f;
	Rng rng;
	f.reset(0.5, 0.0);
	float last = 5.f;
	int steps = 0;
	for (long i = 0; i < 48000L * 60; i++) {
		n.process(c, rng);
		t.process(n.dark, DT);
		f.process(t.pos, 7.0, 1.0, DT, rng, 1.0);
		if (f.out() != last) {
			if (i > 0)
				assert(f.pulse);
			steps++;
		}
		last = f.out();
	}
	assert(steps > 300);
	std::printf("ok  SHAPE 1: %d Stufen, alle genau mit PULSE\n", steps);
}

// Spannungsbereich an OUT: bei jeder Stellung fast 0..10 V, weich ohne
// Spruenge. Dazu: wie viele von 16 Stages erreicht eine 0..10-V-Adresse?
static void testRange() {
	std::printf("SHAPE  RATE [Hz]  90 %% der Zeit [V]  Streuung  am Anschlag  Stages (je > 1 %%)\n");
	for (double s : {0.0, 0.25, 0.5, 1.0})
		for (double v : {5.0, 8.0, 10.0}) {
			NoiseCoeffs c;
			NoiseChannel n;
			NoisyTriangle t;
			Fluctuating f;
			Rng rng;
			rng.seed(11);
			f.reset(0.5, 0.0);
			const long N = 48000L * 600;
			static long hist[1001];
			for (long& h : hist)
				h = 0;
			long stage[16] = {0};
			double sum = 0.0, sq = 0.0, last = 5.0, step = 0.0;
			long limit = 0;
			for (long i = 0; i < N; i++) {
				n.process(c, rng);
				t.process(n.dark, DT);
				f.process(t.pos, v, 1.0, DT, rng, s);
				double y = f.out();
				assert(y >= 0.0 && y <= 10.0);
				if (i > 0)
					step = std::fmax(step, std::fabs(y - last));
				last = y;
				sum += y;
				sq += y * y;
				limit += y <= 0.0 || y >= 10.0;
				hist[int(y * 100.0)]++;
				int k = int(y * 1.6);
				stage[k > 15 ? 15 : k]++;
			}
			double lo = -1.0, hi = -1.0;
			long acc = 0;
			for (int k = 0; k <= 1000; k++) {
				acc += hist[k];
				if (lo < 0.0 && acc >= N / 20)
					lo = k * 0.01;
				if (hi < 0.0 && acc >= N * 19 / 20)
					hi = k * 0.01;
			}
			int used = 0;
			for (long k : stage)
				used += k > N / 100;
			double mean = sum / N, dev = std::sqrt(sq / N - mean * mean);
			std::printf("%5.2f %9.2f %11.1f ... %.1f %10.2f %10.2f %% %10d\n", s,
				Fluctuating::rateFromVoltage(v), lo, hi, dev, 100.0 * limit / N, used);
			assert(std::fabs(mean - 5.0) < 0.4 && dev > 2.0 && dev < 3.2);
			assert(lo < 1.5 && hi > 8.5);
			if (s == 0.0)
				assert(step < 0.05);
		}
	std::printf("ok  Bereich\n");
}

// Alle Stellungen, RATEs und Abtastraten bleiben stabil; Regler darf wandern
static void testStable() {
	for (double fs : {44100.0, 48000.0, 192000.0})
		for (double v : {0.0, 5.0, 10.0}) {
			Fluctuating f;
			Rng rng;
			f.reset(0.5, 0.0);
			for (long i = 0; i < long(fs) * 10; i++) {
				double s = 0.5 + 0.6 * std::sin(i / fs * 9.0);
				s = s < 0.0 ? 0.0 : (s > 1.0 ? 1.0 : s);
				f.process(rng.uniform(), v, 1.0, 1.0 / fs, rng, s);
				assert(std::isfinite(f.raw()) && f.raw() > -5.0 && f.raw() < 15.0);
			}
		}
	std::printf("ok  stabil bei bewegtem Regler\n");
}

int main() {
	testStep();
	testHard();
	testStable();
	testRange();
	std::printf("Alle Tests bestanden.\n");
	return 0;
}
