// Test fuer src/AzzardoHold.hpp (ohne Rack)
//
// Aufruf aus dem Plugin-Ordner:
//   g++ -std=c++11 -O2 -Wall -Wextra -Isrc tests/test_azzardo_hold.cpp -o /tmp/test_azzardo_hold
//   /tmp/test_azzardo_hold

#undef NDEBUG
#include <cassert>
#include <cstdio>

#include "AzzardoHold.hpp"

using namespace azzardo;

static const float DT = 1.f / 48000.f;

static bool near(double a, double b, double tol) {
	return std::fabs(a - b) <= tol;
}

// Haelt Eingang und Gate fuer eine Dauer in Sekunden
static void run(SampleHold& s, float in, bool gate, float seconds,
	float window = SampleHold::windowOriginal()) {
	int n = int(seconds / DT + 0.5f);
	for (int i = 0; i < n; i++)
		s.process(in, gate, DT, window);
}

static void testAlternate() {
	SampleHold s;
	run(s, 9.f, false, 0.02f);
	assert(s.a == 0.f && s.b == 0.f);  // ohne Puls passiert nichts

	const float in[4] = {1.f, -2.f, 3.f, 4.f};
	for (int i = 0; i < 4; i++) {
		run(s, in[i], true, 0.02f);
		assert(s.outAll() == in[i]);
		// Pulse 1 und 3 gehen an A, 2 und 4 an B
		assert(s.pulseA() == (i % 2 == 0));
		assert(s.pulseB() == (i % 2 == 1));
		run(s, 7.f, false, 0.05f);     // Eingang aendert sich, Werte bleiben
		assert(s.outAll() == in[i]);
		assert(!s.pulseA() && !s.pulseB());
	}
	assert(s.a == 3.f && s.b == 4.f);
	std::printf("ok  S&H: abwechselnd A/B, ALL, Pulse mit Gate-Laenge\n");
}

static void testWindow() {
	// Wert kommt erst ein Sample nach dem Puls an und wird noch erfasst
	SampleHold s;
	s.process(0.f, false, DT, SampleHold::windowOriginal());
	s.process(1.f, true, DT, SampleHold::windowOriginal());
	run(s, 5.f, true, 0.02f);
	assert(s.a == 5.f);

	// Aenderung nach dem Fenster wird ignoriert, auch bei gehaltenem Gate
	run(s, 8.f, true, 0.1f);
	assert(s.a == 5.f);

	// Kurzer Trigger: Fenster laeuft trotzdem zu Ende
	SampleHold t;
	t.process(0.f, false, DT, SampleHold::windowOriginal());
	run(t, 1.f, true, 0.001f);
	run(t, 2.f, false, 0.003f);
	assert(t.a == 2.f);
	run(t, 3.f, false, 0.02f);
	assert(t.a == 3.f);
	run(t, 9.f, false, 0.02f);
	assert(t.a == 3.f);

	// Kurzes Fenster: nach 0,2 ms wird gehalten
	SampleHold u;
	u.process(0.f, false, DT, SampleHold::windowShort());
	run(u, 1.f, true, 0.0002f, SampleHold::windowShort());
	run(u, 2.f, true, 0.001f, SampleHold::windowShort());
	assert(u.a == 1.f);
	std::printf("ok  S&H: Abtastfenster 6,9 ms und 0,1 ms\n");
}

static void testLoadedGate() {
	// Gate liegt beim Laden schon an: kein Puls
	SampleHold s;
	run(s, 5.f, true, 0.02f);
	assert(s.a == 0.f && !s.pulseA() && !s.pulseB());
	run(s, 5.f, false, 0.001f);
	run(s, 5.f, true, 0.001f);
	assert(s.a == 5.f && s.pulseA());
	std::printf("ok  S&H: anliegendes Gate loest beim Laden nicht aus\n");
}

static void testTimeRange() {
	assert(near(Integrator::timeFromVoltage(0.f), 0.010, 1e-9));
	assert(near(Integrator::timeFromVoltage(10.f), 10.0, 1e-9));
	assert(near(Integrator::timeFromVoltage(5.f), 0.3162, 1e-3));
	assert(near(Integrator::timeFromVoltage(-3.f), 0.010, 1e-9));
	assert(near(Integrator::timeFromVoltage(15.f), 10.0, 1e-9));
	std::printf("ok  Integrator: 10 ms ... 10 s\n");
}

// Exakte Loesung fuer einen Sprung: sinh(d/k) klingt exponentiell ab
static double exactDiff(double d0, double k, double S, double t) {
	return k * std::asinh(std::sinh(d0 / k) * std::exp(-S * t / k));
}

static void testStep() {
	const double rates[3] = {44100.0, 48000.0, 192000.0};
	const float volts[3] = {0.f, 5.f, 10.f};
	for (int r = 0; r < 3; r++) {
		float dt = float(1.0 / rates[r]);
		for (int v = 0; v < 3; v++) {
			double T = Integrator::timeFromVoltage(volts[v]);
			double S = 10.0 / T;
			int n = int(1.2 * T * rates[r]);
			Integrator up, down;
			double worst = 0.0, last = 0.0;
			for (int i = 1; i <= n; i++) {
				up.process(10.f, volts[v], dt);
				down.process(-10.f, volts[v], dt);
				double ideal = 10.0 - exactDiff(10.0, Integrator::knee(), S, i * double(dt));
				worst = std::fmax(worst, std::fabs(up.out - ideal));
				assert(up.out >= last && up.out <= 10.0);  // kein Ueberschwingen
				assert(near(up.out, -down.out, 1e-9));     // symmetrisch
				last = up.out;
			}
			assert(worst < 0.02);
			assert(near(up.out, 10.0, 0.05));
		}
	}

	// Die Rampe ist weit vom Ziel gerade: 5 V nach der halben Zeit
	Integrator g;
	for (int i = 0; i < 24000; i++)
		g.process(10.f, 6.6667f, DT);  // 1 s fuer 10 V
	assert(near(g.out, 5.0, 0.01));
	std::printf("ok  Integrator: Verlauf wie exakte Loesung, 44,1 bis 192 kHz\n");
}

static void testStable() {
	// Extrem grosses dt darf nicht schwingen
	Integrator g;
	for (int i = 0; i < 100; i++) {
		g.process(10.f, 0.f, 0.1f);
		assert(g.out <= 10.0);
	}
	std::printf("ok  Integrator: stabil\n");
}

int main() {
	testAlternate();
	testWindow();
	testLoadedGate();
	testTimeRange();
	testStep();
	testStable();
	std::printf("Alle Tests bestanden.\n");
	return 0;
}
