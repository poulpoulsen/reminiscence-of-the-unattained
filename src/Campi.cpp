#include "Campi.hpp"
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
		const float FULL_MM = 81.28f; // 16 HP
		const float W_MM = 40.64f;    // linke Haelfte (bisheriges 8-HP-Panel)
		const float CX = W_MM / 2.f;

		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		// LINK-Licht mittig unter dem Namen (wie Bianca), Beschriftung im SVG
		addChild(createLightCentered<SmallLight<GreenLight>>(mm2px(Vec(FULL_MM / 2.f - 4.f, 15.f)), module, Campi::LINK_LIGHT));

		// Zwei Spalten: links die ODD-Baender, rechts die EVEN-Baender
		// (Schachbrett wie bei Partita). Zeilen in Bandreihenfolge:
		// A B / C D / E F / G H / I J.
		const float colOdd = CX - 9.f, colEven = CX + 9.f;

		// Regler: ATTACK links, RELEASE rechts
		const float knobY = 27.f;
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(colOdd, knobY)), module, Campi::ATTACK_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(colEven, knobY)), module, Campi::RELEASE_PARAM));

		// Folger-Ausgaenge, 5 Zeilen im 14,5-mm-Raster (Platte im SVG)
		const float outY0 = 52.5f, stepY = 14.5f;
		for (int b = 0; b < partita::NUM_BANDS; b++) {
			float x = partita::isOdd(b) ? colOdd : colEven;
			float y = outY0 + (b / 2) * stepY;
			addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(x, y)), module, Campi::ENV_OUTPUT + b));
		}

		// Bandbreite B-I: rechte Haelfte, eine Zeile je Band (Bandname im SVG,
		// Q-Regler, Q-CV), Zeilen im 11,5-mm-Raster.
		const float bx0 = W_MM + 0.5f, bw = FULL_MM - 2.5f - bx0;
		const float knobX = bx0 + 19.f, cvX = bx0 + bw - 8.f;
		const float rowY0 = 33.5f, rowStep = 11.5f;
		for (int i = 0; i < Campi::NUM_BW; i++) {
			float y = rowY0 + i * rowStep;
			addParam(createParamCentered<CampiBwKnob>(mm2px(Vec(knobX, y)), module, Campi::BW_PARAM + i));
			addInput(createInputCentered<PJ301MPort>(mm2px(Vec(cvX, y)), module, Campi::BW_CV_INPUT + i));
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
