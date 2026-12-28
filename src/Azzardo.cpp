#include "plugin.hpp"
#include "AzzardoRandom.hpp"
#include "AzzardoHold.hpp"
#include "AzzardoFluct.hpp"
#include "AzzardoLayout.hpp"

// ---------------------------------------------------------------------
// "Azzardo": polyphone Zufallsquelle mit sechs Bereichen (Quantized, Stored,
// Fluctuating 1/2, Sample & Hold, Integrator, Noise).
// Engine rack-frei in AzzardoRandom.hpp, AzzardoHold.hpp und
// AzzardoFluct.hpp, Tests in tests/test_azzardo_*.cpp.
//
// Polyphonie: gemeinsame Regler fuer alle Kanaele, Unterschiede kommen ueber
// polyphone CV. Jeder Kanal hat eigenen Zufall. Deshalb keine Kanalwahl wie
// bei Minerva oder Asdrubale.
//
// Panel 24 HP: res/Azzardo.svg und src/AzzardoLayout.hpp, beide erzeugt von
// make_panel_azzardo.py.
//
// Alles im anonymen Namespace, nur das Model ist exportiert.
// ---------------------------------------------------------------------

namespace {

static constexpr int NUM_CH = azzardo::MAX_CHANNELS;

// Wie AsQuantity in Asdrubale.cpp: Komma als Dezimaltrenner zulassen
struct AzQuantity : ParamQuantity {
	void setDisplayValueString(std::string s) override {
		std::replace(s.begin(), s.end(), ',', '.');
		ParamQuantity::setDisplayValueString(s);
	}
};

// Regler N: zeigt die Stufenzahl beider Ausgaenge statt der Spannung.
// Eingabe: 1 bis 6.
struct StatesQuantity : AzQuantity {
	int n() {
		return azzardo::statesFromVoltage(getValue());
	}
	float getDisplayValue() override {
		return float(n());
	}
	void setDisplayValue(float v) override {
		// Mitte des jeweiligen Bereichs, damit CV in beide Richtungen wirkt
		static const float CENTER[6] = {0.f, 1.3f, 3.6f, 5.9f, 8.2f, 10.f};
		int i = rack::clamp((int) std::round(v), 1, 6);
		setValue(CENTER[i - 1]);
	}
	std::string getDisplayValueString() override {
		return string::f("%d", n());
	}
	std::string getUnit() override {
		return string::f(" (2^N: %d values, N+1: %d values)", 1 << n(), n() + 1);
	}
};

// Regler GATE: zeigt den Anteil am Takt statt der Reglerstellung
struct GateQuantity : AzQuantity {
	float getDisplayValue() override {
		return 100.f * float(azzardo::Fluctuating::gateShare(getValue()));
	}
	void setDisplayValue(float v) override {
		setValue(std::sqrt(rack::clamp(v, 0.f, 100.f) / 100.f));
	}
};

// Regler RATE: Hz, mit Kabel an CLOCK das Verhaeltnis zur Clock ("/4", "x2").
// Eingabe dann ebenso, eine Zahl allein gilt als Vervielfachung.
struct RateQuantity : AzQuantity {
	int clockInput = -1;

	bool clocked() {
		return module && clockInput >= 0 && module->inputs[clockInput].isConnected();
	}
	std::string getDisplayValueString() override {
		if (!clocked())
			return AzQuantity::getDisplayValueString();
		int i = azzardo::ClockFollower::indexFromVoltage(getValue());
		int d = azzardo::ClockFollower::divider(i);
		return d > 1 ? string::f("/%d", d) : string::f("x%d", azzardo::ClockFollower::multiplier(i));
	}
	std::string getUnit() override {
		return clocked() ? " clock" : AzQuantity::getUnit();
	}
	void setDisplayValueString(std::string s) override {
		if (!clocked()) {
			AzQuantity::setDisplayValueString(s);
			return;
		}
		bool divide = s.find('/') != std::string::npos;
		size_t p = s.find_first_of("123456789", divide ? s.find('/') : 0);
		if (p == std::string::npos)
			return;
		int n = std::atoi(s.c_str() + p);
		// Naechstliegendes vorhandenes Verhaeltnis
		int best = 6;
		for (int i = 0; i < azzardo::ClockFollower::RATIOS; i++) {
			if (divide ? i > 6 : i < 6)
				continue;
			int k = divide ? azzardo::ClockFollower::divider(i) : azzardo::ClockFollower::multiplier(i);
			int b = divide ? azzardo::ClockFollower::divider(best) : azzardo::ClockFollower::multiplier(best);
			if (std::abs(k - n) < std::abs(b - n))
				best = i;
		}
		setValue(10.f * best / (azzardo::ClockFollower::RATIOS - 1));
	}
};

struct Azzardo : Module {
	// Enum-Disziplin: nur am Ende erweitern.
	enum ParamId {
		Q_N_PARAM,
		Q_ATT_PARAM,
		S_DIST_PARAM,
		S_ATT_PARAM,
		F1_RATE_PARAM,
		F1_ATT_PARAM,
		F1_PROB_PARAM,
		F2_RATE_PARAM,
		F2_ATT_PARAM,
		F2_PROB_PARAM,
		INT_TIME_PARAM,
		INT_ATT_PARAM,
		F1_SHAPE_PARAM,
		F2_SHAPE_PARAM,
		F1_GATE_PARAM,
		F2_GATE_PARAM,
		MIX_PARAM,
		MIX_ATT_PARAM,
		NUM_PARAMS
	};
	enum InputId {
		Q_PULSE_INPUT,
		Q_CV_INPUT,
		S_PULSE_INPUT,
		S_CV_INPUT,
		F1_CV_INPUT,
		F2_CV_INPUT,
		SH_IN_INPUT,
		SH_PULSE_INPUT,
		INT_IN_INPUT,
		INT_CV_INPUT,
		F1_CLOCK_INPUT,
		F2_CLOCK_INPUT,
		MIX_CV_INPUT,
		NUM_INPUTS
	};
	enum OutputId {
		Q_POW2_OUTPUT,
		Q_PLUS1_OUTPUT,
		S_EVEN_OUTPUT,
		S_BELL_OUTPUT,
		F1_PULSE_OUTPUT,
		F1_OUTPUT,
		F2_PULSE_OUTPUT,
		F2_OUTPUT,
		SH_ALL_OUTPUT,
		SH_A_OUTPUT,
		SH_B_OUTPUT,
		SH_PULSE_A_OUTPUT,
		SH_PULSE_B_OUTPUT,
		INT_OUTPUT,
		WHITE_OUTPUT,
		PINK_OUTPUT,
		DARK_OUTPUT,
		F1_GATE_OUTPUT,
		F2_GATE_OUTPUT,
		F1_STEP_OUTPUT,
		F2_STEP_OUTPUT,
		MIX_OUTPUT,
		NUM_OUTPUTS
	};
	// LEDs, jeweils Kanal 1 (Rack-Test 2026-12-23: reine Spannungsanzeige
	// leuchtete dauernd). Quantized/Stored blitzen bei jedem Puls auf, je hoeher
	// der neue Wert, desto heller; Fluctuating zeigt den Verlauf gespreizt.
	enum LightId {
		Q_POW2_LIGHT,
		Q_PLUS1_LIGHT,
		S_EVEN_LIGHT,
		S_BELL_LIGHT,
		F1_LIGHT,
		F2_LIGHT,
		NUM_LIGHTS
	};
	// Bereiche mit waehlbarer Kanalzahl (Kontextmenue)
	enum Section {
		SEC_QUANTIZED,
		SEC_STORED,
		SEC_FLUCT,
		SEC_NOISE,
		NUM_SECTIONS
	};

	// Schwellen aller Pulseingaenge
	static constexpr float PULSE_LOW = 0.1f;
	static constexpr float PULSE_HIGH = 1.f;

	// 0 = Auto (nach den gesteckten Eingaengen), 1..16 = fest. Fest eingestellt
	// taktet ein Mono-Puls mehrere Kanaele, jeder mit eigenen Werten.
	int channelsOverride[NUM_SECTIONS] = {};
	bool shortWindow = false;   // Sample & Hold: Abtastfenster 0,1 statt 6,9 ms
	int bellWidth = 100;        // Stored: Breite der Glocke in %, 100 = wie Vorlage

	azzardo::QuantizedTables tables;
	azzardo::QuantizedRandom quantized[NUM_CH];
	azzardo::StoredRandom stored[NUM_CH];
	azzardo::SampleHold hold[NUM_CH];
	azzardo::Integrator integrator[NUM_CH];
	azzardo::NoiseCoeffs noiseCoeffs;
	azzardo::NoiseChannel noise[NUM_CH];
	azzardo::NoisyTriangle triangle[NUM_CH];
	azzardo::Fluctuating fluct[2][NUM_CH];
	azzardo::Rng rng[NUM_CH];

	dsp::SchmittTrigger qTrigger[NUM_CH], sTrigger[NUM_CH], hTrigger[NUM_CH];
	dsp::SchmittTrigger clockTrigger[2][NUM_CH];
	dsp::PulseGenerator fluctPulse[2][NUM_CH];
	dsp::ClockDivider lightDivider;
	float flash[2] = {};   // Aufblitzen Quantized, Stored: 1 beim Puls, dann abklingend
	float curRate = 0.f;

	Azzardo() {
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);

		configParam<StatesQuantity>(Q_N_PARAM, 0.f, 10.f, 5.9f, "Number of states N");
		configParam<AzQuantity>(Q_ATT_PARAM, -1.f, 1.f, 0.f, "N CV amount", "%", 0.f, 100.f);
		// 0..12 V, damit die Glocke in Reglermitte sitzt
		configParam<AzQuantity>(S_DIST_PARAM, azzardo::DIST_MIN, azzardo::DIST_MAX, 6.f,
			"Distribution of BELL (low - middle - high)", "%", 0.f, 100.f / azzardo::DIST_MAX);
		configParam<AzQuantity>(S_ATT_PARAM, -1.f, 1.f, 0.f, "Distribution CV amount", "%", 0.f, 100.f);

		// 10 V = Faktor 1000, Anzeige = Faktor^Wert * Mindestwert
		const float base = std::pow(1000.f, 0.1f);
		for (int f = 0; f < 2; f++) {
			const int o = f * (F2_RATE_PARAM - F1_RATE_PARAM);
			configParam<RateQuantity>(F1_RATE_PARAM + o, 0.f, 10.f, 5.f,
				string::f("Fluctuating %d rate", f + 1), " Hz", base, 0.05f)->clockInput = F1_CLOCK_INPUT + f;
			configParam<AzQuantity>(F1_ATT_PARAM + o, -1.f, 1.f, 0.f,
				string::f("Fluctuating %d rate CV amount", f + 1), "%", 0.f, 100.f);
			configParam<AzQuantity>(F1_PROB_PARAM + o, 0.f, 1.f, 1.f,
				string::f("Fluctuating %d pulse probability", f + 1), "%", 0.f, 100.f);
			configParam<AzQuantity>(F1_SHAPE_PARAM + f, 0.f, 1.f, 0.f,
				string::f("Fluctuating %d shape (smooth - steps)", f + 1), "%", 0.f, 100.f);
			// Standard: halber Takt
			configParam<GateQuantity>(F1_GATE_PARAM + f, 0.f, 1.f, std::sqrt(0.5f),
				string::f("Fluctuating %d gate length", f + 1), "% of clock period");
		}
		configParam<AzQuantity>(INT_TIME_PARAM, 0.f, 10.f, 5.f,
			"Integrator time for 10 V", " s", base, 0.01f);
		configParam<AzQuantity>(INT_ATT_PARAM, -1.f, 1.f, 0.f, "Integrator time CV amount", "%", 0.f, 100.f);
		configParam<AzQuantity>(MIX_PARAM, 0.f, 1.f, 0.5f, "Noise mix (white - pink - dark)", "%", 0.f, 100.f);
		configParam<AzQuantity>(MIX_ATT_PARAM, -1.f, 1.f, 0.f, "Noise mix CV amount", "%", 0.f, 100.f);

		configInput(Q_PULSE_INPUT, "Quantized pulse");
		configInput(Q_CV_INPUT, "Quantized N CV");
		configInput(S_PULSE_INPUT, "Stored pulse");
		configInput(S_CV_INPUT, "Stored distribution CV");
		configInput(F1_CV_INPUT, "Fluctuating 1 rate CV");
		configInput(F2_CV_INPUT, "Fluctuating 2 rate CV");
		configInput(SH_IN_INPUT, "Sample & hold signal");
		configInput(SH_PULSE_INPUT, "Sample & hold pulse");
		configInput(INT_IN_INPUT, "Integrator");
		configInput(INT_CV_INPUT, "Integrator time CV");
		configInput(F1_CLOCK_INPUT, "Fluctuating 1 clock (RATE then divides or multiplies)");
		configInput(F2_CLOCK_INPUT, "Fluctuating 2 clock (RATE then divides or multiplies)");
		configInput(MIX_CV_INPUT, "Noise mix CV");

		configOutput(Q_POW2_OUTPUT, "Quantized 2^N (even distribution)");
		configOutput(Q_PLUS1_OUTPUT, "Quantized N+1 (bell distribution)");
		configOutput(S_EVEN_OUTPUT, "Stored, even distribution");
		configOutput(S_BELL_OUTPUT, "Stored, bell distribution");
		configOutput(F1_PULSE_OUTPUT, "Fluctuating 1 pulse");
		configOutput(F1_OUTPUT, "Fluctuating 1");
		configOutput(F2_PULSE_OUTPUT, "Fluctuating 2 pulse");
		configOutput(F2_OUTPUT, "Fluctuating 2");
		configOutput(SH_ALL_OUTPUT, "Sample & hold, every pulse");
		configOutput(SH_A_OUTPUT, "Sample & hold A (odd pulses)");
		configOutput(SH_B_OUTPUT, "Sample & hold B (even pulses)");
		configOutput(SH_PULSE_A_OUTPUT, "Pulse A (odd pulses)");
		configOutput(SH_PULSE_B_OUTPUT, "Pulse B (even pulses)");
		configOutput(INT_OUTPUT, "Integrator");
		configOutput(WHITE_OUTPUT, "White noise (equal energy per hertz)");
		configOutput(PINK_OUTPUT, "Pink noise (equal energy per octave)");
		configOutput(DARK_OUTPUT, "Dark noise (low frequencies)");
		configOutput(F1_GATE_OUTPUT, "Fluctuating 1 gate");
		configOutput(F2_GATE_OUTPUT, "Fluctuating 2 gate");
		configOutput(F1_STEP_OUTPUT, "Fluctuating 1 steps (independent of SHAPE)");
		configOutput(F2_STEP_OUTPUT, "Fluctuating 2 steps (independent of SHAPE)");
		configOutput(MIX_OUTPUT, "Noise mix (equal power)");
		configBypass(INT_IN_INPUT, INT_OUTPUT);

		lightDivider.setDivision(64);
		initState();
	}

	// Neuer Zufallsstart fuer alle Bereiche. Beim Laden eines Patches setzt
	// dataFromJson() danach die gespeicherten Registerstaende ein.
	void initState() {
		azzardo::QuantizedRegister qr[NUM_CH];
		azzardo::StoredRegister sr[NUM_CH];
		azzardo::seedChannels(qr, random::u32());
		azzardo::seedChannels(sr, random::u32());
		for (int c = 0; c < NUM_CH; c++) {
			quantized[c].reg = qr[c];
			stored[c].reg = sr[c];
			stored[c].update();
			hold[c].reset();
			integrator[c].reset();
			rng[c].seed(random::u64());
			// Fluctuating 1 und 2 starten um einen halben Takt versetzt, sonst
			// waeren sie bei gleicher RATE identisch
			double phase = 0.5 * rng[c].uniform();
			for (int f = 0; f < 2; f++) {
				fluct[f][c].reset(rng[c].uniform(), phase + 0.5 * f);
				fluctPulse[f][c].reset();
				clockTrigger[f][c].reset();
			}
		}
	}

	int sectionChannels(int section, int a, int b) {
		int n = channelsOverride[section];
		if (n <= 0)
			n = std::max(a, b);
		return rack::clamp(n, 1, NUM_CH);
	}

	void process(const ProcessArgs& args) override {
		if (args.sampleRate != curRate) {
			curRate = args.sampleRate;
			noiseCoeffs.setSampleRate(curRate);
		}
		processQuantized();
		processStored();
		processNoiseAndFluct(args.sampleTime);
		processHold(args.sampleTime);
		processIntegrator(args.sampleTime);

		if (lightDivider.process())
			updateLights(args.sampleTime * lightDivider.getDivision());
	}

	void updateLights(float dt) {
		for (int i = 0; i < 4; i++) {
			// Auch ein Wert von 0 V blitzt schwach, damit jeder Puls sichtbar ist
			float v = outputs[Q_POW2_OUTPUT + i].getVoltage() / 10.f;
			lights[Q_POW2_LIGHT + i].setBrightness(flash[i / 2] * (0.1f + 0.9f * v));
		}
		for (int s = 0; s < 2; s++)
			flash[s] *= std::exp(-dt / 0.2f);
		for (int f = 0; f < 2; f++) {
			// 2..8 V ueber die ganze Helligkeit, quadratisch fuer mehr Kontrast
			float v = outputs[F1_OUTPUT + f * (F2_OUTPUT - F1_OUTPUT)].getVoltage();
			float x = rack::clamp((v - 2.f) / 6.f, 0.f, 1.f);
			lights[F1_LIGHT + f].setBrightness(x * x);
		}
	}

	void processQuantized() {
		Input& pulse = inputs[Q_PULSE_INPUT];
		Input& cv = inputs[Q_CV_INPUT];
		const int n = sectionChannels(SEC_QUANTIZED, pulse.getChannels(), cv.getChannels());
		const float knob = params[Q_N_PARAM].getValue();
		const float att = params[Q_ATT_PARAM].getValue();
		for (int c = 0; c < n; c++) {
			if (qTrigger[c].process(pulse.getPolyVoltage(c), PULSE_LOW, PULSE_HIGH)) {
				quantized[c].clock();
				if (c == 0)
					flash[0] = 1.f;
			}
			int states = azzardo::statesFromVoltage(knob + att * cv.getPolyVoltage(c));
			outputs[Q_POW2_OUTPUT].setVoltage(quantized[c].outPow2(tables, states), c);
			outputs[Q_PLUS1_OUTPUT].setVoltage(quantized[c].outPlus1(tables, states), c);
		}
		outputs[Q_POW2_OUTPUT].setChannels(n);
		outputs[Q_PLUS1_OUTPUT].setChannels(n);
	}

	void processStored() {
		Input& pulse = inputs[S_PULSE_INPUT];
		Input& cv = inputs[S_CV_INPUT];
		const int n = sectionChannels(SEC_STORED, pulse.getChannels(), cv.getChannels());
		const float knob = params[S_DIST_PARAM].getValue();
		const float att = params[S_ATT_PARAM].getValue();
		const float width = bellWidth / 100.f;
		for (int c = 0; c < n; c++) {
			if (sTrigger[c].process(pulse.getPolyVoltage(c), PULSE_LOW, PULSE_HIGH)) {
				stored[c].clock();
				if (c == 0)
					flash[1] = 1.f;
			}
			outputs[S_EVEN_OUTPUT].setVoltage(stored[c].outEven(), c);
			outputs[S_BELL_OUTPUT].setVoltage(stored[c].outBell(knob + att * cv.getPolyVoltage(c), width), c);
		}
		outputs[S_EVEN_OUTPUT].setChannels(n);
		outputs[S_BELL_OUTPUT].setChannels(n);
	}

	// Noise und Fluctuating gehoeren zusammen: das dunkle Rauschen eines
	// Kanals verwackelt das Dreieck, aus dem beide Fluctuating schoepfen.
	void processNoiseAndFluct(float dt) {
		Input& mixCv = inputs[MIX_CV_INPUT];
		const int nNoise = sectionChannels(SEC_NOISE, mixCv.getChannels(), 1);
		const int nFluct = sectionChannels(SEC_FLUCT,
			std::max(inputs[F1_CV_INPUT].getChannels(), inputs[F2_CV_INPUT].getChannels()),
			std::max(inputs[F1_CLOCK_INPUT].getChannels(), inputs[F2_CLOCK_INPUT].getChannels()));
		const int n = std::max(nNoise, nFluct);

		const float mixKnob = params[MIX_PARAM].getValue();
		const float mixAtt = params[MIX_ATT_PARAM].getValue();
		const bool mixUsed = outputs[MIX_OUTPUT].isConnected();

		float knob[2], att[2], prob[2], shape[2], gate[2];
		bool clocked[2];
		for (int f = 0; f < 2; f++) {
			const int o = f * (F2_RATE_PARAM - F1_RATE_PARAM);
			knob[f] = params[F1_RATE_PARAM + o].getValue();
			att[f] = params[F1_ATT_PARAM + o].getValue();
			prob[f] = params[F1_PROB_PARAM + o].getValue();
			shape[f] = params[F1_SHAPE_PARAM + f].getValue();
			gate[f] = params[F1_GATE_PARAM + f].getValue();
			clocked[f] = inputs[F1_CLOCK_INPUT + f].isConnected();
		}
		for (int c = 0; c < n; c++) {
			noise[c].process(noiseCoeffs, rng[c]);
			if (c < nNoise) {
				outputs[WHITE_OUTPUT].setVoltage(azzardo::NoiseChannel::toVolts(noise[c].white), c);
				outputs[PINK_OUTPUT].setVoltage(azzardo::NoiseChannel::toVolts(noise[c].pink), c);
				outputs[DARK_OUTPUT].setVoltage(azzardo::NoiseChannel::toVolts(noise[c].dark), c);
				if (mixUsed) {
					// 10 V am CV-Eingang = ganzer Weg des Schiebers
					azzardo::NoiseMix mix;
					mix.set(noiseCoeffs, mixKnob + mixAtt * mixCv.getPolyVoltage(c) / 10.f);
					outputs[MIX_OUTPUT].setVoltage(azzardo::NoiseChannel::toVolts(
						mix.process(noise[c].white, noise[c].pink, noise[c].dark)), c);
				}
			}
			if (c < nFluct) {
				triangle[c].process(noise[c].dark, dt);
				for (int f = 0; f < 2; f++) {
					float v = knob[f] + att[f] * inputs[F1_CV_INPUT + f].getPolyVoltage(c);
					bool edge = clocked[f] && clockTrigger[f][c].process(
						inputs[F1_CLOCK_INPUT + f].getPolyVoltage(c), PULSE_LOW, PULSE_HIGH);
					fluct[f][c].process(triangle[c].pos, v, prob[f], dt, rng[c], shape[f], gate[f],
						clocked[f], edge);
					if (fluct[f][c].pulse)
						fluctPulse[f][c].trigger(1e-3f);
					bool high = fluctPulse[f][c].process(dt);
					const int o = f * (F2_OUTPUT - F1_OUTPUT);
					outputs[F1_PULSE_OUTPUT + o].setVoltage(high ? 10.f : 0.f, c);
					outputs[F1_GATE_OUTPUT + f].setVoltage(fluct[f][c].gate ? 10.f : 0.f, c);
					outputs[F1_STEP_OUTPUT + f].setVoltage(fluct[f][c].step(), c);
					outputs[F1_OUTPUT + o].setVoltage(fluct[f][c].out(), c);
				}
			}
		}
		for (int o = WHITE_OUTPUT; o <= DARK_OUTPUT; o++)
			outputs[o].setChannels(nNoise);
		outputs[MIX_OUTPUT].setChannels(nNoise);
		for (int o = F1_PULSE_OUTPUT; o <= F2_OUTPUT; o++)
			outputs[o].setChannels(nFluct);
		for (int f = 0; f < 2; f++) {
			outputs[F1_GATE_OUTPUT + f].setChannels(nFluct);
			outputs[F1_STEP_OUTPUT + f].setChannels(nFluct);
		}
	}

	void processHold(float dt) {
		Input& in = inputs[SH_IN_INPUT];
		Input& pulse = inputs[SH_PULSE_INPUT];
		const int n = std::max(std::max(in.getChannels(), pulse.getChannels()), 1);
		const float window = shortWindow ? azzardo::SampleHold::windowShort()
		                                 : azzardo::SampleHold::windowOriginal();
		for (int c = 0; c < n; c++) {
			hTrigger[c].process(pulse.getPolyVoltage(c), PULSE_LOW, PULSE_HIGH);
			hold[c].process(in.getPolyVoltage(c), hTrigger[c].isHigh(), dt, window);
			outputs[SH_ALL_OUTPUT].setVoltage(hold[c].outAll(), c);
			outputs[SH_A_OUTPUT].setVoltage(hold[c].a, c);
			outputs[SH_B_OUTPUT].setVoltage(hold[c].b, c);
			outputs[SH_PULSE_A_OUTPUT].setVoltage(hold[c].pulseA() ? 10.f : 0.f, c);
			outputs[SH_PULSE_B_OUTPUT].setVoltage(hold[c].pulseB() ? 10.f : 0.f, c);
		}
		for (int o = SH_ALL_OUTPUT; o <= SH_PULSE_B_OUTPUT; o++)
			outputs[o].setChannels(n);
	}

	void processIntegrator(float dt) {
		Input& in = inputs[INT_IN_INPUT];
		Input& cv = inputs[INT_CV_INPUT];
		const int n = std::max(std::max(in.getChannels(), cv.getChannels()), 1);
		const float knob = params[INT_TIME_PARAM].getValue();
		const float att = params[INT_ATT_PARAM].getValue();
		for (int c = 0; c < n; c++) {
			// Ungueltige Werte (NaN) blieben sonst fuer immer im Integrator
			float x = in.getPolyVoltage(c);
			float t = knob + att * cv.getPolyVoltage(c);
			if (std::isfinite(x) && std::isfinite(t))
				integrator[c].process(x, t, dt);
			outputs[INT_OUTPUT].setVoltage(float(integrator[c].out), c);
		}
		outputs[INT_OUTPUT].setChannels(n);
	}

	void onReset(const ResetEvent& e) override {
		Module::onReset(e);
		for (int s = 0; s < NUM_SECTIONS; s++)
			channelsOverride[s] = 0;
		shortWindow = false;
		bellWidth = 100;
		initState();
	}

	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_t* chJ = json_array();
		for (int s = 0; s < NUM_SECTIONS; s++)
			json_array_append_new(chJ, json_integer(channelsOverride[s]));
		json_object_set_new(rootJ, "channels", chJ);
		json_object_set_new(rootJ, "shortWindow", json_boolean(shortWindow));
		json_object_set_new(rootJ, "bellWidth", json_integer(bellWidth));

		// Zustand je Kanal: so geht es nach dem Laden mit denselben Werten weiter
		json_t* qJ = json_array();
		json_t* sJ = json_array();
		json_t* hJ = json_array();
		json_t* iJ = json_array();
		for (int c = 0; c < NUM_CH; c++) {
			json_array_append_new(qJ, json_integer(quantized[c].reg.bits));
			json_array_append_new(sJ, json_integer(stored[c].reg.bits));
			json_t* pairJ = json_array();
			json_array_append_new(pairJ, json_real(hold[c].a));
			json_array_append_new(pairJ, json_real(hold[c].b));
			json_array_append_new(pairJ, json_boolean(hold[c].selectB));
			json_array_append_new(hJ, pairJ);
			json_array_append_new(iJ, json_real(integrator[c].out));
		}
		json_object_set_new(rootJ, "quantized", qJ);
		json_object_set_new(rootJ, "stored", sJ);
		json_object_set_new(rootJ, "hold", hJ);
		json_object_set_new(rootJ, "integrator", iJ);
		return rootJ;
	}

	void dataFromJson(json_t* rootJ) override {
		// json_array_get() liefert bei fehlendem Feld NULL, das wird abgefangen
		json_t* chJ = json_object_get(rootJ, "channels");
		for (int s = 0; s < NUM_SECTIONS; s++) {
			json_t* j = json_array_get(chJ, s);
			if (j)
				channelsOverride[s] = rack::clamp((int) json_integer_value(j), 0, NUM_CH);
		}
		json_t* wJ = json_object_get(rootJ, "shortWindow");
		if (wJ)
			shortWindow = json_is_true(wJ);
		// Fehlt in Patches bis 2.5.1: dann bleibt es bei 100 %
		json_t* bJ = json_object_get(rootJ, "bellWidth");
		if (bJ)
			bellWidth = rack::clamp((int) json_integer_value(bJ), 50, 100);

		json_t* qJ = json_object_get(rootJ, "quantized");
		json_t* sJ = json_object_get(rootJ, "stored");
		json_t* hJ = json_object_get(rootJ, "hold");
		json_t* iJ = json_object_get(rootJ, "integrator");
		for (int c = 0; c < NUM_CH; c++) {
			json_t* j = json_array_get(qJ, c);
			if (j)
				quantized[c].reg.set((uint32_t) json_integer_value(j));
			j = json_array_get(sJ, c);
			if (j) {
				stored[c].reg.set((uint32_t) json_integer_value(j));
				stored[c].update();
			}
			j = json_array_get(hJ, c);
			if (j) {
				hold[c].a = json_number_value(json_array_get(j, 0));
				hold[c].b = json_number_value(json_array_get(j, 1));
				hold[c].selectB = json_is_true(json_array_get(j, 2));
			}
			j = json_array_get(iJ, c);
			if (j)
				integrator[c].out = json_number_value(j);
		}
	}
};


// Waagerechter Schieber fuer MIX. Ziehen, Feineinstellung, Mausrad und Undo
// kommen von Racks SliderKnob, hier nur Groesse und Zeichnung.
struct MixSlider : SliderKnob {
	MixSlider() {
		namespace L = AzzardoLayout;
		box.size = mm2px(Vec(L::MIX_TRAVEL + L::MIX_HANDLE_W, L::MIX_HANDLE_H));
		horizontal = true;
		forceLinear = true;
		// Bei Racks normaler Regler-Empfindlichkeit (0,001 pro Pixel) folgt der
		// Griff genau der Maus
		speed = 1000.f / mm2px(L::MIX_TRAVEL);
	}

	void draw(const DrawArgs& args) override {
		float x = 0.5f;   // im Modulbrowser gibt es keinen Parameter
		ParamQuantity* pq = getParamQuantity();
		if (pq)
			x = rack::clamp(pq->getScaledValue(), 0.f, 1.f);
		const float w = mm2px(AzzardoLayout::MIX_HANDLE_W);
		const float h = box.size.y;
		const float cy = 0.5f * h;
		const float hx = x * (box.size.x - w);

		// Nut
		const float groove = mm2px(1.4f);
		nvgBeginPath(args.vg);
		nvgRoundedRect(args.vg, 0.5f, cy - 0.5f * groove, box.size.x - 1.f, groove, 0.5f * groove);
		nvgFillColor(args.vg, nvgRGB(12, 12, 14));
		nvgFill(args.vg);
		nvgStrokeColor(args.vg, nvgRGB(119, 119, 127));
		nvgStrokeWidth(args.vg, 1.f);
		nvgStroke(args.vg);

		// Griff mit Markierung
		nvgBeginPath(args.vg);
		nvgRoundedRect(args.vg, hx + 0.5f, 0.5f, w - 1.f, h - 1.f, 1.5f);
		nvgFillColor(args.vg, nvgRGB(228, 228, 224));
		nvgFill(args.vg);
		nvgStrokeColor(args.vg, nvgRGB(17, 17, 17));
		nvgStroke(args.vg);
		nvgBeginPath(args.vg);
		nvgRect(args.vg, hx + 0.5f * w - 0.6f, 0.2f * h, 1.2f, 0.6f * h);
		nvgFillColor(args.vg, nvgRGB(34, 34, 34));
		nvgFill(args.vg);

		SliderKnob::draw(args);
	}
};

struct AzzardoWidget : ModuleWidget {
	void knob(float x, float y, int id) {
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(x, y)), module, id));
	}
	void trim(float x, float y, int id) {
		addParam(createParamCentered<Trimpot>(mm2px(Vec(x, y)), module, id));
	}
	void in(float x, float y, int id) {
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(x, y)), module, id));
	}
	void out(float x, float y, int id, int light = -1, float ledDx = AzzardoLayout::LED_DX) {
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(x, y)), module, id));
		if (light >= 0)
			addChild(createLightCentered<SmallLight<RedLight>>(
				mm2px(Vec(x + ledDx, y + AzzardoLayout::LED_DY)), module, light));
	}

	AzzardoWidget(Azzardo* module) {
		setModule(module);
		setPanel(createPanel(asset::plugin(pluginInstance, "res/Azzardo.svg")));
		// Alle Positionen (mm) kommen aus AzzardoLayout.hpp, das make_panel_azzardo.py
		// zusammen mit dem Panel schreibt - Aenderungen nur dort vornehmen.
		namespace L = AzzardoLayout;
		typedef Azzardo M;

		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		// Quantized
		knob(L::TOP_KNOB_X[0], L::TOP_KNOB_Y, M::Q_N_PARAM);
		trim(L::TOP_ATT_X[0], L::TOP_KNOB_Y, M::Q_ATT_PARAM);
		in(L::TOP_PULSE_X[0], L::TOP_JACK_Y, M::Q_PULSE_INPUT);
		in(L::TOP_CV_X[0], L::TOP_JACK_Y, M::Q_CV_INPUT);
		out(L::Q_OUT_X[0], L::TOP_JACK_Y, M::Q_POW2_OUTPUT, M::Q_POW2_LIGHT);
		out(L::Q_OUT_X[1], L::TOP_JACK_Y, M::Q_PLUS1_OUTPUT, M::Q_PLUS1_LIGHT);

		// Stored
		knob(L::TOP_KNOB_X[1], L::TOP_KNOB_Y, M::S_DIST_PARAM);
		trim(L::TOP_ATT_X[1], L::TOP_KNOB_Y, M::S_ATT_PARAM);
		in(L::TOP_PULSE_X[1], L::TOP_JACK_Y, M::S_PULSE_INPUT);
		in(L::TOP_CV_X[1], L::TOP_JACK_Y, M::S_CV_INPUT);
		out(L::S_OUT_X[0], L::TOP_JACK_Y, M::S_EVEN_OUTPUT, M::S_EVEN_LIGHT);
		out(L::S_OUT_X[1], L::TOP_JACK_Y, M::S_BELL_OUTPUT, M::S_BELL_LIGHT);

		// Fluctuating 1 und 2
		for (int f = 0; f < 2; f++) {
			const int p = f * (M::F2_RATE_PARAM - M::F1_RATE_PARAM);
			const int o = f * (M::F2_OUTPUT - M::F1_OUTPUT);
			trim(L::FL_ATT_X[f], L::FL_KNOB_Y, M::F1_ATT_PARAM + p);
			knob(L::FL_RATE_X[f], L::FL_KNOB_Y, M::F1_RATE_PARAM + p);
			trim(L::FL_PROB_X[f], L::FL_KNOB_Y, M::F1_PROB_PARAM + p);
			trim(L::FL_SHAPE_X[f], L::FL_KNOB_Y, M::F1_SHAPE_PARAM + f);
			trim(L::FL_GLEN_X[f], L::FL_KNOB_Y, M::F1_GATE_PARAM + f);
			in(L::FL_CV_X[f], L::FL_JACK_Y, M::F1_CV_INPUT + f);
			in(L::FL_CLOCK_X[f], L::FL_JACK_Y, M::F1_CLOCK_INPUT + f);
			out(L::FL_GATE_X[f], L::FL_JACK_Y, M::F1_GATE_OUTPUT + f);
			out(L::FL_PULSE_X[f], L::FL_JACK_Y, M::F1_PULSE_OUTPUT + o);
			out(L::FL_STEP_X[f], L::FL_JACK_Y, M::F1_STEP_OUTPUT + f);
			out(L::FL_OUT_X[f], L::FL_JACK_Y, M::F1_OUTPUT + o, M::F1_LIGHT + f, L::FL_LED_DX);
		}

		// Sample & Hold
		in(L::SH_IN_X[0], L::SH_Y1, M::SH_IN_INPUT);
		in(L::SH_IN_X[1], L::SH_Y1, M::SH_PULSE_INPUT);
		out(L::SH_ALL_X, L::SH_Y1, M::SH_ALL_OUTPUT);
		for (int i = 0; i < 4; i++)
			out(L::SH_OUT_X[i], L::SH_Y2, M::SH_A_OUTPUT + i);

		// Integrator
		trim(L::INT_ATT_X, L::INT_KNOB_Y, M::INT_ATT_PARAM);
		knob(L::INT_TIME_X, L::INT_KNOB_Y, M::INT_TIME_PARAM);
		in(L::INT_IN_X, L::INT_JACK_Y, M::INT_IN_INPUT);
		in(L::INT_CV_X, L::INT_JACK_Y, M::INT_CV_INPUT);
		out(L::INT_OUT_X, L::INT_JACK_Y, M::INT_OUTPUT);

		// Noise
		for (int i = 0; i < 3; i++)
			out(L::NOISE_X[i], L::NOISE_Y, M::WHITE_OUTPUT + i);
		trim(L::NOISE_ATT_X, L::NOISE_ATT_Y, M::MIX_ATT_PARAM);
		in(L::NOISE_CV_X, L::NOISE_CV_Y, M::MIX_CV_INPUT);
		addParam(createParamCentered<MixSlider>(mm2px(Vec(L::MIX_SLIDER_X, L::MIX_SLIDER_Y)), module, M::MIX_PARAM));
		out(L::MIX_X, L::MIX_Y, M::MIX_OUTPUT);
	}

	void appendContextMenu(Menu* menu) override {
		Azzardo* m = dynamic_cast<Azzardo*>(module);
		if (!m)
			return;
		menu->addChild(new MenuSeparator);
		menu->addChild(createSubmenuItem("BELL width", m->bellWidth == 100 ? "Original" : string::f("%d%%", m->bellWidth), [m](Menu* sub) {
			static const int WIDTHS[3] = {100, 75, 50};
			static const char* const LABELS[3] = {"Original (wide)", "75%", "50% (narrow)"};
			for (int i = 0; i < 3; i++) {
				int w = WIDTHS[i];
				sub->addChild(createCheckMenuItem(LABELS[i], "",
					[m, w]() { return m->bellWidth == w; },
					[m, w]() { m->bellWidth = w; }));
			}
		}));
		menu->addChild(createSubmenuItem("Sample & hold window", m->shortWindow ? "0.1 ms" : "7 ms", [m](Menu* sub) {
			sub->addChild(createCheckMenuItem("7 ms (follows the input briefly, then holds)", "",
				[m]() { return !m->shortWindow; },
				[m]() { m->shortWindow = false; }));
			sub->addChild(createCheckMenuItem("0.1 ms (audio or very fast pulses)", "",
				[m]() { return m->shortWindow; },
				[m]() { m->shortWindow = true; }));
		}));

		menu->addChild(new MenuSeparator);
		static const char* const NAMES[Azzardo::NUM_SECTIONS] = {
			"Channels quantized", "Channels stored", "Channels fluctuating", "Channels noise"};
		for (int s = 0; s < Azzardo::NUM_SECTIONS; s++) {
			int cur = m->channelsOverride[s];
			menu->addChild(createSubmenuItem(NAMES[s], cur == 0 ? "Auto" : string::f("%d", cur), [m, s](Menu* sub) {
				sub->addChild(createCheckMenuItem("Auto", "",
					[m, s]() { return m->channelsOverride[s] == 0; },
					[m, s]() { m->channelsOverride[s] = 0; }));
				for (int n = 1; n <= NUM_CH; n++) {
					sub->addChild(createCheckMenuItem(string::f("%d", n), "",
						[m, s, n]() { return m->channelsOverride[s] == n; },
						[m, s, n]() { m->channelsOverride[s] = n; }));
				}
			}));
		}
	}
};

} // namespace

Model* modelAzzardo = createModel<Azzardo, AzzardoWidget>("Azzardo");
