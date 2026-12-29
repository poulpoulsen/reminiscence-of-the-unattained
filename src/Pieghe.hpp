#pragma once
#include "plugin.hpp"
#include "PanneggioCore.hpp"

// ---------------------------------------------------------------------
// "Pieghe" (ital. Falten): Expander für Panneggio. Regelt Position und
// Stärke jeder der fünf Faltungen einzeln, je mit Attenuverter und CV.
//
// Reiner Regler- und Buchsenträger wie Campi: Panneggio liest die Werte in
// seinem eigenen process() und rechnet damit (foldPoints() in
// PanneggioCore.hpp). In Grundstellung klingt es wie ohne Expander.
//
// Jeder der 16 Kanäle hat eigene Werte (320 echte Rack-Params). Einen
// Kanalwähler gibt es hier nicht: Die Regler zeigen den Kanal, der an
// Panneggio aktiviert ist (shownCh).
//
// Andocken (ein Panneggio bedient höchstens einen Pieghe):
//  - Pieghe rechts neben einem Panneggio gehört immer zu diesem.
//  - Pieghe links neben einem Panneggio gehört zu ihm, wenn links vom Pieghe
//    kein weiterer Panneggio steht und der Panneggio rechts keinen eigenen
//    Pieghe hat.
// Beide Seiten werten piegheFindHost() aus und sind sich daher immer einig.
// ---------------------------------------------------------------------

// Panneggio liegt im anonymen Namespace von Panneggio.cpp und ist hier nicht
// sichtbar; es implementiert dieses Interface (Muster wie PartitaHost).
struct PanneggioHost {
	virtual ~PanneggioHost() = default;
	virtual int shownChannel() const = 0;   // 0..15
};

inline Module* piegheFindHost(Module* self);

// Texteingabe mit Dezimalkomma (siehe PanneggioQuantity)
struct PiegheQuantity : ParamQuantity {
	void setDisplayValueString(std::string s) override {
		std::replace(s.begin(), s.end(), ',', '.');
		ParamQuantity::setDisplayValueString(s);
	}
};

struct Pieghe : Module {
	static constexpr int NUM_CH = 16;
	static constexpr int NUM_FOLDS = panneggio::FOLD_STAGES;
	enum ParamType { PT_POSITION, PT_POSITION_ATT, PT_AMOUNT, PT_AMOUNT_ATT, NUM_PT };

	// Enum-Disziplin: nur am Ende erweitern.
	enum InputId {
		POSITION_CV_INPUT,
		AMOUNT_CV_INPUT = POSITION_CV_INPUT + NUM_FOLDS,
		NUM_INPUTS = AMOUNT_CV_INPUT + NUM_FOLDS
	};
	enum LightId {
		LINK_LIGHT,
		NUM_LIGHTS
	};
	static constexpr int NUM_PARAMS = NUM_PT * NUM_FOLDS * NUM_CH;

	// Je Reglerart und Faltung ein zusammenhängender 16er-Block
	static int paramIndex(int type, int fold, int ch) {
		return (type * NUM_FOLDS + fold) * NUM_CH + ch;
	}

	// Angezeigter Kanal, folgt Panneggio. Abgedockt bleibt der letzte stehen.
	int shownCh = 0;

	// Zwischenspeicher: dynamic_cast nur, wenn sich die Nachbarschaft ändert
	Module* cacheLeft = nullptr;
	Module* cacheRight = nullptr;
	Module* cacheRightRight = nullptr;
	bool cacheValid = false;
	PanneggioHost* host = nullptr;

	Pieghe() {
		config(NUM_PARAMS, NUM_INPUTS, 0, NUM_LIGHTS);
		for (int k = 0; k < NUM_FOLDS; k++) {
			for (int c = 0; c < NUM_CH; c++) {
				configParam<PiegheQuantity>(paramIndex(PT_POSITION, k, c), -1.f, 1.f, 0.f,
					string::f("Fold %d position (channel %d)", k + 1, c + 1), "%", 0.f, 100.f)->description =
					"Left: the fold sets in earlier, right: later. Center = original.";
				configParam<PiegheQuantity>(paramIndex(PT_POSITION_ATT, k, c), -1.f, 1.f, 0.f,
					string::f("Fold %d position CV amount (channel %d)", k + 1, c + 1), "%", 0.f, 100.f);
				configParam<PiegheQuantity>(paramIndex(PT_AMOUNT, k, c), 0.f, 1.f, 1.f,
					string::f("Fold %d amount (channel %d)", k + 1, c + 1), "%", 0.f, 100.f)->description =
					"100 % = original, 0 % = the fold is gone.";
				configParam<PiegheQuantity>(paramIndex(PT_AMOUNT_ATT, k, c), -1.f, 1.f, 0.f,
					string::f("Fold %d amount CV amount (channel %d)", k + 1, c + 1), "%", 0.f, 100.f);
			}
			configInput(POSITION_CV_INPUT + k, string::f("Fold %d position CV", k + 1))->description =
				"+-5 V = center to either end at 100 % CV amount.";
			configInput(AMOUNT_CV_INPUT + k, string::f("Fold %d amount CV", k + 1))->description =
				"10 V = full knob range at 100 % CV amount.";
		}
	}

	// Werte einer Reglerart für die Kanäle c .. c+3
	simd::float_4 param4(int type, int fold, int c) {
		const int i = paramIndex(type, fold, c);
		return simd::float_4(params[i].getValue(), params[i + 1].getValue(),
		                     params[i + 2].getValue(), params[i + 3].getValue());
	}

	void updateHost() {
		Module* l = getLeftExpander().module;
		Module* r = getRightExpander().module;
		Module* rr = r ? r->getRightExpander().module : nullptr;
		if (cacheValid && l == cacheLeft && r == cacheRight && rr == cacheRightRight)
			return;
		cacheLeft = l;
		cacheRight = r;
		cacheRightRight = rr;
		cacheValid = true;
		host = dynamic_cast<PanneggioHost*>(piegheFindHost(this));
	}

	void process(const ProcessArgs& /*args*/) override {
		updateHost();
		if (host)
			shownCh = host->shownChannel();
		lights[LINK_LIGHT].setBrightness(host ? 1.f : 0.f);
	}

	// Auf Bypass nimmt Panneggio die Originalkurve, das Licht geht aus
	void processBypass(const ProcessArgs& /*args*/) override {
		lights[LINK_LIGHT].setBrightness(0.f);
	}

	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "shownCh", json_integer(shownCh));
		return rootJ;
	}

	void dataFromJson(json_t* rootJ) override {
		json_t* j = json_object_get(rootJ, "shownCh");
		if (j)
			shownCh = rack::clamp((int) json_integer_value(j), 0, NUM_CH - 1);
	}
};

// Liefert den Panneggio, der diesen Pieghe bedient, sonst nullptr (Regeln siehe
// oben). Wird von beiden Modulen benutzt.
inline Module* piegheFindHost(Module* self) {
	Module* l = self->getLeftExpander().module;
	if (l && dynamic_cast<PanneggioHost*>(l))
		return l;
	Module* r = self->getRightExpander().module;
	if (r && dynamic_cast<PanneggioHost*>(r)) {
		Module* rr = r->getRightExpander().module;
		if (rr && rr != self && dynamic_cast<Pieghe*>(rr))
			return nullptr;
		return r;
	}
	return nullptr;
}
