#include "Campi.hpp"
#include "CampiLayout.hpp"
#include <history.hpp>

// Panel von Campi (Expander fuer Partita, Logik siehe Campi.hpp).
// Panel als SVG (res/Campi.svg, erzeugt von make_panel_campi.py, 2026-12-18):
// Grundflaeche, Rahmen, Ausgangsplatte und Beschriftung kommen aus dem SVG,
// der Code setzt nur noch die Bauteile. Positionen hier und im Skript
// identisch halten.
// Widgets im anonymen Namespace (interne Bindung, siehe Minerva.cpp/Partita.cpp),
// nur das Model ist exportiert.

namespace {

// Guete-Regler mit Rechtsklick "Apply to all 8 bands" (ein Undo-Schritt,
// kein Eintrag ohne Aenderung - wie partitaApplyToParams in Partita.cpp).
struct CampiBwKnob : RoundSmallBlackKnob {
	void appendContextMenu(Menu* menu) override {
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuItem("Apply to all 8 bands", "", [this]() {
			ParamQuantity* pq = getParamQuantity();
			if (!module || !pq)
				return;
			float value = pq->getValue();
			history::ComplexAction* complex = new history::ComplexAction;
			complex->name = "apply Campi Q to all bands";
			bool changed = false;
			for (int i = 0; i < Campi::NUM_BW; i++) {
				int id = Campi::BW_PARAM + i;
				float oldValue = module->params[id].getValue();
				if (oldValue == value)
					continue;
				history::ParamChange* h = new history::ParamChange;
				h->name = "change parameter";
				h->moduleId = module->id;
				h->paramId = id;
				h->oldValue = oldValue;
				h->newValue = value;
				complex->push(h);
				APP->engine->setParamValue(module, id, value);
				changed = true;
			}
			if (changed)
				APP->history->push(complex);
			else
				delete complex;
		}));
	}
};

struct CampiWidget : ModuleWidget {
	Campi* mod = nullptr;

	CampiWidget(Campi* module) {
		setModule(module);
		mod = module;

		// 16 HP: links (8 HP) Folger wie bisher, rechts (8 HP) Bandbreite.
		// Panel-SVG setzt auch box.size; Rahmen der Panelkante zeichnet SvgPanel selbst.
		setPanel(createPanel(asset::plugin(pluginInstance, "res/Campi.svg")));
		// Alle Positionen (mm) kommen aus CampiLayout.hpp, das make_panel_campi.py
		// zusammen mit dem Panel schreibt - Aenderungen nur dort vornehmen.
		namespace L = CampiLayout;

		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		// LINK-Licht mittig unter dem Namen (wie Bianca), Beschriftung im SVG
		addChild(createLightCentered<SmallLight<GreenLight>>(mm2px(Vec(L::LINK_LIGHT_X, L::LINK_Y)), module, Campi::LINK_LIGHT));

		// Zwei Spalten: links die ODD-Baender, rechts die EVEN-Baender
		// (Schachbrett wie bei Partita). Zeilen in Bandreihenfolge:
		// A B / C D / E F / G H / I J.

		// Regler: ATTACK links, RELEASE rechts
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(L::COL_ODD, L::KNOB_Y)), module, Campi::ATTACK_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(L::COL_EVEN, L::KNOB_Y)), module, Campi::RELEASE_PARAM));

		// Folger-Ausgaenge, 5 Zeilen (Platte im SVG)
		for (int b = 0; b < partita::NUM_BANDS; b++) {
			float x = partita::isOdd(b) ? L::COL_ODD : L::COL_EVEN;
			float y = L::OUT_Y0 + (b / 2) * L::OUT_STEP;
			addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(x, y)), module, Campi::ENV_OUTPUT + b));
		}

		// Bandbreite B-I: rechte Haelfte, eine Zeile je Band (Bandname im SVG,
		// Q-Regler, Q-CV).
		for (int i = 0; i < Campi::NUM_BW; i++) {
			float y = L::ROW_Y0 + i * L::ROW_STEP;
			addParam(createParamCentered<CampiBwKnob>(mm2px(Vec(L::KNOB_X, y)), module, Campi::BW_PARAM + i));
			addInput(createInputCentered<PJ301MPort>(mm2px(Vec(L::CV_X, y)), module, Campi::BW_CV_INPUT + i));
		}
	}

	// Pegelverhalten bei geaenderter Guete (Checkliste nach Faustregel)
	void appendContextMenu(Menu* menu) override {
		Campi* m = mod;
		if (!m)
			return;
		menu->addChild(new MenuSeparator);
		static const char* names[partita::NUM_PEAK_MODES] = {
			"Constant peak", "+3 dB per doubled Q (default)", "+6 dB per doubled Q (like the trimmer)"};
		menu->addChild(createSubmenuItem("Band peak level vs. Q", names[m->peakMode], [m](Menu* sub) {
			for (int i = 0; i < partita::NUM_PEAK_MODES; i++) {
				sub->addChild(createCheckMenuItem(names[i], "",
					[m, i]() { return m->peakMode == i; },
					[m, i]() { m->peakMode = i; }));
			}
		}));
	}
};

} // namespace

Model* modelCampi = createModel<Campi, CampiWidget>("Campi");
