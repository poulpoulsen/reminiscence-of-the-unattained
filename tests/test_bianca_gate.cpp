// Test fuer die Gate-Laenge (Afg::stageGate() in src/Sofonisba.hpp).
// Ohne Rack-SDK. Bauen/Starten aus dem Plugin-Ordner:  sh tests/run_gate_test.sh
#define NEW_ENGINE
#include "engine_driver.hpp"
#include <cmath>
#include <random>

static int failed = 0;
static void check(bool ok, const char* what) {
	printf("%s  %s\n", ok ? "ok    " : "FEHLER", what);
	if (!ok) failed++;
}

struct GRig : Rig {
	float share = 1.f;
	bool gate = false;
	GRig(float stageSeconds = 0.1f, float s = 1.f) {
		dt = 1e-4f; // 0,1 ms je Schritt
		for (float& t : time) t = stageSeconds;
		afg.running = true;
		share = s;
	}
	bool tick(bool cont = false, int addr = 0, bool strobe = false, bool reset = false) {
		step(cont, addr, strobe, reset);
		return gate = afg.stageGate(time, share);
	}
	// n Schritte laufen, Zahl der Schritte mit Gate high
	int high(int n) { int h = 0; for (int k = 0; k < n; k++) h += tick(); return h; }
	void clock(int k, int period) { advConnected = true; advV = (k % period) < 20 ? 10.f : 0.f; }
};
static bool near(int a, int b, int tol = 2) { return std::abs(a - b) <= tol; }

int main() {
	{
		// 100 %: in jedem Sample high, egal was die Section macht (= altes Gate)
		std::mt19937 rng(1);
		bool all = true;
		for (int run = 0; run < 300; run++) {
			GRig g(0.002f + 0.01f * (rng() % 10));
			for (int& m : g.mod) {
				const int bits[] = {0, 0, 0, MOD_SKIP, MOD_STOP, MOD_SUSTAIN, MOD_ENABLE, MOD_SLOPED, MOD_MUTE};
				m |= bits[rng() % 9];
			}
			g.afg.pendulumMode = rng() % 2;
			g.afg.reverseMode = rng() % 2;
			bool adv = rng() % 2;
			for (int k = 0; k < 3000; k++) {
				g.startV = (rng() % 200) < 100 ? 10.f : 0.f;
				if (adv) g.clock(k, 77);
				all = all && g.tick(run % 5 == 0, rng() % 16, rng() % 300 == 0, rng() % 900 == 0);
			}
		}
		check(all, "100 %: Gate immer high, 300 Zufallslaeufe");
	}
	for (float s : {0.05f, 0.25f, 0.5f, 0.99f}) {
		GRig g(0.1f, s);
		char t[80];
		snprintf(t, sizeof t, "%.0f %% von 100 ms: richtige Laenge, 16 Gates je Durchlauf", s * 100);
		int rises = 0, h = 0; bool last = false;
		for (int k = 0; k < 16000; k++) { bool x = g.tick(); h += x; rises += x && !last; last = x; }
		check(near(rises, 16, 1) && near(h, (int) (16000 * s), 40), t);
	}
	{ GRig g(0.1f, 0.f); check(g.high(16000) == 0, "0 %: kein Gate"); }
	{ GRig g(0.1f, -3.f); check(g.high(16000) == 0, "CV-Summe unter 0 %: kein Gate"); }
	{ GRig g(0.1f, 7.f); check(g.high(16000) == 16000, "CV-Summe ueber 100 %: immer high"); }
	{ GRig g(0.1f, 0.001f); check(near(g.high(900), 10), "sehr kurz: mindestens 1 ms"); }
	{
		GRig g(0.1f, 0.5f);
		g.high(300);
		g.afg.running = false;
		bool a = g.high(5000) == 5000;
		g.afg.running = true;
		int rest = g.high(600);
		check(a && near(rest, 200), "gestoppt bei offenem Gate: bleibt high, Rest danach");
		g.afg.running = false;
		check(g.high(5000) == 0, "gestoppt nach dem Gate-Ende: bleibt low");
	}
	{
		GRig g(0.1f, 0.5f);
		g.mod[0] |= MOD_SUSTAIN; g.startV = 10.f;
		bool a = g.high(4000) == 4000;
		g.startV = 0.f;
		check(a && near(g.high(900), 500), "Sustain: high beim Halten, danach volle Laenge");
	}
	{
		GRig g(0.1f, 0.5f);
		g.mod[0] |= MOD_SUSTAIN;
		g.high(700);
		g.startV = 10.f; bool a = g.high(3000) == 0;
		g.startV = 0.f;
		check(a && g.high(200) == 0, "Sustain nach dem Gate-Ende: bleibt low, auch nach Freigabe");
	}
	{
		// Takt 50 ms, Stage 100 ms: 50 % = 25 ms, sobald der Takt gemessen ist
		GRig g(0.1f, 0.5f);
		int k = 0, h = 0;
		for (; k < 1500; k++) { g.clock(k, 500); g.tick(); }
		for (; k < 9500; k++) { g.clock(k, 500); h += g.tick(); }
		check(near(h, 4000, 40), "Advance schneller als Stage: Anteil am Takt");
	}
	{
		GRig g(0.1f, 0.5f);
		int k = 0, h = 0;
		for (; k < 6000; k++) { g.clock(k, 3000); g.tick(); }
		for (; k < 12000; k++) { g.clock(k, 3000); h += g.tick(); }
		check(near(h, 1000, 10), "Advance langsamer als Stage: Anteil an der Stage-Zeit, dann Pause");
	}
	{
		GRig g(0.0005f, 0.5f);
		int k = 0, h = 0;
		for (; k < 3000; k++) { g.clock(k, 300); g.tick(); }
		for (; k < 6000; k++) { g.clock(k, 300); h += g.tick(); }
		check(h > 0 && h <= 100, "Advance, Stage-Zeit unter 1 ms: Gate endet trotzdem");
	}
	{
		GRig g(0.1f, 0.5f);
		int h = 0;
		for (int k = 0; k < 3000; k++) h += g.tick(true, 7);
		check(near(h, 500), "Continuous: endet nach dem Anteil der Stage-Zeit");
		check(g.tick(true, 9), "  neue Adresse: neues Gate");
		h = 0;
		for (int k = 0; k < 900; k++) { g.advConnected = true; h += g.tick(true, 9); }
		check(near(h, 499), "  gestecktes Advance-Kabel aendert dort nichts");
	}
	{
		GRig g(0.1f, 0.25f);
		g.high(600);
		bool a = !g.gate;
		g.tick(false, g.afg.currentStage, true);
		check(a && g.gate && near(g.high(700), 250), "Strobe auf dieselbe Stage: neues Gate");
	}
	{
		GRig g(0.1f, 0.25f);
		g.afg.pendulumMode = true;
		int rises = 0; bool last = false;
		for (int k = 0; k < 32000; k++) { bool x = g.tick(); rises += x && !last; last = x; }
		check(near(rises, 32, 1), "Pendulum: auch die wiederholte Endstage bekommt ein Gate");
	}
	{
		GRig g(0.1f, 0.25f);
		g.setLoop(3, 3, 3);
		int rises = 0; bool last = false;
		for (int k = 0; k < 5900; k++) { bool x = g.tick(); rises += x && !last; last = x; }
		check(rises >= 6, "Schleife ueber eine Stage: Gate je Durchlauf");
	}
	{
		GRig g(0.1f, 0.25f);
		g.high(400);
		g.share = 1.f;
		check(g.high(500) == 0, "Laenge steigt nach dem Gate-Ende: geht nicht wieder auf");
		check(g.high(200) > 0, "  naechste Stage wieder normal");
	}
	{
		GRig g(0.1f, 0.f);
		g.high(3);
		g.share = 0.5f;
		check(near(g.high(800), 500, 5), "CV kommt kurz nach dem Stage-Wechsel an: Gate oeffnet noch");
	}
	{
		// Die uebrigen Ausgaenge duerfen vom Aufruf nicht abhaengen.
		GRig g(0.013f, 0.3f), h(0.013f, 0.3f);
		bool same = true;
		for (int k = 0; k < 30000; k++) {
			g.tick(); h.step();
			same = same && g.vOut == h.vOut && g.tOut == h.tOut && g.ap == h.ap && g.eos == h.eos && g.rg == h.rg;
		}
		check(same, "uebrige Ausgaenge unveraendert");
	}
	printf("%s\n", failed ? "TEST FEHLGESCHLAGEN" : "Alle Pruefungen bestanden");
	return failed ? 1 : 0;
}
