#pragma once
#include "plugin.hpp"
#include "Sofonisba.hpp"

// Ritornello (interner Name Marf248LoopExpander): Loop-Expander fuer
// Sofonisba/Lucia. Wie Amilcare/Bianca ein reiner Jack-Traeger ohne eigene
// DSP-Logik: die Schleifenlogik liegt in Afg (Marf248.hpp), die Anbindung in
// Marf248::process() (liest die Eingaenge hier direkt, schreibt Ausgaenge und
// Anzeigezustand direkt hierher - Begruendung "kein Message-Passing" siehe
// Marf248TriggerExpander.hpp). modelMarf248LoopExpander ist in plugin.hpp
// deklariert.
//
// Konzept und Entscheidungen: doc/Expander-Konzept-Loop-Nachtrag_DE.md.

// Blinkende 0 in der Panel-Anzeige beim Austritt aus einer Schleife: Gesamtdauer
// und Dauer einer An- bzw. Aus-Phase. Bei 0,5 s / 0,1 s ergibt das an aus an
// aus an. Die Gesamtdauer sollte ein ungerades Vielfaches der Phase sein, damit
// das Blinken mit "an" endet.
static const float LOOP_BLINK_SECONDS = 0.5f;
static const float LOOP_BLINK_PERIOD = 0.1f;

struct Marf248LoopExpander : Module, Marf248ExpanderMarker {
	enum ParamId {
		PARAMS_LEN
	};
	enum InputId {
		// Begin-/End-Markierung je Stage (Poly-Gate, Kanal i = Stage i+1,
		// Pegel >= 2 V = Markierung gesetzt, wie die Stage-Modifier-Gates von
		// Amilcare). Gelten fuer BEIDE Sections (stageModifier[] ist ebenfalls
		// modulweit geteilt). Paarung per Klammerung, siehe Afg::loopFlags.
		LOOP_BEGIN_POLY_INPUT,
		LOOP_END_POLY_INPUT,
		// Zaehler je Schleife (Poly-CV, Kanal i = Stage i+1): 1 V pro
		// WIEDERHOLUNG. 0-1 V = endlos, 1-2 V = 1 Wiederholung (2 Durchlaeufe)
		// ... 9-10 V = 9 Wiederholungen (10 Durchlaeufe). Nicht gepatchte/
		// fehlende Kanaele = 0 V = endlos. Gemeinsam fuer Section A und B
		// (getrennte Zaehlerstaende in den beiden Afg-Instanzen).
		// Der Kanal gehoert zur Begin-Stage, ein Mono-Kabel gilt fuer alle
		// Schleifen; per Kontextmenue (countAtBegin = false) zur End-Stage.
		LOOP_COUNT_POLY_INPUT,
		INPUTS_LEN
	};
	enum OutputId {
		// Austrittsimpuls (1 ms) bei jedem regulaeren Austritt aus einer
		// Schleife, unabhaengig von MOD_MUTE (siehe Afg::loopExitGen).
		LOOP_EXIT_A_OUTPUT,
		LOOP_EXIT_B_OUTPUT,
		// Restwert der innersten Schleife: 1 V pro verbleibendem Durchlauf
		// (einschliesslich des laufenden), 0 V = keine Schleife/endlos/
		// Pendulum. Blinkt bewusst nicht (das tut nur die Panel-Anzeige).
		LOOP_REST_A_OUTPUT,
		LOOP_REST_B_OUTPUT,
		// "Gesamtschleife fertig" (1 ms) nur beim regulaeren Austritt aus der
		// AEUSSERSTEN Schleife, unabhaengig von MOD_MUTE (Afg::loopDoneGen).
		// Bewusst am Ende der Enum angehaengt, damit bestehende Patches nicht
		// verrutschen.
		LOOP_DONE_A_OUTPUT,
		LOOP_DONE_B_OUTPUT,
		OUTPUTS_LEN
	};
	enum LightId {
		// Zeigt an, ob gerade ein Marf248 links oder rechts andockt (gleiche
		// Funktion wie bei Amilcare/Bianca).
		LINK_LIGHT,
		LIGHTS_LEN
	};

	// Anzeigezustand je Section (0 = A, 1 = B). Wird ausschliesslich von
	// Marf248::process() beschrieben (auch der Blink-Timer wird dort
	// heruntergezaehlt), das Widget liest nur - keine GUI-Zugriffe aus dem
	// Echtzeit-Thread, kein Schreiben aus zwei Threads (siehe process() unten:
	// dieses Modul raeumt nur auf, wenn kein Host andockt).
	//   restShown: verbleibende Durchlaeufe der innersten Schleife (0..9),
	//              0 = "-" (keine Schleife / endlos / Pendulum).
	//   blinkTimer: > 0 = Austritt gerade erfolgt, Anzeige zeigt eine 0.
	int restShown[2] = {0, 0};

	// Zwischenspeicher fuer die Host-Erkennung (siehe marf248ExpanderLinkedCached
	// in Marf248.hpp): Zeigervergleich pro Sample statt dynamic_cast.
	Marf248LinkCache linkCache;
	float blinkTimer[2] = {0.f, 0.f};

	// Kontextmenue "Count channel", im Patch gespeichert: true = Count am Kanal
	// der Begin-Stage (Voreinstellung), false = am Kanal der End-Stage. Am Begin
	// laesst sich das End verschieben, ohne dass Count oder Restzaehler verloren
	// gehen. Patches aus der Zeit vor dieser Option behalten End, siehe
	// fromJson(). Gelesen von Marf248::process().
	bool countAtBegin = true;

	Marf248LoopExpander() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);

		configInput(LOOP_BEGIN_POLY_INPUT, "Loop Begin gate (poly, ch. 1-16 = stage 1-16, high marks the first stage of a loop)");
		configInput(LOOP_END_POLY_INPUT, "Loop End gate (poly, ch. 1-16 = stage 1-16, high marks the last stage of a loop)");
		configInput(LOOP_COUNT_POLY_INPUT, "Loop Count CV (poly, ch. 1-16 = Begin stage 1-16 of the loop, mono = all loops; End stage selectable in the context menu; 1 V per repetition: 0-1V = endless, 1-2V = 1 repetition (2 passes) ... 9-10V = 9 repetitions (10 passes))");

		configOutput(LOOP_EXIT_A_OUTPUT, "Section A Loop Exit trigger");
		configOutput(LOOP_EXIT_B_OUTPUT, "Section B Loop Exit trigger");
		configOutput(LOOP_REST_A_OUTPUT, "Section A remaining passes of innermost loop (1 V per pass, 0 V = no loop/endless)");
		configOutput(LOOP_REST_B_OUTPUT, "Section B remaining passes of innermost loop (1 V per pass, 0 V = no loop/endless)");
		configOutput(LOOP_DONE_A_OUTPUT, "Section A Overall Loop Done trigger (outermost loop only)");
		configOutput(LOOP_DONE_B_OUTPUT, "Section B Overall Loop Done trigger (outermost loop only)");
	}

	void onReset(const ResetEvent& e) override {
		Module::onReset(e);
		countAtBegin = true;
	}

	// Aeltere Versionen speicherten fuer dieses Modul keinen "data"-Block. Fehlt
	// er, stammt der Patch aus der Zeit mit Count an der End-Stage und soll
	// weiter so spielen (das Plugin ist veroeffentlicht).
	void fromJson(json_t* rootJ) override {
		if (!json_object_get(rootJ, "data"))
			countAtBegin = false;
		Module::fromJson(rootJ);
	}

	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "countAtBegin", json_boolean(countAtBegin));
		return rootJ;
	}

	void dataFromJson(json_t* rootJ) override {
		json_t* j = json_object_get(rootJ, "countAtBegin");
		if (j)
			countAtBegin = json_boolean_value(j);
	}

	// Prueft jeden Frame selbststaendig, ob (noch) ein Marf248 links oder
	// rechts andockt - direkt oder ueber eine Expander-Kette (siehe
	// marf248ExpanderLinked() in Marf248.hpp).
	// Ohne Verbindung werden Outputs, Anzeige und Light zurueckgesetzt - die
	// eigentlichen Werte schreibt nur Marf248, solange es diesen Expander
	// erkennt. Beide Schreibzugriffe schliessen sich damit zeitlich aus.
	void process(const ProcessArgs& args) override {
		bool linked = marf248ExpanderLinkedCached(this, linkCache);

		if (!linked) {
			outputs[LOOP_EXIT_A_OUTPUT].setVoltage(0.f);
			outputs[LOOP_EXIT_B_OUTPUT].setVoltage(0.f);
			outputs[LOOP_REST_A_OUTPUT].setVoltage(0.f);
			outputs[LOOP_REST_B_OUTPUT].setVoltage(0.f);
			outputs[LOOP_DONE_A_OUTPUT].setVoltage(0.f);
			outputs[LOOP_DONE_B_OUTPUT].setVoltage(0.f);
			for (int s = 0; s < 2; s++) {
				restShown[s] = 0;
				blinkTimer[s] = 0.f;
			}
		}
		lights[LINK_LIGHT].setBrightness(linked ? 1.f : 0.f);
	}
};
