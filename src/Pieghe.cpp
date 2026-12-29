#include "Pieghe.hpp"
#include "PiegheLayout.hpp"
#include <history.hpp>

// Panel von Pieghe (Expander für Panneggio, Logik siehe Pieghe.hpp).
// Panel als SVG (res/Pieghe.svg), Positionen aus PiegheLayout.hpp, beides
// erzeugt von make_panel_pieghe.py.

namespace {

// Regler mit Rechtsklick-Einträgen zum Übertragen auf alle Kanäle bzw. alle
// Faltungen, jeweils EIN Undo-Schritt.
template <class TBase>
struct PiegheKnob : TBase {
	int type = 0, fold = 0, channel = 0;

	void apply(bool allFolds, bool allChannels) {
		ParamQuantity* pq = this->getParamQuantity();
		if (!this->module || !pq)
			return;
		const float value = pq->getValue();
		history::ComplexAction* complex = new history::ComplexAction;
		complex->name = "apply Pieghe value";
		bool changed = false;
		for (int k = 0; k < Pieghe::NUM_FOLDS; k++) {
			if (!allFolds && k != fold)
				continue;
			for (int c = 0; c < Pieghe::NUM_CH; c++) {
				if (!allChannels && c != channel)
					continue;
				const int id = Pieghe::paramIndex(type, k, c);
				const float oldValue = this->module->params[id].getValue();
				if (oldValue == value)
					continue;
				history::ParamChange* h = new history::ParamChange;
				h->name = "change parameter";
				h->moduleId = this->module->id;
				h->paramId = id;
				h->oldValue = oldValue;
				h->newValue = value;
				complex->push(h);
				APP->engine->setParamValue(this->module, id, value);
				changed = true;
			}
		}
		if (changed)
			APP->history->push(complex);
		else
			delete complex;
	}

	void appendContextMenu(Menu* menu) override {
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuItem("Apply to all 16 channels", "", [this]() { apply(false, true); }));
		menu->addChild(createMenuItem("Apply to all 5 folds", "", [this]() { apply(true, false); }));
		menu->addChild(createMenuItem("Apply to all folds and channels", "", [this]() { apply(true, true); }));
	}
};

// Zeigt den Kanal, zu dem die Regler gehören
struct PiegheChannelText : TransparentWidget {
	Pieghe* module = nullptr;

	void draw(const DrawArgs& args) override {
		std::shared_ptr<window::Font> font = APP->window->loadFont(asset::plugin(pluginInstance, "res/fonts/Nunito-Bold.ttf"));
		if (!font || font->handle < 0)
			return;
		nvgFontFaceId(args.vg, font->handle);
		nvgFontSize(args.vg, 11.f);
		nvgTextAlign(args.vg, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE);
		nvgFillColor(args.vg, nvgRGB(0x26, 0x26, 0x2a));
		const std::string s = string::f("%d", (module ? module->shownCh : 0) + 1);
		nvgText(args.vg, 0.f, box.size.y / 2.f, s.c_str(), NULL);
	}
};

struct PiegheWidget : ModuleWidget {
	Pieghe* mod = nullptr;
	// Alle Kanäle liegen übereinander, step() zeigt nur den gewählten
	ParamWidget* ctl[Pieghe::NUM_PT][Pieghe::NUM_FOLDS][Pieghe::NUM_CH] = {};

	template <class TKnob>
	void addKnobSet(int type, int fold, Vec posMM) {
		for (int c = 0; c < Pieghe::NUM_CH; c++) {
			TKnob* k = createParamCentered<TKnob>(mm2px(posMM), mod, Pieghe::paramIndex(type, fold, c));
			k->type = type;
			k->fold = fold;
			k->channel = c;
			ctl[type][fold][c] = k;
			addParam(k);
		}
	}

	PiegheWidget(Pieghe* module) {
		setModule(module);
		mod = module;
		setPanel(createPanel(asset::plugin(pluginInstance, "res/Pieghe.svg")));
		namespace L = PiegheLayout;

		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		addChild(createLightCentered<SmallLight<GreenLight>>(mm2px(Vec(L::LINK_LIGHT_X, L::LINK_Y)), module, Pieghe::LINK_LIGHT));
		PiegheChannelText* ch = new PiegheChannelText;
		ch->module = module;
		ch->box.size = mm2px(Vec(6.f, 4.f));
		ch->box.pos = mm2px(Vec(L::CH_NUMBER_X, L::LINK_Y - 2.f));
		addChild(ch);

		// Je Faltung eine Zeile: links Position, rechts Stärke
		const int knobType[2] = {Pieghe::PT_POSITION, Pieghe::PT_AMOUNT};
		const int attType[2] = {Pieghe::PT_POSITION_ATT, Pieghe::PT_AMOUNT_ATT};
		const int cvId[2] = {Pieghe::POSITION_CV_INPUT, Pieghe::AMOUNT_CV_INPUT};
		for (int k = 0; k < Pieghe::NUM_FOLDS; k++) {
			const float y = L::ROW_Y0 + k * L::ROW_STEP;
			for (int s = 0; s < 2; s++) {
				addKnobSet<PiegheKnob<RoundBlackKnob>>(knobType[s], k, Vec(L::KNOB_X[s], y));
				addKnobSet<PiegheKnob<Trimpot>>(attType[s], k, Vec(L::ATT_X[s], y));
				addInput(createInputCentered<PJ301MPort>(mm2px(Vec(L::CV_X[s], y)), module, cvId[s] + k));
			}
		}
	}

	void step() override {
		const int shown = mod ? mod->shownCh : 0;
		for (int t = 0; t < Pieghe::NUM_PT; t++)
			for (int k = 0; k < Pieghe::NUM_FOLDS; k++)
				for (int c = 0; c < Pieghe::NUM_CH; c++)
					if (ctl[t][k][c])
						ctl[t][k][c]->visible = (c == shown);
		ModuleWidget::step();
	}
};

} // namespace

Model* modelPieghe = createModel<Pieghe, PiegheWidget>("Pieghe");
