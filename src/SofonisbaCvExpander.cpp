#include "SofonisbaCvExpander.hpp"

// Panel-Grafik kommt seit der SVG-Umstellung aus res/Bianca.svg (erzeugt mit
// make_panel_bianca.py): Grundflaeche, Rahmen, Ausgangsfelder und alle
// Beschriftungen. PanelBackground, PanelBorder und die NanoVG-PanelLabels
// sind damit entfallen; SvgPanel bringt seinen PanelBorder selbst mit.
//
// WICHTIG: Alle Positionen hier muessen mit make_panel_bianca.py
// uebereinstimmen (COL_*, ROW_*, LINK_X/LINK_Y). Wer hier ein Bauteil
// verschiebt, muss das Skript mitziehen und das SVG neu erzeugen.


struct Marf248CvExpanderWidget : ModuleWidget {
	Marf248CvExpanderWidget(Marf248CvExpander* module) {
		setModule(module);
		// 12 HP, Breite kommt aus dem SVG (60,96 mm)
		setPanel(createPanel(asset::plugin(pluginInstance, "res/Bianca.svg")));

		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		// Zwei Spalten TIME / CURVE symmetrisch um die Panelmitte (30,48 mm)
		const float colCenter = 12.f * 5.08f / 2.f;
		const float colTime = colCenter - 15.f;
		const float colCurve = colCenter + 15.f;

		// Reihen: TIME/CURVE (CV, Attenuverter, Offset/Bias), RATCHET WARP, GATE A/B
		const float rowCv = 23.f, rowAtten = 40.5f, rowOffset = 58.f;
		const float rowWarp = 85.f;
		const float rowGate = 110.f;

		// LINK-Licht unter dem Modulnamen, zwischen den Ueberschriften TIME und CURVE
		addChild(createLightCentered<SmallLight<GreenLight>>(mm2px(Vec(colCenter - 3.f, 10.f)), module, Marf248CvExpander::LINK_LIGHT));

		// TIME: CV, Attenuverter, Offset
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(colTime, rowCv)), module, Marf248CvExpander::STAGE_TIME_CV_INPUT));
		addParam(createParamCentered<Trimpot>(mm2px(Vec(colTime, rowAtten)), module, Marf248CvExpander::TIME_CV_ATTEN_PARAM));
		addParam(createParamCentered<Trimpot>(mm2px(Vec(colTime, rowOffset)), module, Marf248CvExpander::TIME_CV_OFFSET_PARAM));

		// CURVE: CV, Attenuverter, globaler Bias (bewusst groesserer Knopf)
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(colCurve, rowCv)), module, Marf248CvExpander::CURVE_CV_INPUT));
		addParam(createParamCentered<Trimpot>(mm2px(Vec(colCurve, rowAtten)), module, Marf248CvExpander::CURVE_CV_ATTEN_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(colCurve, rowOffset)), module, Marf248CvExpander::CURVE_GLOBAL_PARAM));

		// RATCHET WARP in einer Reihe: CV unter TIME, Attenuverter mittig,
		// Blend (globaler Bias) unter CURVE
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(colTime, rowWarp)), module, Marf248CvExpander::WARP_CV_INPUT));
		addParam(createParamCentered<Trimpot>(mm2px(Vec(colCenter, rowWarp)), module, Marf248CvExpander::WARP_CV_ATTEN_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(colCurve, rowWarp)), module, Marf248CvExpander::WARP_GLOBAL_PARAM));

		// GATE A / GATE B nebeneinander auf dunklen Ausgangsfeldern
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(colTime, rowGate)), module, Marf248CvExpander::GATE_A_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(colCurve, rowGate)), module, Marf248CvExpander::GATE_B_OUTPUT));
	}

	void appendContextMenu(Menu* menu) override {
		Marf248CvExpander* module = dynamic_cast<Marf248CvExpander*>(this->module);
		if (!module)
			return;

		menu->addChild(new MenuSeparator);
		menu->addChild(createBoolPtrMenuItem("Retrigger-Luecke bei Stage-Wiedereintritt (~5ms)", "", &module->regateGapEnabled));
	}
};


Model* modelMarf248CvExpander = createModel<Marf248CvExpander, Marf248CvExpanderWidget>("Marf248CvExpander");
