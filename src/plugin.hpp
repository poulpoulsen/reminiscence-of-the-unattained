#pragma once
#include <rack.hpp>

using namespace rack;

// Von Rack beim Plugin-Load bereitgestellt
extern Plugin* pluginInstance;

// Modul-Modelle (eines pro .cpp-Datei im src/-Ordner)
extern Model* modelMarf248;
extern Model* modelMarf248TriggerExpander;
extern Model* modelMarf248CvExpander;
// Kompaktversion "Lucia" (Session "Kompaktversion Marf248 - Panel &
// Model-Registrierung"): nutzt denselben Module-Typ wie modelMarf248
// (struct Marf248, siehe dortiger Marf248CompactWidget-Kommentar), daher
// KEINE eigene .cpp-Datei - Deklaration/Definition liegen bewusst
// zusammen mit modelMarf248 in Marf248.cpp/Marf248.hpp statt in einer
// separaten Datei, um die dort lokal definierten Widget-Helfer
// (StageSlider, RangeKnob, TrangeButton, StageCurveTrimpot, ...)
// mitzuverwenden, ohne sie zu duplizieren oder zu exportieren.
extern Model* modelMarf248Compact;

// Fuenftes Modul "Europa" (Quad Function Generator mit VCA), eigene
// Datei src/Europa.cpp, Engine in src/EnvGen4.hpp.
extern Model* modelEuropa;

// Sechstes Modul "Minerva" (polyphoner Dual-Spannungsprozessor mit
// Kanalwahl), eigene Datei src/Minerva.cpp,
// Engine in src/VoltageProc.hpp.
extern Model* modelMinerva;

// Siebtes Modul "Elena" (digitaler CV-Prozessor:
// A/B-Transformationssektionen plus sechs Slew-Limiter
// C-H mit Auto-Pulse), eigene Datei src/Elena.cpp, Engine in
// src/CvProcElena.hpp.
extern Model* modelElena;

// Achtes Modul "Anna-Maria" (Lowpass Gate nach dem Modell von Parker/D'Angelo, DAFx-13;
// vier Kanaele), eigene Datei src/AnnaMaria.cpp, Engine in src/AnnaMariaLpg.hpp.
extern Model* modelAnnaMaria;

// Neuntes Modul "Ritornello" (Loop-Expander fuer Sofonisba/Lucia, interner
// Name Marf248LoopExpander): Begin/End-Schleifen mit Zaehler, Austrittsimpuls,
// Restwert und Panel-Ziffernanzeige. Reiner Jack-Traeger wie Amilcare/Bianca,
// eigene Dateien src/SofonisbaLoopExpander.hpp/.cpp, Logik in Afg (Marf248.hpp).
extern Model* modelMarf248LoopExpander;

// Zehntes Modul "Asdrubale" (polyphoner Frequenzschieber mit Balanced
// Modulator), eigene Datei src/Asdrubale.cpp, Engine in src/FreqShiftCore.hpp.
extern Model* modelAsdrubale;
// "10-band fixed filter bank: lowpass, eight bandpasses and highpass,
// individual band outputs, odd/even and sum outputs, level CV per band,
// polyphonic with individual settings for all 16 channels."
extern Model* modelPartita;
// Expander "Campi" fuer Partita: Huellkurvenfolger je Band (A-J), gemeinsame
// Attack/Release, logarithmischer Ausgang passend zum LEVEL-CV-Eingang;
// eigene Dateien src/Campi.hpp/.cpp, Folger-Engine in src/PartitaCore.hpp.
extern Model* modelCampi;
// "Scacchi": zeigt Lucias Stages in der Reihe direkt ueber oder unter Lucia.
// Liegt in Sofonisba.cpp, weil es die dortigen Regler-Klassen mitbenutzt;
// Andockregel in src/ScacchiDock.hpp.
extern Model* modelScacchi;
// "Azzardo": polyphone Zufallsquelle (Quantized, Stored, Fluctuating, Sample &
// Hold, Integrator, Noise), eigene Datei src/Azzardo.cpp, Engine in
// src/AzzardoRandom.hpp, AzzardoHold.hpp und AzzardoFluct.hpp.
extern Model* modelAzzardo;
// "Panneggio": polyphoner Wavefolder mit TIMBRE, SYMMETRY und ORDER (zweiter
// Former an TRI), eigene Datei src/Panneggio.cpp, Engine in src/PanneggioCore.hpp.
extern Model* modelPanneggio;

// "Pieghe": Expander für Panneggio, Position und Stärke der fünf Faltungen
// einzeln mit CV; eigene Dateien src/Pieghe.hpp/.cpp, gerechnet in Panneggio.
extern Model* modelPieghe;
