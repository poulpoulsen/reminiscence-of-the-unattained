#include "SofonisbaTriggerExpander.hpp"

// Panel-Grafik kommt seit der SVG-Umstellung aus res/Amilcare.svg (erzeugt
// mit make_panel_amilcare.py): Grundflaeche, Rahmen, Ausgangsplatten und alle
// Beschriftungen. PanelBackground, PanelBorder und die NanoVG-PanelLabels
// sind damit entfallen; SvgPanel bringt seinen PanelBorder selbst mit.
//
// WICHTIG: Alle Positionen hier muessen mit make_panel_amilcare.py
// uebereinstimmen (COL_X, ROW_Y, LINK_X/LINK_Y). Wer hier eine Buchse
// verschiebt, muss das Skript mitziehen und das SVG neu erzeugen.


struct Marf248TriggerExpanderWidget : ModuleWidget {
	Marf248TriggerExpanderWidget(Marf248TriggerExpander* module) {
		setModule(module);
		// 42 HP, Breite kommt aus dem SVG (213,36 mm)
		setPanel(createPanel(asset::plugin(pluginInstance, "res/Amilcare.svg")));

		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		// Raster: 7 Spalten A-G im 27-mm-Abstand, symmetrisch um die Panelmitte
		// (106,68 mm), damit links und rechts gleich viel Rand bleibt.
		const float W = 42.f * 5.08f;
		const float pitch = 27.f;
		const float colA = W / 2.f - 3.f * pitch;   // 25,68 mm
		const float colB = colA + 1.f * pitch;
		const float colC = colA + 2.f * pitch;
		const float colD = colA + 3.f * pitch;
		const float colE = colA + 4.f * pitch;
		const float colF = colA + 5.f * pitch;
		const float colG = colA + 6.f * pitch;      // 187,68 mm

		// 7 Reihen im 15-mm-Abstand; die Ausgangsreihen 3 und 4 haben 16,5 mm,
		// damit ueber den Buchsen das Section-Band der dunklen Platten Platz hat.
		const float row1 = 20.f, row2 = 35.f, row3 = 51.5f, row4 = 68.f;
		const float row5 = 83.f, row6 = 98.f, row7 = 113.f;

		// LINK-Licht unter dem Modulnamen, Beschriftung steht im SVG rechts daneben
		addChild(createLightCentered<SmallLight<GreenLight>>(mm2px(Vec(W / 2.f - 3.f, 10.f)), module, Marf248TriggerExpander::LINK_LIGHT));

		auto in = [&](float x, float y, int id) {
			addInput(createInputCentered<PJ301MPort>(mm2px(Vec(x, y)), module, id));
		};
		auto out = [&](float x, float y, int id) {
			addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(x, y)), module, id));
		};

		// Reihe 1: Clear / Reset Values / Preset, Run Gate A/B, Adress-CV
		in(colA, row1, Marf248TriggerExpander::CLEAR_INPUT);
		in(colB, row1, Marf248TriggerExpander::RESET_VALUES_INPUT);
		in(colC, row1, Marf248TriggerExpander::PRESET_LOAD_POLY_INPUT);
		in(colD, row1, Marf248TriggerExpander::RUN_GATE_A_INPUT);
		in(colE, row1, Marf248TriggerExpander::RUN_GATE_B_INPUT);
		in(colF, row1, Marf248TriggerExpander::STAGE_ADDR_POLY_INPUT);

		// Reihe 2: Scale Major/Minor/Chromatic, Key CV, Range CV, Int/Ext
		in(colA, row2, Marf248TriggerExpander::SCALE_MAJOR_INPUT);
		in(colB, row2, Marf248TriggerExpander::SCALE_MINOR_INPUT);
		in(colC, row2, Marf248TriggerExpander::SCALE_CHROMATIC_INPUT);
		in(colD, row2, Marf248TriggerExpander::KEY_CV_INPUT);
		in(colE, row2, Marf248TriggerExpander::STAGE_RANGE_POLY_INPUT);
		in(colF, row2, Marf248TriggerExpander::STAGE_ADDR_INTEXT_POLY_INPUT);

		// Reihe 3: Start/End of Cycle A/B (Ausgaenge auf dunkler Platte),
		// Quantized Glide, Continuous, End of Stage A
		out(colA, row3, Marf248TriggerExpander::START_CYCLE_A_OUTPUT);
		out(colB, row3, Marf248TriggerExpander::END_CYCLE_A_OUTPUT);
		out(colC, row3, Marf248TriggerExpander::START_CYCLE_B_OUTPUT);
		out(colD, row3, Marf248TriggerExpander::END_CYCLE_B_OUTPUT);
		in(colE, row3, Marf248TriggerExpander::STAGE_QUANTGLIDE_POLY_INPUT);
		in(colF, row3, Marf248TriggerExpander::STAGE_ADDR_CONTINUOUS_POLY_INPUT);
		out(colG, row3, Marf248TriggerExpander::EOS_A_OUTPUT);

		// Reihe 4: Strobe A/B, Address Recall A/B, Volt Ext CH, Freeze, End of Stage B
		in(colA, row4, Marf248TriggerExpander::STROBE_A_INPUT);
		in(colB, row4, Marf248TriggerExpander::STROBE_B_INPUT);
		in(colC, row4, Marf248TriggerExpander::ADDR_RECALL_A_POLY_INPUT);
		in(colD, row4, Marf248TriggerExpander::ADDR_RECALL_B_POLY_INPUT);
		in(colE, row4, Marf248TriggerExpander::STAGE_VOLTEXT_CH_POLY_INPUT);
		in(colF, row4, Marf248TriggerExpander::STAGE_ADDR_FREEZE_POLY_INPUT);
		out(colG, row4, Marf248TriggerExpander::EOS_B_OUTPUT);

		// Reihe 5: Advance A/B, Skip/First/Last, Ratchet Offset
		in(colA, row5, Marf248TriggerExpander::ADVANCE_A_INPUT);
		in(colB, row5, Marf248TriggerExpander::ADVANCE_B_INPUT);
		in(colC, row5, Marf248TriggerExpander::STAGE_SKIP_POLY_INPUT);
		in(colD, row5, Marf248TriggerExpander::STAGE_FIRST_POLY_INPUT);
		in(colE, row5, Marf248TriggerExpander::STAGE_LAST_POLY_INPUT);
		in(colF, row5, Marf248TriggerExpander::STAGE_RATCHET_OFFSET_POLY_INPUT);

		// Reihe 6: Stop/Sustain/Enable/Pulse1/Pulse2, Ratchet
		in(colA, row6, Marf248TriggerExpander::STAGE_STOP_POLY_INPUT);
		in(colB, row6, Marf248TriggerExpander::STAGE_SUSTAIN_POLY_INPUT);
		in(colC, row6, Marf248TriggerExpander::STAGE_ENABLE_POLY_INPUT);
		in(colD, row6, Marf248TriggerExpander::STAGE_PULSE1_POLY_INPUT);
		in(colE, row6, Marf248TriggerExpander::STAGE_PULSE2_POLY_INPUT);
		in(colF, row6, Marf248TriggerExpander::STAGE_RATCHET_POLY_INPUT);

		// Reihe 7: Slope/Mute, Address Store A/B, Time Ext CH, Ratchet Count
		in(colA, row7, Marf248TriggerExpander::STAGE_SLOPE_POLY_INPUT);
		in(colB, row7, Marf248TriggerExpander::STAGE_MUTE_POLY_INPUT);
		in(colC, row7, Marf248TriggerExpander::ADDR_STORE_A_POLY_INPUT);
		in(colD, row7, Marf248TriggerExpander::ADDR_STORE_B_POLY_INPUT);
		in(colE, row7, Marf248TriggerExpander::STAGE_TIMEEXT_CH_POLY_INPUT);
		in(colF, row7, Marf248TriggerExpander::STAGE_RATCHET_COUNT_POLY_INPUT);
	}
};


Model* modelMarf248TriggerExpander = createModel<Marf248TriggerExpander, Marf248TriggerExpanderWidget>("Marf248TriggerExpander");
