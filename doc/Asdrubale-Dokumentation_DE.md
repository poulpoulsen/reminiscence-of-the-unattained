# Asdrubale – Frequenzschieber und Balanced Modulator

Modul im Plugin *reminiscence of the unattained* · 20 HP · polyphon bis 16 Kanäle · Stand 2026-12-06

> **Hinweis:** Asdrubale ist ein eigenständiges Werk, stark inspiriert von der wunderbaren Buchla-Modulwelt. Es besteht keine Verbindung zu Herstellern; alle Marken gehören ihren Inhabern. Grundlage waren Schaltpläne und Unterlagen eines analogen Frequenzschiebers mit Balanced Modulator aus den frühen 1970er-Jahren (im Folgenden „Referenzdokumentation“ bzw. „Original“).
>
> Der Name stammt von Asdrubale Anguissola, dem einzigen Bruder von Sofonisba.

---

## Inhalt

1. [Überblick](#as-ueberblick) ([[#1. Überblick|Obsidian]])
2. [Panel](#as-panel) ([[#2. Panel|Obsidian]])
3. [Frequenzschieber](#as-fs) ([[#3. Frequenzschieber|Obsidian]])
4. [Balanced Modulator](#as-bm) ([[#4. Balanced Modulator|Obsidian]])
5. [Polyphonie und Kanalwahl](#as-poly) ([[#5. Polyphonie und Kanalwahl|Obsidian]])
6. [Kontextmenü](#as-menu) ([[#6. Kontextmenü|Obsidian]])
7. [Technische Details](#as-technik) ([[#7. Technische Details|Obsidian]])
8. [Patch-Ideen](#as-patches) ([[#8. Patch-Ideen|Obsidian]])
9. [Hinweise und Eigenheiten](#as-hinweise) ([[#9. Hinweise und Eigenheiten|Obsidian]])
10. [Designentscheidungen](#as-entscheidungen) ([[#10. Designentscheidungen|Obsidian]])

---

<a id="as-ueberblick"></a>

## 1. Überblick

Asdrubale vereint zwei Geräte in einem Modul:

- **Frequenzschieber** (obere Sektion): verschiebt alle Frequenzanteile eines Signals um denselben Betrag in Hertz – nach oben (`SUM`) und gleichzeitig nach unten (`DIFF`). Anders als beim Tonhöhenwechsel bleiben die Abstände zwischen den Teiltönen gleich, die Verhältnisse verschieben sich. Harmonische Klänge werden dadurch unharmonisch, glockig oder metallisch; bei kleinen Verschiebungen (wenige Hertz) entstehen Schwebungen und Phasing-artige Bewegungen. Ein eingebauter Sinus-Oszillator liefert die Referenz (1 Hz … 1 kHz), alternativ eine externe Referenz.
- **Balanced Modulator** (untere Sektion): ein Ringmodulator (`RING`) plus ein spannungsgesteuerter Überblender (`VAR`), der stufenlos zwischen dem unveränderten Eingangssignal und der Ringmodulation wechselt.

Beide Sektionen sind unabhängig nutzbar. Bleibt der Referenzeingang des Balanced Modulators leer, liegt dort der interne Oszillator des Frequenzschiebers an – so gibt es Ringmodulation ohne zusätzliches Modul.

Die Phasenschieber sind standardmäßig aus den Bauteilwerten des Originals nachgebildet (Modus **Analog**). Dadurch bleibt wie beim Original ein leises Rest-Seitenband hörbar. Der Modus **Ideal** im Kontextmenü unterdrückt es fast vollständig.

---

<a id="as-panel"></a>

## 2. Panel

Alle Ein- und Ausgänge sind polyphon. Alle Regler und Schalter (außer Kanalwahl) gelten **pro Kanal**, siehe [Polyphonie und Kanalwahl](#as-poly) ([[#5. Polyphonie und Kanalwahl|Obsidian]]).

### 2.1 Kopfzeile

| Element | Funktion |
|---|---|
| `CHANNEL` (links neben dem Namen) | wählt den Kanal 1–16, dessen Werte die Regler zeigen sollen |
| `ACTIVATE` (rechts neben dem Namen) | übernimmt die Kanalwahl: die Regler springen auf die gespeicherten Werte dieses Kanals |

### 2.2 Frequenzschieber (obere Sektion, blau)

**Werteingabe per Rechtsklick:** Alle Regler von Asdrubale, auch die des Balanced Modulators, nehmen getippte Werte mit Komma oder Punkt als Dezimaltrenner an (`7,5` und `7.5` sind gleich). Beim Regler **REFERENCE** kann die Frequenz außerdem als Note eingegeben werden:

- **Zahl in Hz:** z. B. `261,6` oder `440`
- **Notenname:** z. B. `c4`, `a#3`, `db5` – ergibt die Frequenz der Note (C4 = 261,6 Hz, A4 = 440 Hz)
- **Notenname mit „v“:** z. B. `c4v` oder `a4v` – wirkt hier genauso wie ohne „v“

Werte außerhalb von 1 Hz … 1 kHz landen am Anschlag (z. B. `c6` = 1046 Hz → 1 kHz). Notennamen brauchen eine aktuelle Rack-Version.

Reglerreihe, darunter jeweils die zugehörige Eingangsbuchse (unter REF SOURCE stehen zwei Buchsen: `GATE` links, `REF` rechts):

| Regler | Buchse darunter | Funktion |
|---|---|---|
| **CTRL** (klein, ⊖/⊕) | `CTRL` | Attenuverter für die Steuerspannung an `CTRL`; voll ⊕ = +100 Hz/V, Mitte = keine Wirkung, voll ⊖ = −100 Hz/V |
| **REFERENCE** (groß) | `SIG` | Frequenz des internen Oszillators, 1 Hz … 1 kHz, exponentiell; Mitte ≈ 31,6 Hz. `SIG` ist der Audioeingang des Frequenzschiebers |
| **FM** (klein) | `MOD` | Abschwächer für `MOD`, pro Kanal, kubische Kurve; Tooltip und Eingabe in Prozent („% of MOD“). Ohne Kabel an `MOD` ohne Wirkung |
| **REF SOURCE** (INT/EXT) | `GATE`, `REF` | Quelle der Referenz: interner Oszillator (INT) oder Signal an `REF` (EXT). Ist `GATE` gesteckt, schaltet das Gate pro Kanal um (high = EXT), der Schalter ist dann gesperrt, siehe [Referenz: intern oder extern](#as-ref) ([[#3.2 Referenz: intern oder extern\|Obsidian]]) |

Ausgänge (dunkle Platte):

| Buchse | Signal |
|---|---|
| `DIFF` | Eingangssignal nach unten verschoben (Frequenz − Referenz) |
| `SUM` | Eingangssignal nach oben verschoben (Frequenz + Referenz) |
| `REF OUT` | Sinus des internen Oszillators, ±5 V – auch wenn REF SOURCE auf EXT steht |

### 2.3 Balanced Modulator (untere Sektion)

| Element | Funktion |
|---|---|
| **MODULATION** (klein, ⊖/⊕, über `CTRL`) | Attenuverter für die Steuerspannung an `CTRL` der unteren Sektion |
| **ZERO – RING** (groß) | Grundstellung der Überblendung an `VAR`: links unverändertes Signal, rechts volle Ringmodulation |
| `CTRL` | Steuerspannung für die Überblendung; 0 … 10 V = voller Weg (bei MODULATION voll ⊕) |
| `SIG` | Audioeingang des Balanced Modulators |
| `REF` | Referenz (Modulator) für die Ringmodulation; leer → interner Oszillator des Frequenzschiebers (abschaltbar) |

Ausgänge (dunkle Platte):

| Buchse | Signal |
|---|---|
| `RING` | Ringmodulation `SIG` × `REF` |
| `VAR` | Überblendung zwischen `SIG` und `RING` |

---

<a id="as-fs"></a>

## 3. Frequenzschieber

### 3.1 Funktionsweise

Das Eingangssignal wird von zwei parallelen Allpass-Ketten in zwei Anteile zerlegt, die über den gesamten Hörbereich etwa 90° gegeneinander phasenverschoben sind. Die Referenz läuft – wie im Original – durch ein zweites, gleich aufgebautes Netzwerk. Zwei Multiplizierer und ein Summierer bilden daraus:

- **SUM** – nur das obere Seitenband: jeder Teilton liegt um die Referenzfrequenz höher.
- **DIFF** – nur das untere Seitenband: jeder Teilton liegt um die Referenzfrequenz tiefer.

Beispiel: Sinus 1 kHz an `SIG`, REFERENCE 200 Hz → `SUM` 1200 Hz, `DIFF` 800 Hz.

Pegel: ein Signal mit ±5 V und die interne Referenz (±5 V) ergeben ±5 V an `SUM` und `DIFF`.

Ein Ringmodulator würde beide Seitenbänder gleichzeitig liefern (800 Hz **und** 1200 Hz); der Frequenzschieber trennt sie.

**Wichtig:** Das zu verschiebende Signal gehört an `SIG` der **oberen** Sektion. `SIG` der unteren Sektion wirkt nur auf `RING` und `VAR`.

<a id="as-ref"></a>

### 3.2 Referenz: intern oder extern

**Was die Referenz ist:** Der Frequenzschieber verschiebt jede Frequenz im Eingangssignal um denselben Betrag in Hertz. Diesen Betrag liefert die Referenz – ein Sinus mit genau dieser Frequenz. Referenz 100 Hz heißt: Aus 1000 Hz wird an `SUM` 1100 Hz und an `DIFF` 900 Hz. Der Schalter **REF SOURCE** („Quelle der Referenz“) legt fest, woher dieser Sinus kommt:

- **INT** (Standard): Der interne Sinus-Oszillator ist die Referenz. Frequenz über REFERENCE, `CTRL` und `MOD`.
- **EXT**: Das Signal an `REF` ist die Referenz. Da auch die Referenz durch ein Phasennetzwerk läuft, funktionieren nicht nur Sinusschwingungen, sondern auch komplexe Signale. Das Ergebnis ist dann eine Art einseitige Ringmodulation (nur Summen- bzw. nur Differenzfrequenzen).
- **EXT ohne Kabel an `REF`** = Stille an `SUM` und `DIFF` (wie im Original).

`REF OUT` liefert immer den internen Oszillator, unabhängig von REF SOURCE.

**Umschalten per Gate (`GATE`):** Statt mit dem Schalter lässt sich REF SOURCE auch per Spannung umschalten, pro Kanal:

- Gate **high** = EXT, Gate **low** = INT. Schmitt-Trigger: high ab 1 V, wieder low erst unter 0,1 V – verrauschte oder langsam abfallende Spannungen flattern nicht.
- Ist `GATE` gesteckt, gilt **nur das Gate**. Der Schalter ist dann blass dargestellt, lässt sich nicht bedienen und zeigt den Zustand laut Gate. Sein eigener Wert bleibt gespeichert und gilt wieder, sobald das Kabel gezogen wird.
- **Polyphon:** Kanal 1 des Gate-Kabels schaltet Kanal 1 usw. Ein Mono-Gate schaltet alle Kanäle gemeinsam. Kanäle, die das Gate-Kabel nicht führt (z. B. Kanal 5–16 bei einem 4-kanaligen Gate), stehen auf INT.
- Bei Kanalzahl „Auto“ zählt `GATE` mit: Ein 16-kanaliges Gate schaltet 16 Frequenzschieber ein.
- Das Umschalten ist **hart** (ohne Überblendung) – rhythmisch scharf, kann aber knacken.

**Tooltip des Schalters bei gestecktem Gate:**

```
Reference source (channel 1): External (gate)
Gate patched, switch inactive:
Ch 1 Ext   Ch 2 Ext   Ch 3 Ext
```

- Die erste Zeile nennt den Kanal, **dessen Schalter gerade angezeigt wird** (gewählt mit `CHANNEL`/`ACTIVATE`) – nicht die Zahl der aktiven Kanäle. „(gate)“ zeigt, dass der Wert vom Gate kommt.
- Darunter stehen alle aktiven Kanäle mit ihrem Zustand, vier pro Zeile. Die Anzeige läuft live mit.
- Ohne Gate-Kabel zeigt der Tooltip wie gewohnt nur den Schalterwert des angezeigten Kanals.

### 3.3 REFERENCE, CTRL und MOD

Die Referenzfrequenz setzt sich zusammen aus:

**Referenz = REFERENCE-Regler + CTRL-Spannung × CTRL-Regler × 100 Hz/V + 1 kHz × (MOD-Spannung ÷ 5 V)³ × FM-Regler³**

Der REFERENCE-Regler ist exponentiell: links 1 Hz, Mitte ≈ 31,6 Hz, rechts 1 kHz. Der Tooltip zeigt die Frequenz in Hz.

`CTRL` und `MOD` verändern beide die Referenzfrequenz – also die Frequenz, um die das Signal verschoben wird und die an `REF OUT` anliegt. Sie unterscheiden sich so:

| | `CTRL` | `MOD` |
|---|---|---|
| Regler | CTRL, ⊖/⊕ (Attenuverter, kann umkehren) | FM, 0 … 100 % (Abschwächer, kubische Kurve) |
| Kennlinie | linear: 100 Hz/V | kubisch: ±5 V = ±1 kHz (bei FM 100 %) |
| Gleichspannung | wirkt (dauerhafte Verstimmung) | wirkt ebenfalls (gleichspannungsgekoppelt) |
| typischer Einsatz | Referenz einstellen oder langsam steuern, z. B. per Hüllkurve oder Sequenzer | Modulation: LFO, bei der kleine Ausschläge fein und große kräftig wirken |

`CTRL` ist linear (Hz pro Volt), `MOD` kubisch; keiner der beiden Eingänge ist V/Oct.

**Kennlinie von `MOD`** (FM 100 %): Die Verschiebung wächst mit der dritten Potenz der Spannung, das Vorzeichen bleibt erhalten. Kleine Spannungen wirken also sehr fein, große sehr kräftig:

| Spannung an `MOD` | Verschiebung |
|---|---|
| ±1 V | ±8 Hz |
| ±2,5 V | ±125 Hz |
| ±5 V | ±1 kHz |
| ±10 V | ±8 kHz (begrenzt auf ein Viertel der internen Rate) |

Ein Sinus-LFO an `MOD` verweilt dadurch länger in der Nähe der eingestellten Referenz und schwingt an den Spitzen schnell weit aus.

Jeder Kanal folgt seiner eigenen Spannung im polyphonen Kabel und wird von seinem eigenen FM-Regler abgeschwächt, siehe [FM-Regler als Abschwächer](#as-fm) ([[#3.4 FM-Regler als Abschwächer|Obsidian]]).

Ohne Through-Zero (Standard) bleibt die Referenz bei **1 Hz** stehen, wenn die Summe darunter fallen würde. Mit Through-Zero läuft sie in negative Frequenzen weiter, siehe [Through-Zero und Umklappen](#as-tz) ([[#3.5 Through-Zero und Umklappen|Obsidian]]).

**Beispiel:** REFERENCE 200 Hz, FM 100 %, LFO ±5 V an `MOD`, Sinus 1 kHz an `SIG`:

| LFO | Referenz | SUM |
|---|---|---|
| +5 V | 200 + 1000 = 1200 Hz | 2200 Hz |
| 0 V | 200 Hz | 1200 Hz |
| −5 V, ohne Through-Zero | bleibt bei 1 Hz stehen | 1001 Hz |
| −5 V, mit Through-Zero | −800 Hz | 200 Hz |

Im Analyzer wandert außerdem das schwache Rest-Seitenband (1000 Hz − Referenz, im Modus Analog ca. 40 dB tiefer) mit und läuft nach unten – nicht mit der Hauptlinie verwechseln.

<a id="as-fm"></a>

### 3.4 FM-Regler als Abschwächer

Der FM-Regler schwächt die Spannung an `MOD` ab, und zwar kubisch: **Faktor = Regler³**. Das wirkt genau so, als würde man das Signal vor `MOD` mit einem linearen Abschwächer verkleinern – ein halb aufgedrehter Regler halbiert die Spannung, die Verschiebung sinkt dadurch auf ein Achtel.

| Regler | Faktor | ±5-V-LFO ergibt |
|---|---|---|
| 25 % | 1,6 % | ±16 Hz |
| 50 % | 12,5 % | ±125 Hz |
| 75 % | 42 % | ±422 Hz |
| 100 % | 100 % | ±1 kHz |

- **Pro Kanal:** Wie alle Regler hat FM für jeden Kanal einen eigenen Wert, Grundstellung 0. Ein Kanal, dessen FM-Regler auf 0 steht, bleibt unmoduliert – auch wenn sein Kanal im Kabel an `MOD` eine Spannung führt. Mit Rechtsklick → **Apply to all 16 channels** wirkt der Wert auf alle Kanäle.
- **Tooltip:** Er zeigt den Faktor als „% of MOD“, bei gestecktem `MOD` darunter die Kennlinie, ohne Kabel den Hinweis, dass der Regler dann nicht wirkt. Eingetippte Werte gelten als Prozent (z. B. `12,5` für einen halb aufgedrehten Regler).
- **Ohne Kabel an `MOD`** hat der Regler keine Wirkung.

<a id="as-tz"></a>

### 3.5 Through-Zero und Umklappen

**Negative Frequenz** bedeutet: Der Referenzoszillator läuft rückwärts. An `REF OUT` (ein einzelner Sinus) ist das nicht zu erkennen, nur die Phase ist umgekehrt. Der Frequenzschieber nutzt dagegen Kosinus und Sinus gleichzeitig und erkennt so die Drehrichtung: Bei negativer Referenz schiebt `SUM` nach unten und `DIFF` nach oben.

Mit **FM through zero** (Kontextmenü) gleitet die Verschiebung bei Modulation stetig von „nach oben“ über „keine Verschiebung“ nach „unten“. Ohne bleibt sie bei 1 Hz stehen. Die Option betrifft die Summe aus REFERENCE, `CTRL` und `MOD`.

Der Durchgang durch 0 Hz ist knackfrei, auch bei schneller Modulation und in beiden Phasennetzwerken. Dafür wird die Phasenabweichung des Netzwerks unterhalb von etwa 3 Hz weich ausgeblendet: Nahe null gilt eine exakte 90°-Quadratur, ab etwa 10 Hz wirkt die Abweichung wie gewohnt. Das Rest-Seitenband im Modus Analog bleibt dadurch erhalten.

Beispiel: Sinus 1 kHz an `SIG`, REFERENCE ganz links (1 Hz), CTRL-Regler voll ⊕:

| CV an `CTRL` | Referenz | SUM | DIFF |
|---|---|---|---|
| −1 V | −99 Hz (nur mit Through-Zero) | 901 Hz | 1099 Hz |
| 0 V | 1 Hz | 1001 Hz | 999 Hz |
| +1 V | 101 Hz | 1101 Hz | 899 Hz |
| +5 V | 501 Hz | 1501 Hz | 499 Hz |

**Umklappen:** Ist die Referenz größer als die Signalfrequenz, ergäbe `DIFF` eine negative Frequenz. Hörbar ist sie als positive Frequenz: Bei Referenz 1201 Hz und Signal 1 kHz liegt `DIFF` bei 201 Hz und steigt bei weiter steigender Referenz wieder an. Das ist beim Original genauso. Im Modus Analog liegt das Rest-Seitenband (hier 2201 Hz) etwa 26 dB tiefer – im Analyzer nicht mit der Hauptlinie verwechseln.

<a id="as-phase"></a>

### 3.6 Phasennetzwerk: Analog oder Ideal

| Modus | Aufbau | Phasendifferenz | Unterdrückung des Gegen-Seitenbands |
|---|---|---|---|
| **Analog** (Standard) | zwei Allpass-Ketten mit 6 bzw. 5 Stufen, Polfrequenzen aus den Bauteilwerten des Originals | 90° ± ca. 10° | ca. 20–46 dB, je nach Signal- und Referenzfrequenz |
| **Ideal** | zwei Ketten mit je 11 Stufen, numerisch optimiert | 90° ± 0,03° (5 Hz … 20 kHz) | über 60 dB |

Im Modus **Analog** bleibt das jeweils andere Seitenband leise hörbar. Das gehört zum Klang des Originals: Die Verschiebung wirkt etwas „verschmierter“, und bei Modulation läuft ein schwacher Schatten gegenläufig mit. Messwerte (Sinus 1 kHz): Referenz 100 Hz → SUM ca. 32 dB, DIFF ca. 20 dB; Referenz 200 Hz → SUM ca. 42–46 dB.

Im Modus **Ideal** ist das Gegen-Seitenband praktisch verschwunden – für saubere, technische Verschiebungen.

---

<a id="as-bm"></a>

## 4. Balanced Modulator

### 4.1 RING

`RING` = `SIG` × `REF` (skaliert, zwei Signale mit ±5 V ergeben ±5 V). Es entstehen Summen- und Differenzfrequenzen beider Eingänge, die Eingangsfrequenzen selbst verschwinden. Beispiel: 1 kHz an `SIG`, 200 Hz an `REF` → 800 Hz und 1200 Hz.

### 4.2 VAR: Überblendung mit MODULATION, CTRL und ZERO – RING

`VAR` blendet zwischen dem unveränderten Signal an `SIG` und der Ringmodulation über. Die Stellung der Überblendung ergibt sich aus:

**Stellung = ZERO–RING-Regler + CTRL-Spannung × MODULATION ÷ 10 V**, begrenzt auf 0 (unverändertes Signal) bis 1 (volle Ringmodulation).

Der große Regler legt den Ausgangspunkt fest, die Steuerspannung verschiebt von dort aus. MODULATION ist ein **Attenuverter** für `CTRL` (wie ⊖/⊕ beim Frequenzschieber); in der Mitte hat die Steuerspannung keine Wirkung.

- **Negative CV** (MODULATION auf ⊕) schiebt in Richtung unverändertes Signal – hörbar nur, wenn ZERO – RING nicht ganz links steht.
- **MODULATION auf ⊖** kehrt die Wirkung um: Positive Spannung zieht Richtung Signal. Typisch: ZERO – RING ganz rechts, MODULATION auf ⊖ → ein Gate an `CTRL` blendet die Ringmodulation weg, solange es anliegt.

| ZERO – RING | MODULATION | CV | Ergebnis |
|---|---|---|---|
| links (zero) | ⊕ | positiv | Gate blendet die Ringmodulation ein |
| links (zero) | ⊕ oder ⊖ | negativ bzw. positiv | keine Wirkung (schon am Anschlag) |
| rechts (ring) | ⊖ | positiv | Gate blendet die Ringmodulation weg |
| Mitte | ⊕ | bipolar, z. B. LFO ±5 V | pendelt um die Mitte, voller Weg |

Wie im Original werden Regler und Steuerspannung addiert und steuern gemeinsam zwei gegenläufig arbeitende Fotowiderstände (Vactrols). Deren Trägheit ist nachgebildet: Einblenden schnell (ca. 2,4 ms), Zurückgleiten langsamer (ca. 50 ms). Schnelle Gates klingen dadurch weich, ohne Knacken. Das Zeitverhalten ist eine Näherung (gleiche Kennwerte wie bei Anna-Maria), da die Beschaltung um die Vactrols in der Referenzdokumentation nicht sicher ablesbar war.

### 4.3 Referenz des Balanced Modulators

- `REF` gesteckt: Das Signal an `REF` ist der Modulator.
- `REF` leer, Option **Modulator REF normalled to internal oscillator** an (Standard): Der interne Oszillator des Frequenzschiebers ist der Modulator – derselbe Sinus wie an `REF OUT`, gesteuert von REFERENCE, `CTRL` und `MOD` der oberen Sektion. Das gilt auch, wenn REF SOURCE oben auf EXT steht.
- `REF` leer, Option aus: Keine Referenz – `RING` bleibt stumm, `VAR` liefert nur den Signalanteil.

---

<a id="as-poly"></a>

## 5. Polyphonie und Kanalwahl

Asdrubale verarbeitet bis zu 16 Kanäle. Jeder Kanal hat eigene Werte für alle sechs Regler/Schalter (CTRL, REFERENCE, FM, REF SOURCE, MODULATION, ZERO – RING) – z. B. für jede Stimme eine andere Verschiebung.

**Bedienung wie bei Minerva:**

1. Mit `CHANNEL` den gewünschten Kanal wählen.
2. `ACTIVATE` drücken – die Regler zeigen jetzt die Werte dieses Kanals.
3. Regler einstellen; sie wirken nur auf diesen Kanal.

**Rechtsklick** auf einen Regler oder Schalter → **Apply to all 16 channels** überträgt den aktuellen Wert auf alle Kanäle (ein Undo-Schritt).

**Kanalzahl:** Standardmäßig richtet sich jede Sektion nach dem Eingang mit den meisten Kanälen (Auto). Im Kontextmenü lässt sich die Kanalzahl je Sektion fest auf 1–16 einstellen. Es laufen intern immer so viele Kanäle, wie die größere Sektion braucht, weil der Oszillator des Frequenzschiebers auch die Referenz für den Balanced Modulator liefern kann.

Mono-Kabel an einem Steuereingang wirken auf alle Kanäle.

**„(channel n)“ in Tooltips:** Alle Regler und Schalter nennen im Tooltip den Kanal, dessen Werte gerade angezeigt werden – nicht, wie viele Kanäle laufen.

**Jeden Kanal einzeln steuern:** Alle Eingänge sind polyphon, jeder Kanal liest seine eigene Spannung aus dem Kabel. So lassen sich 16 Frequenzschieber unabhängig modulieren:

1. Bis zu 16 einzelne CV-Quellen (LFOs, Hüllkurven, Sequenzer-Spuren) in ein **Merge**-Modul stecken → ein Kabel mit 16 Kanälen.
2. Dieses Kabel an `CTRL` oder `MOD` (bzw. `GATE`) – Kanal 1 steuert Frequenzschieber 1, Kanal 2 Frequenzschieber 2 usw.
3. An `SIG` genügt ein Mono-Kabel; es wirkt auf alle Kanäle → 16 unterschiedlich verschobene Fassungen desselben Signals.
4. `SUM`/`DIFF` liefern 16 Kanäle: in einen polyphonen Mixer oder per **Split** auf einzelne Kabel verteilen (z. B. Stereo-Panorama).

Pro Eingang lässt sich mischen, z. B. `CTRL` mit 16 Kanälen und `MOD` mono als gemeinsame Modulation (FM-Regler dafür bei allen Kanälen aufdrehen). Führt ein polyphones Kabel weniger Kanäle als laufen, bekommen die übrigen 0 V. Für den Balanced Modulator (`CTRL`, `SIG`, `REF` unten) gilt dasselbe.

**Rechenlast in Vierergruppen:** Asdrubale rechnet intern immer vier Kanäle gleichzeitig. 1–4 Kanäle kosten daher gleich viel, erst ab 5, 9 und 13 Kanälen steigt die Last stufenweise. 16 Kanäle brauchen etwa ein Drittel dessen, was 16 einzeln gerechnete Kanäle bräuchten.

---

<a id="as-menu"></a>

## 6. Kontextmenü

Die Einstellungen gelten für das ganze Modul und werden mit dem Patch gespeichert.

| Eintrag | Optionen | Standard |
|---|---|---|
| **Phase network** | Analog / Ideal | Analog |
| **FM through zero** | aus / an | aus |
| **Modulator REF normalled to internal oscillator** | an / aus | an |
| **Channels frequency shifter** | Auto / 1–16 | Auto |
| **Channels balanced modulator** | Auto / 1–16 | Auto |

Siehe [Phasennetzwerk: Analog oder Ideal](#as-phase) ([[#3.6 Phasennetzwerk: Analog oder Ideal|Obsidian]]) und [Through-Zero und Umklappen](#as-tz) ([[#3.5 Through-Zero und Umklappen|Obsidian]]).

---

<a id="as-technik"></a>

## 7. Technische Details

- **Polfrequenzen Modus Analog:** Kette A (6 Stufen) 0,234 Hz / 3,19 Hz / 31,9 Hz / 319 Hz / 3,50 kHz / 48,2 kHz; Kette B (5 Stufen) 1,1 Hz / 11 Hz / 110 Hz / 1,1 kHz / 11 kHz. Die Pole liegen jeweils um den Faktor ≈ 3,2 (√10) versetzt ineinander verschachtelt.
- **Oversampling:** Die Ketten reichen bis fast 50 kHz. Damit die Phasenlage auch bei 44,1/48 kHz stimmt, läuft der Frequenzschieber unterhalb von 88 kHz Abtastrate intern mit doppelter Rate (eigenes Halbband-Filter, flach bis 18 kHz, Spiegelfrequenzen mindestens 62 dB gedämpft). Ab 88 kHz läuft er ohne Oversampling. **Latenz** des Frequenzschiebers bei 44,1/48 kHz: ca. 0,5 ms.
- Der **Balanced Modulator** läuft auf der normalen Abtastrate. Ringmodulation mit einer Audio-Referenz kann deshalb – wie bei den meisten Ringmodulatoren in Rack – bei hohen Frequenzen leicht spiegeln (Aliasing).
- **Eingangskopplung:** `SIG` und `REF` des Frequenzschiebers sind wie im Original wechselspannungsgekoppelt (Hochpass ca. 1 Hz); ein Gleichanteil wird entfernt.
- **Oszillator:** Sinus ±5 V, Phase mit doppelter Genauigkeit. Untergrenze ohne Through-Zero: 1 Hz.
- **Bypass:** `SIG` oben → `SUM`, `SIG` unten → `VAR`.
- **Rechenlast:** Die Engine rechnet mit SIMD je vier Kanäle gleichzeitig (Gruppen 1–4, 5–8, 9–12, 13–16); der Oszillator läuft pro Kanal mit doppelter Genauigkeit. CPU-Anzeige in Rack bei 44,1 kHz: 1–4 Kanäle ca. 1,6–1,9 %, 16 Kanäle ca. 5 % (vor der SIMD-Umstellung 13 %). Werte vom eigenen Rechner, andere Systeme weichen ab.

---

<a id="as-patches"></a>

## 8. Patch-Ideen

- **Stereo-Raum / Kreiseffekt:** `SUM` auf den linken, `DIFF` auf den rechten Kanal, REFERENCE auf wenige Hertz (ganz links = 1 Hz). Der Klang scheint im Raum zu kreisen.
- **Barberpole-Phasing:** Signal und unbearbeitetes Original mischen, REFERENCE 0,5–3 Hz. Eine Hälfte über `SUM`, die andere über `DIFF` ergibt gegenläufige Bewegungen.
- **Glocken und Metall:** Obertonreiches Signal (Sägezahn, Rechteck) an `SIG`, REFERENCE 50–300 Hz – die Teiltöne verlieren ihr harmonisches Verhältnis.
- **Harmonische Verschiebung mit mitlaufender Referenz:** REF SOURCE auf EXT, an `REF` einen Sinus-Oszillator, der dieselbe V/Oct bekommt wie die Klangquelle, aber versetzt. Die Verschiebung steht dann für jede gespielte Note im selben Verhältnis zum Grundton, und der Klang bleibt harmonisch:
  - Referenz = Grundton (gleiche V/Oct): An `SUM` liegen die Teiltöne bei 2f, 3f, 4f … Der Grundton fehlt, die Tonhöhe bleibt, der Klang wird dünner.
  - Referenz eine Oktave tiefer (−1 V): An `SUM` und `DIFF` liegen nur ungerade Vielfache von f/2. Der Klang wirkt eine Oktave tiefer und hohl.
  - Andere ganzzahlige Verhältnisse (z. B. f/3, −1,585 V) bleiben ebenfalls harmonisch. Die hörbare Tonhöhe liegt dann aber meist beim gemeinsamen Teiler (bei f/3 also Oktave plus Quinte unter dem Grundton), nicht bei einem transponierten Grundton.

  So arbeiten intern auch Frequenzschieber mit V/Oct-Eingang. Im Modus Analog bleibt das leise Rest-Seitenband hörbar.
- **Feste Referenz auf einer Note – harmonisch nur für „verwandte“ Töne:** REF SOURCE auf INT, REFERENCE auf die Frequenz eines Tons stellen, z. B. 261,6 Hz (C4; per Rechtsklick eintippen). Obertonreiches Signal an `SIG`, Melodie spielen. Ob das Ergebnis an `SUM` harmonisch klingt, hängt vom Verhältnis zwischen Verschiebung und gespielter Note ab:
  - C3, C4, C5 (Verhältnis 2 : 1, 1 : 1, 1 : 2): harmonisch; bei C5 klingt es eine Oktave tiefer und hohl.
  - G4 (≈ 2 : 3): fast harmonisch, sehr leicht schief.
  - E4 (≈ 4 : 5): eher unharmonisch.
  - F#4 (≈ 0,707 : 1, kein einfaches Verhältnis): deutlich glockig.

  Die Abstände zwischen den Teiltönen bleiben dabei immer gleich (Frequenz der gespielten Note). Es ändert sich nur, ob die verschobenen Teiltöne noch auf Vielfachen eines gemeinsamen Grundtons liegen. So entsteht eine Melodie, bei der manche Töne sauber und andere metallisch klingen – je nach Abstand zum Bezugston.
- **Lebendige Verschiebung:** LFO (0,5–8 Hz) an `MOD`, FM 50–75 %. Mit Through-Zero pendelt die Verschiebung durch null hindurch.
- **Jede Stimme mit eigenem Pendel:** polyphones LFO (pro Kanal eigene Phase oder Rate) an `MOD`, FM-Regler pro Kanal unterschiedlich weit auf – jeder Kanal pendelt verschieden stark um seine Referenz.
- **Audio-FM:** Ein zweiter Oszillator (50–500 Hz) an `MOD` erzeugt dichte, metallische Spektren. Durch die kubische Kennlinie wird das Modulationssignal dabei zusätzlich verformt (bei einem Sinus kommt die dreifache Frequenz hinzu).
- **Gesteuerte Ringmodulation:** Hüllkurve an `CTRL` des Balanced Modulators, MODULATION ⊕, ZERO – RING links → die Ringmodulation blendet mit jeder Note ein und gleitet danach zurück.
- **Ringmodulation abwerfen:** ZERO – RING rechts, MODULATION ⊖, Gate an `CTRL` → solange das Gate anliegt, ist das unveränderte Signal zu hören.
- **Wandernde Klangwolke aus einem Signal:** REFERENCE bei allen Kanälen auf wenige Hertz, Kanalzahl 16. 16 langsame LFOs mit leicht unterschiedlichen Raten per Merge an `CTRL`, ein Mono-Signal an `SIG`. `SUM` in einen polyphonen Mixer mit Panning – jeder Kanal wandert anders, es entsteht eine breite, sich ständig bewegende Wolke.
- **Referenz im Takt wechseln:** Clock oder Gate-Sequenz an `GATE`, ein zweiter Oszillator an `REF`. Die Verschiebung springt im Takt zwischen internem Sinus (INT) und externem Signal (EXT); polyphon per Merge auch mit eigenem Rhythmus pro Kanal.
- **Ein Oszillator für alles:** `REF` des Balanced Modulators leer lassen – Frequenzschieber und Ringmodulator laufen mit demselben internen Oszillator; zusätzlich `REF OUT` als LFO oder Audiosignal weiterverwenden.

---

<a id="as-hinweise"></a>

## 9. Hinweise und Eigenheiten

- **REF SOURCE auf EXT, aber kein Kabel an `REF`:** `SUM` und `DIFF` sind stumm (wie im Original). Das gilt auch, wenn das Gate auf EXT schaltet.
- **Schalter REF SOURCE blass und ohne Reaktion:** An `GATE` steckt ein Kabel – dann gilt nur das Gate. Kabel ziehen, und der Schalter wirkt wieder.
- **Tooltip zeigt „channel 1“, obwohl mehrere Kanäle laufen:** Gemeint ist der angezeigte Kanal; die Liste darunter zeigt alle Kanäle.
- **Umschalten per `GATE` knackt:** gewollt (hartes Umschalten). Für weiche Übergänge die Referenz eher über `CTRL`/`MOD` verändern.
- **Signal an der falschen `SIG`-Buchse:** Der Frequenzschieber verarbeitet nur `SIG` der oberen Sektion.
- **Rest-Seitenband im Analyzer:** Im Modus Analog ist das Gegen-Seitenband ca. 20–46 dB leiser sichtbar und bewegt sich bei Modulation gegenläufig. Das ist gewollt; für eine saubere Messung Modus Ideal wählen.
- **`MOD` wirkt nur auf Kanal 1:** Bei den übrigen Kanälen steht der FM-Regler noch auf 0 (Grundstellung). Kanal wählen und aufdrehen oder Rechtsklick → Apply to all 16 channels.
- **Konstante Spannung an `MOD` wirkt dauerhaft** (gleichspannungsgekoppelt), wie an `CTRL` – nur mit kubischer Kennlinie.
- **Verschiebung in Hertz, kein Transponieren:** Der Frequenzschieber addiert zu allen Teiltönen denselben Betrag in Hertz. Eine Einstellung, die z. B. C4 auf F4 schiebt (+87,6 Hz), trifft bei jeder anderen Note kein Intervall. Auch bei der C4 selbst landen die Obertöne nicht auf denen von F4 (2. Teilton 610,9 Hz statt 698,5 Hz) – daher der unharmonische Klang. Für eine harmonische, mit der Note mitlaufende Verschiebung siehe die Patch-Idee [Harmonische Verschiebung mit mitlaufender Referenz](#as-patches) ([[#8. Patch-Ideen|Obsidian]]).
- **`CTRL` (linear, Hz/V) und `MOD` (kubisch) sind nicht V/Oct** – ein Keyboard-Pitch-CV ergibt keine musikalisch gestimmte Verschiebung.
- **`REF OUT` zeigt keine negative Frequenz:** Mit Through-Zero sieht der Sinus bei negativer Referenz aus wie bei positiver; der Unterschied zeigt sich nur an `SUM`/`DIFF`.
- **Umklappen:** Referenz größer als die Signalfrequenz → `DIFF` steigt wieder an, statt weiter zu fallen.
- **Rest-Seitenband nahe 0 Hz (Through-Zero, Modus Analog):** Unterhalb von etwa 3 Hz ist die Verschiebung so sauber wie im Modus Ideal. Ein echtes Netzwerk würde dort beide Seitenbänder zusammenfallen lassen; das ist für den knackfreien Nulldurchgang bewusst ausgeblendet.

---

<a id="as-entscheidungen"></a>

## 10. Designentscheidungen

- **Notennamen mit „v“ im Hz-Feld:** In Rack steht `c4v` für die Spannung (C4 = 0 V). Im Hz-Feld von REFERENCE ergäbe das 0 Hz. Weil ich Noten gewohnheitsmäßig so eingebe, wird eine Eingabe mit „v“ am Ende hier in die Frequenz der Note umgerechnet.
- **Analoge Allpass-Ketten als Standard.** Ich wollte das Original nachbilden, nicht einen beliebigen Frequenzschieber. Die Polfrequenzen stammen aus den Bauteilwerten der Referenzdokumentation; das Rest-Seitenband gehört zum Klang. Das präzise Netzwerk gibt es als Option „Ideal“.
- **Polyphon im Minerva-Muster.** Bis 16 Kanäle, alle Regler pro Kanal einstellbar über Kanalwahl und ACTIVATE, „Apply to all 16 channels“ im Rechtsklick.
- **Keine eigene Oszillator-Sektion für den Balanced Modulator.** Ist dessen `REF` leer, liegt der interne Oszillator des Frequenzschiebers an (abschaltbar). So bleibt das Panel bei 20 HP, und Ringmodulation geht ohne Zusatzmodul.
- **REFERENCE exponentiell (1 Hz … 1 kHz).** Ein linearer Regler hätte den musikalisch wichtigen Bereich unter 50 Hz auf wenige Millimeter zusammengedrückt.
- **Steuereingänge:** Frequenzschieber 1 V = 100 Hz, additiv zum Regler; Balanced Modulator 0 … 10 V = voller Weg von zero nach ring.
- **`MOD` kubisch, gleichspannungsgekoppelt, FM-Regler als Abschwächer.** Zuerst war `MOD` wie im Original wechselspannungsgekoppelt und linear (200 Hz/V × FM-Regler³). Im Test mit einem polyphonen LFO fiel auf, dass nur Kanal 1 moduliert wurde – die FM-Regler der anderen Kanäle standen auf 0. Ich wollte, dass jeder Kanal einfach seiner eigenen Spannung folgt, mit derselben Kurve wie der Regler: 1 kHz × (V ÷ 5 V)³, ±5 V = ±1 kHz, weil die meisten LFOs mit ±5 V arbeiten. Der Hochpass fiel weg, damit auch langsame LFOs vollen Hub haben. Der FM-Regler bleibt pro Kanal und schwächt kubisch ab (Faktor = Regler³) – das fühlt sich an wie ein linearer Abschwächer vor der Buchse. Through-Zero bleibt Option im Kontextmenü.
- **Inkompatibel zu älteren Patches:** Patches mit Kabel an `MOD` klingen anders als vorher (andere Kennlinie, kein Hochpass).
- **Zusätzliche Buchse `REF OUT`** für den internen Oszillator.
- **Alle Ausgänge einfach.** Das Original hat jeden Ausgang doppelt; in Rack lassen sich mehrere Kabel an einen Ausgang stecken.
- **Oversampling nur für den Frequenzschieber.** Die Phasenlage der Ketten braucht bei 44,1/48 kHz die doppelte Rate; der Balanced Modulator hat keine Phasennetzwerke und läuft auf der Basisrate.
- **Vactrol-Zeitverhalten wie Anna-Maria** (ca. 2,4 ms ein, ca. 50 ms zurück) als Näherung, weil die Beschaltung im Original nicht sicher ablesbar war.
- **EXT ohne Kabel = Stille,** wie im Original (keine automatische Rückfallebene auf INT).
- **Panel 20 HP:** Kopfzeile wie bei den anderen Modulen, Kanalwahl links und rechts neben dem Namen; jede Eingangsbuchse des Frequenzschiebers steht unter ihrem Regler (unter REF SOURCE `GATE` und `REF` nebeneinander, der Schalter mittig darüber); Ausgänge auf dunkler Platte.
- **SIMD für die Polyphonie.** Die Engine rechnet vier Kanäle gleichzeitig. Bei 16 Kanälen sank die Last in Rack von 13 % auf etwa 5 %, klanglich ist das Ergebnis bitgleich zur vorherigen Fassung. Mit 1–4 Kanälen bringt das nichts, schadet aber auch nicht. Der Oszillator bleibt pro Kanal mit doppelter Genauigkeit, damit auch 1 Hz nicht driftet.
- **Gate-Eingang für REF SOURCE.** Ich wollte die Referenzquelle pro Kanal per Spannung umschalten können. Ist `GATE` gesteckt, gilt nur das Gate (keine Verknüpfung mit dem Schalter) – eindeutiger beim Patchen. Schmitt-Trigger 0,1 V / 1 V wie für Gates in Rack üblich. Hartes Umschalten statt Überblendung: rhythmisch scharf und ohne zusätzliche Rechenlast (eine Überblendung bräuchte ein zweites Referenz-Netzwerk pro Kanal).
- **Gate-Zustände im Tooltip.** Der gesperrte Schalter zeigt den Gate-Zustand des angezeigten Kanals, der Tooltip alle Kanäle – so ist auch bei 16 Kanälen sichtbar, welcher gerade auf EXT steht.
- **Through-Zero ohne Knacken.** Beim Durchgang durch 0 Hz knackte es hörbar, in beiden Modi. Ursache war die nachgebildete Phasenabweichung des Netzwerks: Sie wurde nur alle 32 Samples neu berechnet, sprang beim schnellen Nulldurchgang und hat bei 0 Hz einen Knick. Jetzt wird sie stetig nachgeführt (Tabelle, Glättung 1 ms) und unterhalb von etwa 3 Hz ausgeblendet. Das Original kann nicht durch null fahren, hier gibt es also kein Vorbild. Eine Vorzeichenfunktion, wie sie bei VCAs üblich ist, hilft hier nicht: Die Referenz ist bei 0 Hz nicht null, ein Vorzeichenwechsel wäre selbst ein Sprung. Seitenbandunterdrückung und Rechenlast bleiben unverändert.
