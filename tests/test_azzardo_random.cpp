// Test fuer src/AzzardoRandom.hpp (ohne Rack)
//
// Aufruf aus dem Plugin-Ordner:
//   g++ -std=c++11 -O2 -Wall -Wextra -Isrc tests/test_azzardo_random.cpp -o /tmp/test_azzardo
//   /tmp/test_azzardo
//
// Die Sollwerte stammen aus einer unabhaengigen Rechnung (Python).

#undef NDEBUG
#include <algorithm>
#include <cassert>
#include <cstdio>
#include <set>
#include <vector>

#include "AzzardoRandom.hpp"

using namespace azzardo;

static bool near(double a, double b, double tol) {
	return std::fabs(a - b) <= tol;
}

template <class REG>
static uint32_t measurePeriod() {
	REG r;
	r.set(1);
	uint32_t n = 0;
	do {
		r.clock();
		n++;
	} while (r.bits != 1u && n < 1000000u);
	return n;
}

static double mean(const std::vector<float>& v) {
	double s = 0;
	for (size_t i = 0; i < v.size(); i++)
		s += v[i];
	return s / double(v.size());
}

// Korrelation von a mit dem um "lag" verschobenen b (zyklisch)
static double corr(const std::vector<float>& a, const std::vector<float>& b, size_t lag) {
	double ma = mean(a), mb = mean(b), sab = 0, saa = 0, sbb = 0;
	size_t n = a.size();
	for (size_t i = 0; i < n; i++) {
		double x = a[i] - ma;
		double y = b[(i + lag) % n] - mb;
		sab += x * y;
		saa += x * x;
		sbb += y * y;
	}
	return sab / std::sqrt(saa * sbb);
}

static size_t countValues(const std::vector<float>& v) {
	std::set<long> s;
	for (size_t i = 0; i < v.size(); i++)
		s.insert(std::lround(double(v[i]) * 1e4));
	return s.size();
}

static void testPeriods() {
	assert(measurePeriod<QuantizedRegister>() == 131071u);
	assert(measurePeriod<StoredRegister>() == 32767u);

	// Zustand 0 darf nicht haengen bleiben
	QuantizedRegister r;
	r.set(0);
	assert(r.bits == 1u);
	std::printf("ok  Periodenlaengen 131071 / 32767\n");
}

static void testThresholds() {
	assert(statesFromVoltage(-5.f) == 1);
	assert(statesFromVoltage(0.f) == 1);
	assert(statesFromVoltage(0.2f) == 2);
	assert(statesFromVoltage(2.40f) == 2);
	assert(statesFromVoltage(2.50f) == 3);
	assert(statesFromVoltage(5.f) == 4);
	assert(statesFromVoltage(7.1f) == 5);
	assert(statesFromVoltage(9.3f) == 5);
	assert(statesFromVoltage(10.f) == 6);
	assert(statesFromVoltage(20.f) == 6);
	std::printf("ok  Schwellen fuer n\n");
}

static void testQuantized() {
	QuantizedTables t;
	const size_t N = 131071;
	for (int n = 1; n <= 6; n++) {
		QuantizedRandom q;
		std::vector<float> a(N), b(N);
		for (size_t i = 0; i < N; i++) {
			q.clock();
			a[i] = q.outPow2(t, n);
			b[i] = q.outPlus1(t, n);
			assert(a[i] >= 0.f && a[i] <= 10.0001f);
			assert(b[i] >= 0.f && b[i] <= 10.0001f);
		}
		assert(countValues(a) == size_t(1 << n));
		assert(countValues(b) == size_t(n + 1));
		assert(near(mean(a), 5.0, 0.01));
		assert(near(mean(b), 5.0, 0.01));
		if (n == 6) {
			assert(near(corr(a, a, 1), 0.09, 0.01));
			assert(near(corr(a, a, 3), 0.37, 0.01));
			assert(near(corr(a, a, 4), 0.22, 0.01));
			assert(near(corr(b, b, 1), 0.33, 0.01));
			assert(near(corr(b, b, 4), 0.50, 0.01));
		}
	}
	std::printf("ok  Quantized: 2/4/8/16/32/64 und 2/3/4/5/6/7 Werte, Gedaechtnis\n");
}

static void testStored() {
	const size_t N = 32767;
	StoredRandom s;
	std::vector<float> even(N), raw(N), low(N), mid(N), high(N), top(N);
	int hist[10] = {0};
	for (size_t i = 0; i < N; i++) {
		s.clock();
		even[i] = s.outEven();
		raw[i] = s.sum;
		low[i] = s.outBell(0.f);
		mid[i] = s.outBell(6.f);
		high[i] = s.outBell(9.f);
		top[i] = s.outBell(12.f);
		assert(even[i] >= 0.f && even[i] <= 10.0001f);
		int k = int(mid[i]);
		hist[k > 9 ? 9 : k]++;
	}
	assert(countValues(even) == 256);
	assert(near(mean(even), 5.0, 0.01));
	assert(near(corr(even, even, 1), 0.04, 0.01));
	assert(near(corr(even, even, 2), 0.42, 0.01));

	assert(near(corr(raw, raw, 1), 0.88, 0.01));
	assert(near(corr(raw, raw, 2), 0.83, 0.01));
	assert(near(corr(raw, raw, 4), 0.67, 0.01));

	assert(near(mean(low), 2.33, 0.03));
	assert(near(mean(mid), 4.93, 0.03));
	assert(near(mean(high), 7.46, 0.03));
	assert(near(mean(top), 7.60, 0.04));

	// Glocke: Mitte haeufiger als die Raender
	assert(hist[4] > 2 * hist[0] && hist[5] > 2 * hist[9]);
	std::printf("ok  Stored: 256 Werte, Mittelwerte unten/mitte/oben %.2f / %.2f / %.2f V\n",
		mean(low), mean(mid), mean(high));
}

// Anteil p (0..1) der sortierten Werte
static double quantile(std::vector<float> v, double p) {
	std::sort(v.begin(), v.end());
	return v[size_t(p * double(v.size() - 1))];
}

static void testBellWidth() {
	const size_t N = 32767;
	const float DIST[5] = {0.f, 3.f, 6.f, 9.f, 12.f};
	const float WIDTH[3] = {1.f, 0.75f, 0.5f};
	double sd[3] = {0, 0, 0};
	double lo[3], hi[3];
	for (int w = 0; w < 3; w++) {
		for (int d = 0; d < 5; d++) {
			StoredRandom s;
			std::vector<float> v(N);
			double sum = 0;
			for (size_t i = 0; i < N; i++) {
				s.clock();
				sum += s.sum;
				v[i] = s.outBell(DIST[d], WIDTH[w]);
				assert(v[i] >= 0.f && v[i] <= 10.f);
				if (w == 0)  // Breite 1 muss exakt der Vorlage entsprechen
					assert(v[i] == s.outBell(DIST[d]));
			}
			assert(near(sum / double(N), BELL_CENTER, 0.002));
			double m = mean(v);
			if (d == 2) {
				for (size_t i = 0; i < N; i++)
					sd[w] += (v[i] - m) * (v[i] - m);
				sd[w] = std::sqrt(sd[w] / double(N));
				assert(near(m, 4.93, 0.03));  // Mitte bleibt in der Mitte
				lo[w] = quantile(v, 0);
				hi[w] = quantile(v, 1);
			}
			std::printf("    Breite %3.0f %%, DISTRIBUTION %3.0f %%: Mittel %.2f, 80 %%: %.2f - %.2f, 90 %%: %.2f - %.2f V\n",
				100 * WIDTH[w], 100 * DIST[d] / DIST_MAX, m,
				quantile(v, 0.1), quantile(v, 0.9), quantile(v, 0.05), quantile(v, 0.95));
		}
	}
	assert(near(sd[0], 2.41, 0.02));
	assert(near(sd[1], 1.70, 0.02));
	assert(near(sd[2], 1.13, 0.02));
	// Keine Ausreisser: in der Mittelstellung liegen ALLE Werte im Bereich
	assert(lo[1] > 0.75 && hi[1] < 9.25);
	assert(lo[2] > 2.1 && hi[2] < 7.8);
	std::printf("    Mitte, kleinster/groesster Wert: 75 %% %.2f / %.2f, 50 %% %.2f / %.2f V\n",
		lo[1], hi[1], lo[2], hi[2]);
	std::printf("ok  Glockenbreite: Streuung in der Mitte %.2f / %.2f / %.2f V\n", sd[0], sd[1], sd[2]);
}

static void testFold() {
	// stetig an beiden Kanten, symmetrisch um 4,95 V
	assert(near(StoredRandom::fold(4.5999f), StoredRandom::fold(4.6001f), 1e-3));
	assert(near(StoredRandom::fold(-4.5999f), StoredRandom::fold(-4.6001f), 1e-3));
	for (float x = 0.f; x < 9.f; x += 0.1f)
		assert(near(StoredRandom::fold(x) + StoredRandom::fold(-x), 9.9, 1e-4));
	// jenseits der Kante laeuft die Spannung zurueck
	assert(StoredRandom::fold(6.f) > StoredRandom::fold(4.6f));
	assert(StoredRandom::fold(-6.f) < StoredRandom::fold(-4.6f));
	std::printf("ok  Faltung stetig und symmetrisch\n");
}

static void testChannels() {
	QuantizedTables t;
	QuantizedRandom q[MAX_CHANNELS];
	StoredRandom s[MAX_CHANNELS];
	QuantizedRegister qr[MAX_CHANNELS];
	StoredRegister sr[MAX_CHANNELS];
	seedChannels(qr, DEFAULT_SEED);
	seedChannels(sr, DEFAULT_SEED);
	for (int c = 0; c < MAX_CHANNELS; c++) {
		q[c].reg = qr[c];
		s[c].reg = sr[c];
		s[c].update();
	}
	const size_t NQ = 131071, NS = 32767;
	std::vector<std::vector<float> > a(MAX_CHANNELS, std::vector<float>(NQ));
	std::vector<std::vector<float> > b(MAX_CHANNELS, std::vector<float>(NS));
	for (size_t i = 0; i < NQ; i++)
		for (int c = 0; c < MAX_CHANNELS; c++) {
			q[c].clock();
			a[c][i] = q[c].outPow2(t, 6);
		}
	for (size_t i = 0; i < NS; i++)
		for (int c = 0; c < MAX_CHANNELS; c++) {
			s[c].clock();
			b[c][i] = s[c].sum;
		}
	// Kein Kanal darf einem anderen gleichen, auch nicht leicht versetzt
	for (int c = 1; c < MAX_CHANNELS; c++)
		for (size_t lag = 0; lag < 20; lag++) {
			assert(std::fabs(corr(a[0], a[c], lag)) < 0.01);
			assert(std::fabs(corr(b[0], b[c], lag)) < 0.01);
		}
	std::printf("ok  16 Kanaele unabhaengig\n");
}

static void testRestore() {
	// Speichern und Laden: gleicher Zustand -> gleiche Fortsetzung
	StoredRandom a, b;
	for (int i = 0; i < 1234; i++)
		a.clock();
	b.reg.set(a.reg.bits);
	b.update();
	for (int i = 0; i < 100; i++) {
		assert(a.outEven() == b.outEven());
		assert(a.outBell(3.f) == b.outBell(3.f));
		a.clock();
		b.clock();
	}
	std::printf("ok  Zustand speichern und laden\n");
}

int main() {
	testPeriods();
	testThresholds();
	testQuantized();
	testStored();
	testBellWidth();
	testFold();
	testChannels();
	testRestore();
	std::printf("Alle Tests bestanden.\n");
	return 0;
}
