#include "SofonisbaTriggerExpander.hpp"
#include "AmilcareLayout.hpp"

// Panel-Grafik kommt seit der SVG-Umstellung aus res/Amilcare.svg (erzeugt
// mit make_panel_amilcare.py): Grundflaeche, Rahmen, Ausgangsplatten und alle
// Beschriftungen. PanelBackground, PanelBorder und die NanoVG-PanelLabels
// sind damit entfallen; SvgPanel bringt seinen PanelBorder selbst mit.
//
// Alle Positionen (mm) kommen aus AmilcareLayout.hpp, das dasselbe Skript
// schreibt. Eine Buchse verschieben: Wert im Skript aendern, Skript
// ausfuehren, neu kompilieren.


struct Marf248TriggerExpanderWidget : ModuleWidget {
	Marf248TriggerExpanderWidget(Marf248TriggerExpander* module) {
		setModule(module);
		// 42 HP, Breite kommt aus dem SVG (213,36 mm)
		setPanel(createPanel(asset::plugin(pluginInstance, "res/Amilcare.svg")));

		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		// Raster: 7 Spalten A-G, symmetrisch um die Panelmitte, 7 Reihen.
		namespace L = AmilcareLayout;
		enum { A, B, C, D, E, F, G };

		// LINK-Licht unter dem Modulnamen, Beschriftung steht im SVG rechts daneben
		addChild(createLightCentered<SmallLight<GreenLight>>(mm2px(Vec(L::LINK_X, L::LINK_Y)), module, Marf248TriggerExpander::LINK_LIGHT));

		auto in = [&](float x, float y, int id) {
			addInput(createInputCentered<PJ301MPort>(mm2px(Vec(x, y)), module, id));
		};
		auto out = [&](float x, float y, int id) {
			addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(x, y)), module, id));
		};

		// Reihe 1: Clear / Reset Values / Preset, Run Gate A/B, Adress-CV
		in(L::COL_X[A], L::ROW_Y[0], Marf248TriggerExpander::CLEAR_INPUT);
		in(L::COL_X[B], L::ROW_Y[0], Marf248TriggerExpander::RESET_VALUES_INPUT);
		in(L::COL_X[C], L::ROW_Y[0], Marf248TriggerExpander::PRESET_LOAD_POLY_INPUT);
		in(L::COL_X[D], L::ROW_Y[0], Marf248TriggerExpander::RUN_GATE_A_INPUT);
		in(L::COL_X[E], L::ROW_Y[0], Marf248TriggerExpander::RUN_GATE_B_INPUT);
		in(L::COL_X[F], L::ROW_Y[0], Marf248TriggerExpander::STAGE_ADDR_POLY_INPUT);

		// Reihe 2: Scale Major/Minor/Chromatic, Key CV, Range CV, Int/Ext
		in(L::COL_X[A], L::ROW_Y[1], Marf248TriggerExpander::SCALE_MAJOR_INPUT);
		in(L::COL_X[B], L::ROW_Y[1], Marf248TriggerExpander::SCALE_MINOR_INPUT);
		in(L::COL_X[C], L::ROW_Y[1], Marf248TriggerExpander::SCALE_CHROMATIC_INPUT);
		in(L::COL_X[D], L::ROW_Y[1], Marf248TriggerExpander::KEY_CV_INPUT);
		in(L::COL_X[E], L::ROW_Y[1], Marf248TriggerExpander::STAGE_RANGE_POLY_INPUT);
		in(L::COL_X[F], L::ROW_Y[1], Marf248TriggerExpander::STAGE_ADDR_INTEXT_POLY_INPUT);

		// Reihe 3: Start/End of Cycle A/B (Ausgaenge auf dunkler Platte),
		// Quantized Glide, Continuous, End of Stage A
		out(L::COL_X[A], L::ROW_Y[2], Marf248TriggerExpander::START_CYCLE_A_OUTPUT);
		out(L::COL_X[B], L::ROW_Y[2], Marf248TriggerExpander::END_CYCLE_A_OUTPUT);
		out(L::COL_X[C], L::ROW_Y[2], Marf248TriggerExpander::START_CYCLE_B_OUTPUT);
		out(L::COL_X[D], L::ROW_Y[2], Marf248TriggerExpander::END_CYCLE_B_OUTPUT);
		in(L::COL_X[E], L::ROW_Y[2], Marf248TriggerExpander::STAGE_QUANTGLIDE_POLY_INPUT);
		in(L::COL_X[F], L::ROW_Y[2], Marf248TriggerExpander::STAGE_ADDR_CONTINUOUS_POLY_INPUT);
		out(L::COL_X[G], L::ROW_Y[2], Marf248TriggerExpander::EOS_A_OUTPUT);

		// Reihe 4: Strobe A/B, Address Recall A/B, Volt Ext CH, Freeze, End of Stage B
		in(L::COL_X[A], L::ROW_Y[3], Marf248TriggerExpander::STROBE_A_INPUT);
		in(L::COL_X[B], L::ROW_Y[3], Marf248TriggerExpander::STROBE_B_INPUT);
		in(L::COL_X[C], L::ROW_Y[3], Marf248TriggerExpander::ADDR_RECALL_A_POLY_INPUT);
		in(L::COL_X[D], L::ROW_Y[3], Marf248TriggerExpander::ADDR_RECALL_B_POLY_INPUT);
		in(L::COL_X[E], L::ROW_Y[3], Marf248TriggerExpander::STAGE_VOLTEXT_CH_POLY_INPUT);
		in(L::COL_X[F], L::ROW_Y[3], Marf248TriggerExpander::STAGE_ADDR_FREEZE_POLY_INPUT);
		out(L::COL_X[G], L::ROW_Y[3], Marf248TriggerExpander::EOS_B_OUTPUT);

		// Reihe 5: Advance A/B, Skip/First/Last, Ratchet Offset
		in(L::COL_X[A], L::ROW_Y[4], Marf248TriggerExpander::ADVANCE_A_INPUT);
		in(L::COL_X[B], L::ROW_Y[4], Marf248TriggerExpander::ADVANCE_B_INPUT);
		in(L::COL_X[C], L::ROW_Y[4], Marf248TriggerExpander::STAGE_SKIP_POLY_INPUT);
		in(L::COL_X[D], L::ROW_Y[4], Marf248TriggerExpander::STAGE_FIRST_POLY_INPUT);
		in(L::COL_X[E], L::ROW_Y[4], Marf248TriggerExpander::STAGE_LAST_POLY_INPUT);
		in(L::COL_X[F], L::ROW_Y[4], Marf248TriggerExpander::STAGE_RATCHET_OFFSET_POLY_INPUT);

		// Reihe 6: Stop/Sustain/Enable/Pulse1/Pulse2, Ratchet
		in(L::COL_X[A], L::ROW_Y[5], Marf248TriggerExpander::STAGE_STOP_POLY_INPUT);
		in(L::COL_X[B], L::ROW_Y[5], Marf248TriggerExpander::STAGE_SUSTAIN_POLY_INPUT);
		in(L::COL_X[C], L::ROW_Y[5], Marf248TriggerExpander::STAGE_ENABLE_POLY_INPUT);
		in(L::COL_X[D], L::ROW_Y[5], Marf248TriggerExpander::STAGE_PULSE1_POLY_INPUT);
		in(L::COL_X[E], L::ROW_Y[5], Marf248TriggerExpander::STAGE_PULSE2_POLY_INPUT);
		in(L::COL_X[F], L::ROW_Y[5], Marf248TriggerExpander::STAGE_RATCHET_POLY_INPUT);

		// Reihe 7: Slope/Mute, Address Store A/B, Time Ext CH, Ratchet Count
		in(L::COL_X[A], L::ROW_Y[6], Marf248TriggerExpander::STAGE_SLOPE_POLY_INPUT);
		in(L::COL_X[B], L::ROW_Y[6], Marf248TriggerExpander::STAGE_MUTE_POLY_INPUT);
		in(L::COL_X[C], L::ROW_Y[6], Marf248TriggerExpander::ADDR_STORE_A_POLY_INPUT);
		in(L::COL_X[D], L::ROW_Y[6], Marf248TriggerExpander::ADDR_STORE_B_POLY_INPUT);
		in(L::COL_X[E], L::ROW_Y[6], Marf248TriggerExpander::STAGE_TIMEEXT_CH_POLY_INPUT);
		in(L::COL_X[F], L::ROW_Y[6], Marf248TriggerExpander::STAGE_RATCHET_COUNT_POLY_INPUT);
	}
};


Model* modelMarf248TriggerExpander = createModel<Marf248TriggerExpander, Marf248TriggerExpanderWidget>("Marf248TriggerExpander");
