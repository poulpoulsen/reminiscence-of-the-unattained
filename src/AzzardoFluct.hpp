#pragma once
// AzzardoFluct.hpp - Teil 3 der Engine fuer das Modul Azzardo
// "Noise" und "Fluctuating Random" mit PULSE, GATE, PROB, SHAPE und externer CLOCK
//
// Ohne Rack-Abhaengigkeit, C++11.
// Tests: tests/test_azzardo_fluct.cpp, tests/test_azzardo_gate.cpp,
// tests/test_azzardo_shape.cpp, tests/test_azzardo_clock.cpp,
// tests/test_azzardo_step.cpp, tests/test_azzardo_mix.cpp
//
// Ablauf pro Kanal und Sample:
//   NoiseChannel   -> weiss, rosa, dunkel, daraus MIX
//   NoisyTriangle  <- dunkel (verwackelt die Dreieckschwingung)
//   Fluctuating 1  <- Dreieck, eigener Takt
//   Fluctuating 2  <- dasselbe Dreieck, eigener Takt

#include <cmath>
#include <complex>
#include <cstdint>

namespace azzardo {

static const double AZ_PI = 3.14159265358979323846;

// ---------------------------------------------------------------------------
// Zufallsgenerator (xorshift64*), einer pro Kanal
// ---------------------------------------------------------------------------
struct Rng {
	uint64_t state = 0x9E3779B97F4A7C15ull;

	void seed(uint64_t s) {
		// durchmischen, damit benachbarte Startwerte nicht aehnlich klingen
		s += 0x9E3779B97F4A7C15ull;
		s = (s ^ (s >> 30)) * 0xBF58476D1CE4E5B9ull;
		s = (s ^ (s >> 27)) * 0x94D049BB133111EBull;
		state = s ^ (s >> 31);
		if (state == 0)
			state = 1;
	}
	uint32_t next() {
		state ^= state >> 12;
		state ^= state << 25;
		state ^= state >> 27;
		return uint32_t((state * 0x2545F4914F6CDD1Dull) >> 32);
	}
	// 0 <= x < 1
	double uniform() {
		return double(next()) * (1.0 / 4294967296.0);
	}
};

// ---------------------------------------------------------------------------
// Noise
// ---------------------------------------------------------------------------
// WHITE: gleiche Energie pro Hertz
// PINK:  gleiche Energie pro Oktave
// DARK:  Filter aus den Bauteilwerten der Vorlage: faellt mit 6 dB/Oktave,
//        unter 14 Hz wieder leiser (kein Gleichanteil)
// Alle drei Ausgaenge haben etwa denselben Effektivwert.

// Filterkoeffizienten, einmal pro Modul, bei Wechsel der Abtastrate neu
struct NoiseCoeffs {
	enum { PINK_STAGES = 6 };
	int stages = 0;
	double pb0[PINK_STAGES], pb1[PINK_STAGES], pa1[PINK_STAGES];
	double pinkGain = 1.0;
	double db0 = 0, da1 = 0, da2 = 0;  // Bandpass: b1 = 0, b2 = -b0
	double darkGain = 1.0;
	// Leistungen und Kovarianzen von weiss, rosa, dunkel (weiss = 1), fuer MIX
	double pp = 1.0, dd = 1.0, wp = 0.0, wd = 0.0, pd = 0.0;

	NoiseCoeffs() {
		setSampleRate(48000.0);
	}

	void setSampleRate(double fs) {
		// Rosa: Polstellen und Nullstellen im Wechsel, Abstand Faktor 5
		stages = 0;
		double pole = 8.0;
		for (int i = 0; i < PINK_STAGES; i++, pole *= 5.0) {
			double zero = pole * std::sqrt(5.0);
			if (zero > 0.45 * fs)
				break;
			double wp = std::tan(AZ_PI * pole / fs);
			double wz = std::tan(AZ_PI * zero / fs);
			double g = wp / (wz * (1.0 + wp));
			pb0[i] = g * (wz + 1.0);
			pb1[i] = g * (wz - 1.0);
			pa1[i] = (wp - 1.0) / (wp + 1.0);
			stages++;
		}
		// Dunkel: Bandpass 2. Ordnung aus 1 uF, 10 nF, 27k, 470k
		const double C5 = 1e-6, C6 = 1e-8, R8 = 27e3, R7 = 470e3;
		double w0 = 1.0 / std::sqrt(C5 * C6 * R8 * R7);
		double q = w0 * C5 * R8 * R7 / (R7 + R8);
		double k = std::tan(w0 / (2.0 * fs));
		double n = 1.0 / (1.0 + k / q + k * k);
		db0 = k / q * n;
		da1 = 2.0 * (k * k - 1.0) * n;
		da2 = (1.0 - k / q + k * k) * n;

		// Rauschen gleicher Amplitude verteilt sich bei hoeherer Abtastrate
		// auf mehr Bandbreite; ausgleichen. Faktoren aus der Impulsantwort.
		double comp = std::sqrt(fs / 48000.0);
		pinkGain = 21.6 * comp;
		darkGain = 49.5 * comp;
		computePowers(fs);
	}

	// Alle drei Farben entstehen aus demselben weissen Rauschen und sind darum
	// verwandt. Mit weissem Rauschen als Partner zaehlt nur der erste Wert der
	// Impulsantwort, der Rest kommt aus dem Frequenzgang (logarithmisches
	// Raster von 0,01 Hz bis fs/2, Trapezregel).
	void computePowers(double fs) {
		wp = pinkGain;
		for (int i = 0; i < stages; i++)
			wp *= pb0[i];
		wd = darkGain * db0;

		typedef std::complex<double> C;
		const int N = 800;
		const double lo = std::log(0.01), step = (std::log(0.5 * fs) - lo) / N;
		pp = dd = pd = 0.0;
		for (int i = 0; i <= N; i++) {
			double f = std::exp(lo + step * i);
			C z = std::polar(1.0, -2.0 * AZ_PI * f / fs);  // z^-1
			C p = pinkGain;
			for (int k = 0; k < stages; k++)
				p *= (pb0[k] + pb1[k] * z) / (1.0 + pa1[k] * z);
			C d = darkGain * db0 * (1.0 - z * z) / (1.0 + da1 * z + da2 * z * z);
			double w = (i == 0 || i == N ? 0.5 : 1.0) * step * f * 2.0 / fs;
			pp += w * std::norm(p);
			dd += w * std::norm(d);
			pd += w * std::real(p * std::conj(d));
		}
	}
};

// MIX: Ueberblendung aller drei Farben, x = 0 weiss, 0,5 Mischung, 1 dunkel.
// Anteile (1-x)^2, 2x(1-x), x^2, geteilt durch den Effektivwert der Summe:
// gleiche Leistung in jeder Stellung (Equal Power).
struct NoiseMix {
	double w = 1.0, p = 0.0, d = 0.0;

	void set(const NoiseCoeffs& c, double x) {
		if (!(x > 0.0))  // auch bei NaN
			x = 0.0;
		if (x > 1.0)
			x = 1.0;
		w = (1.0 - x) * (1.0 - x);
		p = 2.0 * x * (1.0 - x);
		d = x * x;
		double power = w * w + p * p * c.pp + d * d * c.dd
			+ 2.0 * (w * p * c.wp + w * d * c.wd + p * d * c.pd);
		double g = 1.0 / std::sqrt(power);
		w *= g;
		p *= g;
		d *= g;
	}
	double process(double white, double pink, double dark) const {
		return w * white + p * pink + d * dark;
	}
};

struct NoiseChannel {
	double white = 0.0, pink = 0.0, dark = 0.0;  // Effektivwert etwa 1

	// w: weisses Rauschen mit Effektivwert 1
	void process(const NoiseCoeffs& c, double w) {
		white = w;
		double x = w;
		for (int i = 0; i < c.stages; i++) {
			double y = c.pb0[i] * x + ps[i];
			ps[i] = c.pb1[i] * x - c.pa1[i] * y;
			x = y;
		}
		pink = x * c.pinkGain;

		double y = c.db0 * w + d1;
		d1 = -c.da1 * y + d2;
		d2 = -c.db0 * w - c.da2 * y;
		dark = y * c.darkGain;
	}

	void process(const NoiseCoeffs& c, Rng& rng) {
		process(c, (2.0 * rng.uniform() - 1.0) * 1.7320508075688772);
	}

	// Ausgangspegel in Volt: Effektivwert 1,7 V
	static float toVolts(double x) {
		double v = 1.7 * x;
		return float(v > 10.0 ? 10.0 : (v < -10.0 ? -10.0 : v));
	}

private:
	double ps[NoiseCoeffs::PINK_STAGES] = {0, 0, 0, 0, 0, 0};
	double d1 = 0.0, d2 = 0.0;
};

// ---------------------------------------------------------------------------
// Verrauschtes Dreieck, gemeinsame Quelle fuer Fluctuating 1 und 2
// ---------------------------------------------------------------------------
// Ohne Rauschen ca. 146 Hz. Das dunkle Rauschen macht eine Flanke schneller
// und die andere langsamer, bis zum Faktor 9. Nach wenigen Hundertstel
// Sekunden ist die Lage dadurch nicht mehr vorhersagbar.
struct NoisyTriangle {
	double pos = 0.5;  // 0..1
	double dir = 1.0;

	void process(double dark, double dt) {
		double n = 1.2 * dark;  // geschaetzter Pegel, begrenzt vom OP
		n = 0.8 * (n > 1.0 ? 1.0 : (n < -1.0 ? -1.0 : n));
		pos += (dir + n) * 292.0 * dt;
		if (pos >= 1.0) {
			pos = 1.0;
			dir = -1.0;
		}
		else if (pos <= 0.0) {
			pos = 0.0;
			dir = 1.0;
		}
	}
};

// ---------------------------------------------------------------------------
// Externer Takt
// ---------------------------------------------------------------------------
// Externer Takt fuer einen Fluctuating-Kanal: misst den Abstand der letzten
// beiden Pulse und teilt oder vervielfacht. Neue Verhaeltnisse gelten ab dem
// naechsten Puls der Clock, damit alles im Raster bleibt.
struct ClockFollower {
	enum { RATIOS = 13 };

	// RATE (Regler + CV, 0..10 V) -> Stufe 0..12, Mitte = 6 = 1:1
	static int indexFromVoltage(double v) {
		v = v < 0.0 ? 0.0 : (v > 10.0 ? 10.0 : v);
		return int(v / 10.0 * (RATIOS - 1) + 0.5);
	}
	static int divider(int i) {
		static const int D[RATIOS] = {16, 8, 6, 4, 3, 2, 1, 1, 1, 1, 1, 1, 1};
		return D[i];
	}
	static int multiplier(int i) {
		static const int M[RATIOS] = {1, 1, 1, 1, 1, 1, 1, 2, 3, 4, 6, 8, 16};
		return M[i];
	}

	bool tick = false;   // true nur in dem Sample, in dem ein Takt kommt
	double rate = 2.0;   // Takt nach Teilen/Vervielfachen in Hz
	double phase = 1.0;  // seit dem letzten Takt, 1 = naechster erwartet

	void reset() {
		*this = ClockFollower();
	}

	// edge: steigende Flanke der Clock in diesem Sample
	void process(double rateVoltage, bool edge, double dt) {
		tick = false;
		sinceEdge += dt;
		sinceTick += dt;
		if (edge) {
			if (running) {
				// Eine Pause von mehr als 4 Clock-Abstaenden gilt als Stopp:
				// altes Tempo behalten und beim Teilen neu zaehlen. Kommt der
				// lange Abstand ein zweites Mal, ist er das neue Tempo.
				bool stopped = known && !paused && sinceEdge > 4.0 * period;
				if (stopped)
					count = 0;
				else {
					period = sinceEdge < 1e-4 ? 1e-4 : sinceEdge;
					known = true;
				}
				paused = stopped;
			}
			running = true;
			sinceEdge = 0.0;
			sub = 1;
			int i = indexFromVoltage(rateVoltage);
			div = divider(i);
			mul = multiplier(i);
			// count = Clock-Pulse bis zum naechsten Takt
			if (count > div - 1)
				count = div - 1;
			if (count <= 0) {
				tick = true;
				count = div;
			}
			count--;
			rate = double(mul) / (double(div) * period);
		}
		// Zwischentakte; kommt der naechste Clock-Puls frueher, entfallen die
		// restlichen, kommt er spaeter, wird gewartet
		else if (running && known && sub < mul && sinceEdge >= sub * period / mul - 0.5 * dt) {
			tick = true;
			sub++;
		}
		if (tick)
			sinceTick = 0.0;
		phase = sinceTick * rate;
	}

private:
	bool running = false;  // mindestens ein Puls da
	bool known = false;    // Abstand gemessen (vorher 0,5 s angenommen)
	bool paused = false;
	double period = 0.5, sinceEdge = 0.0, sinceTick = 1.0;
	int count = 0, div = 1, mul = 1, sub = 1;
};

// ---------------------------------------------------------------------------
// Fluctuating Random
// ---------------------------------------------------------------------------
// Der Takt holt Werte aus dem Dreieck, ein Tiefpass 2. Ordnung verbindet sie
// zu einer gleitenden Spannung. Takt und Filter haengen am selben Regler.
struct Fluctuating {
	bool pulse = false;  // true nur in dem Sample, in dem ein Puls kommt
	bool gate = false;   // beginnt mit dem Puls, Laenge: Regler GATE, siehe gateShare()

	// Regler + CV in Volt -> Takt in Hz (auch fuer den Tooltip)
	// 0 V = 0,05 Hz, 10 V = 50 Hz, also fast genau 1 V pro Oktave
	static double rateFromVoltage(double v) {
		v = v < 0.0 ? 0.0 : (v > 10.0 ? 10.0 : v);
		return 0.05 * std::pow(1000.0, v / 10.0);
	}

	// Regler GATE (0..1) -> Laenge als Anteil am Takt, unabhaengig von RATE.
	// Quadratisch, damit kurze Gates viel Reglerweg haben. 0 = kein Gate,
	// sonst mindestens 1 ms; vor dem naechsten Takt bleibt immer 1 ms Pause.
	static double gateShare(double knob) {
		double x = knob < 0.0 ? 0.0 : (knob > 1.0 ? 1.0 : knob);
		return x * x;
	}

	// Filtergrenze in Hz zum Takt. Stuetzpunkte aus den Datenblattwerten der
	// beiden Vactrols bei gleichem LED-Strom (1, 2, 3, 5, 10, 14 mA).
	// Darunter bleibt das Verhaeltnis bei etwa 13 : 1.
	static double cutoffFromRate(double rate) {
		static const double R[6] = {16.7, 24.4, 29.6, 36.5, 45.6, 50.0};
		static const double F[6] = {1.27, 3.25, 5.5, 10.3, 21.4, 28.5};
		if (rate <= R[0])
			return rate * F[0] / R[0];
		for (int i = 1; i < 6; i++) {
			if (rate <= R[i]) {
				double t = std::log(rate / R[i - 1]) / std::log(R[i] / R[i - 1]);
				return F[i - 1] * std::pow(F[i] / F[i - 1], t);
			}
		}
		return F[5];
	}

	// SHAPE: Filtergrenze von weich (0, wie Vorlage) bis hart (1). Dazwischen
	// steigt sie gleichmaessig (exponentiell) bis zum 100-fachen Takt. In der
	// Mitte erreicht die Spannung den neuen Wert so in etwa einem Drittel des
	// Takts. Bei 1 gibt process() den Abtastwert direkt aus.
	static double shapedCutoff(double rate, double shape) {
		double fc = cutoffFromRate(rate);
		return shape <= 0.0 ? fc : fc * std::pow(100.0 * rate / fc, shape);
	}

	// Daempfung: 0 schwingt leicht ueber (Vorlage), ab der Mitte gar nicht
	// mehr, damit die Stufen ihren Wert ohne Ueberschwinger treffen
	static double shapedDamp(double shape) {
		double k = shape <= 0.0 ? 0.0 : (shape >= 0.5 ? 1.0 : 2.0 * shape);
		return DAMP() + (2.0 - DAMP()) * k;
	}

	// Verstaerkung um die Mitte (5 V). Je weicher das Filter, desto kleiner
	// wird die Schwankung; ohne Ausgleich blieben bei SHAPE 0 nur ca.
	// 2,2..7,5 V, zu wenig z. B. fuer eine Stage-Adresse mit 0..10 V.
	// h: Schwankung nach dem Filter im Verhaeltnis zum Abtastwert.
	static double spread(double rate, double shape) {
		if (shape >= 1.0)
			return 1.0;
		double u = AZ_PI * shapedCutoff(rate, shape) / (rate * shapedDamp(shape));
		double h = std::sqrt(u / std::sqrt(1.0 + u * u));
		return std::pow(h, -1.1);  // damit alle Spannungen etwa gleich oft kommen
	}

	// value:  Startwert 0..1 (sonst dauerte es bei kleiner RATE Minuten, bis
	//         die Spannung ihren Bereich erreicht)
	// phase:  Startpunkt des Takts 0..1. Fluctuating 1 und 2 muessen
	//         verschieden starten, sonst liefern sie bei gleicher RATE
	//         dieselbe Spannung.
	void reset(double value, double phase) {
		held = 10.0 * value;
		band = 0.0;
		low = held;
		clockPhase = phase;
		pulse = false;
		gate = gatePending = false;
		external = false;
		clock.reset();
		gateLow = 1.0;
		smoothed = -1.0;
	}

	// triangle: 0..1, rateVoltage: Regler + CV, probability: 0..1,
	// shape: 0 = weich, 1 = harte Stufen, gateKnob: 0..1,
	// clocked: externer Takt gesteckt, clockEdge: Flanke in diesem Sample
	void process(double triangle, double rateVoltage, double probability,
		double dt, Rng& rng, double shape = 0.0,
		double gateKnob = 0.7071, bool clocked = false, bool clockEdge = false) {
		if (clocked != external) {
			// Kabel gesteckt oder gezogen: Takt neu aufsetzen
			external = clocked;
			clock.reset();
			smoothed = lastUpdate = -1.0;
			if (!clocked)
				clockPhase = 0.0;
		}
		// Traegheit der Vactrols: schnell auf (2,5 ms), langsam zu (35 ms)
		double target = rateVoltage < 0.0 ? 0.0
			: (rateVoltage > 10.0 ? 10.0 : rateVoltage);
		if (smoothed < 0.0) {
			smoothed = target;
			lastUpdate = -1.0;
		}
		else {
			double k = dt / (target > smoothed ? 0.0025 : 0.035);
			smoothed += (target - smoothed) * (k < 1.0 ? k : 1.0);
		}
		if (clocked)
			clock.process(target, clockEdge, dt);
		// Koeffizienten nur bei merklicher Aenderung neu rechnen
		bool changed = clocked ? std::fabs(clock.rate - rate) > 1e-3 * rate
			: std::fabs(smoothed - lastUpdate) > 1e-3;
		if (changed || lastUpdate < 0.0 || dt != lastDt
			|| shape != lastShape) {
			lastShape = shape;
			lastUpdate = smoothed;
			lastDt = dt;
			rate = clocked ? clock.rate : rateFromVoltage(smoothed);
			double fn = shapedCutoff(rate, shape) * dt;
			g = std::tan(AZ_PI * (fn < 0.4 ? fn : 0.4));
			a1 = 1.0 / (1.0 + g * (g + shapedDamp(shape)));
			gain = spread(rate, shape);
			knee = gain * gain * gain * gain - 1.0;
		}

		// Takt
		pulse = false;
		bool tick;
		if (clocked) {
			tick = clock.tick;
			clockPhase = clock.phase;
		}
		else {
			clockPhase += rate * dt;
			tick = clockPhase >= 1.0;
			if (tick)
				clockPhase -= std::floor(clockPhase);
		}
		if (tick) {
			// Mit externer Clock koennen beide Kanaele im selben Moment takten
			// und laesen dann denselben Punkt des Dreiecks. Deshalb hier eigene
			// Zufallswerte, ebenfalls gleichverteilt
			held = 10.0 * (clocked ? rng.uniform() : triangle);
			// Die Spannung haengt nicht von PROB ab, nur der Puls
			pulse = rng.uniform() < probability;
			gate = false;
			gatePending = pulse;  // Gate nur zusammen mit dem Puls
		}
		processGate(gateShare(gateKnob), dt);

		if (shape >= 1.0) {
			// Harte Stufen. Filter mitfuehren, damit es beim Zurueckdrehen
			// ohne Sprung weitergeht
			value = low = held;
			band = 0.0;
			return;
		}

		// Tiefpass 2. Ordnung, bei SHAPE 0 Guete ca. 1,12 (schwingt leicht ueber).
		// double, weil die Grenzfrequenz bis 0,004 Hz hinunterreicht
		double v3 = held - low;
		double v1 = a1 * (band + g * v3);
		double v2 = low + g * v1;
		band = 2.0 * v1 - band;
		low = 2.0 * v2 - low;
		value = v2;
	}

	// Filterausgang ohne Spreizung und Begrenzung, fuer Tests
	double raw() const { return value; }

	// 0..10 V, gespreizt. Um die Mitte linear mit gain, zu den Grenzen hin
	// flacher: 0 und 10 V bleiben 0 und 10 V, nichts wird hart gekappt.
	// Bei gain 1 (harte Stufen) unveraendert.
	float out() const {
		double u = (value - 5.0) * 0.2;
		u *= u;
		double v = 5.0 + gain * (value - 5.0) / std::sqrt(std::sqrt(1.0 + knee * u * u));
		return float(v < 0.0 ? 0.0 : (v > 10.0 ? 10.0 : v));
	}

	// Abtastwert vor dem Filter, 0..10 V: harte Stufen, unabhaengig von SHAPE.
	// Wechselt bei jedem Takt, auch wenn PROB den Puls ausfallen laesst.
	float step() const {
		return float(held < 0.0 ? 0.0 : (held > 10.0 ? 10.0 : held));
	}

private:
	static double GATE_MIN() { return 1e-3; }  // Sekunden, Gate und Pause

	void processGate(double share, double dt) {
		double end = 0.0;  // Ende des Gates als Taktphase
		if (share > 0.0) {
			double last = 1.0 - rate * (GATE_MIN() + dt);
			end = std::fmax(share, rate * GATE_MIN());
			end = std::fmin(end, last);
		}
		// Einmal beendet, bleibt es bis zum naechsten Takt aus
		if (clockPhase >= end)
			gate = gatePending = false;
		// Beschleunigt eine CV den Takt ploetzlich, kommt er frueher als
		// geplant. Dann beginnt das Gate erst, wenn 1 ms Pause vorbei ist
		else if (gatePending && gateLow >= GATE_MIN() - 0.5 * dt) {
			gate = true;
			gatePending = false;
		}
		gateLow = gate ? 0.0 : gateLow + dt;
	}

	static double DAMP() { return 1.0 / 1.118; }

	double held = 5.0;
	double band = 0.0, low = 5.0, value = 5.0;
	double clockPhase = 0.0;
	double smoothed = -1.0, lastUpdate = -1.0, lastDt = 0.0, lastShape = 0.0;
	double rate = 0.05, g = 0.0, a1 = 1.0;
	double gain = 1.0, knee = 0.0;
	bool gatePending = false;
	bool external = false;
	ClockFollower clock;
	double gateLow = 1.0;  // Zeit seit dem Ende des letzten Gates
};

}  // namespace azzardo
