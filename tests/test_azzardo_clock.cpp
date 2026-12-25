// Test fuer den externen Takt von Fluctuating (AzzardoFluct.hpp)
//   g++ -std=c++11 -O2 -Wall -Wextra -Isrc tests/test_azzardo_clock.cpp -o /tmp/test_azzardo_clock
//   /tmp/test_azzardo_clock
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <initializer_list>
#include <vector>
#include "AzzardoFluct.hpp"

using namespace azzardo;

static const double DT = 1.0 / 48000.0;

static double volts(int index) {
	return 10.0 * index / (ClockFollower::RATIOS - 1);
}

// Alle 13 Verhaeltnisse: Zahl der Takte, gleiche Abstaende, Gate-Anteil
static void testRatios() {
	const long P = 24000;  // 0,5 s
	std::printf("Verhaeltnis   Takte in 96 Clock-Pulsen   Gate-Anteil\n");
	for (int i = 0; i < ClockFollower::RATIOS; i++) {
		int div = ClockFollower::divider(i), mul = ClockFollower::multiplier(i);
		Fluctuating f;
		Rng rng;
		f.reset(0.5, 0.0);
		int ticks = 0;
		long last = -1, on = 0;
		for (long n = 0; n < 112 * P; n++) {
			f.process(0.5, volts(i), 1.0, DT, rng, 0.0, 0.7071, true, n % P == 0);
			if (n < 16 * P)
				continue;   // eingeschwungen
			on += f.gate;
			if (f.pulse) {
				ticks++;
				if (last >= 0)
					assert(std::labs((n - last) - P * div / mul) <= 1);
				last = n;
				if (mul == 1)
					assert(n % P == 0);   // genau auf der Clock
				else if ((ticks - 1) % mul == 0)
					assert(n % P == 0);
			}
		}
		double share = double(on) / (96 * P);
		std::printf("%5s%-2d %18d %21.3f\n", div > 1 ? "/" : "x", div > 1 ? div : mul, ticks, share);
		assert(ticks == 96 * mul / div);
		assert(std::fabs(share - 0.5) < 0.005);
	}
	std::printf("ok  alle Verhaeltnisse genau im Raster\n");
}

// Ohne Clock-Kabel aendert sich nichts, ohne Pulse bleibt alles stehen
static void testStop() {
	Fluctuating f;
	Rng rng;
	f.reset(0.5, 0.0);
	for (long n = 0; n < 48000 * 5; n++)
		assert((f.process(0.5, 5.0, 1.0, DT, rng, 1.0, 1.0, true, false), !f.pulse && !f.gate));
	// 8 Pulse, dann Stopp: kein Puls mehr, Gate zu, OUT steht
	for (long n = 0; n < 8 * 12000; n++)
		f.process(0.5, volts(9), 1.0, DT, rng, 1.0, 1.0, true, n % 12000 == 0);
	float hold = 0.f;
	for (long n = 0; n < 48000 * 10; n++) {
		f.process(0.5, volts(9), 1.0, DT, rng, 1.0, 1.0, true, false);
		if (n == 100)
			hold = f.out();
		if (n > 100)
			assert(!f.pulse && !f.gate && f.out() == hold);
	}
	std::printf("ok  Clock-Stopp: keine Pulse, Gate zu, OUT steht\n");
}

// Nach einem Stopp zaehlt /4 ab dem ersten Puls, das Tempo bleibt bekannt
static void testRestart() {
	for (int stopAfter = 9; stopAfter < 13; stopAfter++) {
		Fluctuating f;
		Rng rng;
		f.reset(0.5, 0.0);
		for (long n = 0; n < stopAfter * 6000L; n++)
			f.process(0.5, volts(3), 1.0, DT, rng, 0.0, 0.7071, true, n % 6000 == 0);
		for (long n = 0; n < 48000 * 3; n++)
			f.process(0.5, volts(3), 1.0, DT, rng, 0.0, 0.7071, true, false);
		long on = 0;
		for (long n = 0; n < 16 * 6000; n++) {
			f.process(0.5, volts(3), 1.0, DT, rng, 0.0, 0.7071, true, n % 6000 == 0);
			assert(f.pulse == (n % 24000 == 0));
			on += f.gate;
		}
		assert(std::labs(on - 48000) < 50);
	}
	std::printf("ok  Neustart nach Pause: /4 beginnt auf dem ersten Puls\n");
}

// Deutlich langsamere Clock (mehr als Faktor 4) wird ab dem zweiten Abstand uebernommen
static void testSlower() {
	ClockFollower c;
	for (long n = 0; n < 10 * 2400; n++)
		c.process(5.0, n % 2400 == 0, DT);
	for (long n = 0; n < 4 * 48000; n++)
		c.process(5.0, n % 48000 == 0, DT);
	assert(std::fabs(c.rate - 1.0) < 0.001);
	std::printf("ok  Tempowechsel um den Faktor 20\n");
}

// Unregelmaessige Clock, wechselnde Verhaeltnisse: Pause zwischen Gates bleibt
static void testIrregular() {
	Rng r;
	double shortest = 1.0;
	int pulses = 0, gates = 0;
	for (double knob : {0.2, 0.7071, 1.0}) {
		Fluctuating f;
		Rng rng;
		f.reset(0.5, 0.0);
		long next = 0, off = 1000;
		bool last = false;
		for (long n = 0; n < 48000L * 120; n++) {
			bool edge = n == next;
			if (edge)
				next = n + 480 + long(r.uniform() * 24000);
			double v = 5.0 + 5.0 * std::sin(n * 0.0001);
			f.process(0.5, v, 1.0, DT, rng, 0.5, knob, true, edge);
			assert(std::isfinite(f.raw()));
			pulses += f.pulse;
			if (f.gate && !last) {
				gates++;
				shortest = std::fmin(shortest, off * DT);
			}
			off = f.gate ? 0 : off + 1;
			last = f.gate;
		}
	}
	assert(shortest >= 0.001 - 0.6 * DT);
	std::printf("ok  unregelmaessige Clock: %d Pulse, %d Gates, kuerzeste Pause %.2f ms\n",
		pulses, gates, 1e3 * shortest);
}

// Beide Kanaele an derselben Clock: verschiedene, gleichverteilte Werte
static void testIndependent() {
	Fluctuating a, b;
	Rng rng;
	a.reset(0.5, 0.0);
	b.reset(0.5, 0.5);
	double sa = 0, sb = 0, saa = 0, sbb = 0, sab = 0;
	int k = 0, hist[10] = {0};
	for (long n = 0; n < 4800L * 20000; n++) {
		a.process(0.5, 5.0, 1.0, DT, rng, 1.0, 0.5, true, n % 4800 == 0);
		b.process(0.5, 5.0, 1.0, DT, rng, 1.0, 0.5, true, n % 4800 == 0);
		if (n % 4800 == 100) {
			double x = a.out(), y = b.out();
			sa += x; sb += y; saa += x * x; sbb += y * y; sab += x * y;
			hist[int(x * 0.9999)]++;
			k++;
		}
	}
	double c = (sab / k - sa / k * sb / k)
		/ std::sqrt((saa / k - sa / k * sa / k) * (sbb / k - sb / k * sb / k));
	for (int h : hist)
		assert(h > k / 10 * 0.9 && h < k / 10 * 1.1);
	assert(std::fabs(c) < 0.03);
	std::printf("ok  zwei Kanaele an einer Clock: Zusammenhang %.3f, gleichverteilt\n", c);
}

// Kabel stecken und ziehen im Lauf
static void testPlug() {
	Fluctuating f;
	Rng rng;
	f.reset(0.5, 0.0);
	bool last = false;
	int pulses = 0;
	for (long n = 0; n < 48000L * 60; n++) {
		bool clocked = (n / 70000) % 2;
		f.process(0.5, 7.0, 1.0, DT, rng, 0.0, 1.0, clocked, clocked && n % 5000 == 0);
		assert(std::isfinite(f.raw()));
		if (f.pulse)
			pulses++;
		last = f.gate;
	}
	(void) last;
	assert(pulses > 200);
	std::printf("ok  Kabel stecken und ziehen\n");
}

int main() {
	testRatios();
	testStop();
	testRestart();
	testSlower();
	testIrregular();
	testIndependent();
	testPlug();
	std::printf("Alle Tests bestanden.\n");
	return 0;
}
