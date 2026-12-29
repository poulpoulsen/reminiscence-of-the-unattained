#include "plugin.hpp"
#include "PanneggioCore.hpp"
#include "PanneggioLayout.hpp"
#include "Pieghe.hpp"
#include <history.hpp>

// ---------------------------------------------------------------------
// "Panneggio": polyphoner Wavefolder. Engine in PanneggioCore.hpp
// (rack-frei, Tests in tests/).
//
// IN -> TIMBRE -> SYMMETRY -> Falter; TRI -> zweiter Former (ebenfalls mit
// TIMBRE und SYMMETRY); ORDER blendet vom Falter zum zweiten Former über.
// Belegung der Eingänge:
//   nur IN        reiner Falter, ORDER ohne Wirkung
//   nur TRI       ein Sinus aus TRI speist den Falter, beide Wege in Phase
//   IN und TRI    zwei unabhängige Klänge
//
// Polyphon im Minerva-Muster: jeder der 16 Kanäle hat eigene Werte für alle
// Regler (96 echte Rack-Params). Die GUI zeigt nur den gewählten Kanal
// (pendingCh/displayedCh, kein Param, JSON).
//
// SIMD: VoiceT<float_4> rechnet vier Kanäle gleichzeitig, daher 4 Gruppen.
//
// Expander Pieghe (Pieghe.hpp): Position und Stärke der fünf Faltungen einzeln.
// Er trägt nur Regler und Buchsen, gerechnet wird hier. Ohne Pieghe (oder wenn
// er auf Bypass steht) läuft der Falter unverändert mit der Originalkurve.
//
// Panel als SVG (res/Panneggio.svg), Positionen aus PanneggioLayout.hpp,
// beides erzeugt von make_panel_panneggio.py.
//
// Alles im anonymen Namespace (interne Bindung), nur das Model ist exportiert.
// ---------------------------------------------------------------------

namespace {

static constexpr int NUM_CH = 16;
static constexpr int NUM_GROUPS = NUM_CH / 4;   // je 4 Kanäle in einem float_4
using simd::float_4;
enum ParamType { PT_TIMBRE, PT_TIMBRE_ATT, PT_SYMMETRY, PT_SYMMETRY_ATT, PT_ORDER, PT_ORDER_ATT, NUM_PT };

// Index eines Params: je Reglerart ein zusammenhängender 16er-Block.
static inline int paramIndex(int type, int ch) {
	return type * NUM_CH + ch;
}

// Texteingabe mit Dezimalkomma (siehe AsQuantity in Asdrubale.cpp): Racks
// Formelparser liest das Komma als Listen-Trenner, "7,5" ergäbe sonst 5.
struct PanneggioQuantity : ParamQuantity {
	void setDisplayValueString(std::string s) override {
		std::replace(s.begin(), s.end(), ',', '.');
		ParamQuantity::setDisplayValueString(s);
	}
};

struct Panneggio : Module, PanneggioHost {
	// Enum-Disziplin: nur am Ende erweitern.
	enum ParamId {
		TIMBRE_PARAM,
		TIMBRE_ATT_PARAM = TIMBRE_PARAM + NUM_CH,
		SYMMETRY_PARAM = TIMBRE_ATT_PARAM + NUM_CH,
		SYMMETRY_ATT_PARAM = SYMMETRY_PARAM + NUM_CH,
		ORDER_PARAM = SYMMETRY_ATT_PARAM + NUM_CH,
		ORDER_ATT_PARAM = ORDER_PARAM + NUM_CH,
		NUM_PARAMS = ORDER_ATT_PARAM + NUM_CH
	};
	enum InputId {
		IN_INPUT,
		TRI_INPUT,
		TIMBRE_CV_INPUT,
		SYMMETRY_CV_INPUT,
		ORDER_CV_INPUT,
		NUM_INPUTS
	};
	enum OutputId {
		OUT_OUTPUT,
		NUM_OUTPUTS
	};
	enum LightId {
		NUM_LIGHTS
	};

	// Reiner GUI-Zustand (kein Param, kein History-Eintrag, siehe Lucia/Minerva).
	int pendingCh = 0;
	int displayedCh = 0;

	// Modulweite Einstellungen, nur im JSON (keine Params). Das Menü schreibt nur
	// diese Werte, process() übernimmt sie im Engine-Thread.
	int channelsOverride = 0;                    // 0 = Auto, 1..16 = fest
	int oversampling = panneggio::OS_AUTO;       // panneggio::OversamplingMode
	int outputStage = panneggio::STAGE_CIRCUIT;  // panneggio::OutputStage
	bool lowpassOn = true;
	bool symmetryExtended = false;
	bool couplingOn = true;
	bool triHighpassOn = true;

	// Voice-Gruppe g rechnet die Kanäle 4g .. 4g+3
	panneggio::VoiceT<float_4> voices[NUM_GROUPS];
	float curRate = 0.f;                         // 0 = beim nächsten process() neu einrichten
	int curOversampling = -1;
	int curStage = -1;
	int curGroups = 0;

	// Angedockter Pieghe oder nullptr, dazu die Nachbarn der letzten Suche
	Pieghe* pieghe = nullptr;
	Module* nbLeft = nullptr;
	Module* nbRight = nullptr;
	Module* nbLeftLeft = nullptr;
	bool nbValid = false;

	Panneggio() {
		static_assert(NUM_PARAMS == NUM_PT * NUM_CH, "paramIndex() passt nicht zum Enum");
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		for (int c = 0; c < NUM_CH; c++) {
			configParam<PanneggioQuantity>(paramIndex(PT_TIMBRE, c), 0.f, 1.f, 0.f,
			            string::f("Timbre (channel %d)", c + 1), "%", 0.f, 100.f);
			configParam<PanneggioQuantity>(paramIndex(PT_TIMBRE_ATT, c), -1.f, 1.f, 0.f,
			            string::f("Timbre CV amount (channel %d)", c + 1), "%", 0.f, 100.f);
			configParam<PanneggioQuantity>(paramIndex(PT_SYMMETRY, c), -1.f, 1.f, 0.f,
			            string::f("Symmetry (channel %d)", c + 1), "%", 0.f, 100.f);
			configParam<PanneggioQuantity>(paramIndex(PT_SYMMETRY_ATT, c), -1.f, 1.f, 0.f,
			            string::f("Symmetry CV amount (channel %d)", c + 1), "%", 0.f, 100.f);
			configParam<PanneggioQuantity>(paramIndex(PT_ORDER, c), 0.f, 1.f, 0.f,
			            string::f("Order (channel %d)", c + 1), "%", 0.f, 100.f)->description =
			            "0 % = folder, 100 % = second shaper. Needs a cable at TRI.";
			configParam<PanneggioQuantity>(paramIndex(PT_ORDER_ATT, c), -1.f, 1.f, 0.f,
			            string::f("Order CV amount (channel %d)", c + 1), "%", 0.f, 100.f);
		}
		configInput(IN_INPUT, "Signal")->description = "Feeds the folder. If only TRI is patched, a sine derived from TRI is used instead.";
		configInput(TRI_INPUT, "Triangle")->description = "Feeds the second shaper: triangle, 10 V peak to peak. An offset is removed (context menu).";
		configInput(TIMBRE_CV_INPUT, "Timbre CV")->description = "10 V = full knob range at 100 % CV amount.";
		configInput(SYMMETRY_CV_INPUT, "Symmetry CV")->description = "+-5 V = center to either end at 100 % CV amount.";
		configInput(ORDER_CV_INPUT, "Order CV")->description = "10 V = full knob range at 100 % CV amount.";
		configOutput(OUT_OUTPUT, "Shaped signal");
		configBypass(IN_INPUT, OUT_OUTPUT);
	}

	// Vier Kanäle ab c lesen. Unbelegter Eingang = 0 V, Mono wirkt auf alle Kanäle.
	static inline float_4 readIn4(Input& in, int c) {
		if (!in.isConnected())
			return float_4(0.f);
		return in.getPolyVoltageSimd<float_4>(c);
	}

	// Ein Param-Typ für die Kanäle c .. c+3
	inline float_4 param4(int type, int c) {
		return float_4(params[paramIndex(type, c)].getValue(),
		               params[paramIndex(type, c + 1)].getValue(),
		               params[paramIndex(type, c + 2)].getValue(),
		               params[paramIndex(type, c + 3)].getValue());
	}

	// Diesen Kanal zeigen auch die Regler des Expanders
	int shownChannel() const override { return displayedCh; }

	// Welchen Pieghe bedient dieses Modul? Rechts vor links. Beide Seiten werten
	// piegheFindHost() aus und sind sich daher einig (wie Partita und Campi).
	void updatePiegheLink() {
		Module* l = getLeftExpander().module;
		Module* r = getRightExpander().module;
		Module* ll = l ? l->getLeftExpander().module : nullptr;
		if (nbValid && l == nbLeft && r == nbRight && ll == nbLeftLeft)
			return;
		nbLeft = l;
		nbRight = r;
		nbLeftLeft = ll;
		nbValid = true;
		Module* self = this;
		Pieghe* right = r ? dynamic_cast<Pieghe*>(r) : nullptr;
		Pieghe* left = l ? dynamic_cast<Pieghe*>(l) : nullptr;
		if (right && piegheFindHost(right) == self)
			pieghe = right;
		else if (left && piegheFindHost(left) == self)
			pieghe = left;
		else
			pieghe = nullptr;
	}

	// Werte des Expanders für die Kanäle c .. c+3
	static void readFolds(Pieghe* p, int c, panneggio::FoldInputT<float_4>& f) {
		for (int k = 0; k < Pieghe::NUM_FOLDS; k++) {
			f.setPosition(k, p->param4(Pieghe::PT_POSITION, k, c),
			              readIn4(p->inputs[Pieghe::POSITION_CV_INPUT + k], c),
			              p->param4(Pieghe::PT_POSITION_ATT, k, c));
			f.setAmount(k, p->param4(Pieghe::PT_AMOUNT, k, c),
			            readIn4(p->inputs[Pieghe::AMOUNT_CV_INPUT + k], c),
			            p->param4(Pieghe::PT_AMOUNT_ATT, k, c));
		}
	}

	void process(const ProcessArgs& args) override {
		updatePiegheLink();
		Pieghe* const folds = (pieghe && !pieghe->isBypassed()) ? pieghe : nullptr;

		// Abtastrate, Überabtastung oder Ausgangsstufe geändert: Filter neu einrichten
		const int os = oversampling;
		const int stage = outputStage;
		if (args.sampleRate != curRate || os != curOversampling || stage != curStage) {
			curRate = args.sampleRate;
			curOversampling = os;
			curStage = stage;
			for (int g = 0; g < NUM_GROUPS; g++)
				voices[g].configure(curRate, (panneggio::OversamplingMode) os, (panneggio::OutputStage) stage);
		}

		int n = channelsOverride;
		if (n <= 0) {
			n = 1;
			for (int i = 0; i < NUM_INPUTS; i++)
				n = std::max(n, inputs[i].getChannels());
			if (folds) {
				for (int i = 0; i < Pieghe::NUM_INPUTS; i++)
					n = std::max(n, folds->inputs[i].getChannels());
			}
		}
		n = rack::clamp(n, 1, NUM_CH);
		outputs[OUT_OUTPUT].setChannels(n);

		// Neu hinzugekommene Gruppen starten leer statt mit altem Filterinhalt
		const int groups = (n + 3) / 4;
		for (int g = curGroups; g < groups; g++)
			voices[g].reset();
		curGroups = groups;

		for (int g = 0; g < groups; g++) {
			const int c = 4 * g;
			panneggio::VoiceT<float_4>& v = voices[g];
			v.lowpassOn = lowpassOn;
			v.symmetryExtended = symmetryExtended;
			v.couplingOn = couplingOn;
			v.triHighpassOn = triHighpassOn;
			v.inConnected = inputs[IN_INPUT].isConnected();
			v.triConnected = inputs[TRI_INPUT].isConnected();

			panneggio::InputT<float_4> in;
			in.sig = readIn4(inputs[IN_INPUT], c);
			in.timbre = param4(PT_TIMBRE, c);
			in.timbreCv = readIn4(inputs[TIMBRE_CV_INPUT], c);
			in.timbreAtt = param4(PT_TIMBRE_ATT, c);
			in.symmetry = param4(PT_SYMMETRY, c);
			in.symmetryCv = readIn4(inputs[SYMMETRY_CV_INPUT], c);
			in.symmetryAtt = param4(PT_SYMMETRY_ATT, c);
			in.tri = readIn4(inputs[TRI_INPUT], c);
			in.order = param4(PT_ORDER, c);
			in.orderCv = readIn4(inputs[ORDER_CV_INPUT], c);
			in.orderAtt = param4(PT_ORDER_ATT, c);
			if (folds) {
				panneggio::FoldInputT<float_4> f;
				readFolds(folds, c, f);
				outputs[OUT_OUTPUT].setVoltageSimd(v.process(in, &f), c);
			}
			else {
				outputs[OUT_OUTPUT].setVoltageSimd(v.process(in), c);
			}
		}
	}

	void onReset() override {
		pendingCh = 0;
		displayedCh = 0;
		channelsOverride = 0;
		oversampling = panneggio::OS_AUTO;
		outputStage = panneggio::STAGE_CIRCUIT;
		lowpassOn = true;
		symmetryExtended = false;
		couplingOn = true;
		triHighpassOn = true;
		curRate = 0.f;   // erzwingt Neuinitialisierung im nächsten process()
	}

	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "pendingCh", json_integer(pendingCh));
		json_object_set_new(rootJ, "displayedCh", json_integer(displayedCh));
		json_object_set_new(rootJ, "channels", json_integer(channelsOverride));
		json_object_set_new(rootJ, "oversampling", json_integer(oversampling));
		json_object_set_new(rootJ, "outputStage", json_integer(outputStage));
		json_object_set_new(rootJ, "lowpassOn", json_boolean(lowpassOn));
		json_object_set_new(rootJ, "symmetryExtended", json_boolean(symmetryExtended));
		json_object_set_new(rootJ, "couplingOn", json_boolean(couplingOn));
		json_object_set_new(rootJ, "triHighpassOn", json_boolean(triHighpassOn));
		return rootJ;
	}

	void dataFromJson(json_t* rootJ) override {
		json_t* j = json_object_get(rootJ, "pendingCh");
		if (j)
			pendingCh = rack::clamp((int) json_integer_value(j), 0, NUM_CH - 1);
		j = json_object_get(rootJ, "displayedCh");
		if (j)
			displayedCh = rack::clamp((int) json_integer_value(j), 0, NUM_CH - 1);
		j = json_object_get(rootJ, "channels");
		if (j)
			channelsOverride = rack::clamp((int) json_integer_value(j), 0, NUM_CH);
		j = json_object_get(rootJ, "oversampling");
		if (j)
			oversampling = rack::clamp((int) json_integer_value(j), (int) panneggio::OS_AUTO, (int) panneggio::OS_8X);
		j = json_object_get(rootJ, "outputStage");
		if (j)
			outputStage = rack::clamp((int) json_integer_value(j), (int) panneggio::STAGE_CIRCUIT, (int) panneggio::STAGE_CLEAN);
		j = json_object_get(rootJ, "lowpassOn");
		if (j)
			lowpassOn = json_is_true(j);
		j = json_object_get(rootJ, "symmetryExtended");
		if (j)
			symmetryExtended = json_is_true(j);
		j = json_object_get(rootJ, "couplingOn");
		if (j)
			couplingOn = json_is_true(j);
		j = json_object_get(rootJ, "triHighpassOn");
		if (j)
			triHighpassOn = json_is_true(j);
	}
};


// ---------------------------------------------------------------------
// Widgets (lokale Kopien der Asdrubale-Widgets mit eigenem Namen)
// ---------------------------------------------------------------------

// Kanal-Auswahlknob mit Zentrumsziffer (1-16), kein Param.
struct PanneggioSelectKnob : OpaqueWidget {
	Panneggio* module = nullptr;
	float dragAccumPx = 0.f;

	PanneggioSelectKnob() {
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

// Aktivieren-Button: überträgt pendingCh -> displayedCh.
struct PanneggioActivateButton : OpaqueWidget {
	Panneggio* module = nullptr;

	PanneggioActivateButton() {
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

// Wert eines Reglers für alle 16 Kanaele übernehmen, als EIN
// Undo-Schritt (wie minervaApplyToAllChannels).
static void panneggioApplyToAllChannels(ParamWidget* w, int baseParamId) {
	ParamQuantity* pq = w->getParamQuantity();
	if (!w->module || !pq)
		return;
	float value = pq->getValue();

	history::ComplexAction* complex = new history::ComplexAction;
	complex->name = "apply Panneggio value to all channels";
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

// Regler mit Rechtsklick-Eintrag "Apply to all 16 channels" (für
// kleine und große Knobs).
template <class TBase>
struct PanneggioKnob : TBase {
	int baseParamId = 0;

	void appendContextMenu(Menu* menu) override {
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuItem("Apply to all 16 channels", "", [this]() { panneggioApplyToAllChannels(this, baseParamId); }));
	}
};


struct PanneggioWidget : ModuleWidget {
	Panneggio* mod = nullptr;
	// [Reglerart][Kanal] - alle Widgets liegen übereinander, step() blendet
	// alle bis auf den angezeigten Kanal aus.
	ParamWidget* ctl[NUM_PT][NUM_CH] = {};

	template <class TKnob>
	void addKnobSet(int type, Vec posMM) {
		for (int c = 0; c < NUM_CH; c++) {
			TKnob* k = createParamCentered<TKnob>(mm2px(posMM), mod, paramIndex(type, c));
			k->baseParamId = paramIndex(type, 0);
			ctl[type][c] = k;
			addParam(k);
		}
	}

	PanneggioWidget(Panneggio* module) {
		setModule(module);
		mod = module;

		// Panel-SVG (12 HP) setzt auch box.size
		setPanel(createPanel(asset::plugin(pluginInstance, "res/Panneggio.svg")));
		// Alle Positionen (mm) kommen aus PanneggioLayout.hpp, das make_panel_panneggio.py
		// zusammen mit dem Panel schreibt - Änderungen nur dort vornehmen.
		namespace L = PanneggioLayout;

		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		// Kanalwahl
		PanneggioSelectKnob* sel = new PanneggioSelectKnob;
		sel->module = module;
		sel->box.pos = mm2px(Vec(L::SEL_X, L::SEL_Y)) - sel->box.size / 2.f;
		addChild(sel);
		PanneggioActivateButton* act = new PanneggioActivateButton;
		act->module = module;
		act->box.pos = mm2px(Vec(L::ACT_X, L::SEL_Y)) - act->box.size / 2.f;
		addChild(act);

		// Drei Spalten TIMBRE / SYMMETRY / ORDER: Regler, Abschwächer, CV
		const int knobType[3] = {PT_TIMBRE, PT_SYMMETRY, PT_ORDER};
		const int attType[3] = {PT_TIMBRE_ATT, PT_SYMMETRY_ATT, PT_ORDER_ATT};
		const int cvId[3] = {Panneggio::TIMBRE_CV_INPUT, Panneggio::SYMMETRY_CV_INPUT, Panneggio::ORDER_CV_INPUT};
		for (int i = 0; i < 3; i++) {
			addKnobSet<PanneggioKnob<RoundLargeBlackKnob>>(knobType[i], Vec(L::COL_X[i], L::KNOB_Y));
			addKnobSet<PanneggioKnob<Trimpot>>(attType[i], Vec(L::COL_X[i], L::ATT_Y));
			addInput(createInputCentered<PJ301MPort>(mm2px(Vec(L::COL_X[i], L::CV_Y)), module, cvId[i]));
		}

		// Untere Reihe
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(L::COL_X[0], L::IO_Y)), module, Panneggio::IN_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(L::COL_X[1], L::IO_Y)), module, Panneggio::TRI_INPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(L::COL_X[2], L::IO_Y)), module, Panneggio::OUT_OUTPUT));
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
		Panneggio* m = mod;
		if (!m)
			return;
		menu->addChild(new MenuSeparator);

		// Reihenfolge = Zahlenwerte von panneggio::OversamplingMode
		static const char* const OS_NAMES[5] = {"Auto", "None", "2x", "4x", "8x"};
		// Bei Auto steht der tatsächliche Faktor dabei
		const int factor = 1 << panneggio::oversamplingStages(panneggio::OS_AUTO, APP->engine->getSampleRate());
		const std::string autoText = (factor == 1) ? "None" : string::f("%dx", factor);
		std::string osText = OS_NAMES[m->oversampling];
		if (m->oversampling == panneggio::OS_AUTO)
			osText += " (" + autoText + ")";
		menu->addChild(createSubmenuItem("Oversampling", osText, [m, autoText](Menu* sub) {
			for (int i = 0; i < 5; i++) {
				sub->addChild(createCheckMenuItem(OS_NAMES[i], i == panneggio::OS_AUTO ? autoText : "",
					[m, i]() { return m->oversampling == i; },
					[m, i]() { m->oversampling = i; }));
			}
		}));
		menu->addChild(createSubmenuItem("Output stage", m->outputStage == panneggio::STAGE_CLEAN ? "Clean" : "Circuit", [m](Menu* sub) {
			sub->addChild(createCheckMenuItem("Circuit (limiter always at work, even level)", "",
				[m]() { return m->outputStage == panneggio::STAGE_CIRCUIT; },
				[m]() { m->outputStage = panneggio::STAGE_CIRCUIT; }));
			sub->addChild(createCheckMenuItem("Clean (limits only when overdriven)", "",
				[m]() { return m->outputStage == panneggio::STAGE_CLEAN; },
				[m]() { m->outputStage = panneggio::STAGE_CLEAN; }));
		}));
		menu->addChild(createSubmenuItem("Symmetry range", m->symmetryExtended ? "Extended" : "Normal", [m](Menu* sub) {
			sub->addChild(createCheckMenuItem("Normal (+-0.6 V at the folder)", "",
				[m]() { return !m->symmetryExtended; },
				[m]() { m->symmetryExtended = false; }));
			sub->addChild(createCheckMenuItem("Extended (+-2 V at the folder)", "",
				[m]() { return m->symmetryExtended; },
				[m]() { m->symmetryExtended = true; }));
		}));
		menu->addChild(createBoolPtrMenuItem("Output lowpass (1.3 kHz, 6 dB/oct)", "", &m->lowpassOn));
		menu->addChild(createBoolPtrMenuItem("AC-coupled TRI input (1 Hz highpass)", "", &m->triHighpassOn));
		menu->addChild(createBoolPtrMenuItem("AC-coupled output (1 Hz highpass)", "", &m->couplingOn));

		menu->addChild(new MenuSeparator);
		std::string current = (m->channelsOverride == 0) ? "Auto" : string::f("%d", m->channelsOverride);
		menu->addChild(createSubmenuItem("Channels", current, [m](Menu* sub) {
			sub->addChild(createCheckMenuItem("Auto", "",
				[m]() { return m->channelsOverride == 0; },
				[m]() { m->channelsOverride = 0; }));
			for (int n = 1; n <= NUM_CH; n++) {
				sub->addChild(createCheckMenuItem(string::f("%d", n), "",
					[m, n]() { return m->channelsOverride == n; },
					[m, n]() { m->channelsOverride = n; }));
			}
		}));
	}
};

} // namespace

Model* modelPanneggio = createModel<Panneggio, PanneggioWidget>("Panneggio");
