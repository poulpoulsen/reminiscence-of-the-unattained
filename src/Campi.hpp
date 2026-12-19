#pragma once
#include "plugin.hpp"
#include "PartitaCore.hpp"

// ---------------------------------------------------------------------
// "Campi": Expander fuer Partita mit einem Huellkurvenfolger je Band
// (benannt nach Bernardino Campi, Sofonisbas erstem Lehrer).
//
// Reiner Buchsen- und Reglertraeger wie Bianca: Partita rechnet die
// Folger in ihrem eigenen process() (PartitaFollower aus PartitaCore.hpp,
// direkt hinter den Bandfiltern, VOR Regler/CV) und schreibt die zehn
// Ausgaenge dieses Moduls direkt. Campi selbst prueft nur, ob es
// angedockt ist, und legt sonst 0 V an.
//
// Ausgang: logarithmisch, V = 10 + log2(Huellkurve / Bezug), 6,02 dB pro
// Volt, 0..10 V - passt zum LEVEL-CV-Eingang von Partita (Folger einer
// Partita -> LEVEL CV einer zweiten = Spektraltransfer/Vocoder).
// Polyphon: so viele Kanaele wie die Partita.
//
// Bandbreite (Schritt 6, 2026-12-07): je Bandpass B-I ein Guete-Regler
// (global fuer alle Kanaele, 1/4 x .. 8 x der Originalguete, Mitte = Original)
// und eine CV-Buchse (bipolar, additiv, 1 V = Faktor 2, polyphon = eigene
// Guete je Kanal; gesamt begrenzt auf 1/8 x .. 16 x, kein Eigenschwingen).
// Auch hier rechnet Partita; Campi traegt nur Regler und Buchsen. Ohne
// angedockten Campi laufen die Baender mit Originalguete.
// Pegelverhalten im Kontextmenue (peakMode, JSON): Spitze konstant /
// +3 dB je doppelter Guete (Standard) / +6 dB (wie der Trimmer im Original).
//
// Andocken (eine Partita bedient hoechstens einen Campi):
//  - Campi rechts neben einer Partita gehoert immer zu dieser Partita.
//  - Campi links neben einer Partita gehoert zu ihr, wenn links vom Campi
//    keine weitere Partita steht und die Partita rechts keinen eigenen
//    Campi hat.
// Damit ist die Reihe "Partita 1 | Campi | Partita 2" eindeutig: der Campi
// gehoert zu Partita 1. Beide Seiten (Partita und Campi) werten dieselbe
// Funktion campiFindHost() aus und sind sich daher immer einig.
// ---------------------------------------------------------------------

// Marker-Interface fuer die Host-Erkennung (Muster wie Marf248Host):
// Partita ist im anonymen Namespace von Partita.cpp definiert und daher
// hier nicht sichtbar; sie implementiert dieses Interface zusaetzlich.
struct PartitaHost {
	virtual ~PartitaHost() = default;
};

struct Campi;
inline Module* campiFindHost(Module* self);

// Anzeige des Guete-Reglers: Faktor (Racks displayBase 2) plus absolute
// Guete des Bandes, z. B. "Band F (1 kHz) Q: 2x (Q 12.0)".
struct CampiBwQuantity : ParamQuantity {
	float q0 = 1.f;    // Guete bei Originalabgleich (partita::bandpassQ)
	std::string getString() override {
		return ParamQuantity::getString() + string::f(" (Q %.1f)", q0 * std::pow(2.f, getValue()));
	}
};

struct Campi : Module {
	// Anzahl der Bandpaesse mit Guete-Regler (B..I); Index i = Band B + i
	static constexpr int NUM_BW = 8;

	// Enum-Disziplin: nur am Ende erweitern.
	enum ParamId {
		ATTACK_PARAM,     // 0..1 -> 1..100 ms (exponentiell)
		RELEASE_PARAM,    // 0..1 -> 10 ms..2 s (exponentiell)
		BW_PARAM,         // B..I: Guete-Faktor in Oktaven, -2..+3 (1/4 x .. 8 x), 0 = Original
		PARAMS_LEN = BW_PARAM + NUM_BW
	};
	enum InputId {
		BW_CV_INPUT,      // B..I: bipolar, 1 V = Faktor 2 (+1 V = halbe Bandbreite)
		INPUTS_LEN = BW_CV_INPUT + NUM_BW
	};
	enum OutputId {
		ENV_OUTPUT,       // A..J
		OUTPUTS_LEN = ENV_OUTPUT + partita::NUM_BANDS
	};
	enum LightId {
		LINK_LIGHT,
		LIGHTS_LEN
	};

	// Reglerkennlinien (auch von Partita benutzt). Rack zeigt den Wert ueber
	// displayBase/displayMultiplier in ms an: Anzeige = Basis^x * Faktor.
	static float attackSeconds(float x) { return 0.001f * std::pow(100.f, x); }
	static float releaseSeconds(float x) { return 0.01f * std::pow(200.f, x); }

	// Zwischenspeicher der Host-Erkennung: dynamic_cast nur, wenn sich die
	// Nachbarschaft aendert (Zeigervergleich pro Sample, siehe Marf248LinkCache).
	Module* cacheLeft = nullptr;
	Module* cacheRight = nullptr;
	Module* cacheRightRight = nullptr;
	bool cacheValid = false;
	bool linked = false;

	// Pegelverhalten bei geaenderter Guete (partita::PeakMode), modulweit, JSON
	int peakMode = partita::PEAK_MID;

	Campi() {
		config(PARAMS_LEN, INPUTS_LEN, OUTPUTS_LEN, LIGHTS_LEN);
		// Standard 5 ms bzw. 100 ms: x = log(5)/log(100), log(10)/log(200)
		configParam(ATTACK_PARAM, 0.f, 1.f, 0.349485f, "Attack", " ms", 100.f, 1.f);
		configParam(RELEASE_PARAM, 0.f, 1.f, 0.434588f, "Release", " ms", 200.f, 10.f);
		static const char* bandDesc[partita::NUM_BANDS] = {
			"A (lowpass 100 Hz)", "B (200 Hz)", "C (350 Hz)", "D (500 Hz)", "E (700 Hz)",
			"F (1 kHz)", "G (1.4 kHz)", "H (2 kHz)", "I (3.2 kHz)", "J (highpass 7 kHz)"};
		for (int b = 0; b < partita::NUM_BANDS; b++)
			configOutput(ENV_OUTPUT + b, string::f("Band %s envelope (6 dB/V, 10 V = full level)", bandDesc[b]));
		for (int i = 0; i < NUM_BW; i++) {
			const char* d = bandDesc[partita::BAND_B + i];
			CampiBwQuantity* q = configParam<CampiBwQuantity>(BW_PARAM + i,
				partita::BW_OCT_KNOB_MIN, partita::BW_OCT_KNOB_MAX, 0.f,
				string::f("Band %s Q", d), "\u00d7", 2.f, 1.f);
			q->q0 = float(partita::bandpassQ(i));
			q->description = "Factor on the original Q; higher = narrower band";
			configInput(BW_CV_INPUT + i, string::f("Band %s Q CV (1 V = factor 2)", d));
		}
	}

	void onReset() override {
		peakMode = partita::PEAK_MID;
	}

	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "peakMode", json_integer(peakMode));
		return rootJ;
	}

	void dataFromJson(json_t* rootJ) override {
		json_t* j = json_object_get(rootJ, "peakMode");
		if (j)
			peakMode = rack::clamp((int) json_integer_value(j), 0, partita::NUM_PEAK_MODES - 1);
	}

	bool hostLinked() {
		Module* l = getLeftExpander().module;
		Module* r = getRightExpander().module;
		Module* rr = r ? r->getRightExpander().module : nullptr;
		if (!cacheValid || l != cacheLeft || r != cacheRight || rr != cacheRightRight) {
			cacheLeft = l;
			cacheRight = r;
			cacheRightRight = rr;
			cacheValid = true;
			linked = (campiFindHost(this) != nullptr);
		}
		return linked;
	}

	void process(const ProcessArgs& /*args*/) override {
		bool l = hostLinked();
		if (!l) {
			// Ohne Partita: 0 V (Partita schreibt die Ausgaenge nur, wenn sie
			// diesen Campi bedient).
			for (int b = 0; b < partita::NUM_BANDS; b++) {
				outputs[ENV_OUTPUT + b].setChannels(1);
				outputs[ENV_OUTPUT + b].setVoltage(0.f);
			}
		}
		lights[LINK_LIGHT].setBrightness(l ? 1.f : 0.f);
	}
};

// Liefert die Partita, die diesen Campi bedient, sonst nullptr (Regeln siehe
// oben). Wird von Campi UND Partita benutzt.
inline Module* campiFindHost(Module* self) {
	Module* l = self->getLeftExpander().module;
	if (l && dynamic_cast<PartitaHost*>(l))
		return l;
	Module* r = self->getRightExpander().module;
	if (r && dynamic_cast<PartitaHost*>(r)) {
		// Hat die Partita rechts schon einen eigenen Campi (rechts von ihr),
		// bedient sie diesen und nicht uns.
		Module* rr = r->getRightExpander().module;
		if (rr && rr != self && dynamic_cast<Campi*>(rr))
			return nullptr;
		return r;
	}
	return nullptr;
}
