#include "SofonisbaLoopExpander.hpp"
#include "RitornelloLayout.hpp"

// Panel-Hintergrund: res/SofonisbaLoopExpander.svg, erzeugt mit
// make_panel_loopexpander.py (Rahmen, Platten, alle Beschriftungen). Hier
// werden nur noch Buchsen, LINK-Licht und die Ziffernanzeigen gesetzt. Alle
// Positionen stehen identisch im Skript - aendert sich hier eine, dort
// mitziehen (und umgekehrt).

// Ziffernanzeige je Section (Muster TempoBpmDisplay aus Sofonisba.cpp: reines
// Text-Widget ohne Interaktion, Outline-Trick, gleiche Amber-Farbe). Liest nur
// restShown/blinkTimer vom Modul (beschrieben von Marf248::process()):
//   blinkTimer > 0   -> blinkende "0" (Austritt gerade erfolgt,
//                       LOOP_BLINK_SECONDS lang)
//   restShown > 0    -> Ziffer 1..10 (verbleibende Durchlaeufe der innersten
//                       Schleife, wie LOOP_REST_x_OUTPUT)
//   sonst            -> "-" (keine Schleife / endlos / Pendulum)
// Der Strich wird als Rechteck gezeichnet statt als Textzeichen, damit er nicht
// von einem Glyph in der Schrift abhaengt. module bleibt im Rack-Browser-
// Vorschaubild nullptr - dann steht dort eine 3 als Platzhalter.
struct LoopRestDisplay : TransparentWidget {
	Marf248LoopExpander* module = nullptr;
	int section = 0; // 0 = Section A, 1 = Section B

	void draw(const DrawArgs& args) override {
		nvgBeginPath(args.vg);
		nvgRoundedRect(args.vg, 0.5f, 0.5f, box.size.x - 1.f, box.size.y - 1.f, 1.5f);
		nvgFillColor(args.vg, nvgRGB(40, 40, 44));
		nvgFill(args.vg);
		nvgStrokeColor(args.vg, nvgRGBA(90, 90, 100, 200));
		nvgStrokeWidth(args.vg, 1.f);
		nvgStroke(args.vg);

		int digit = 3; // Platzhalter im Browser
		if (module) {
			if (module->blinkTimer[section] > 0.f) {
				// Echtes Blinken: LOOP_BLINK_PERIOD an, LOOP_BLINK_PERIOD aus, ...
				// beginnend und endend mit "an" (bei 0,5 s / 0,1 s: an aus an
				// aus an). Die "aus"-Phasen zeigen nur den Rahmen.
				float elapsed = LOOP_BLINK_SECONDS - module->blinkTimer[section];
				bool on = ((int) (elapsed / LOOP_BLINK_PERIOD) % 2) == 0;
				if (!on) {
					return;
				}
				digit = 0;
			}
			else {
				digit = module->restShown[section];
				if (digit < 0) digit = 0;
				if (digit > 10) digit = 10;
				if (digit == 0) digit = -1; // Strich
			}
		}

		float cx = box.size.x / 2.f;
		float cy = box.size.y / 2.f;

		if (digit < 0) {
			float w = 14.f;
			float h = 2.6f;
			nvgBeginPath(args.vg);
			nvgRect(args.vg, cx - w / 2.f - 0.8f, cy - h / 2.f - 0.8f, w + 1.6f, h + 1.6f);
			nvgFillColor(args.vg, nvgRGB(20, 20, 20));
			nvgFill(args.vg);
			nvgBeginPath(args.vg);
			nvgRect(args.vg, cx - w / 2.f, cy - h / 2.f, w, h);
			nvgFillColor(args.vg, nvgRGB(235, 170, 60));
			nvgFill(args.vg);
			return;
		}

		std::shared_ptr<Font> font = APP->window->loadFont(asset::system("res/fonts/ShareTechMono-Regular.ttf"));
		if (!font || !font->handle) {
			return;
		}
		std::string text = string::f("%d", digit);
		nvgFontFaceId(args.vg, font->handle);
		nvgFontSize(args.vg, 24.f);
		nvgTextAlign(args.vg, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);

		nvgFillColor(args.vg, nvgRGB(20, 20, 20));
		nvgText(args.vg, cx - 0.8f, cy, text.c_str(), NULL);
		nvgText(args.vg, cx + 0.8f, cy, text.c_str(), NULL);
		nvgText(args.vg, cx, cy - 0.8f, text.c_str(), NULL);
		nvgText(args.vg, cx, cy + 0.8f, text.c_str(), NULL);

		nvgFillColor(args.vg, nvgRGB(235, 170, 60));
		nvgText(args.vg, cx, cy, text.c_str(), NULL);
	}
};


struct Marf248LoopExpanderWidget : ModuleWidget {
	Marf248LoopExpanderWidget(Marf248LoopExpander* module) {
		setModule(module);
		// Setzt auch box.size (12 HP) aus der SVG-Groesse.
		setPanel(createPanel(asset::plugin(pluginInstance, "res/SofonisbaLoopExpander.svg")));

		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		// Alle Positionen (mm) kommen aus RitornelloLayout.hpp, das
		// make_panel_loopexpander.py zusammen mit dem Panel schreibt -
		// Aenderungen nur dort vornehmen. Zwei Spalten im 27-mm-Pitch wie
		// Amilcare, symmetrisch um die Panelmitte.
		namespace L = RitornelloLayout;

		// LINK-Licht unter dem Modulnamen (Wort "LINK" steht im SVG rechts daneben).
		addChild(createLightCentered<SmallLight<GreenLight>>(mm2px(Vec(L::LINK_LIGHT_X, L::Y_LINK)), module, Marf248LoopExpander::LINK_LIGHT));

		// Ziffernanzeige je Section im hellen Section-Feld.
		for (int s = 0; s < 2; s++) {
			LoopRestDisplay* disp = new LoopRestDisplay;
			disp->box.size = mm2px(Vec(L::DISP_W, L::DISP_H));
			disp->box.pos = mm2px(Vec(s == 0 ? L::COL_A : L::COL_B, L::Y_DISP)).minus(disp->box.size.div(2));
			disp->module = module;
			disp->section = s;
			addChild(disp);
		}

		// Dunkle Ausgangsplatte je Section: Rest-CV, Austrittsimpuls,
		// Gesamtschleife fertig.
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(L::COL_A, L::Y_REST)), module, Marf248LoopExpander::LOOP_REST_A_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(L::COL_B, L::Y_REST)), module, Marf248LoopExpander::LOOP_REST_B_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(L::COL_A, L::Y_EXIT)), module, Marf248LoopExpander::LOOP_EXIT_A_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(L::COL_B, L::Y_EXIT)), module, Marf248LoopExpander::LOOP_EXIT_B_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(L::COL_A, L::Y_DONE)), module, Marf248LoopExpander::LOOP_DONE_A_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(L::COL_B, L::Y_DONE)), module, Marf248LoopExpander::LOOP_DONE_B_OUTPUT));

		// Konfigurationsfeld (gilt fuer beide Sections): Begin/End als Paar,
		// Count mittig darunter.
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(L::COL_A, L::Y_BEGIN_END)), module, Marf248LoopExpander::LOOP_BEGIN_POLY_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(L::COL_B, L::Y_BEGIN_END)), module, Marf248LoopExpander::LOOP_END_POLY_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(L::CX, L::Y_COUNT)), module, Marf248LoopExpander::LOOP_COUNT_POLY_INPUT));
	}

	void appendContextMenu(Menu* menu) override {
		Marf248LoopExpander* m = dynamic_cast<Marf248LoopExpander*>(module);
		if (!m)
			return;
		menu->addChild(new MenuSeparator);
		menu->addChild(createSubmenuItem("Count channel", m->countAtBegin ? "Begin stage" : "End stage", [m](Menu* sub) {
			sub->addChild(createCheckMenuItem("Begin stage (End can move freely, mono = all loops)", "",
				[m]() { return m->countAtBegin; },
				[m]() { m->countAtBegin = true; }));
			sub->addChild(createCheckMenuItem("End stage", "",
				[m]() { return !m->countAtBegin; },
				[m]() { m->countAtBegin = false; }));
		}));
	}
};


Model* modelMarf248LoopExpander = createModel<Marf248LoopExpander, Marf248LoopExpanderWidget>("Marf248LoopExpander");
