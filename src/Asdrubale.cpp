#include "plugin.hpp"
#include "PanelLabel.hpp"
#include "FreqShiftCore.hpp"
#include <history.hpp>

// ---------------------------------------------------------------------
// "Asdrubale": polyphoner Frequenzschieber + Balanced Modulator.
// Engine in FreqShiftCore.hpp (rack-frei, Tests in tests/).
//
// Polyphon im Minerva-Muster: jeder der 16 Kanaele hat eigene Werte fuer
// alle Regler und den INT/EXT-Schalter (96 echte Rack-Params). Die GUI zeigt
// nur den gewaehlten Kanal (pendingCh/displayedCh, kein Param, JSON).
//
// Panel 20 HP nach Plugin-Konvention (Schritt 3, 2026-12-04).
//
// SIMD (2026-12-05): Die Engine rechnet vier Kanaele gleichzeitig
// (AsdrubaleVoiceT<float_4>), das Modul hat daher 4 Voice-Gruppen statt
// 16 einzelner Voices. Klanglich identisch zur skalaren Fassung (Test
// tests/test_asdrubale_simd.cpp).
//
// Alles im anonymen Namespace (interne Bindung), nur das Model ist
// exportiert - wie in Minerva.cpp.
// ---------------------------------------------------------------------

namespace {

static constexpr int NUM_CH = 16;
static constexpr int NUM_GROUPS = NUM_CH / 4;   // je 4 Kanaele in einem float_4
using simd::float_4;
enum ParamType { PT_FS_CTRL_ATT, PT_FS_FREQ, PT_FS_FM, PT_FS_REF_SRC, PT_BM_CTRL_ATT, PT_BM_AMOUNT, NUM_PT };

// Index eines Params: je Reglerart ein zusammenhaengender 16er-Block.
static inline int paramIndex(int type, int ch) {
	return type * NUM_CH + ch;
}

// FM-Tiefe: kubische Reglerkurve (Kinovice-Test 2026-12-04: linear passierte
// fast alles auf den ersten 10-20 %). Wirksame Staerke = 200 Hz/V * Wert^3,
// also 50 % = 25 Hz/V, 100 % = 200 Hz/V. Tooltip und Texteingabe in Hz/V.
// Template: gilt fuer float (Tooltip) und float_4 (Engine).
template <typename T>
static inline T fmCurve(T knob) {
	return knob * knob * knob;
}

// Basis aller Regler-Anzeigen (Muster AmQuantity aus AnnaMaria.cpp). Rack wertet
// getippte Werte mit tinyexpr aus, dort ist das Komma ein Listen-Trenner ("7,5"
// ergibt 5). Deshalb wird das Komma vor der Auswertung durch einen Punkt ersetzt.
// Tausendertrennzeichen gibt es in Rack nicht, ein Komma ist hier immer ein
// Dezimalzeichen.
struct AsQuantity : ParamQuantity {
	void setDisplayValueString(std::string s) override {
		std::replace(s.begin(), s.end(), ',', '.');
		ParamQuantity::setDisplayValueString(s);
	}
};

// REFERENCE-Regler (Anzeige in Hz). Racks Formelparser kennt Notennamen:
// "c4" = Frequenz in Hz, "c4v" = Spannung (C4 = 0 V). Im Hz-Feld ergaebe
// "c4v" also 0 Hz (Anschlag 1 Hz, Kinovice-Bugreport 2026-12-05). Endet die
// Eingabe auf "v", wird sie deshalb mit Racks eigener Funktion vtof() in Hz
// umgerechnet ("c4v" -> vtof(c4v) = 261,6 Hz).
struct RefFreqQuantity : AsQuantity {
	void setDisplayValueString(std::string s) override {
		std::replace(s.begin(), s.end(), ',', '.');
		size_t end = s.find_last_not_of(" \t");
		if (end != std::string::npos && (s[end] == 'v' || s[end] == 'V'))
			s = "vtof(" + s + ")";
		ParamQuantity::setDisplayValueString(s);
	}
};

// MOD gesteckt (Kinovice, 2026-12-06): jeder Kanal verschiebt die Referenz
// nach seiner eigenen Spannung, Kurve wie der FM-Regler (kubisch, Vorzeichen
// bleibt): +-5 V = +-1 kHz, also 1 kHz * (V / 5 V)^3. Gleichspannungsgekoppelt,
// kein Hochpass. Der FM-Regler wirkt dann pro Kanal als kubischer
// Abschwaecher: Faktor = Regler^3 (Kinovice, 2026-12-06).
static const float MOD_FULL_V = 5.f;
static const float MOD_FULL_HZ = 1000.f;
static inline float_4 modShiftHz(float_4 v) {
	float_4 x = v / MOD_FULL_V;
	return MOD_FULL_HZ * x * x * x;
}

// FM-Regler: kubischer Abschwaecher fuer MOD, Anzeige und Eingabe immer in
// Prozent (Regler^3 * 100). Definition von modPatched() nach struct Asdrubale.
struct FmDepthQuantity : AsQuantity {
	bool modPatched();
	float getDisplayValue() override {
		return 100.f * fmCurve(getValue());
	}
	void setDisplayValue(float displayValue) override {
		float x = rack::clamp(displayValue / 100.f, 0.f, 1.f);
		setValue(std::cbrt(x));
	}
	std::string getUnit() override {
		return " % of MOD";
	}
	std::string getDescription() override {
		if (modPatched())
			return "Attenuates MOD of this channel (cubic).\nAt 100 %: 1 kHz * (V / 5 V)^3, e.g. 1 V = 8 Hz, 2.5 V = 125 Hz, 5 V = 1 kHz.\nDC coupled.";
		return "No effect without a cable at MOD.";
	}
};

// Schalter REF SOURCE: Ist das Gate gesteckt, zeigt der Tooltip den
// Gate-Zustand dieses Kanals als Wert und darunter alle aktiven Kanaele
// ("Ch 1 Ext  Ch 2 Int ..."). Definition nach struct Asdrubale.
struct RefSrcQuantity : SwitchQuantity {
	std::string getDisplayValueString() override;
	std::string getDescription() override;
};

struct Asdrubale : Module {
	// Enum-Disziplin: nur am Ende erweitern.
	enum ParamId {
		FS_CTRL_ATT_PARAM,
		FS_FREQ_PARAM = FS_CTRL_ATT_PARAM + NUM_CH,
		FS_FM_PARAM = FS_FREQ_PARAM + NUM_CH,
		FS_REF_SRC_PARAM = FS_FM_PARAM + NUM_CH,
		BM_CTRL_ATT_PARAM = FS_REF_SRC_PARAM + NUM_CH,
		BM_AMOUNT_PARAM = BM_CTRL_ATT_PARAM + NUM_CH,
		NUM_PARAMS = BM_AMOUNT_PARAM + NUM_CH
	};
	enum InputId {
		FS_CTRL_INPUT,
		FS_REF_INPUT,
		FS_SIG_INPUT,
		FS_MOD_INPUT,
		BM_CTRL_INPUT,
		BM_SIG_INPUT,
		BM_REF_INPUT,
		FS_REF_GATE_INPUT,   // 2026-12-05: Poly-Gate fuer REF SOURCE (high = EXT)
		NUM_INPUTS
	};
	// Jeder Ausgang einfach: im Original doppelt (Mult), in Rack lassen sich
	// aber mehrere Kabel an einen Ausgang stecken.
	enum OutputId {
		DIFF_OUTPUT,
		SUM_OUTPUT,
		REF_OUTPUT,
		RING_OUTPUT,
		VAR_OUTPUT,
		NUM_OUTPUTS
	};
	enum LightId {
		NUM_LIGHTS
	};

	// Reiner GUI-Zustand (kein Param, kein History-Eintrag, siehe Lucia/Minerva).
	int pendingCh = 0;
	int displayedCh = 0;
	// Kanalzahl je Sektion: 0 = Auto (Maximum der angeschlossenen Eingaenge,
	// mindestens 1), 1..16 = fest. [0] = Frequenzschieber, [1] = Balanced Modulator.
	int channelsOverride[2] = {0, 0};
	// Modulweite Einstellungen, nur im JSON (keine Params).
	int phaseMode = asdrubale::PHASE_ANALOG;   // Analog (Standard) / Ideal
	bool bmNormalled = true;                   // BM REF leer -> interner Oszillator
	bool throughZero = false;                  // FM durch Null

	// Voice-Gruppe g rechnet die Kanaele 4g .. 4g+3
	asdrubale::AsdrubaleVoiceT<float_4> voices[NUM_GROUPS];
	float curRate = 0.f;

	// REF-SOURCE-Gate: Schmitt-Trigger pro Kanal (0,1 V / 1 V), Zustand als
	// Bitmaske je Vierergruppe. Fuer die Anzeige des Schalters schreibt die
	// Engine Zustand und "gesteckt" mit; die GUI liest nur (Tearing bei bool
	// harmlos, Muster wie displayedCh).
	static constexpr float GATE_LOW = 0.1f;
	static constexpr float GATE_HIGH = 1.f;
	float_4 refGateState[NUM_GROUPS];
	bool refGateHigh[NUM_CH] = {};
	bool refGatePatched = false;
	int fsChannels = 1;   // aktive Kanaele Frequenzschieber (fuer den Tooltip)
	bool fsModPatched = false;   // MOD gesteckt? Nur fuer die Tooltip-Beschreibung (GUI liest nur)

	Asdrubale() {
		static_assert(NUM_PARAMS == NUM_PT * NUM_CH, "paramIndex() passt nicht zum Enum");
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		for (int c = 0; c < NUM_CH; c++) {
			configParam<AsQuantity>(paramIndex(PT_FS_CTRL_ATT, c), -1.f, 1.f, 0.f,
			            string::f("Shifter control amount (channel %d)", c + 1), "%", 0.f, 100.f);
			// Anzeige in Hz: 1 Hz * 1000^Wert (exponentiell, 1 Hz .. 1 kHz)
			configParam<RefFreqQuantity>(paramIndex(PT_FS_FREQ, c), 0.f, 1.f, 0.5f,
			            string::f("Reference frequency (channel %d)", c + 1), " Hz", 1000.f, 1.f);
			configParam<FmDepthQuantity>(paramIndex(PT_FS_FM, c), 0.f, 1.f, 0.f,
			                             string::f("FM attenuator (channel %d)", c + 1));
			configSwitch<RefSrcQuantity>(paramIndex(PT_FS_REF_SRC, c), 0.f, 1.f, 0.f,
			             string::f("Reference source (channel %d)", c + 1), {"Internal", "External"});
			configParam<AsQuantity>(paramIndex(PT_BM_CTRL_ATT, c), -1.f, 1.f, 0.f,
			            string::f("Modulation control amount (channel %d)", c + 1), "%", 0.f, 100.f);
			configParam<AsQuantity>(paramIndex(PT_BM_AMOUNT, c), 0.f, 1.f, 0.f,
			            string::f("Modulation zero .. ring (channel %d)", c + 1), "%", 0.f, 100.f);
		}
		configInput(FS_CTRL_INPUT, "Shifter control (1 V = 100 Hz)");
		configInput(FS_REF_INPUT, "Shifter external reference");
		configInput(FS_SIG_INPUT, "Shifter signal");
		configInput(FS_MOD_INPUT, "Shifter FM (DC coupled, per channel)");
		configInput(BM_CTRL_INPUT, "Modulation control (0..10 V = zero .. ring)");
		configInput(BM_SIG_INPUT, "Modulator signal");
		configInput(BM_REF_INPUT, "Modulator reference (normalled to internal oscillator)");
		configInput(FS_REF_GATE_INPUT, "Shifter reference source gate (high = external, overrides switch)");
		for (int g = 0; g < NUM_GROUPS; g++)
			refGateState[g] = float_4::zero();
		configOutput(DIFF_OUTPUT, "Difference (shifted down)");
		configOutput(SUM_OUTPUT, "Sum (shifted up)");
		configOutput(REF_OUTPUT, "Internal reference (sine)");
		configOutput(RING_OUTPUT, "Ring");
		configOutput(VAR_OUTPUT, "Variable (signal .. ring)");
		configBypass(FS_SIG_INPUT, SUM_OUTPUT);
		configBypass(BM_SIG_INPUT, VAR_OUTPUT);
	}

	// Vier Kanaele ab c lesen. Unbelegter Eingang = 0 V, Mono-Eingang wirkt
	// auf alle Kanaele (wie vorher getPolyVoltage() pro Kanal).
	static inline float_4 readIn4(Input& in, int c) {
		if (!in.isConnected())
			return float_4(0.f);
		return in.getPolyVoltageSimd<float_4>(c);
	}

	// Ein Param-Typ fuer die Kanaele c .. c+3
	inline float_4 param4(int type, int c) {
		return float_4(params[paramIndex(type, c)].getValue(),
		               params[paramIndex(type, c + 1)].getValue(),
		               params[paramIndex(type, c + 2)].getValue(),
		               params[paramIndex(type, c + 3)].getValue());
	}

	static inline int maxChannels(Input& a, Input& b, Input& c, Input& d) {
		return std::max(std::max(a.getChannels(), b.getChannels()),
		                std::max(std::max(c.getChannels(), d.getChannels()), 1));
	}

	void process(const ProcessArgs& args) override {
		if (args.sampleRate != curRate) {
			curRate = args.sampleRate;
			for (int g = 0; g < NUM_GROUPS; g++)
				voices[g].setSampleRate(curRate);
		}

		Input& fsCtrl = inputs[FS_CTRL_INPUT];
		Input& fsRef = inputs[FS_REF_INPUT];
		Input& fsSig = inputs[FS_SIG_INPUT];
		Input& fsMod = inputs[FS_MOD_INPUT];
		Input& bmCtrl = inputs[BM_CTRL_INPUT];
		Input& bmSig = inputs[BM_SIG_INPUT];
		Input& bmRef = inputs[BM_REF_INPUT];

		int nFs = channelsOverride[0];
		if (nFs <= 0)
			nFs = std::max(maxChannels(fsCtrl, fsRef, fsSig, fsMod),
			               inputs[FS_REF_GATE_INPUT].getChannels());
		nFs = rack::clamp(nFs, 1, NUM_CH);
		fsChannels = nFs;
		int nBm = channelsOverride[1];
		if (nBm <= 0)
			nBm = std::max(maxChannels(bmCtrl, bmSig, bmRef, bmRef), 1);
		nBm = rack::clamp(nBm, 1, NUM_CH);
		// Der Oszillator gehoert zum Frequenzschieber, wird aber auch fuer die
		// Normalisierung des Balanced Modulators gebraucht: daher laufen
		// so viele Kanaele wie die groessere der beiden Sektionen hat.
		int n = std::max(nFs, nBm);

		for (int o = DIFF_OUTPUT; o <= REF_OUTPUT; o++)
			outputs[o].setChannels(nFs);
		for (int o = RING_OUTPUT; o <= VAR_OUTPUT; o++)
			outputs[o].setChannels(nBm);

		const bool bmRefPatched = bmRef.isConnected();
		Input& refGate = inputs[FS_REF_GATE_INPUT];
		const bool gatePatched = refGate.isConnected();
		refGatePatched = gatePatched;
		fsModPatched = fsMod.isConnected();
		const asdrubale::PhaseMode mode = (asdrubale::PhaseMode) phaseMode;

		// Gruppen zu je 4 Kanaelen. Ueberzaehlige Kanaele der letzten Gruppe
		// (z.B. Kanal 2-4 bei n = 1) rechnen mit, ihre Werte liegen aber
		// jenseits von setChannels() und sind am Ausgang nicht sichtbar.
		const int groups = (n + 3) / 4;
		for (int g = 0; g < groups; g++) {
			const int c = 4 * g;
			asdrubale::AsdrubaleVoiceT<float_4>& v = voices[g];
			v.core.setPhaseMode(mode);
			v.core.throughZero = throughZero;
			v.bm.normalled = bmNormalled;

			asdrubale::FsInputT<float_4> fi;
			fi.sig = readIn4(fsSig, c);
			fi.refExt = readIn4(fsRef, c);
			// REF SOURCE als Bitmaske pro Kanal: Gate gesteckt -> nur das Gate
			// (Schmitt-Trigger, Mono-Gate wirkt auf alle Kanaele), sonst Schalter.
			if (gatePatched) {
				float_4 gv = refGate.getPolyVoltageSimd<float_4>(c);
				float_4 st = refGateState[g];
				st = asdrubale::vselect(gv >= float_4(GATE_HIGH), float_4::mask(), st);
				st = asdrubale::vselect(gv <= float_4(GATE_LOW), float_4::zero(), st);
				refGateState[g] = st;
				fi.useExtRef = st;
				int bits = simd::movemask(st);
				for (int l = 0; l < 4; l++)
					refGateHigh[c + l] = (bits >> l) & 1;
			}
			else {
				fi.useExtRef = param4(PT_FS_REF_SRC, c) > float_4(0.5f);
			}
			fi.freqKnob = param4(PT_FS_FREQ, c);
			fi.ctrlV = readIn4(fsCtrl, c);
			fi.ctrlAtt = param4(PT_FS_CTRL_ATT, c);
			// MOD: Verschiebung pro Kanal direkt aus der Spannung (kubisch,
			// gleichspannungsgekoppelt), FM-Regler als kubischer Abschwaecher.
			// Ohne Kabel liefert readIn4() 0 V -> keine Verschiebung.
			fi.fmDirectHz = modShiftHz(readIn4(fsMod, c)) * fmCurve(param4(PT_FS_FM, c));

			asdrubale::BmInputT<float_4> bi;
			bi.sig = readIn4(bmSig, c);
			bi.refExt = readIn4(bmRef, c);
			bi.refPatched = bmRefPatched;
			bi.amount = param4(PT_BM_AMOUNT, c);
			bi.ctrlV = readIn4(bmCtrl, c);
			bi.ctrlAtt = param4(PT_BM_CTRL_ATT, c);

			asdrubale::FsOutputT<float_4> fo;
			asdrubale::BmOutputT<float_4> bo;
			v.process(fi, fo, bi, bo);

			if (c < nFs) {
				outputs[DIFF_OUTPUT].setVoltageSimd(fo.diff, c);
				outputs[SUM_OUTPUT].setVoltageSimd(fo.sum, c);
				outputs[REF_OUTPUT].setVoltageSimd(fo.refOut, c);
			}
			if (c < nBm) {
				outputs[RING_OUTPUT].setVoltageSimd(bo.ring, c);
				outputs[VAR_OUTPUT].setVoltageSimd(bo.var, c);
			}
		}
	}

	void onReset() override {
		pendingCh = 0;
		displayedCh = 0;
		channelsOverride[0] = 0;
		channelsOverride[1] = 0;
		phaseMode = asdrubale::PHASE_ANALOG;
		bmNormalled = true;
		throughZero = false;
		for (int g = 0; g < NUM_GROUPS; g++)
			refGateState[g] = float_4::zero();
		curRate = 0.f;   // erzwingt Neuinitialisierung aller Kanaele im naechsten process()
	}

	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "pendingCh", json_integer(pendingCh));
		json_object_set_new(rootJ, "displayedCh", json_integer(displayedCh));
		json_object_set_new(rootJ, "channelsFs", json_integer(channelsOverride[0]));
		json_object_set_new(rootJ, "channelsBm", json_integer(channelsOverride[1]));
		json_object_set_new(rootJ, "phaseMode", json_integer(phaseMode));
		json_object_set_new(rootJ, "bmNormalled", json_boolean(bmNormalled));
		json_object_set_new(rootJ, "throughZero", json_boolean(throughZero));
		return rootJ;
	}

	void dataFromJson(json_t* rootJ) override {
		json_t* j = json_object_get(rootJ, "pendingCh");
		if (j)
			pendingCh = rack::clamp((int) json_integer_value(j), 0, NUM_CH - 1);
		j = json_object_get(rootJ, "displayedCh");
		if (j)
			displayedCh = rack::clamp((int) json_integer_value(j), 0, NUM_CH - 1);
		j = json_object_get(rootJ, "channelsFs");
		if (j)
			channelsOverride[0] = rack::clamp((int) json_integer_value(j), 0, NUM_CH);
		j = json_object_get(rootJ, "channelsBm");
		if (j)
			channelsOverride[1] = rack::clamp((int) json_integer_value(j), 0, NUM_CH);
		j = json_object_get(rootJ, "phaseMode");
		phaseMode = j ? rack::clamp((int) json_integer_value(j), (int) asdrubale::PHASE_ANALOG, (int) asdrubale::PHASE_IDEAL)
		              : (int) asdrubale::PHASE_ANALOG;
		j = json_object_get(rootJ, "bmNormalled");
		bmNormalled = j ? json_is_true(j) : true;
		j = json_object_get(rootJ, "throughZero");
		throughZero = j ? json_is_true(j) : false;
	}
};


bool FmDepthQuantity::modPatched() {
	Asdrubale* m = dynamic_cast<Asdrubale*>(module);
	return m && m->fsModPatched;
}

std::string RefSrcQuantity::getDisplayValueString() {
	Asdrubale* m = dynamic_cast<Asdrubale*>(module);
	if (!m || !m->refGatePatched)
		return SwitchQuantity::getDisplayValueString();
	int ch = rack::clamp(paramId - paramIndex(PT_FS_REF_SRC, 0), 0, NUM_CH - 1);
	return std::string(m->refGateHigh[ch] ? "External" : "Internal") + " (gate)";
}

std::string RefSrcQuantity::getDescription() {
	Asdrubale* m = dynamic_cast<Asdrubale*>(module);
	if (!m || !m->refGatePatched)
		return SwitchQuantity::getDescription();
	// vier Kanaele pro Zeile, wie die Vierergruppen der Engine
	std::string s = "Gate patched, switch inactive:";
	const int n = rack::clamp(m->fsChannels, 1, NUM_CH);
	for (int c = 0; c < n; c++) {
		s += (c % 4 == 0) ? "\n" : "   ";
		s += string::f("Ch %d %s", c + 1, m->refGateHigh[c] ? "Ext" : "Int");
	}
	return s;
}


// ---------------------------------------------------------------------
// Widgets (lokale Kopien der Minerva-Widgets mit eigenem Namen)
// ---------------------------------------------------------------------

struct AsdrubalePanelBackground : Widget {
	NVGcolor color = nvgRGB(228, 228, 226);

	void draw(const DrawArgs& args) override {
		nvgBeginPath(args.vg);
		nvgRect(args.vg, 0.f, 0.f, box.size.x, box.size.y);
		nvgFillColor(args.vg, color);
		nvgFill(args.vg);
	}
};

struct AsdrubaleSectionFrame : TransparentWidget {
	NVGcolor color = nvgRGB(120, 120, 120);

	void draw(const DrawArgs& args) override {
		nvgBeginPath(args.vg);
		nvgRoundedRect(args.vg, 0.5f, 0.5f, box.size.x - 1.f, box.size.y - 1.f, 3.f);
		nvgStrokeColor(args.vg, color);
		nvgStrokeWidth(args.vg, 1.f);
		nvgStroke(args.vg);
	}
};

// Dunkle Platte hinter den Ausgaengen (wie bei Europa)
struct AsdrubaleOutPlate : TransparentWidget {
	void draw(const DrawArgs& args) override {
		nvgBeginPath(args.vg);
		nvgRoundedRect(args.vg, 0.f, 0.f, box.size.x, box.size.y, 2.f);
		nvgFillColor(args.vg, nvgRGB(60, 60, 64));
		nvgFill(args.vg);
	}
};

// Kanal-Auswahlknob mit Zentrumsziffer (1-16), kein Param.
struct AsdrubaleSelectKnob : OpaqueWidget {
	Asdrubale* module = nullptr;
	float dragAccumPx = 0.f;

	AsdrubaleSelectKnob() {
		box.size = mm2px(Vec(14.f, 14.f));
	}

	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT) {
			e.consume(this);
		}
	}

	void onDragStart(const DragStartEvent& e) override {
		if (e.button != GLFW_MOUSE_BUTTON_LEFT)
			return;
		dragAccumPx = 0.f;
		APP->window->cursorLock();
	}

	void onDragEnd(const DragEndEvent& e) override {
		APP->window->cursorUnlock();
	}

	void onDragMove(const DragMoveEvent& e) override {
		if (!module)
			return;
		dragAccumPx -= e.mouseDelta.y;
		float pxPerStep = mm2px(4.f);
		while (dragAccumPx >= pxPerStep) {
			module->pendingCh = std::min(module->pendingCh + 1, NUM_CH - 1);
			dragAccumPx -= pxPerStep;
		}
		while (dragAccumPx <= -pxPerStep) {
			module->pendingCh = std::max(module->pendingCh - 1, 0);
			dragAccumPx += pxPerStep;
		}
	}

	void draw(const DrawArgs& args) override {
		float r = box.size.x / 2.f;
		Vec c = Vec(r, r);

		nvgBeginPath(args.vg);
		nvgCircle(args.vg, c.x, c.y, r - 1.f);
		nvgFillColor(args.vg, nvgRGB(40, 40, 44));
		nvgFill(args.vg);
		nvgStrokeColor(args.vg, nvgRGBA(90, 90, 100, 200));
		nvgStrokeWidth(args.vg, 1.f);
		nvgStroke(args.vg);

		int pending = module ? module->pendingCh : 0;
		int displayed = module ? module->displayedCh : 0;
		bool isActive = (pending == displayed);
		NVGcolor textColor = isActive ? nvgRGB(90, 220, 110) : nvgRGB(235, 170, 60);

		std::shared_ptr<window::Font> font = APP->window->loadFont(asset::plugin(pluginInstance, "res/fonts/Nunito-Bold.ttf"));
		if (font && font->handle >= 0) {
			nvgFontFaceId(args.vg, font->handle);
			nvgFontSize(args.vg, 15.f);
			nvgTextAlign(args.vg, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			nvgFillColor(args.vg, textColor);
			std::string label = string::f("%d", pending + 1);
			nvgText(args.vg, c.x, c.y, label.c_str(), NULL);
		}
	}
};

// Aktivieren-Button: uebertraegt pendingCh -> displayedCh.
struct AsdrubaleActivateButton : OpaqueWidget {
	Asdrubale* module = nullptr;

	AsdrubaleActivateButton() {
		box.size = mm2px(Vec(8.f, 8.f));
	}

	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT) {
			if (module) {
				module->displayedCh = module->pendingCh;
			}
			e.consume(this);
		}
	}

	void draw(const DrawArgs& args) override {
		bool isActive = module && (module->pendingCh == module->displayedCh);
		nvgBeginPath(args.vg);
		nvgRoundedRect(args.vg, 0.f, 0.f, box.size.x, box.size.y, 1.5f);
		nvgFillColor(args.vg, isActive ? nvgRGB(90, 220, 110) : nvgRGB(220, 70, 70));
		nvgFill(args.vg);
		nvgStrokeColor(args.vg, nvgRGBA(90, 90, 100, 200));
		nvgStrokeWidth(args.vg, 1.f);
		nvgStroke(args.vg);
	}
};

// Wert eines Reglers/Schalters fuer alle 16 Kanaele uebernehmen, als EIN
// Undo-Schritt (wie minervaApplyToAllChannels).
static void asdrubaleApplyToAllChannels(ParamWidget* w, int baseParamId) {
	ParamQuantity* pq = w->getParamQuantity();
	if (!w->module || !pq)
		return;
	float value = pq->getValue();

	history::ComplexAction* complex = new history::ComplexAction;
	complex->name = "apply Asdrubale value to all channels";
	bool changed = false;
	for (int i = 0; i < NUM_CH; i++) {
		int id = baseParamId + i;
		float oldValue = w->module->params[id].getValue();
		if (oldValue == value)
			continue;
		history::ParamChange* h = new history::ParamChange;
		h->name = "change parameter";
		h->moduleId = w->module->id;
		h->paramId = id;
		h->oldValue = oldValue;
		h->newValue = value;
		complex->push(h);
		APP->engine->setParamValue(w->module, id, value);
		changed = true;
	}
	if (changed) {
		APP->history->push(complex);
	}
	else {
		delete complex;
	}
}

// Regler mit Rechtsklick-Eintrag "Apply to all 16 channels" (fuer
// kleine und grosse Knobs).
template <class TBase>
struct AsdrubaleKnob : TBase {
	int baseParamId = 0;

	void appendContextMenu(Menu* menu) override {
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuItem("Apply to all 16 channels", "", [this]() { asdrubaleApplyToAllChannels(this, baseParamId); }));
	}
};

// Textschalter mit zwei Zustaenden (INT/EXT), Optik wie MinervaToggle.
struct AsdrubaleToggle : app::Switch {
	int baseParamId = -1;
	std::string textOff = "INT";
	std::string textOn = "EXT";
	NVGcolor colorOn = nvgRGB(220, 150, 40);

	AsdrubaleToggle() {
		box.size = mm2px(Vec(11.f, 5.f));
	}

	void appendContextMenu(Menu* menu) override {
		if (baseParamId < 0)
			return;
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuItem("Apply to all 16 channels", "", [this]() { asdrubaleApplyToAllChannels(this, baseParamId); }));
	}

	// REF-SOURCE-Gate gesteckt? Dann gilt nur das Gate, der Schalter ist
	// gesperrt und zeigt blass den Gate-Zustand seines Kanals.
	bool gated(bool* gateOn = nullptr) {
		Asdrubale* m = dynamic_cast<Asdrubale*>(module);
		if (!m || !m->refGatePatched)
			return false;
		if (gateOn) {
			int ch = rack::clamp(paramId - baseParamId, 0, NUM_CH - 1);
			*gateOn = m->refGateHigh[ch];
		}
		return true;
	}

	void onDragStart(const DragStartEvent& e) override {
		if (gated())
			return;
		app::Switch::onDragStart(e);
	}

	void onDoubleClick(const DoubleClickEvent& e) override {
		if (gated())
			return;
		app::Switch::onDoubleClick(e);
	}

	void draw(const DrawArgs& args) override {
		ParamQuantity* pq = getParamQuantity();
		bool on = pq && pq->getValue() > 0.5f;
		bool gateOn = false;
		const bool isGated = gated(&gateOn);
		if (isGated)
			on = gateOn;

		nvgBeginPath(args.vg);
		nvgRoundedRect(args.vg, 0.f, 0.f, box.size.x, box.size.y, 1.5f);
		NVGcolor fill = on ? colorOn : nvgRGB(205, 205, 200);
		if (isGated)
			fill = nvgLerpRGBA(fill, nvgRGB(228, 228, 226), 0.55f);   // blass zur Panelfarbe hin
		nvgFillColor(args.vg, fill);
		nvgFill(args.vg);
		nvgStrokeColor(args.vg, nvgRGBA(90, 90, 100, isGated ? 110 : 220));
		nvgStrokeWidth(args.vg, 1.f);
		nvgStroke(args.vg);

		std::shared_ptr<window::Font> font = APP->window->loadFont(asset::plugin(pluginInstance, "res/fonts/Nunito-Bold.ttf"));
		if (font && font->handle >= 0) {
			nvgFontFaceId(args.vg, font->handle);
			nvgFontSize(args.vg, 8.f);
			nvgTextAlign(args.vg, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			NVGcolor textCol = on ? nvgRGB(255, 255, 255) : nvgRGB(60, 60, 60);
			if (isGated)
				textCol = on ? nvgRGB(255, 255, 255) : nvgRGB(140, 140, 140);
			nvgFillColor(args.vg, textCol);
			const std::string& t = on ? textOn : textOff;
			nvgText(args.vg, box.size.x / 2.f, box.size.y / 2.f + 0.5f, t.c_str(), NULL);
		}
	}
};


struct AsdrubaleWidget : ModuleWidget {
	Asdrubale* mod = nullptr;
	// [Reglerart][Kanal] - alle Widgets liegen uebereinander, step() blendet
	// alle bis auf den angezeigten Kanal aus.
	ParamWidget* ctl[NUM_PT][NUM_CH] = {};

	void addLabel(Vec posMM, const std::string& text, NVGcolor color) {
		addChild(new PanelLabel(posMM, text, color));
	}

	template <class TKnob>
	void addKnobSet(int type, Vec posMM, const std::string& label, NVGcolor col, float labelDy) {
		for (int c = 0; c < NUM_CH; c++) {
			TKnob* k = createParamCentered<TKnob>(mm2px(posMM), mod, paramIndex(type, c));
			k->baseParamId = paramIndex(type, 0);
			ctl[type][c] = k;
			addParam(k);
		}
		addLabel(Vec(posMM.x, posMM.y + labelDy), label, col);
	}

	void addOutPlate(Vec posMM, Vec sizeMM) {
		AsdrubaleOutPlate* p = new AsdrubaleOutPlate;
		p->box.pos = mm2px(posMM);
		p->box.size = mm2px(sizeMM);
		addChild(p);
	}

	AsdrubaleWidget(Asdrubale* module) {
		setModule(module);
		mod = module;

		const float HP = 20.f;
		box.size = Vec(HP * RACK_GRID_WIDTH, RACK_GRID_HEIGHT);
		const float W_MM = 101.6f; // 20 HP
		const float CX = W_MM / 2.f;
		const NVGcolor COL_OUT_TEXT = nvgRGB(235, 235, 235);

		AsdrubalePanelBackground* panelBg = new AsdrubalePanelBackground;
		panelBg->box.size = box.size;
		addChild(panelBg);

		PanelBorder* panelBorder = new PanelBorder;
		panelBorder->box.size = box.size;
		addChild(panelBorder);

		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		// Modulname nach Panel-Konvention: zentriert oben, Groesse 13, y = 3,5 mm,
		// darunter die Funktionszeile (Groesse 6, y = 9,2 mm) wie bei Minerva.
		// Beschriftung grau (COLOR_SYSTEM): Blau ist bereits Sektion A.
		addChild(new PanelLabel(Vec(CX, 3.5f), "ASDRUBALE", COLOR_SYSTEM, 13.f));
		addChild(new PanelLabel(Vec(CX, 9.2f), "FREQUENCY SHIFTER / BALANCED MODULATOR", COLOR_SYSTEM, 6.f));

		// Kanalwahl (gemeinsam fuer beide Sektionen) links und rechts neben
		// Name und Funktionszeile (Muster Elena) statt in eigener Reihe darunter
		// wie bei Minerva: spart ca. 6 mm Hoehe fuer die beiden Sektionen.
		// Funktionszeile reicht etwa von x 29 bis 74 mm, Knob endet bei 24 mm.
		const float selX = 17.f, actX = W_MM - 17.f, selY = 11.f;
		AsdrubaleSelectKnob* sel = new AsdrubaleSelectKnob;
		sel->module = module;
		sel->box.pos = mm2px(Vec(selX, selY)) - sel->box.size / 2.f;
		addChild(sel);
		AsdrubaleActivateButton* act = new AsdrubaleActivateButton;
		act->module = module;
		act->box.pos = mm2px(Vec(actX, selY)) - act->box.size / 2.f;
		addChild(act);
		addLabel(Vec(selX, 19.f), "CHANNEL", COLOR_SYSTEM);
		addLabel(Vec(actX, 19.f), "ACTIVATE", COLOR_SYSTEM);

		// Vertikales Raster beider Sektionen (relativ zur Rahmenoberkante f):
		//   f + 2      Sektionstitel
		//   f + 12     Reglerreihe, Beschriftung darunter (+6,2 klein / +7,5 gross)
		//   f + 28     Buchsenreihe Frequenzschieber, f + 29 Balanced Modulator
		//              (dort Luft zwischen ZERO - RING und Ausgangsplatte)
		//   Buchsenbeschriftung +4,8 unter der Buchsenmitte: dicht an der
		//   eigenen Buchse, klar getrennt von der Ausgangsplatte darunter
		//   (Kinovice-Test: lag vorher zu nah an den Ausgaengen).
		const float KNOB_Y = 12.f;
		const float LBL_SMALL = 6.2f, LBL_BIG = 7.5f;
		const float JACK_LBL = 4.8f;

		// ---------------- Frequenzschieber: Rahmen y 25..79,5 ----------------
		{
			const float f = 25.f;
			const NVGcolor col = COLOR_SECTION_A;
			AsdrubaleSectionFrame* frame = new AsdrubaleSectionFrame;
			NVGcolor frameCol = col;
			frameCol.a = 0.65f;
			frame->color = frameCol;
			frame->box.pos = mm2px(Vec(3.f, f));
			frame->box.size = mm2px(Vec(W_MM - 6.f, 54.5f));
			addChild(frame);
			addChild(new PanelLabel(Vec(6.5f, f + 2.f), "FREQUENCY SHIFTER", col, 8.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP));

			// Reglerreihe: vier Spalten, jede Buchse steht unter ihrem Regler
			const float ky = f + KNOB_Y;
			const float colX[4] = {14.f, 38.f, 62.f, 86.f};
			// Spalte 4 (2026-12-05): GATE und REF nebeneinander, der Schalter
			// REF SOURCE mittig darueber (statt REF direkt unter dem Schalter).
			const float GATE_X = 78.f, REF_X = 91.f;
			const float REF_SRC_X = 0.5f * (GATE_X + REF_X);
			addKnobSet<AsdrubaleKnob<RoundSmallBlackKnob>>(PT_FS_CTRL_ATT, Vec(colX[0], ky), "CTRL", col, LBL_SMALL);
			addKnobSet<AsdrubaleKnob<RoundBlackKnob>>(PT_FS_FREQ, Vec(colX[1], ky), "REFERENCE", col, LBL_BIG);
			addKnobSet<AsdrubaleKnob<RoundSmallBlackKnob>>(PT_FS_FM, Vec(colX[2], ky), "FM", col, LBL_SMALL);
			for (int c = 0; c < NUM_CH; c++) {
				AsdrubaleToggle* t = createParamCentered<AsdrubaleToggle>(mm2px(Vec(REF_SRC_X, ky)), module, paramIndex(PT_FS_REF_SRC, c));
				t->baseParamId = paramIndex(PT_FS_REF_SRC, 0);
				ctl[PT_FS_REF_SRC][c] = t;
				addParam(t);
			}
			addLabel(Vec(REF_SRC_X, ky + LBL_SMALL), "REF SOURCE", col);

			// Eingaenge, Reihenfolge nach Zugehoerigkeit:
			// CTRL unter CTRL, SIG unter REFERENCE, MOD unter FM,
			// GATE und REF unter REF SOURCE (GATE links, REF rechts).
			const float iy = f + 28.f;
			const float ix[5] = {colX[0], colX[1], colX[2], GATE_X, REF_X};
			const char* il[5] = {"CTRL", "SIG", "MOD", "GATE", "REF"};
			const int iid[5] = {Asdrubale::FS_CTRL_INPUT, Asdrubale::FS_SIG_INPUT, Asdrubale::FS_MOD_INPUT,
			                    Asdrubale::FS_REF_GATE_INPUT, Asdrubale::FS_REF_INPUT};
			for (int j = 0; j < 5; j++) {
				addInput(createInputCentered<PJ301MPort>(mm2px(Vec(ix[j], iy)), module, iid[j]));
				addLabel(Vec(ix[j], iy + JACK_LBL), il[j], col);
			}

			// Ausgaenge auf dunkler Platte (Oberkante 6 mm unter der
			// Buchsenbeschriftung)
			const float oy = f + 44.f;
			addOutPlate(Vec(5.f, oy - 5.f), Vec(W_MM - 10.f, 13.5f));
			const float ox[3] = {20.f, 44.f, 82.f};
			const char* ol[3] = {"DIFF", "SUM", "REF OUT"};
			const int oid[3] = {Asdrubale::DIFF_OUTPUT, Asdrubale::SUM_OUTPUT, Asdrubale::REF_OUTPUT};
			for (int j = 0; j < 3; j++) {
				addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(ox[j], oy)), module, oid[j]));
				addLabel(Vec(ox[j], oy + JACK_LBL), ol[j], COL_OUT_TEXT);
			}
		}

		// ---------------- Balanced Modulator: Rahmen y 82..121,5 ----------------
		{
			const float f = 82.f;
			const NVGcolor col = COLOR_SECTION_B;
			AsdrubaleSectionFrame* frame = new AsdrubaleSectionFrame;
			NVGcolor frameCol = col;
			frameCol.a = 0.65f;
			frame->color = frameCol;
			frame->box.pos = mm2px(Vec(3.f, f));
			frame->box.size = mm2px(Vec(W_MM - 6.f, 39.5f));
			addChild(frame);
			addChild(new PanelLabel(Vec(6.5f, f + 2.f), "BALANCED MODULATOR", col, 8.f, NVG_ALIGN_LEFT | NVG_ALIGN_TOP));

			// MODULATION steht ueber seiner CTRL-Buchse
			const float ky = f + KNOB_Y;
			addKnobSet<AsdrubaleKnob<RoundSmallBlackKnob>>(PT_BM_CTRL_ATT, Vec(16.f, ky), "MODULATION", col, LBL_SMALL);
			addKnobSet<AsdrubaleKnob<RoundBlackKnob>>(PT_BM_AMOUNT, Vec(62.f, ky), "ZERO - RING", col, LBL_BIG);

			const float jy = f + 29.f;
			const float ix[3] = {16.f, 32.f, 48.f};
			const char* il[3] = {"CTRL", "SIG", "REF"};
			const int iid[3] = {Asdrubale::BM_CTRL_INPUT, Asdrubale::BM_SIG_INPUT, Asdrubale::BM_REF_INPUT};
			for (int j = 0; j < 3; j++) {
				addInput(createInputCentered<PJ301MPort>(mm2px(Vec(ix[j], jy)), module, iid[j]));
				addLabel(Vec(ix[j], jy + JACK_LBL), il[j], col);
			}

			addOutPlate(Vec(58.f, jy - 5.f), Vec(W_MM - 63.f, 13.5f));
			const float ox[2] = {68.f, 86.f};
			const char* ol[2] = {"RING", "VAR"};
			const int oid[2] = {Asdrubale::RING_OUTPUT, Asdrubale::VAR_OUTPUT};
			for (int j = 0; j < 2; j++) {
				addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(ox[j], jy)), module, oid[j]));
				addLabel(Vec(ox[j], jy + JACK_LBL), ol[j], COL_OUT_TEXT);
			}
		}
	}

	void step() override {
		int shown = mod ? mod->displayedCh : 0;
		for (int t = 0; t < NUM_PT; t++) {
			for (int c = 0; c < NUM_CH; c++) {
				if (ctl[t][c])
					ctl[t][c]->visible = (c == shown);
			}
		}
		ModuleWidget::step();
	}

	void appendContextMenu(Menu* menu) override {
		Asdrubale* m = mod;
		if (!m)
			return;
		menu->addChild(new MenuSeparator);

		menu->addChild(createSubmenuItem("Phase network", m->phaseMode == asdrubale::PHASE_IDEAL ? "Ideal" : "Analog", [m](Menu* sub) {
			sub->addChild(createCheckMenuItem("Analog (original component values)", "",
				[m]() { return m->phaseMode == asdrubale::PHASE_ANALOG; },
				[m]() { m->phaseMode = asdrubale::PHASE_ANALOG; }));
			sub->addChild(createCheckMenuItem("Ideal (precise 90\xC2\xB0)", "",
				[m]() { return m->phaseMode == asdrubale::PHASE_IDEAL; },
				[m]() { m->phaseMode = asdrubale::PHASE_IDEAL; }));
		}));
		menu->addChild(createCheckMenuItem("FM through zero", "",
			[m]() { return m->throughZero; },
			[m]() { m->throughZero = !m->throughZero; }));
		menu->addChild(createCheckMenuItem("Modulator REF normalled to internal oscillator", "",
			[m]() { return m->bmNormalled; },
			[m]() { m->bmNormalled = !m->bmNormalled; }));

		menu->addChild(new MenuSeparator);
		const char* names[2] = {"Channels frequency shifter", "Channels balanced modulator"};
		for (int s = 0; s < 2; s++) {
			std::string current = (m->channelsOverride[s] == 0) ? "Auto" : string::f("%d", m->channelsOverride[s]);
			menu->addChild(createSubmenuItem(names[s], current, [m, s](Menu* sub) {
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

Model* modelAsdrubale = createModel<Asdrubale, AsdrubaleWidget>("Asdrubale");
