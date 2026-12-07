#include "Campi.hpp"
#include "PanelLabel.hpp"

// Panel von Campi (Expander fuer Partita, Logik siehe Campi.hpp).
// Widgets im anonymen Namespace (interne Bindung, siehe Minerva.cpp/Partita.cpp),
// nur das Model ist exportiert.

namespace {

struct CampiPanelBackground : Widget {
	NVGcolor color = nvgRGB(228, 228, 226);

	void draw(const DrawArgs& args) override {
		nvgBeginPath(args.vg);
		nvgRect(args.vg, 0.f, 0.f, box.size.x, box.size.y);
		nvgFillColor(args.vg, color);
		nvgFill(args.vg);
	}
};

// Dekorativer Rahmen (wie bei Partita), faengt keine Maus-Events ab.
struct CampiFrame : TransparentWidget {
	NVGcolor color = nvgRGB(120, 120, 120);

	void draw(const DrawArgs& args) override {
		nvgBeginPath(args.vg);
		nvgRoundedRect(args.vg, 0.5f, 0.5f, box.size.x - 1.f, box.size.y - 1.f, 3.f);
		nvgStrokeColor(args.vg, color);
		nvgStrokeWidth(args.vg, 1.f);
		nvgStroke(args.vg);
	}
};

// Dunkle Platte hinter den Ausgaengen (wie bei Partita/Europa/Asdrubale).
struct CampiOutPlate : TransparentWidget {
	void draw(const DrawArgs& args) override {
		nvgBeginPath(args.vg);
		nvgRoundedRect(args.vg, 0.f, 0.f, box.size.x, box.size.y, 2.f);
		nvgFillColor(args.vg, nvgRGB(60, 60, 64));
		nvgFill(args.vg);
	}
};

struct CampiWidget : ModuleWidget {
	void addLabel(Vec posMM, const std::string& text, NVGcolor color) {
		addChild(new PanelLabel(posMM, text, color));
	}

	void addFrame(Vec posMM, Vec sizeMM) {
		CampiFrame* f = new CampiFrame;
		f->box.pos = mm2px(posMM);
		f->box.size = mm2px(sizeMM);
		addChild(f);
	}

	CampiWidget(Campi* module) {
		setModule(module);

		const float HP = 8.f;
		box.size = Vec(HP * RACK_GRID_WIDTH, RACK_GRID_HEIGHT);
		const float W_MM = 40.64f; // 8 HP
		const float CX = W_MM / 2.f;

		CampiPanelBackground* panelBg = new CampiPanelBackground;
		panelBg->box.size = box.size;
		addChild(panelBg);

		PanelBorder* panelBorder = new PanelBorder;
		panelBorder->box.size = box.size;
		addChild(panelBorder);

		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		addChild(new PanelLabel(Vec(CX, 3.5f), "CAMPI", COLOR_SYSTEM, 13.f));
		addChild(new PanelLabel(Vec(CX, 9.2f), "BAND FOLLOWER", COLOR_SYSTEM, 6.f));

		// LINK-Licht unter dem Namen (wie Bianca)
		addChild(createLightCentered<SmallLight<GreenLight>>(mm2px(Vec(CX - 4.f, 15.f)), module, Campi::LINK_LIGHT));
		addChild(new PanelLabel(Vec(CX - 1.5f, 15.f), "LINK", COLOR_STAGEMOD, 7.f, NVG_ALIGN_LEFT | NVG_ALIGN_MIDDLE));

		// Zwei Spalten: links die ODD-Baender (Farbe Section A), rechts die
		// EVEN-Baender (Farbe Section B) - Schachbrett wie bei Partita. Zeilen
		// in Bandreihenfolge: A B / C D / E F / G H / I J.
		const float colOdd = CX - 9.f, colEven = CX + 9.f;

		// Regler: ATTACK links, RELEASE rechts
		const float knobY = 27.f;
		addFrame(Vec(2.5f, 19.f), Vec(W_MM - 5.f, 19.5f));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(colOdd, knobY)), module, Campi::ATTACK_PARAM));
		addLabel(Vec(colOdd, knobY + 5.8f), "ATTACK", COLOR_SYSTEM);
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(colEven, knobY)), module, Campi::RELEASE_PARAM));
		addLabel(Vec(colEven, knobY + 5.8f), "RELEASE", COLOR_SYSTEM);

		// Folger-Ausgaenge, 5 Zeilen im 14,5-mm-Raster
		const char* names[partita::NUM_BANDS] = {
			"A 100", "B 200", "C 350", "D 500", "E 700", "F 1k", "G 1k4", "H 2k", "I 3k2", "J 7k"};
		// Rahmen 42..122 mm, Titel innerhalb oben (Schrift 8 wie die
		// Rahmentitel von Partita), darunter Platte und Buchsen.
		const float outY0 = 52.5f, stepY = 14.5f;
		addFrame(Vec(2.5f, 42.f), Vec(W_MM - 5.f, 80.f));
		addChild(new PanelLabel(Vec(CX, 43.5f), "ENVELOPE OUT", COLOR_SYSTEM, 8.f, NVG_ALIGN_CENTER | NVG_ALIGN_TOP));
		// Ausgaenge auf dunkler Platte, helle Beschriftung in aufgehellten
		// Sektionsfarben (gleiche Werte wie ODD/EVEN bei Partita).
		CampiOutPlate* plate = new CampiOutPlate;
		plate->box.pos = mm2px(Vec(4.5f, 47.f));
		plate->box.size = mm2px(Vec(W_MM - 9.f, 72.5f));
		addChild(plate);
		const NVGcolor COL_OUT_A = nvgRGB(120, 175, 240);
		const NVGcolor COL_OUT_B = nvgRGB(245, 170, 90);
		for (int b = 0; b < partita::NUM_BANDS; b++) {
			bool odd = partita::isOdd(b);
			float x = odd ? colOdd : colEven;
			float y = outY0 + (b / 2) * stepY;
			addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(x, y)), module, Campi::ENV_OUTPUT + b));
			addLabel(Vec(x, y + 5.f), names[b], odd ? COL_OUT_A : COL_OUT_B);
		}
	}
};

} // namespace

Model* modelCampi = createModel<Campi, CampiWidget>("Campi");
