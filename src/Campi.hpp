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

struct Campi : Module {
	// Enum-Disziplin: nur am Ende erweitern.
	enum ParamId {
		ATTACK_PARAM,     // 0..1 -> 1..100 ms (exponentiell)
		RELEASE_PARAM,    // 0..1 -> 10 ms..2 s (exponentiell)
		PARAMS_LEN
	};
	enum InputId {
		INPUTS_LEN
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
