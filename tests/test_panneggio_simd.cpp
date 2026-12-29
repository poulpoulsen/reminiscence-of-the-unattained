// test_panneggio_simd.cpp – Gleichheits- und Lasttest für PanneggioCore.hpp
//
// Vergleicht 16 Kanäle mit unterschiedlichen Einstellungen: T = float gegen
// T = float_4. Erwartung: bitgleich. Danach Rechenzeit für 16 Kanäle.
//
// Bauen (braucht nur die Header aus dem Rack-SDK, nichts wird gelinkt),
// eine Zeile, aus dem Plugin-Ordner aufrufen:
//   g++ -std=c++11 -O3 -march=nehalem -I src
//       -I ~/vcvrack-sdk/Rack-SDK/include -I ~/vcvrack-sdk/Rack-SDK/dep/include
//       tests/test_panneggio_simd.cpp -o build/test_panneggio_simd

// Bitgleich nur ohne -funsafe-math-optimizations (wie bei test_asdrubale_simd.cpp):
// Mit dieser Rack-Option bleiben winzige Rundungsunterschiede, unhörbar.

#include <chrono>
#include <cmath>
#include <cstdio>
#include <cstdlib>
#include <simd/Vector.hpp>
#include "PanneggioCore.hpp"

using rack::simd::float_4;
using namespace panneggio;

static const int NCH = 16;
static volatile float sink;

static Input inputAt(int c, long n, float rate) {
	const double w = 6.283185307179586 * n / rate;
	Input in;
	in.sig = (float) ((3.0 + 0.6 * c) * std::sin(w * (55.0 + 131.0 * c)));
	in.timbre = c / 15.f;
	in.timbreCv = (float) (5.0 + 5.0 * std::sin(w * (0.5 + 40.0 * c)));
	in.timbreAtt = (c % 3 - 1) * 0.8f;
	in.symmetry = (c % 5 - 2) * 0.5f;
	in.symmetryCv = (float) (5.0 * std::sin(w * (1.0 + c)));
	in.symmetryAtt = (c % 2) ? 0.6f : 0.f;
	double ph = std::fmod(n * (40.0 + 173.0 * c) / rate, 1.0);
	in.tri = (float) ((3.0 + 0.4 * c) * (4.0 * std::fabs(ph - 0.5) - 1.0));
	in.order = (c % 4) / 3.f;
	in.orderCv = (float) (5.0 * std::sin(w * (3.0 + 20.0 * c)));
	in.orderAtt = (c % 3 - 1) * 0.5f;
	return in;
}

// Werte des Expanders, schnell und langsam bewegt
static FoldInput foldsAt(int c, long n, float rate) {
	const double w = 6.283185307179586 * n / rate;
	FoldInput f;
	for (int k = 0; k < FOLD_STAGES; k++) {
		f.setPosition(k, ((c + k) % 5 - 2) * 0.5f, (float) (5.0 * std::sin(w * (1.0 + 60.0 * c + 7.0 * k))), (k % 3 - 1) * 0.7f);
		f.setAmount(k, ((c + 2 * k) % 4) / 3.f, (float) (10.0 * std::sin(w * (0.7 + 45.0 * c + 11.0 * k))), (c % 3 - 1) * 0.6f);
	}
	return f;
}

// inputs: 0 = nur IN, 1 = nur TRI, 2 = beide, dazu +3 = mit Expander
static double compare(float rate, OversamplingMode mode, bool lowpass, bool extended, OutputStage stage, int inputsAndFolds) {
	const int inputs = inputsAndFolds % 3;
	const bool folds = inputsAndFolds >= 3;
	Voice sca[NCH];
	VoiceT<float_4> vec[NCH / 4];
	for (Voice& v : sca) { v.lowpassOn = lowpass; v.symmetryExtended = extended; v.inConnected = (inputs != 1); v.triConnected = (inputs > 0); v.configure(rate, mode, stage); }
	for (VoiceT<float_4>& v : vec) { v.lowpassOn = lowpass; v.symmetryExtended = extended; v.inConnected = (inputs != 1); v.triConnected = (inputs > 0); v.configure(rate, mode, stage); }
	double maxDiff = 0;
	for (long n = 0; n < (long) rate / 2; n++) {
		for (int g = 0; g < NCH / 4; g++) {
			InputT<float_4> iv;
			FoldInputT<float_4> fv;
			float expected[4];
			for (int l = 0; l < 4; l++) {
				Input in = inputAt(4 * g + l, n, rate);
				iv.sig.s[l] = in.sig;
				iv.timbre.s[l] = in.timbre; iv.timbreCv.s[l] = in.timbreCv; iv.timbreAtt.s[l] = in.timbreAtt;
				iv.symmetry.s[l] = in.symmetry; iv.symmetryCv.s[l] = in.symmetryCv; iv.symmetryAtt.s[l] = in.symmetryAtt;
				iv.tri.s[l] = in.tri;
				iv.order.s[l] = in.order; iv.orderCv.s[l] = in.orderCv; iv.orderAtt.s[l] = in.orderAtt;
				FoldInput f = foldsAt(4 * g + l, n, rate);
				for (int k = 0; k < FOLD_STAGES; k++) { fv.position[k].s[l] = f.position[k]; fv.amount[k].s[l] = f.amount[k]; }
				expected[l] = sca[4 * g + l].process(in, folds ? &f : nullptr);
			}
			float_4 y = vec[g].process(iv, folds ? &fv : nullptr);
			for (int l = 0; l < 4; l++) {
				double d = std::fabs(y.s[l] - expected[l]);
				if (!(d <= maxDiff)) maxDiff = d;   // fängt auch NaN
			}
		}
	}
	return maxDiff;
}

int main() {
	int fails = 0;
	const OversamplingMode modes[4] = {OS_NONE, OS_2X, OS_4X, OS_8X};
	for (int inputs = 0; inputs < 6; inputs++) for (OutputStage stage : {STAGE_CIRCUIT, STAGE_CLEAN}) for (float rate : {44100.f, 96000.f}) for (int m = 0; m < 4; m++) for (int o = 0; o < 4; o++) {
		double d = compare(rate, modes[m], (o & 1) != 0, (o & 2) != 0, stage, inputs);
		if (!(d == 0.0)) {
			fails++;
			std::printf("FEHLER: %.0f Hz, %d-fach, Tiefpass %d, Extended %d, Stufe %d, Eingaenge %d: Abweichung %.2e V\n", rate, 1 << m, o & 1, o >> 1, (int) stage, inputs, d);
		}
	}
	std::printf("Gleichheit float <-> float_4: %s\n", fails ? "FEHLER" : "384 Faelle bitgleich");

	const char* const inputNames[6] = {"nur IN ", "nur TRI", "IN+TRI ", "nur IN,  Expander", "nur TRI, Expander", "IN+TRI,  Expander"};
	for (OutputStage stage : {STAGE_CIRCUIT, STAGE_CLEAN}) for (int inputs = 0; inputs < 6; inputs++) {
		std::printf("Rechenzeit 16 Kanaele, 48 kHz, Stufe %s, %s (Anteil eines Kerns):", stage == STAGE_CIRCUIT ? "Circuit" : "Clean  ", inputNames[inputs]);
		for (int m = 0; m < 4; m++) {
			VoiceT<float_4> vec[NCH / 4];
			for (VoiceT<float_4>& v : vec) { v.inConnected = (inputs % 3 != 1); v.triConnected = (inputs % 3 > 0); v.configure(48000.f, modes[m], stage); }
			InputT<float_4> in;
			in.timbre = 0.8f;
			FoldInputT<float_4> f;
			float_4 acc = 0.f;
			const long N = 48000 * 5;
			std::chrono::steady_clock::time_point t0 = std::chrono::steady_clock::now();
			for (long i = 0; i < N; i++) {
				in.sig = (float) ((i % 200) - 100) * 0.05f;
				in.tri = (float) (std::labs(i % 200 - 100) - 50) * 0.1f;
				in.order = 0.5f;
				for (VoiceT<float_4>& v : vec) acc += v.process(in, inputs >= 3 ? &f : nullptr);
			}
			std::chrono::duration<double> sec = std::chrono::steady_clock::now() - t0;
			sink = acc.s[0];
			std::printf("  %d-fach %.1f %%", 1 << m, 100.0 * sec.count() / 5.0);
		}
		std::printf("\n");
	}
	std::printf("%s\n", fails ? "FEHLER" : "Alle Gleichheitstests bestanden.");
	return fails ? 1 : 0;
}
