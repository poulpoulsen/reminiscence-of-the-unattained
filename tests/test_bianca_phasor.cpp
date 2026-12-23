// Test fuer den Phasor-Ausgang (Afg::phasorVoltage() in src/Sofonisba.hpp).
// Ohne Rack-SDK. Bauen/Starten aus dem Plugin-Ordner:  sh tests/run_phasor_test.sh
#define NEW_ENGINE
#include "engine_driver.hpp"
#include <chrono>
#include <cmath>
#include <functional>

static int failed = 0;
static void check(bool ok, const char* what) {
	printf("%s  %s\n", ok ? "ok    " : "FEHLER", what);
	if (!ok) failed++;
}

struct PRig : Rig {
	PRig() {
		dt = 1e-4f;
		for (int i = 0; i < NUM_STAGES; i++) time[i] = 0.05f + 0.01f * (i % 5);
		afg.running = true;
	}
	void only(int first1, int last1) {
		mod[0] &= ~MOD_FIRST;
		mod[NUM_STAGES - 1] &= ~MOD_LAST;
		mod[first1 - 1] |= MOD_FIRST;
		mod[last1 - 1] |= MOD_LAST;
		afg.currentStage = first1 - 1;
	}
	void allTimes(float t) { for (float& x : time) x = t; }
	void curveAll(int bit, float power, bool slope = true) {
		for (int i = 0; i < NUM_STAGES; i++) {
			mod[i] |= bit | (slope ? MOD_SLOPED : 0);
			curve[i] = power;
		}
	}
	float y() { return afg.phasorVoltage(time, mod, curve); }
	float run(int n) { for (int k = 0; k < n; k++) step(); return y(); }
};

struct Stat { float mn = 99, mx = -99; int wraps = 0, jumps = 0, turns = 0, up = 0, down = 0; };

// Schritte ueber 9 V = Ruecksprung am Zyklusende, ueber 0,1 V = Sprung.
static Stat scan(PRig& g, int n = 40000, std::function<void(PRig&, int)> before = nullptr, float jumpLimit = 0.1f) {
	Stat s;
	float last = 0;
	int dir = 0;
	for (int k = 0; k < n; k++) {
		if (before) before(g, k);
		g.step();
		float v = g.y();
		s.mn = std::min(s.mn, v);
		s.mx = std::max(s.mx, v);
		if (k) {
			float d = v - last;
			if (std::fabs(d) > 9.f) s.wraps++;
			else if (std::fabs(d) > jumpLimit) s.jumps++;
			else if (std::fabs(d) > 1e-6f) {
				int nd = d > 0 ? 1 : -1;
				(nd > 0 ? s.up : s.down)++;
				if (dir && nd != dir) s.turns++;
				dir = nd;
			}
		}
		last = v;
	}
	return s;
}
static bool full(const Stat& s) { return s.mn < 0.03f && s.mx > 9.97f && s.mx <= 10.f; }
static bool rising(const Stat& s) { return full(s) && s.wraps > 0 && !s.jumps && !s.down; }

static std::function<void(PRig&, int)> clockEvery(int period) {
	return [period](PRig& g, int k) { g.advConnected = true; g.advV = (k % period) < 20 ? 10.f : 0.f; };
}

int main() {
	{ PRig g; check(rising(scan(g)), "freier Lauf, ungleiche Zeiten: 0-10 V ohne Sprung"); }
	{
		PRig g; g.allTimes(0.05f);
		float dev = 0;
		for (int k = 1; k < 7900; k++) { g.step(); dev = std::max(dev, std::fabs(g.y() - 10.f * k * g.dt / 0.8f)); }
		check(dev < 0.03f, "gleiche Zeiten: gerade Rampe");
	}
	{ PRig g; g.mod[3] |= MOD_SKIP; g.mod[7] |= MOD_SKIP; check(rising(scan(g)), "Skip: volle 0-10 V"); }
	{ PRig g; g.only(3, 6); check(rising(scan(g)), "Segment 3-6: volle 0-10 V"); }
	{
		PRig g; for (int i = 0; i < NUM_STAGES; i += 2) g.mod[i] |= MOD_MUTE;
		PRig h; bool same = true;
		for (int k = 0; k < 20000; k++) { g.step(); h.step(); same = same && g.y() == h.y(); }
		check(same, "Mute zaehlt mit");
	}
	for (int bit : {(int) MOD_SLEW_EXP, (int) MOD_SLEW_LOG})
		for (int norm : {0, (int) MOD_SLEW_NORMALIZE})
			for (float p : {2.5f, 15.6f}) {
				PRig g; g.curveAll(bit | norm, p);
				char t[80];
				snprintf(t, sizeof t, "Slope %s%s, Potenz %.1f: monoton ohne Sprung", bit == MOD_SLEW_EXP ? "Exp" : "Log", norm ? " normalisiert" : "", p);
				check(rising(scan(g)), t);
			}
	{
		PRig g, h; g.curveAll(MOD_SLEW_EXP, 15.6f, false);
		bool same = true;
		for (int k = 0; k < 20000; k++) { g.step(); h.step(); same = same && g.y() == h.y(); }
		check(same, "Kurve ohne Slope: Gerade");
	}
	{
		PRig g; g.afg.reverseMode = true; g.afg.currentStage = 15;
		Stat s = scan(g);
		check(full(s) && s.wraps > 0 && !s.jumps && !s.up, "Reverse: faellt 10-0 V, auch in der ersten Stage");
	}
	for (int variant = 0; variant < 3; variant++) {
		PRig g; g.afg.pendulumMode = true;
		if (variant == 1) g.curveAll(MOD_SLEW_EXP, 2.5f);
		if (variant == 2) { g.mod[0] |= MOD_SKIP; g.mod[15] |= MOD_SKIP; g.afg.currentStage = 1; }
		Stat s = scan(g);
		const char* t[] = {"Pendulum: Dreieck", "Pendulum mit Slope Exp", "Pendulum, First und Last geskippt"};
		check(full(s) && !s.wraps && !s.jumps && s.turns >= 3, t[variant]);
	}
	{
		PRig g; g.run(1000);
		g.afg.reverseMode = true;
		float a = g.y(); g.step(); float b = g.y();
		check(std::fabs(a - b) < 0.05f, "Reverse umschalten: wirkt erst ab der naechsten Stage");
	}
	{
		PRig g; float a = g.run(1234);
		g.afg.running = false; float b = g.run(3000);
		g.afg.running = true; float c = g.run(1);
		check(a == b && std::fabs(c - b) < 0.05f, "Section gestoppt: haelt und laeuft weiter");
	}
	{
		PRig g; g.mod[2] |= MOD_SUSTAIN | MOD_SLOPED; g.startV = 10.f;
		float a = g.run(5000), b = g.run(2000);
		g.startV = 0.f; float c = g.run(1);
		check(a == b && std::fabs(a - 1.25f) < 0.01f && std::fabs(c - b) < 0.05f, "Sustain mit Slope: haelt und laeuft weiter");
	}
	{
		PRig g; g.run(3000);
		g.step(false, 0, false, true);
		check(g.y() < 0.03f, "Reset: 0 V");
		g.step(false, 8, true);
		check(std::fabs(g.y() - 5.f) < 0.03f, "Strobe auf Stage 9: 5 V");
		g.step(true, 12);
		check(std::fabs(g.y() - 7.5f) < 0.03f, "Continuous auf Stage 13: 7,5 V");
	}
	{
		PRig g; g.only(3, 6); g.step(false, 10, true);
		check(g.y() == 0.f, "Stage ausserhalb des Segments: 0 V");
		Stat s = scan(g);
		check(full(s) && !s.jumps, "  danach normale Rampe");
	}
	{
		PRig g; g.run(3000);
		int c = g.afg.currentStage;
		g.mod[15] |= MOD_SKIP;
		float v = g.run(16);
		check(g.afg.currentStage == c && v > 10.f * c / 15.f && v < 10.f * (c + 1) / 15.f, "Skip mitten in der Stage: springt auf die richtige Position");
	}
	{ PRig g; for (int& m : g.mod) m |= MOD_SKIP; g.step(); check(g.y() == 0.f, "alles geskippt: 0 V"); }
	{
		PRig g; g.setLoop(5, 8, 2);
		Stat s = scan(g, 14000);
		check(s.jumps == 1 && s.mx > 9.97f, "Schleife: genau ein Ruecksprung je Wiederholung");
	}
	{ PRig g; Stat s = scan(g, 40000, clockEvery(1200)); check(full(s) && !s.jumps, "Advance langsamer als Stage: wartet, kein Sprung"); }
	{
		PRig g; g.allTimes(0.1f);
		scan(g, 1500, clockEvery(500)); // einmessen
		auto c = clockEvery(500);
		Stat s = scan(g, 40000, c);
		check(full(s) && s.wraps > 0 && !s.jumps, "Advance schneller als Stage: Taktmessung, kein Sprung");
	}
	{
		// Aussetzer: nach einer Pause gilt hoechstens die Stage-Zeit.
		PRig g; g.allTimes(0.1f);
		scan(g, 2000, clockEvery(500));
		g.advV = 0.f; float a = g.run(5000), b = g.run(1000);
		check(a == b, "Advance-Takt setzt aus: wartet am Stage-Ende");
		g.advConnected = false; g.step();
		check(g.afg.advanceInterval == 0.f, "Kabel gezogen: Messung verworfen");
	}
	{
		// Rechenzeit: Engine allein, mit Taktmessung, mit Phasor.
		const int n = 3000000;
		double ns[5];
		for (int v = 0; v < 5; v++) {
			double best = 1e9;
			for (int r = 0; r < 5; r++) {
				PRig g; g.advConnected = v > 0 && v < 3;
				if (v < 3) g.curveAll(MOD_SLEW_EXP, 2.5f);
				volatile float sink = 0;
				auto t0 = std::chrono::steady_clock::now();
				for (int k = 0; k < n; k++) {
					g.advV = (k % 500) < 20 ? 10.f : 0.f;
					g.step();
					if (v == 2 || v == 4) sink = g.y();
				}
				(void) sink;
				best = std::min(best, std::chrono::duration<double, std::nano>(std::chrono::steady_clock::now() - t0).count() / n);
			}
			ns[v] = best;
		}
		printf("\nRechenzeit je Section und Sample (48 kHz, Anteil eines Kerns):\n");
		printf("  Engine ohne / mit Advance samt Messung: %.1f / %.1f ns\n", ns[0], ns[1]);
		printf("  Phasor mit Slew-Kurve: %.1f ns (%.2f %%)\n", ns[2] - ns[1], (ns[2] - ns[1]) * 48e-4);
		printf("  Phasor linear:         %.1f ns (%.2f %%)\n\n", ns[4] - ns[3], (ns[4] - ns[3]) * 48e-4);
	}
	printf("%s\n", failed ? "TEST FEHLGESCHLAGEN" : "Alle Pruefungen bestanden");
	return failed ? 1 : 0;
}
