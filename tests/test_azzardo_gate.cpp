// Test fuer GATE von Fluctuating (AzzardoFluct.hpp)
//   g++ -std=c++11 -O2 -Wall -Wextra -Isrc tests/test_azzardo_gate.cpp -o /tmp/test_azzardo_gate
//   /tmp/test_azzardo_gate
#undef NDEBUG
#include <cassert>
#include <cmath>
#include <cstdio>
#include <initializer_list>
#include "AzzardoFluct.hpp"

using namespace azzardo;

// Laenge haengt nur vom Regler ab (als Anteil am Takt), Grenzen 1 ms
static void testLength() {
	std::printf("GATE [%% Regler]  Anteil     0,1 Hz    1,6 Hz     50 Hz   (Gate in ms)\n");
	for (double fs : {44100.0, 48000.0, 192000.0}) {
		const double dt = 1.0 / fs;
		for (double k : {0.05, 0.1, 0.25, 0.5, 0.7071, 0.9, 1.0}) {
			if (fs == 48000.0)
				std::printf("%10.0f %12.1f %%", 100 * k, 100 * Fluctuating::gateShare(k));
			for (double v : {1.0, 5.0, 10.0}) {
				Fluctuating f;
				Rng rng;
				f.reset(0.5, 0.99);
				double period = 1.0 / Fluctuating::rateFromVoltage(v);
				double want = std::fmin(std::fmax(Fluctuating::gateShare(k) * period, 0.001), period - 0.001);
				long on = 0, off = 0;
				for (int ticks = 0; ticks < 4;) {
					f.process(0.5, v, 1.0, dt, rng, 0.0, k);
					if (f.pulse) {
						if (ticks > 0) {
							assert(std::fabs(on * dt - want) <= 2.5 * dt + 1e-6);
							assert(off * dt >= 0.001 - 0.6 * dt);
							if (ticks == 1 && fs == 48000.0)
								std::printf(" %9.1f", on * 1e3 * dt);
						}
						ticks++;
						on = off = 0;
						assert(f.gate);   // beginnt im selben Sample wie der Puls
					}
					if (ticks > 0) {
						if (f.gate) {
							assert(off == 0);   // genau ein Gate pro Takt
							on++;
						}
						else
							off++;
					}
				}
			}
			if (fs == 48000.0)
				std::printf("\n");
		}
	}
	std::printf("ok  Laenge, mindestens 1 ms Pause, Beginn mit dem Puls\n");
}

// Regler GATE auf 0: Pulse ja, Gates nein
static void testZero() {
	for (double v : {3.0, 10.0}) {
		Fluctuating f;
		Rng rng;
		f.reset(0.5, 0.0);
		int pulses = 0;
		for (long i = 0; i < 48000L * 60; i++) {
			f.process(0.5, v, 1.0, 1.0 / 48000.0, rng, 0.0, 0.0);
			pulses += f.pulse;
			assert(!f.gate);
		}
		assert(pulses >= 20);
	}
	std::printf("ok  GATE 0: Pulse, aber kein Gate\n");
}

// PROB: Puls und Gate fallen gemeinsam aus
static void testProbability() {
	for (double p : {0.0, 0.5, 1.0}) {
		Fluctuating f;
		Rng rng;
		f.reset(0.5, 0.0);
		int pulses = 0;
		bool last = false;
		for (long i = 0; i < 48000L * 100; i++) {
			f.process(0.5, 8.0, p, 1.0 / 48000.0, rng, 0.0, 1.0);
			assert((f.gate && !last) == f.pulse);
			last = f.gate;
			pulses += f.pulse;
		}
		std::printf("ok  PROB %3.0f %%: %d Pulse, ebenso viele Gates\n", 100 * p, pulses);
	}
}

// Schnelle, starke CV auf RATE, auch mit Spruengen, und bewegter Regler GATE:
// zwischen zwei Gates immer 1 ms Pause, kein Gate ohne Puls
static void testModulation() {
	const double dt = 1.0 / 48000.0;
	double shortest = 1.0, latest = 0.0;
	int pulses = 0, gates = 0;
	for (int square = 0; square < 2; square++)
		for (double k : {0.3, 1.0, -1.0})
			for (double lfo : {0.3, 3.0, 40.0, 700.0}) {
				Fluctuating f;
				Rng rng;
				f.reset(0.5, 0.0);
				bool last = false;
				long off = 1000, since = 0;
				bool free = false;   // Puls da, sein Gate noch nicht
				for (long i = 0; i < 48000L * 60; i++) {
					double w = std::sin(2.0 * AZ_PI * lfo * i * dt);
					double v = square ? (w > 0 ? 10.0 : 0.0) : 5.0 + 7.0 * w;
					double knob = k < 0 ? 0.5 + 0.5 * std::sin(i * 0.0007) : k;
					f.process(0.5, v, 1.0, dt, rng, 0.0, knob);
					since++;
					if (f.pulse) {
						pulses++;
						since = 0;
						free = true;
					}
					if (f.gate && !last) {
						assert(free);
						free = false;
						gates++;
						shortest = std::fmin(shortest, off * dt);
						latest = std::fmax(latest, since * dt);
					}
					off = f.gate ? 0 : off + 1;
					last = f.gate;
				}
			}
	assert(shortest >= 0.001 - 0.6 * dt);
	assert(latest <= 0.001 + dt);
	std::printf("ok  Modulation: %d Pulse, %d Gates, kuerzeste Pause %.2f ms, Beginn hoechstens %.2f ms nach dem Puls\n",
		pulses, gates, 1e3 * shortest, 1e3 * latest);
}

int main() {
	testLength();
	testZero();
	testProbability();
	testModulation();
	std::printf("Alle Tests bestanden.\n");
	return 0;
}
