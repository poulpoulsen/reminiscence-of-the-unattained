#include "plugin.hpp"
#include "PartitaCore.hpp"
#include "Campi.hpp"
#include <history.hpp>
#include <vector>

// ---------------------------------------------------------------------
// "Partita": polyphone 10-Band-Filterbank (Engine: PartitaCore.hpp).
//
// Je Band ein Pegelregler (Audio-Kennlinie) und ein CV-Eingang, der den
// Regler abschwaecht (10 V = Reglerwert, 0 V = stumm, ohne Kabel = 10 V).
// Einzelausgaenge A-J liegen VOR Regler/CV (wie im Original), SUM/ODD/EVEN
// dahinter; SUM = ODD + EVEN.
//
// Expander Campi (Campi.hpp): Huellkurvenfolger je Band. Partita rechnet die
// Folger selbst (hinter den Bandfiltern, vor Regler/CV) und schreibt die
// Ausgaenge des angedockten Campi direkt - nur, wenn ein Campi angedockt ist
// und mindestens eine seiner Buchsen belegt ist.
//
// Bandbreite der Bandpaesse B-I (Schritt 6): Regler und CV sitzen auf Campi,
// gerechnet wird hier. Ohne Campi Originalguete. Regler global, CV pro Kanal
// (1 V = Faktor 2), Summe auf 1/8 x .. 16 x begrenzt (PartitaCore.hpp).
//
// Poly-Buchsen (2026-12-08):
//  - LEVEL POLY (Eingang): Kanal 1..10 = Band A..J, wirkt gleich auf alle
//    Stimmen. Die Reglerstellung wird in die gleichwertige CV-Spannung
//    umgerechnet (Regler zu = 0 V, 0 dB = 10 V), die Poly-CV bipolar addiert,
//    die Summe auf 0..10 V begrenzt (6-dB/V-Kennlinie). Ohne Kabel bzw. 0 V
//    bleibt der Regler unveraendert. Mono-Kabel = gleicher Wert fuer alle
//    Baender. Bestimmt NICHT die Stimmenzahl. Die Einzel-CV-Eingaenge
//    schwaechen danach weiter ab.
//  - BANDS (Ausgang): die zehn Einzelausgaenge A..J (Audio, vor Regler/CV)
//    der angezeigten (aktivierten) Stimme als 10-Kanal-Kabel.
//
// DC-Kopplung (Kontextmenue): Koppel-Hochpaesse am Ein- und Ausgang
// abschaltbar (PartitaCoefs::design()).
//
// Polyphon bis 16 Kanaele, Regler im Minerva-Muster: JEDER Kanal hat eigene
// Pegelwerte (160 echte Rack-Params), die GUI zeigt nur den gewaehlten Kanal
// (pendingCh/displayedCh, kein Param, per JSON gespeichert). 16 Widget-Sets
// je Regler liegen uebereinander, nur eines ist sichtbar.
//
// Panel als SVG (res/Partita.svg, erzeugt von make_panel_partita.py, 2026-12-18):
// Grundflaeche, Rahmen, Ausgangsplatten und Beschriftung kommen aus dem SVG,
// der Code setzt nur noch die Bauteile. Positionen hier und im Skript
// identisch halten.
//
// Alles im anonymen Namespace (interne Bindung, siehe Minerva.cpp), nur das
// Model ist exportiert.
// ---------------------------------------------------------------------

namespace {

using simd::float_4;

static constexpr int NUM_CH = 16;
static constexpr int NUM_BANDS = partita::NUM_BANDS;

// Audio-Kennlinie der Pegelregler: Verstaerkung = Stellung^k mit
// k = log2(10) -> Reglermitte = 0,1 = -20 dB, 0 = stumm, 1 = 0 dB.
static constexpr float TAPER_EXP = 3.321928f;

static inline float knobToGain(float x) {
	if (x <= 0.f)
		return 0.f;
	return std::pow(x, TAPER_EXP);
}

// Umkehrung von partita::cvToGain: Verstaerkung 0..1 -> gleichwertige
// CV-Spannung 0..10 V (0 -> 0 V, 1 -> 10 V). Fuer LEVEL POLY.
static inline float gainToCv(float g) {
	if (g <= 0.f)
		return 0.f;
	if (g >= 1.f)
		return 10.f;
	const float fl = 1.f / 1024.f; // 2^-10
	return 10.f + std::log2(g * (1.f - fl) + fl);
}

// Index eines Pegel-Params: je Band ein zusammenhaengender 16er-Block.
static inline int gainParam(int band, int ch) {
	return band * NUM_CH + ch;
}

// SIMD-Fassung von partita::cvToGain (0..10 V -> 0..1, 6 dB/V, 0 V = exakt 0).
static inline float_4 cvToGain4(float_4 volts) {
	const float fl = 1.f / 1024.f; // 2^-10
	float_4 x = simd::fmin(simd::fmax(volts, float_4(0.f)), float_4(10.f));
	float_4 e = simd::exp((x - float_4(10.f)) * float_4(0.69314718f)); // 2^(x-10)
	float_4 g = simd::fmax((e - float_4(fl)) * float_4(1.f / (1.f - fl)), float_4(0.f));
	return simd::ifelse(volts <= float_4(0.f), float_4(0.f), g);
}

// Pegelregler-Anzeige in dB (Param speichert die Reglerstellung 0..1).
struct PartitaGainQuantity : ParamQuantity {
	float getDisplayValue() override {
		float x = getValue();
		if (x <= 0.f)
			return -INFINITY;
		return 20.f * TAPER_EXP * std::log10(x);
	}
	void setDisplayValue(float db) override {
		if (!std::isfinite(db) || db < -120.f) {
			setValue(0.f);
			return;
		}
		setValue(rack::clamp(std::pow(10.f, db / (20.f * TAPER_EXP)), 0.f, 1.f));
	}
	std::string getDisplayValueString() override {
		if (getValue() <= 0.f)
			return "-inf";
		return ParamQuantity::getDisplayValueString();
	}
};

struct Partita : Module, PartitaHost {
	// Enum-Disziplin: nur am Ende erweitern.
	enum ParamId {
		GAIN_PARAM,                                  // 10 Baender x 16 Kanaele
		NUM_PARAMS = GAIN_PARAM + NUM_BANDS * NUM_CH
	};
	enum InputId {
		IN_INPUT,
		CV_INPUT,                                    // A..J
		LEVEL_POLY_INPUT = CV_INPUT + NUM_BANDS,     // 2026-12-08
		NUM_INPUTS
	};
	enum OutputId {
		BAND_OUTPUT,                                 // A..J
		SUM_OUTPUT = BAND_OUTPUT + NUM_BANDS,
		ODD_OUTPUT,
		EVEN_OUTPUT,
		BANDS_POLY_OUTPUT,                           // 2026-12-08
		NUM_OUTPUTS
	};
	enum LightId {
		NUM_LIGHTS
	};

	// Reiner GUI-Zustand (kein Param, kein History-Eintrag, siehe Lucia/Minerva).
	int pendingCh = 0;
	int displayedCh = 0;
	// Kanalzahl: 0 = Auto (Maximum aus IN und CV-Eingaengen, mindestens 1),
	// 1..16 = fest.
	int channelsOverride = 0;

	// Engine: Koeffizienten fuer alle Kanaele gemeinsam, Zustand je 4er-Block.
	partita::PartitaCoefs coefs;
	partita::PartitaCore<float_4> core[NUM_CH / 4];
	double coefFs = 0.0;
	// DC-Kopplung (Menue, per JSON gespeichert) und Stand der Koeffizienten
	bool dcCoupled = false;
	bool coefDc = false;

	// Expander Campi: Zeiger auf den bedienten Campi (oder nullptr) plus
	// Zwischenspeicher der Nachbarschaft (dynamic_cast nur bei Aenderung,
	// siehe campiFindHost() in Campi.hpp).
	Campi* campi = nullptr;
	Module* nbLeft = nullptr;
	Module* nbRight = nullptr;
	Module* nbLeftLeft = nullptr;
	bool nbValid = false;
	// Folger: Bezugspegel/Zeiten (FollowerCoefs) und Zustand je 4er-Block.
	partita::FollowerCoefs folCoefs;
	partita::PartitaFollower<float_4> follower[NUM_CH / 4];
	float folAttackX = -1.f, folReleaseX = -1.f; // erzwingt setTimes()
	bool folActive = false;
	// Bandbreite: k/Pegelfaktor aus dem Reglerwert (ohne CV), nur bei
	// Aenderung neu gerechnet. Index = Band (nur B..I benutzt).
	float bwKnobCache[NUM_BANDS];
	float bwPeCache = -1.f;
	float bwK[NUM_BANDS], bwScale[NUM_BANDS];

	// Zwischenspeicher der Reglerkennlinie (pow nur bei Aenderung rechnen).
	float knobPos[NUM_BANDS * NUM_CH];
	float knobGain[NUM_BANDS * NUM_CH];
	float knobVolt[NUM_BANDS * NUM_CH]; // gleichwertige CV (LEVEL POLY)

	Partita() {
		config(NUM_PARAMS, NUM_INPUTS, NUM_OUTPUTS, NUM_LIGHTS);
		static const char* bandDesc[NUM_BANDS] = {
			"A (lowpass 100 Hz)", "B (200 Hz)", "C (350 Hz)", "D (500 Hz)", "E (700 Hz)",
			"F (1 kHz)", "G (1.4 kHz)", "H (2 kHz)", "I (3.2 kHz)", "J (highpass 7 kHz)"};
		for (int b = 0; b < NUM_BANDS; b++) {
			for (int c = 0; c < NUM_CH; c++) {
				configParam<PartitaGainQuantity>(gainParam(b, c), 0.f, 1.f, 1.f,
					string::f("Band %s level (channel %d)", bandDesc[b], c + 1), " dB");
			}
			configInput(CV_INPUT + b, string::f("Band %s level CV", bandDesc[b]));
			configOutput(BAND_OUTPUT + b, string::f("Band %s", bandDesc[b]));
		}
		configInput(IN_INPUT, "Audio");
		configOutput(SUM_OUTPUT, "Sum");
		configOutput(ODD_OUTPUT, "Odd bands (A C E G I)");
		configOutput(EVEN_OUTPUT, "Even bands (B D F H J)");
		configInput(LEVEL_POLY_INPUT, "Level CV, polyphonic (channel 1-10 = band A-J, mono = all bands, added to knob)");
		configOutput(BANDS_POLY_OUTPUT, "Bands A-J of the displayed channel (channel 1-10 = band A-J)");
		// Bypass: Eingang unveraendert auf SUM (wie Asdrubale/Anna-Maria).
		configBypass(IN_INPUT, SUM_OUTPUT);
		for (int i = 0; i < NUM_BANDS * NUM_CH; i++) {
			knobPos[i] = -1.f; // erzwingt Berechnung im ersten process()
			knobGain[i] = 0.f;
			knobVolt[i] = 0.f;
		}
		for (int b = 0; b < NUM_BANDS; b++) {
			bwKnobCache[b] = NAN; // erzwingt Berechnung
			bwK[b] = 1.f;
			bwScale[b] = 1.f;
		}
	}

	void resetEngine() {
		for (int i = 0; i < NUM_CH / 4; i++) {
			core[i].reset();
			follower[i].reset();
		}
	}

	// Welchen Campi bedient diese Partita? Rechts vor links; beide Seiten
	// werten campiFindHost() aus, damit Partita und Campi sich einig sind.
	void updateCampiLink() {
		Module* l = getLeftExpander().module;
		Module* r = getRightExpander().module;
		Module* ll = l ? l->getLeftExpander().module : nullptr;
		if (nbValid && l == nbLeft && r == nbRight && ll == nbLeftLeft)
			return;
		nbLeft = l;
		nbRight = r;
		nbLeftLeft = ll;
		nbValid = true;
		Module* self = this;
		Campi* found = nullptr;
		Campi* cr = r ? dynamic_cast<Campi*>(r) : nullptr;
		if (cr && campiFindHost(cr) == self)
			found = cr;
		if (!found) {
			Campi* cl = l ? dynamic_cast<Campi*>(l) : nullptr;
			if (cl && campiFindHost(cl) == self)
				found = cl;
		}
		campi = found;
	}

	void process(const ProcessArgs& args) override {
		const bool srChanged = (args.sampleRate != coefFs);
		if (srChanged || dcCoupled != coefDc) {
			coefFs = args.sampleRate;
			coefDc = dcCoupled;
			coefs.design(coefFs, coefDc);
			// Bezugspegel der Folger haengen von den Filterkoeffizienten ab;
			// die Zeiten werden unten aus den Campi-Reglern gesetzt.
			folCoefs.design(coefs, coefFs, 0.005, 0.1);
			folAttackX = folReleaseX = -1.f;
			bwPeCache = -1.f;
			// Nur bei neuer Abtastrate zuruecksetzen; beim Umschalten der
			// DC-Kopplung laufen die Filter weiter (kein Klick).
			if (srChanged)
				resetEngine();
		}

		// Campi: nur rechnen, wenn angedockt und mindestens eine Buchse belegt.
		updateCampiLink();
		bool fol = false;
		if (campi) {
			for (int b = 0; b < NUM_BANDS && !fol; b++)
				fol = campi->outputs[Campi::ENV_OUTPUT + b].isConnected();
		}
		if (fol) {
			if (!folActive) {
				// (Wieder-)Einstieg: keinen alten Huellkurvenstand weitergeben
				for (int i = 0; i < NUM_CH / 4; i++)
					follower[i].reset();
			}
			float ax = campi->params[Campi::ATTACK_PARAM].getValue();
			float rx = campi->params[Campi::RELEASE_PARAM].getValue();
			if (ax != folAttackX || rx != folReleaseX) {
				folAttackX = ax;
				folReleaseX = rx;
				folCoefs.setTimes(coefFs, Campi::attackSeconds(ax), Campi::releaseSeconds(rx));
			}
		}
		folActive = fol;

		// Bandbreite: nur mit angedocktem Campi, sonst Originalguete (nullptr).
		const bool bw = (campi != nullptr);
		float peakExp = 0.5f;
		bool bwCv[NUM_BANDS] = {};
		if (bw) {
			peakExp = partita::peakExponent(campi->peakMode);
			bool peChanged = (peakExp != bwPeCache);
			bwPeCache = peakExp;
			for (int i = 0; i < Campi::NUM_BW; i++) {
				const int b = partita::BAND_B + i;
				float x = campi->params[Campi::BW_PARAM + i].getValue();
				if (peChanged || x != bwKnobCache[b]) {
					bwKnobCache[b] = x;
					coefs.bandwidth(b, x, peakExp, bwK[b], bwScale[b]);
				}
				bwCv[b] = campi->inputs[Campi::BW_CV_INPUT + i].isConnected();
			}
		}

		Input& in = inputs[IN_INPUT];
		int n = channelsOverride;
		if (n <= 0) {
			n = std::max(in.getChannels(), 1);
			for (int b = 0; b < NUM_BANDS; b++)
				n = std::max(n, inputs[CV_INPUT + b].getChannels());
			if (bw) {
				for (int i = 0; i < Campi::NUM_BW; i++)
					n = std::max(n, campi->inputs[Campi::BW_CV_INPUT + i].getChannels());
			}
		}
		n = rack::clamp(n, 1, NUM_CH);
		// LEVEL POLY zaehlt bewusst nicht mit (seine Kanaele sind Baender).
		for (int o = 0; o < NUM_OUTPUTS; o++) {
			if (o != BANDS_POLY_OUTPUT)
				outputs[o].setChannels(n);
		}
		outputs[BANDS_POLY_OUTPUT].setChannels(NUM_BANDS);
		// Angezeigte Stimme fuer BANDS; liegt sie ausserhalb der Stimmenzahl,
		// gibt BANDS 0 V aus.
		const int shown = displayedCh;
		if (shown >= n) {
			for (int b = 0; b < NUM_BANDS; b++)
				outputs[BANDS_POLY_OUTPUT].setVoltage(0.f, b);
		}

		// LEVEL POLY: Offset je Band (V), fuer alle Stimmen gleich.
		Input& lvlPoly = inputs[LEVEL_POLY_INPUT];
		const bool lvl = lvlPoly.isConnected();
		float lvlOff[NUM_BANDS] = {};
		if (lvl) {
			const int pc = lvlPoly.getChannels();
			for (int b = 0; b < NUM_BANDS; b++) {
				if (pc == 1)
					lvlOff[b] = lvlPoly.getVoltage(0);
				else
					lvlOff[b] = (b < pc) ? lvlPoly.getVoltage(b) : 0.f;
			}
		}
		if (fol) {
			for (int b = 0; b < NUM_BANDS; b++)
				campi->outputs[Campi::ENV_OUTPUT + b].setChannels(n);
		}

		// Reglerkennlinie nur fuer geaenderte Regler neu rechnen.
		for (int b = 0; b < NUM_BANDS; b++) {
			for (int ch = 0; ch < n; ch++) {
				int id = gainParam(b, ch);
				float x = params[id].getValue();
				if (x != knobPos[id]) {
					knobPos[id] = x;
					knobGain[id] = knobToGain(x);
					knobVolt[id] = gainToCv(knobGain[id]);
				}
			}
		}

		for (int c = 0; c < n; c += 4) {
			// Unbelegter Eingang = 0 V; Mono-Eingang geht auf alle Kanaele.
			float_4 x = in.isConnected() ? in.getPolyVoltageSimd<float_4>(c) : float_4(0.f);

			float_4 gain[NUM_BANDS];
			for (int b = 0; b < NUM_BANDS; b++) {
				// c Vielfaches von 4 und n <= 16 -> Index immer gueltig
				float_4 g;
				if (lvl) // Regler (als Spannung) + Poly-CV, begrenzt 0..10 V
					g = cvToGain4(float_4::load(&knobVolt[gainParam(b, c)]) + float_4(lvlOff[b]));
				else
					g = float_4::load(&knobGain[gainParam(b, c)]);
				Input& cv = inputs[CV_INPUT + b];
				if (cv.isConnected()) // ohne Kabel = 10 V = Reglerwert
					g *= cvToGain4(cv.getPolyVoltageSimd<float_4>(c));
				gain[b] = g;
			}

			// Bandbreite je Band: ohne CV der zwischengespeicherte Reglerwert,
			// mit CV pro Kanal: oct = Regler + CV, begrenzt, k = k0 * 2^-oct,
			// Pegelfaktor = 2^(oct * (peakExp - 1)).
			float_4 kq[NUM_BANDS], sq[NUM_BANDS];
			if (bw) {
				const float LN2 = 0.69314718f;
				for (int b = 0; b < NUM_BANDS; b++) {
					kq[b] = float_4(bwK[b]);
					sq[b] = float_4(bwScale[b]);
					if (!bwCv[b])
						continue;
					const int i = b - partita::BAND_B;
					float_4 oct = float_4(bwKnobCache[b]) +
						campi->inputs[Campi::BW_CV_INPUT + i].getPolyVoltageSimd<float_4>(c);
					oct = simd::fmin(simd::fmax(oct, float_4(partita::BW_OCT_MIN)), float_4(partita::BW_OCT_MAX));
					kq[b] = float_4(coefs.svfK0[b]) * simd::exp(oct * float_4(-LN2));
					sq[b] = simd::exp(oct * float_4((peakExp - 1.f) * LN2));
				}
			}

			float_4 bandOut[NUM_BANDS], sum, odd, even;
			core[c / 4].process(coefs, x, gain, bandOut, sum, odd, even,
			                    bw ? kq : nullptr, bw ? sq : nullptr);

			for (int b = 0; b < NUM_BANDS; b++)
				outputs[BAND_OUTPUT + b].setVoltageSimd(bandOut[b], c);
			// BANDS: angezeigte Stimme liegt in diesem 4er-Block
			if (shown >= c && shown < c + 4 && shown < n) {
				for (int b = 0; b < NUM_BANDS; b++)
					outputs[BANDS_POLY_OUTPUT].setVoltage(bandOut[b][shown - c], b);
			}

			// Folger hinter den Bandfiltern, vor Regler/CV (misst das Eingangsspektrum)
			if (fol) {
				float_4 env[NUM_BANDS];
				follower[c / 4].process(folCoefs, bandOut, env);
				for (int b = 0; b < NUM_BANDS; b++)
					campi->outputs[Campi::ENV_OUTPUT + b].setVoltageSimd(env[b], c);
			}
			outputs[SUM_OUTPUT].setVoltageSimd(sum, c);
			outputs[ODD_OUTPUT].setVoltageSimd(odd, c);
			outputs[EVEN_OUTPUT].setVoltageSimd(even, c);
		}
	}

	void onReset() override {
		pendingCh = 0;
		displayedCh = 0;
		channelsOverride = 0;
		dcCoupled = false;
		resetEngine();
	}

	json_t* dataToJson() override {
		json_t* rootJ = json_object();
		json_object_set_new(rootJ, "pendingCh", json_integer(pendingCh));
		json_object_set_new(rootJ, "displayedCh", json_integer(displayedCh));
		json_object_set_new(rootJ, "channels", json_integer(channelsOverride));
		json_object_set_new(rootJ, "dcCoupled", json_boolean(dcCoupled));
		return rootJ;
	}

	void dataFromJson(json_t* rootJ) override {
		json_t* j = json_object_get(rootJ, "pendingCh");
		if (j)
			pendingCh = rack::clamp((int) json_integer_value(j), 0, NUM_CH - 1);
		j = json_object_get(rootJ, "displayedCh");
		if (j)
			displayedCh = rack::clamp((int) json_integer_value(j), 0, NUM_CH - 1);
		j = json_object_get(rootJ, "channels");
		if (j)
			channelsOverride = rack::clamp((int) json_integer_value(j), 0, NUM_CH);
		j = json_object_get(rootJ, "dcCoupled");
		if (j)
			dcCoupled = json_boolean_value(j);
	}
};


// ---------------------------------------------------------------------
// Widgets (lokale Kopien der Minerva-Widgets mit eigenem Namen)
// ---------------------------------------------------------------------

// Kanal-Auswahlknob (kein Param, schreibt auf module->pendingCh). Ziffer
// gruen, wenn angewaehlter == angezeigter Kanal, sonst amber.
struct PartitaSelectKnob : OpaqueWidget {
	Partita* module = nullptr;
	float dragAccumPx = 0.f;

	PartitaSelectKnob() {
		box.size = mm2px(Vec(14.f, 14.f));
	}

	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT)
			e.consume(this);
	}

	void onDragStart(const DragStartEvent& e) override {
		if (e.button != GLFW_MOUSE_BUTTON_LEFT)
			return;
		dragAccumPx = 0.f;
		APP->window->cursorLock();
	}

	void onDragEnd(const DragEndEvent& /*e*/) override {
		APP->window->cursorUnlock();
	}

	void onDragMove(const DragMoveEvent& e) override {
		if (!module)
			return;
		// 4 mm Mausweg pro Kanal-Schritt, Maus nach oben = Wert steigt.
		dragAccumPx -= e.mouseDelta.y;
		float pxPerStep = mm2px(4.f);
		while (dragAccumPx >= pxPerStep) {
			module->pendingCh = std::min(module->pendingCh + 1, NUM_CH - 1);
			dragAccumPx -= pxPerStep;
		}
		while (dragAccumPx <= -pxPerStep) {
			module->pendingCh = std::max(module->pendingCh - 1, 0);
			dragAccumPx += pxPerStep;
		}
	}

	void draw(const DrawArgs& args) override {
		float r = box.size.x / 2.f;
		Vec c = Vec(r, r);

		nvgBeginPath(args.vg);
		nvgCircle(args.vg, c.x, c.y, r - 1.f);
		nvgFillColor(args.vg, nvgRGB(40, 40, 44));
		nvgFill(args.vg);
		nvgStrokeColor(args.vg, nvgRGBA(90, 90, 100, 200));
		nvgStrokeWidth(args.vg, 1.f);
		nvgStroke(args.vg);

		int pending = module ? module->pendingCh : 0;
		int displayed = module ? module->displayedCh : 0;
		NVGcolor textColor = (pending == displayed) ? nvgRGB(90, 220, 110) : nvgRGB(235, 170, 60);

		std::shared_ptr<window::Font> font = APP->window->loadFont(asset::plugin(pluginInstance, "res/fonts/Nunito-Bold.ttf"));
		if (font && font->handle >= 0) {
			nvgFontFaceId(args.vg, font->handle);
			nvgFontSize(args.vg, 15.f);
			nvgTextAlign(args.vg, NVG_ALIGN_CENTER | NVG_ALIGN_MIDDLE);
			nvgFillColor(args.vg, textColor);
			std::string label = string::f("%d", pending + 1);
			nvgText(args.vg, c.x, c.y, label.c_str(), NULL);
		}
	}
};

// Aktivieren-Button: pendingCh -> displayedCh. Rot, solange die Auswahl
// noch nicht uebernommen ist, sonst gruen.
struct PartitaActivateButton : OpaqueWidget {
	Partita* module = nullptr;

	PartitaActivateButton() {
		box.size = mm2px(Vec(8.f, 8.f));
	}

	void onButton(const ButtonEvent& e) override {
		OpaqueWidget::onButton(e);
		if (e.action == GLFW_PRESS && e.button == GLFW_MOUSE_BUTTON_LEFT) {
			if (module)
				module->displayedCh = module->pendingCh;
			e.consume(this);
		}
	}

	void draw(const DrawArgs& args) override {
		bool isActive = module && (module->pendingCh == module->displayedCh);
		nvgBeginPath(args.vg);
		nvgRoundedRect(args.vg, 0.f, 0.f, box.size.x, box.size.y, 1.5f);
		nvgFillColor(args.vg, isActive ? nvgRGB(90, 220, 110) : nvgRGB(220, 70, 70));
		nvgFill(args.vg);
		nvgStrokeColor(args.vg, nvgRGBA(90, 90, 100, 200));
		nvgStrokeWidth(args.vg, 1.f);
		nvgStroke(args.vg);
	}
};

// Uebernimmt den Reglerwert auf eine Liste von Params, als EIN Undo-Schritt.
// Kein Undo-Eintrag, falls sich nichts aendert.
static void partitaApplyToParams(ParamWidget* w, const std::vector<int>& ids, const std::string& actionName) {
	ParamQuantity* pq = w->getParamQuantity();
	if (!w->module || !pq)
		return;
	float value = pq->getValue();

	history::ComplexAction* complex = new history::ComplexAction;
	complex->name = actionName;
	bool changed = false;
	for (int id : ids) {
		float oldValue = w->module->params[id].getValue();
		if (oldValue == value)
			continue;
		history::ParamChange* h = new history::ParamChange;
		h->name = "change parameter";
		h->moduleId = w->module->id;
		h->paramId = id;
		h->oldValue = oldValue;
		h->newValue = value;
		complex->push(h);
		APP->engine->setParamValue(w->module, id, value);
		changed = true;
	}
	if (changed)
		APP->history->push(complex);
	else
		delete complex;
}

// Pegelregler mit Rechtsklick-Eintraegen:
//  - "Apply to all 16 channels": gleiches Band, alle Kanaele
//  - "Apply to all 10 bands":    gleicher Kanal, alle Baender
//  - "Apply to all bands and channels": alle 160 Regler
// (Nacheinander "bands" und "channels" erreicht NICHT alle 160: "channels"
// betrifft nur das Band des angeklickten Reglers.)
struct PartitaLevelKnob : RoundSmallBlackKnob {
	int band = 0;
	int channel = 0;

	void appendContextMenu(Menu* menu) override {
		menu->addChild(new MenuSeparator);
		menu->addChild(createMenuItem("Apply to all 16 channels", "", [this]() {
			std::vector<int> ids;
			for (int c = 0; c < NUM_CH; c++)
				ids.push_back(gainParam(band, c));
			partitaApplyToParams(this, ids, "apply Partita level to all channels");
		}));
		menu->addChild(createMenuItem("Apply to all 10 bands", "", [this]() {
			std::vector<int> ids;
			for (int b = 0; b < NUM_BANDS; b++)
				ids.push_back(gainParam(b, channel));
			partitaApplyToParams(this, ids, "apply Partita level to all bands");
		}));
		menu->addChild(createMenuItem("Apply to all bands and channels", "", [this]() {
			std::vector<int> ids;
			for (int b = 0; b < NUM_BANDS; b++)
				for (int c = 0; c < NUM_CH; c++)
					ids.push_back(gainParam(b, c));
			partitaApplyToParams(this, ids, "apply Partita level to all bands and channels");
		}));
	}
};


struct PartitaWidget : ModuleWidget {
	Partita* mod = nullptr;
	// [Band][Kanal] - alle 160 Regler liegen uebereinander, step() blendet
	// alle bis auf den angezeigten Kanal aus.
	PartitaLevelKnob* knobs[NUM_BANDS][NUM_CH] = {};

	PartitaWidget(Partita* module) {
		setModule(module);
		mod = module;

		// Panel-SVG (22 HP) setzt auch box.size; Rahmen der Panelkante zeichnet SvgPanel selbst.
		setPanel(createPanel(asset::plugin(pluginInstance, "res/Partita.svg")));
		const float W_MM = 111.76f; // 22 HP
		const float CX = W_MM / 2.f;

		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, 0)));
		addChild(createWidget<ScrewSilver>(Vec(RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));
		addChild(createWidget<ScrewSilver>(Vec(box.size.x - 2 * RACK_GRID_WIDTH, RACK_GRID_HEIGHT - RACK_GRID_WIDTH)));

		// Kanalwahl, Mitte y = 19 mm (wie Minerva).
		const float selX = CX - 18.f, actX = CX + 18.f, selY = 19.f;
		PartitaSelectKnob* sel = new PartitaSelectKnob;
		sel->module = module;
		sel->box.pos = mm2px(Vec(selX, selY)) - sel->box.size / 2.f;
		addChild(sel);
		PartitaActivateButton* act = new PartitaActivateButton;
		act->module = module;
		act->box.pos = mm2px(Vec(actX, selY)) - act->box.size / 2.f;
		addChild(act);

		// Zehn Spalten A-J, Raster 10 mm (Buchstabe/Frequenz im SVG, ODD-Baender
		// in der Farbe von Section A, EVEN in der von Section B).
		const float colX0 = (W_MM - 9.f * 10.f) / 2.f;
		const float knobY = 44.f, cvY = 60.f, outY = 76.f;

		for (int b = 0; b < NUM_BANDS; b++) {
			float x = colX0 + b * 10.f;
			for (int c = 0; c < NUM_CH; c++) {
				PartitaLevelKnob* k = createParamCentered<PartitaLevelKnob>(
					mm2px(Vec(x, knobY)), module, gainParam(b, c));
				k->band = b;
				k->channel = c;
				knobs[b][c] = k;
				addParam(k);
			}
			addInput(createInputCentered<PJ301MPort>(mm2px(Vec(x, cvY)), module, Partita::CV_INPUT + b));
			addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(x, outY)), module, Partita::BAND_OUTPUT + b));
		}

		// Untere Reihe: IN und LEVEL POLY links, BANDS / ODD / EVEN / SUM rechts
		// (Rahmen, Platte und Beschriftung im SVG).
		const float ioY = 100.f;
		const float inX = 11.f, lvlX = 27.f;
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(inX, ioY)), module, Partita::IN_INPUT));
		addInput(createInputCentered<PJ301MPort>(mm2px(Vec(lvlX, ioY)), module, Partita::LEVEL_POLY_INPUT));

		const float bandsX = W_MM - 63.f;
		const float oddX = W_MM - 47.f, evenX = W_MM - 31.f, sumX = W_MM - 15.f;
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(bandsX, ioY)), module, Partita::BANDS_POLY_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(oddX, ioY)), module, Partita::ODD_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(evenX, ioY)), module, Partita::EVEN_OUTPUT));
		addOutput(createOutputCentered<PJ301MPort>(mm2px(Vec(sumX, ioY)), module, Partita::SUM_OUTPUT));
	}

	void step() override {
		int shown = mod ? mod->displayedCh : 0;
		for (int b = 0; b < NUM_BANDS; b++) {
			for (int c = 0; c < NUM_CH; c++) {
				if (knobs[b][c])
					knobs[b][c]->visible = (c == shown);
			}
		}
		ModuleWidget::step();
	}

	// Kanalzahl (Auto oder fest 1-16), Checkliste nach Faustregel.
	void appendContextMenu(Menu* menu) override {
		Partita* m = mod;
		if (!m)
			return;
		menu->addChild(new MenuSeparator);
		std::string current = (m->channelsOverride == 0) ? "Auto" : string::f("%d", m->channelsOverride);
		menu->addChild(createSubmenuItem("Channels", current, [m](Menu* sub) {
			sub->addChild(createCheckMenuItem("Auto", "",
				[m]() { return m->channelsOverride == 0; },
				[m]() { m->channelsOverride = 0; }));
			for (int n = 1; n <= NUM_CH; n++) {
				sub->addChild(createCheckMenuItem(string::f("%d", n), "",
					[m, n]() { return m->channelsOverride == n; },
					[m, n]() { m->channelsOverride = n; }));
			}
		}));
		// Koppel-Hochpaesse (10 Hz) an Ein- und Ausgang abschalten
		menu->addChild(createBoolPtrMenuItem("DC-coupled (no 10 Hz highpass)", "", &m->dcCoupled));
	}
};

} // namespace

Model* modelPartita = createModel<Partita, PartitaWidget>("Partita");
