#pragma once
// AzzardoRandom.hpp - Zufallslogik fuer das Modul Azzardo
// Teil 1: "Quantized Random" und "Stored Random"
//
// Ohne Rack-Abhaengigkeit, C++11. Test: tests/test_azzardo_random.cpp
//
// Grundidee: Die Zufallswerte stammen aus rueckgekoppelten Schieberegistern.
// Jeder Puls schiebt alle Bits eine Stufe weiter. Ein Bit taucht deshalb
// einige Pulse spaeter an einem anderen Abgriff wieder auf; aufeinander
// folgende Werte haengen also zusammen. Das ist Absicht und darf nicht durch
// einen gewoehnlichen Zufallsgenerator ersetzt werden.

#include <cmath>
#include <cstdint>

namespace azzardo {

enum { MAX_CHANNELS = 16 };

inline float clampf(float x, float lo, float hi) {
	return x < lo ? lo : (x > hi ? hi : x);
}

// ---------------------------------------------------------------------------
// Schieberegister mit XOR-Rueckkopplung
// ---------------------------------------------------------------------------
// LEN = Anzahl der Stufen, TAP = zweiter Abgriff der Rueckkopplung.
// Bit 0 ist Stufe 1 (neuestes Bit), Bit LEN-1 ist die letzte Stufe.
template <int LEN, int TAP>
struct ShiftRegister {
	enum : uint32_t {
		MASK = (uint32_t(1) << LEN) - 1u,
		PERIOD = MASK  // maximale Laenge: alle Zustaende ausser 0
	};

	uint32_t bits = 1;

	// Zustand setzen. 0 waere eine Sackgasse (es kaemen nur noch Nullen)
	// und wird deshalb durch 1 ersetzt.
	void set(uint32_t state) {
		bits = state & MASK;
		if (bits == 0)
			bits = 1;
	}

	void clock() {
		uint32_t feedback = ((bits >> (LEN - 1)) ^ (bits >> (TAP - 1))) & 1u;
		bits = ((bits << 1) | feedback) & MASK;
	}

	// Stufe 1..LEN
	int stage(int k) const {
		return int((bits >> (k - 1)) & 1u);
	}
};

typedef ShiftRegister<17, 5> QuantizedRegister;
typedef ShiftRegister<15, 1> StoredRegister;

// Verteilt die Register von 16 Kanaelen gleichmaessig ueber die Folge.
// Kanal 1 startet bei "state", jeder weitere 1/16 Periode spaeter.
// Laeuft einmal fast durch die ganze Folge: nur beim Anlegen, Reset oder
// Randomize aufrufen, nicht in jedem Sample.
template <class REG>
inline void seedChannels(REG* regs, uint32_t state) {
	REG r;
	r.set(state);
	const uint32_t spacing = uint32_t(REG::PERIOD) / uint32_t(MAX_CHANNELS);
	for (int c = 0; c < MAX_CHANNELS; c++) {
		regs[c] = r;
		for (uint32_t i = 0; i < spacing; i++)
			r.clock();
	}
}

// Startwert fuer reproduzierbare Folgen. Bewusst nicht 1: sonst waeren die
// ersten Pulse fast alle 0 V.
enum : uint32_t { DEFAULT_SEED = 0x5ACE5 };

// ---------------------------------------------------------------------------
// Quantized Random
// ---------------------------------------------------------------------------
// n = 1..6 waehlt die Zahl der Stufen:
//   Ausgang "2^n": 2, 4, 8, 16, 32 oder 64 Werte, 0..10 V
//   Ausgang "n+1": 2, 3, 4, 5, 6 oder 7 Werte, 0..10 V, Glockenverteilung
// n wirkt sofort auf die Ausgaenge, auch zwischen zwei Pulsen (wie Vorlage).

// Steuerspannung (Regler + CV, 0..10 V) -> n
inline int statesFromVoltage(float v) {
	// Spannungsteiler 68,1k / 4 x 10k / 680 Ohm an 15 V,
	// Eingangsverstaerkung 60,1k / 100k
	static const float TH[5] = {0.1560f, 2.4504f, 4.7448f, 7.0393f, 9.3337f};
	int n = 1;
	for (int i = 0; i < 5; i++)
		if (v > TH[i])
			n++;
	return n;
}

// Wertetabellen, einmal pro Modul anlegen (gilt fuer alle Kanaele)
struct QuantizedTables {
	float pow2[6][64];
	float plus1[6][64];

	QuantizedTables() {
		// Widerstaende der binaer gewichteten Summe in kOhm,
		// Reihenfolge wie in index()
		static const float R[6] = {24.9f, 49.9f, 100.f, 200.f, 402.f, 820.f};
		for (int n = 1; n <= 6; n++) {
			for (int idx = 0; idx < 64; idx++) {
				// 2^n: gewichtetes Mittel der ersten n Bits
				float num = 0.f, den = 0.f;
				for (int i = 0; i < n; i++) {
					float g = 1.f / R[i];
					den += g;
					if ((idx >> i) & 1)
						num += g;
				}
				pow2[n - 1][idx] = 10.f * num / den;

				// n+1: Mittel gleich gewichteter Bits. Stufe 4 (Bit 5 im
				// Index) ist immer dabei, dazu die ersten n-1 Bits.
				int count = (idx >> 5) & 1;
				for (int i = 0; i < n - 1; i++)
					count += (idx >> i) & 1;
				plus1[n - 1][idx] = 10.f * float(count) / float(n);
			}
		}
	}
};

struct QuantizedRandom {
	QuantizedRegister reg;

	void clock() {
		reg.clock();
	}

	// Die sechs benutzten Stufen als Tabellenindex, Bit 0 = hoechstes Gewicht
	int index() const {
		return reg.stage(17)
			| (reg.stage(14) << 1)
			| (reg.stage(13) << 2)
			| (reg.stage(9) << 3)
			| (reg.stage(5) << 4)
			| (reg.stage(4) << 5);
	}

	float outPow2(const QuantizedTables& t, int n) const {
		return t.pow2[n - 1][index()];
	}
	float outPlus1(const QuantizedTables& t, int n) const {
		return t.plus1[n - 1][index()];
	}
};

// ---------------------------------------------------------------------------
// Stored Random
// ---------------------------------------------------------------------------
//   Ausgang EVEN: 256 Werte, gleichverteilt, 0..10 V
//   Ausgang BELL: Glockenverteilung, mit "distribution" verschiebbar

// Steuerspannung, bei der die Glocke genau in der Mitte (5 V) sitzt, und
// Regelbereich. Reglermitte = 6 V = Glocke mittig.
static const float DIST_MIN = 0.f;
static const float DIST_MAX = 12.f;

// Mittelwert der Bitsumme ueber die volle Periode. Um diesen Punkt wird die
// Glocke gestaucht, damit ihre Lage bei jeder Breite gleich bleibt.
static const float BELL_CENTER = 8.977f;

// Weiche Grenze fuer die Abweichung vom Mittelwert, wenn die Glocke schmaler
// gestellt ist. Die Bitsumme weicht hoechstens um ca. 9 V ab; der Kern bleibt
// fast unveraendert, nur seltene Ausreisser werden herangezogen.
static const float BELL_LIMIT = 5.6f;

struct StoredRandom {
	StoredRegister reg;
	float even = 0.f;  // 0..10 V
	float sum = 0.f;   // Bitsumme fuer BELL, 0..ca. 17,95 V
	float squeezed = 0.f;  // Abweichung von BELL_CENTER, weich begrenzt

	StoredRandom() {
		update();
	}

	void clock() {
		reg.clock();
		update();
	}

	// Nach dem Setzen von reg (Patch laden, Startwert) aufrufen
	void update() {
		// Stufe 1..8, binaer gewichtet in vertauschter Reihenfolge, kOhm
		static const float RE[8] = {100.f, 200.f, 820.f, 390.f,
			1500.f, 47.f, 3300.f, 24.f};
		// Stufe 1..15, fast gleich gewichtet, kOhm
		static const float RB[15] = {120.f, 130.f, 120.f, 180.f, 120.f,
			180.f, 200.f, 150.f, 200.f, 130.f, 200.f, 130.f, 180.f,
			150.f, 150.f};

		float num = 0.f, den = 0.f;
		for (int i = 0; i < 8; i++) {
			float g = 1.f / RE[i];
			den += g;
			if (reg.stage(i + 1))
				num += g;
		}
		even = 10.f * num / den;

		float current = 0.f;  // mA
		for (int i = 0; i < 15; i++)
			if (reg.stage(i + 1))
				current += 10.f / RB[i];
		sum = 18.f * current;  // 18k Rueckkopplung
		squeezed = BELL_LIMIT * std::tanh((sum - BELL_CENTER) / BELL_LIMIT);
	}

	float outEven() const {
		return even;
	}

	// dist = Regler + CV in Volt. Wirkt sofort, auch zwischen zwei Pulsen.
	// 0 V: Werte haeufen sich unten, 6 V: Glocke, 12 V: Werte oben.
	// width = Breite der Glocke: 1 = wie Vorlage, kleiner = schmaler. Gestaucht
	// wird vor der Faltung, DISTRIBUTION behaelt so den vollen Weg.
	float outBell(float dist, float width = 1.f) const {
		float s = sum;
		if (width != 1.f)
			s = BELL_CENTER + width * squeezed;
		return clampf(fold(15.f - clampf(dist, DIST_MIN, DIST_MAX) - s),
			0.f, 10.f);
	}

	// Faltung: Was ueber den Rand hinausgeht, wird zurueckgeklappt
	static float fold(float x) {
		const float EDGE = 4.6f;  // Totzone der Diodenbruecke
		float w = 0.f;
		if (x > EDGE)
			w = -(x - EDGE);
		else if (x < -EDGE)
			w = -(x + EDGE);
		return 4.95f - 1.1f * x - 2.2f * w;
	}
};

}  // namespace azzardo
