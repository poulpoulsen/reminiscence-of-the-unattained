// Test fuer STEP von Fluctuating (AzzardoFluct.hpp)
//   g++ -std=c++11 -O2 -Wall -Wextra -Isrc tests/test_azzardo_step.cpp -o /tmp/test_azzardo_step
//   /tmp/test_azzardo_step
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include "AzzardoFluct.hpp"

using namespace azzardo;

static const double DT = 1.0 / 48000.0;

// Gleiche Zufallsfolge, verschiedene Stellungen von SHAPE: STEP ist in jedem
// Sample gleich, aendert sich nur mit dem Takt und entspricht bei SHAPE 1 OUT
static void testIndependent() {
	const double S[4] = {0.0, 0.3, 0.7, 1.0};
	NoiseCoeffs c;
	NoiseChannel n;
	NoisyTriangle t;
	Rng noise, rng[4];
	Fluctuating f[4];
	for (int k = 0; k < 4; k++) {
		rng[k].seed(5);
		f[k].reset(0.3, 0.0);
	}
	assert(std::fabs(f[0].step() - 3.f) < 1e-6f);  // Startwert
	float last = f[0].step();
	int steps = 0;
	double apart = 0.0;
	for (long i = 0; i < 48000L * 60; i++) {
		n.process(c, noise);
		t.process(n.dark, DT);
		for (int k = 0; k < 4; k++) {
			f[k].process(t.pos, 6.0, 1.0, DT, rng[k], S[k]);
			assert(f[k].step() == f[0].step());
		}
		float s = f[0].step();
		assert(s >= 0.f && s <= 10.f);
		assert(f[3].out() == s);
		if (s != last) {
			assert(f[0].pulse);
			steps++;
		}
		last = s;
		apart = std::fmax(apart, std::fabs(f[0].out() - s));
	}
	assert(steps > 150);
	assert(apart > 2.0);  // weiches OUT ist wirklich etwas anderes
	std::printf("ok  %d Stufen, alle genau mit PULSE, unabhaengig von SHAPE\n", steps);
}

// PROB 0: keine Pulse, STEP wechselt trotzdem
static void testProb() {
	Fluctuating f;
	Rng rng;
	f.reset(0.5, 0.0);
	float last = f.step();
	int steps = 0;
	for (long i = 0; i < 48000L * 20; i++) {
		f.process(rng.uniform(), 7.0, 0.0, DT, rng);
		assert(!f.pulse && !f.gate);
		steps += f.step() != last;
		last = f.step();
	}
	assert(steps > 100);
	std::printf("ok  PROB 0: keine Pulse, %d Stufen\n", steps);
}

// Externe Clock 2 Hz bei x1: eine Stufe je Clock-Puls, im selben Sample.
// Danach steht die Clock: STEP haelt, OUT laeuft zu diesem Wert
static void testClock() {
	Fluctuating f;
	Rng rng;
	f.reset(0.5, 0.0);
	float last = f.step();
	int steps = 0;
	for (long i = 0; i < 48000L * 30; i++) {
		bool edge = i % 24000 == 100;
		f.process(0.5, 5.0, 1.0, DT, rng, 0.0, 0.7071, true, edge);
		if (f.step() != last) {
			assert(edge);
			steps++;
		}
		last = f.step();
	}
	assert(steps == 60);
	for (long i = 0; i < 48000L * 60; i++)
		f.process(0.5, 5.0, 1.0, DT, rng, 0.0, 0.7071, true, false);
	assert(f.step() == last);
	assert(std::fabs(f.raw() - last) < 0.01);
	std::printf("ok  externe Clock: %d Stufen auf 60 Pulse, haelt nach dem Stopp\n", steps);
}

int main() {
	testIndependent();
	testProb();
	testClock();
	std::printf("Alle Tests bestanden.\n");
	return 0;
}
