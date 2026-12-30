#include "SofonisbaCvExpander.hpp"
#include "BiancaLayout.hpp"

// Panel-Grafik kommt seit der SVG-Umstellung aus res/Bianca.svg (erzeugt mit
// make_panel_bianca.py): Grundflaeche, Rahmen, Ausgangsfelder und alle
// Beschriftungen. PanelBackground, PanelBorder und die NanoVG-PanelLabels
// sind damit entfallen; SvgPanel bringt seinen PanelBorder selbst mit.
//
// Alle Positionen (mm) kommen aus BiancaLayout.hpp, das dasselbe Skript
// schreibt. Ein Bauteil verschieben: Wert im Skript aendern, Skript
// ausfuehren, neu kompilieren.


struct Marf248CvExpanderWidget : ModuleWidget {
	Marf248CvExpanderWidget(Marf248CvExpander* module) {
		setModule(module);
		// 16 HP, Breite kommt aus dem SVG (81,28 mm)
		setPanel(createPanel(asset::plugin(pluginInstance, "res/Bianca.svg")));

		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		// Drei Spalten TIME / CURVE / GATE LENGTH; Reihen: CV, Attenuverter,
		// Offset/Bias bzw. Laenge A und B, darunter RATCHET WARP, GATE/PHASOR je Section
		namespace L = BiancaLayout;

		// LINK-Licht unter dem Modulnamen, zwischen den Ueberschriften TIME und CURVE
		addChild(createLightCentered<SmallLight<GreenLight>>(mm2px(Vec(L::LINK_X, L::LINK_Y)), module, Marf248CvExpander::LINK_LIGHT));

		// TIME: CV, Attenuverter, Offset
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(L::COL_TIME, L::ROW_CV)), module, Marf248CvExpander::STAGE_TIME_CV_INPUT));
		addParam(createParamCentered<Trimpot>(mm2px(Vec(L::COL_TIME, L::ROW_ATTEN)), module, Marf248CvExpander::TIME_CV_ATTEN_PARAM));
		addParam(createParamCentered<Trimpot>(mm2px(Vec(L::COL_TIME, L::ROW_OFFSET)), module, Marf248CvExpander::TIME_CV_OFFSET_PARAM));

		// CURVE: CV, Attenuverter, globaler Bias (bewusst groesserer Knopf)
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(L::COL_CURVE, L::ROW_CV)), module, Marf248CvExpander::CURVE_CV_INPUT));
		addParam(createParamCentered<Trimpot>(mm2px(Vec(L::COL_CURVE, L::ROW_ATTEN)), module, Marf248CvExpander::CURVE_CV_ATTEN_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(L::COL_CURVE, L::ROW_OFFSET)), module, Marf248CvExpander::CURVE_GLOBAL_PARAM));

		// GATE LENGTH: CV, Attenuverter und Regler, links A, rechts B
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(L::COL_LEN_A, L::ROW_CV)), module, Marf248CvExpander::GATE_LEN_CV_A_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(L::COL_LEN_B, L::ROW_CV)), module, Marf248CvExpander::GATE_LEN_CV_B_INPUT));
		addParam(createParamCentered<Trimpot>(mm2px(Vec(L::COL_LEN_A, L::ROW_ATTEN)), module, Marf248CvExpander::GATE_LEN_CV_ATTEN_A_PARAM));
		addParam(createParamCentered<Trimpot>(mm2px(Vec(L::COL_LEN_B, L::ROW_ATTEN)), module, Marf248CvExpander::GATE_LEN_CV_ATTEN_B_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(mm2px(Vec(L::COL_LEN_A, L::ROW_OFFSET)), module, Marf248CvExpander::GATE_LEN_A_PARAM));
		addParam(createParamCentered<RoundSmallBlackKnob>(mm2px(Vec(L::COL_LEN_B, L::ROW_OFFSET)), module, Marf248CvExpander::GATE_LEN_B_PARAM));

		// RATCHET WARP in einer Reihe: CV unter TIME, Attenuverter mittig,
		// Blend (globaler Bias) unter GATE LENGTH
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(L::COL_TIME, L::ROW_WARP)), module, Marf248CvExpander::WARP_CV_INPUT));
		addParam(createParamCentered<Trimpot>(mm2px(Vec(L::COL_CURVE, L::ROW_WARP)), module, Marf248CvExpander::WARP_CV_ATTEN_PARAM));
		addParam(createParamCentered<RoundBlackKnob>(mm2px(Vec(L::COL_LEN, L::ROW_WARP)), module, Marf248CvExpander::WARP_GLOBAL_PARAM));

		// Je Section GATE und PHASOR nebeneinander auf dunklem Ausgangsfeld
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(L::COL_GATE_A, L::ROW_GATE)), module, Marf248CvExpander::GATE_A_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(L::COL_PHASOR_A, L::ROW_GATE)), module, Marf248CvExpander::PHASOR_A_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(L::COL_GATE_B, L::ROW_GATE)), module, Marf248CvExpander::GATE_B_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(L::COL_PHASOR_B, L::ROW_GATE)), module, Marf248CvExpander::PHASOR_B_OUTPUT));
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
