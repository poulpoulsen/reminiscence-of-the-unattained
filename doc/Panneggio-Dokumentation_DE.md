# Panneggio – Wavefolder

Modul im Plugin *reminiscence of the unattained* · 12 HP · polyphon bis 16 Kanäle · Stand 2026-12-29

> **Hinweis:** Panneggio ist ein eigenständiges Werk, stark inspiriert von der wunderbaren Buchla-Modulwelt. Es besteht keine Verbindung zu Herstellern; alle Marken gehören ihren Inhabern. Grundlage waren Schaltpläne eines analogen Oszillators aus den späten 1970er-Jahren (im Folgenden „Referenzdokumentation“ bzw. „Original“). Nachgebildet ist nur die Klangformung, nicht der ganze Oszillator.
>
> *Panneggio* ist italienisch für den Faltenwurf in der Malerei.

---

## Inhalt

1. [Überblick](#pa-ueberblick) ([[#1. Überblick|Obsidian]])
2. [Panel](#pa-panel) ([[#2. Panel|Obsidian]])
3. [Was speist welchen Former?](#pa-eingaenge) ([[#3. Was speist welchen Former?|Obsidian]])
4. [TIMBRE](#pa-timbre) ([[#4. TIMBRE|Obsidian]])
5. [SYMMETRY](#pa-symmetry) ([[#5. SYMMETRY|Obsidian]])
6. [ORDER](#pa-order) ([[#6. ORDER|Obsidian]])
7. [Steuerspannungen](#pa-cv) ([[#7. Steuerspannungen|Obsidian]])
8. [Polyphonie](#pa-poly) ([[#8. Polyphonie|Obsidian]])
9. [Kontextmenü](#pa-menu) ([[#9. Kontextmenü|Obsidian]])
10. [Technische Details](#pa-technik) ([[#10. Technische Details|Obsidian]])
11. [Patch-Ideen](#pa-patches) ([[#11. Patch-Ideen|Obsidian]])
12. [Hinweise und Eigenheiten](#pa-hinweise) ([[#12. Hinweise und Eigenheiten|Obsidian]])
13. [Designentscheidungen](#pa-entscheidungen) ([[#13. Designentscheidungen|Obsidian]])

---

<a id="pa-ueberblick"></a>

## 1. Überblick

Panneggio macht aus einfachen Wellenformen obertonreiche Klänge. Dafür hat es zwei Former:

- **Der Falter** klappt die Spitzen einer Welle um, statt sie abzuschneiden. Je lauter das Signal am Falter ist, desto mehr Falten entstehen. Am besten eignet sich ein Sinus.
- **Der zweite Former** braucht ein Dreieck. Er macht daraus eine Säge mit einem kleinen Absatz in der Mitte.

`TIMBRE` und `SYMMETRY` wirken auf beide Former, `ORDER` blendet vom Falter zum zweiten Former über.

**Schnellstart:** Dreieck eines VCO an `TRI`, `OUT` an den Mixer. `TIMBRE` aufdrehen, dann `ORDER` bewegen.

---

<a id="pa-panel"></a>

## 2. Panel

| Element | Funktion |
|---|---|
| `CHANNEL`, `ACTIVATE` | Kanal wählen, dessen Werte die Regler zeigen, siehe [Polyphonie](#pa-poly) ([[#8. Polyphonie\|Obsidian]]) |
| `TIMBRE` | Menge der Obertöne, 0 bis 100 % |
| `SYMMETRY` | Verhältnis von geraden zu ungeraden Obertönen, −100 bis +100 % |
| `ORDER` | Überblendung, 0 % = Falter, 100 % = zweiter Former |
| `ATT` | bipolarer Abschwächer für die `CV`-Buchse darunter, Mitte = aus |
| `CV` | Steuereingang, addiert sich zum Regler |
| `IN` | Audioeingang des Falters |
| `TRI` | Dreieck-Eingang |
| `OUT` | Ausgang, etwa ±5 V |

Blaue Beschriftung gehört zum Falter, rote zum zweiten Former.

---

<a id="pa-eingaenge"></a>

## 3. Was speist welchen Former?

Das entscheiden die gesteckten Kabel:

| Gesteckt | Falter bekommt | Zweiter Former bekommt | `ORDER` |
|---|---|---|---|
| nur `IN` | `IN` | nichts | ohne Wirkung, es klingt nur der Falter |
| nur `TRI` | einen Sinus, der aus `TRI` geformt wird | `TRI` | blendet zwischen zwei Klängen gleicher Tonhöhe |
| `IN` und `TRI` | `IN` | `TRI` | blendet zwischen zwei unabhängigen Klängen |

„Nur `TRI`“ entspricht dem Original. Beide Former laufen dann genau in Phase.

**Dreieck an `TRI`:** Vorgesehen sind 10 V von Spitze zu Spitze. Ein Versatz stört nicht, ein Hochpass entfernt ihn. Auch ein Dreieck mit 0 bis 10 V, wie es viele LFOs liefern, funktioniert also. Bei leiseren Dreiecken fehlt dem zweiten Former Pegel, lautere werden kräftiger.

---

<a id="pa-timbre"></a>

## 4. TIMBRE

### Falter

`TIMBRE` bestimmt, wie laut das Signal am Falter ankommt. Bei 0 % bleibt ein Sinus ein Sinus. Darüber setzen nacheinander fünf Faltstufen ein. Bei ±5 V an `IN` liegen die Einsätze ungefähr hier:

| Faltstufe | 1 | 2 | 3 | 4 | 5 |
|---|---|---|---|---|---|
| `TIMBRE` | 7 % | 28 % | 48 % | 67 % | 91 % |

Lautere Signale werden stärker gefaltet, auch über die Stellung 100 % hinaus.

### Zweiter Former

`TIMBRE` blendet vom Sinus zur Säge. Bei etwa 50 % ist die Form weitgehend erreicht, danach wird sie nur noch schärfer. Der Pegel bleibt über den ganzen Regler bei etwa ±5 V.

![Wellenformen des zweiten Formers](figures/Panneggio_SecondShaper.svg)<br>
*`OUT` bei `ORDER` 100 %, Dreieck mit 110 Hz an `TRI`. Senkrecht Volt, waagerecht Millisekunden.*

---

<a id="pa-symmetry"></a>

## 5. SYMMETRY

`SYMMETRY` verschiebt bei beiden Formern das Verhältnis von geraden und ungeraden Obertönen.

| Stellung | Falter | Zweiter Former bei hohem `TIMBRE` |
|---|---|---|
| Mitte | nur ungerade Obertöne, hohler Klang | nur ungerade Obertöne |
| zu den Anschlägen hin | gerade Obertöne kommen dazu | gerade Obertöne überwiegen, der Klang rückt fast eine Oktave höher |

Links und rechts klingen gleich, die Welle ist nur gespiegelt. Hörbar wird der Unterschied, wenn sich das Signal mit anderen mischt oder etwas moduliert.

Für den Falter gibt es im [Kontextmenü](#pa-menu) ([[#9. Kontextmenü|Obsidian]]) einen größeren Bereich (*Symmetry range*). Für den zweiten Former ändert sich dadurch nichts.

---

<a id="pa-order"></a>

## 6. ORDER

`ORDER` blendet zwischen den Formern: 0 % ist nur der Falter, 100 % nur der zweite Former. In der Mitte sind beide gleich stark beteiligt. Der Weg ist leicht S-förmig, nahe den Anschlägen ändert sich also wenig.

`ORDER` wirkt nur mit einem Kabel an `TRI`.

---

<a id="pa-cv"></a>

## 7. Steuerspannungen

| Eingang | Bereich | Wirkung bei `ATT` +100 % |
|---|---|---|
| `TIMBRE` `CV` | 0 bis 10 V | 10 V = ganzer Reglerweg |
| `SYMMETRY` `CV` | ±5 V | 5 V = von der Mitte bis zum Anschlag |
| `ORDER` `CV` | 0 bis 10 V | 10 V = ganzer Reglerweg |

- `ATT` ist bipolar: In der Mitte (Standard) wirkt die CV nicht, links davon umgekehrt.
- Die CV addiert sich zum Regler, die Summe endet an den Anschlägen. Für den vollen Hub nach oben stehen `TIMBRE` und `ORDER` auf 0 %, `SYMMETRY` für beide Richtungen in der Mitte.
- Bipolare CV geht auch an `TIMBRE` und `ORDER`: ±5 V bewegen den Regler um ±50 %, am besten aus der Mitte.
- Alle CV-Eingänge arbeiten ohne Trägheit bis in den Audiobereich.

---

<a id="pa-poly"></a>

## 8. Polyphonie

Jeder der 16 Kanäle hat eigene Werte für alle sechs Regler. Das Panel zeigt immer einen Kanal:

1. Am Knopf `CHANNEL` den Kanal wählen. Die Zahl wird orange.
2. `ACTIVATE` drücken. Jetzt zeigen die Regler die Werte dieses Kanals, die Zahl wird grün.

Rechtsklick auf einen Regler, **Apply to all 16 channels**, überträgt seinen Wert auf alle Kanäle.

In der Einstellung Auto richtet sich die Kanalzahl nach dem Eingang mit den meisten Kanälen, CV-Eingänge eingeschlossen. Ein Mono-Kabel wirkt auf alle Kanäle.

---

<a id="pa-menu"></a>

## 9. Kontextmenü

| Eintrag | Optionen | Standard |
|---|---|---|
| **Oversampling** | Auto / None / 2x / 4x / 8x | Auto |
| **Output stage** | Circuit / Clean | Circuit |
| **Symmetry range** | Normal / Extended | Normal |
| **Output lowpass** | an / aus | an |
| **AC-coupled TRI input** | an / aus | an |
| **AC-coupled output** | an / aus | an |
| **Channels** | Auto / 1–16 | Auto |

- **Oversampling:** höhere Werte verringern Aliasing und kosten mehr Rechenzeit. Auto nimmt 4x bei 44,1 und 48 kHz, 2x bei 88,2 und 96 kHz, darüber keines.
- **Output stage:** betrifft nur den Falter. *Circuit* folgt der Schaltung des Originals: Ein Begrenzer rundet die Falten ab, der Pegel bleibt über Tonhöhe und `TIMBRE` ziemlich gleichmäßig. *Clean* begrenzt nur bei Übersteuerung. Hohe Töne werden dort durch den Tiefpass deutlich leiser.
- **Symmetry range:** *Extended* verschiebt das Signal am Falter um bis zu ±2 V statt ±0,6 V.
- **Output lowpass:** ein sanfter Tiefpass (1,3 kHz, 6 dB pro Oktave) hinter dem Falter, wie im Original. Ohne ihn klingt der Falter schärfer.
- **AC-coupled TRI input:** Hochpass mit 1 Hz, entfernt einen Versatz am Dreieck. Für Dreiecke unter etwa 5 Hz ausschalten, dann muss das Dreieck aber wirklich ±5 V haben.
- **AC-coupled output:** Hochpass mit 1 Hz am Ausgang. Für langsame Steuerspannungen ausschalten.

Die Einstellungen gelten für alle Kanäle und werden mit dem Patch gespeichert.

---

<a id="pa-technik"></a>

## 10. Technische Details

- **Falter:** fünf Stufen parallel zu einem direkten Weg, Schwellen und Steigungen aus den Bauteilwerten der Referenzdokumentation berechnet. Die Knicke der Kennlinie werden über jedes Sample gemittelt (ADAA), das verringert Aliasing zusätzlich zum Oversampling.
- **Zweiter Former:** Das Dreieck läuft durch zwei Dioden, dadurch entsteht der Absatz um 0 V. An jeder Spitze des Dreiecks wechselt das Vorzeichen, daher die Sprünge. Eine Spitze gilt als erreicht, wenn das Dreieck 50 mV zurückgelaufen ist.
- **Zacken an den Sprüngen:** Sie stammen von minBLEP, das die Sprünge auf den darstellbaren Frequenzbereich begrenzt. Das ist kein Übersteuern.
- **Überblendung im zweiten Former:** Kennlinie eines typischen Optokopplers; der genaue Typ geht aus der Referenzdokumentation nicht hervor. Ein Pegelausgleich hält die Spitze bei 5 V.
- **Laufzeit:** bei 48 kHz und 4x etwa 35 Samples (0,7 ms), ohne Oversampling höchstens 4 Samples.
- **Rechenzeit:** Vier Kanäle werden gleichzeitig berechnet. Ein Kabel an `TRI` verdoppelt den Aufwand ungefähr.
- **Bypass:** `IN` → `OUT`.

---

<a id="pa-patches"></a>

## 11. Patch-Ideen

- **Klassische Klangfarbenfahrt:** Dreieck an `TRI`, `ORDER` auf 0 %, eine Hüllkurve auf `TIMBRE` `CV`. Der Klang öffnet und schließt sich ähnlich wie mit einem Filter, aber mit wandernden Obertönen.
- **Atmende Symmetrie:** ein langsamer LFO (±5 V) auf `SYMMETRY` `CV`, `ATT` wenig aufgedreht.
- **Zwei Stimmen, ein Regler:** VCO 1 an `IN`, das Dreieck von VCO 2 an `TRI`, beide leicht verstimmt oder im Intervall. `ORDER` blendet dazwischen.
- **Wandernde Klangfarbe:** `OUT` von Azzardo Fluctuating auf `ORDER` `CV`, `SHAPE` links.
- **Metallisch:** ein zweiter Oszillator im Audiobereich auf `TIMBRE` `CV` oder `SYMMETRY` `CV`.
- **Akkord mit eigenen Farben:** polyphones Dreieck an `TRI`, pro Kanal ein anderer Wert für `TIMBRE` und `ORDER`.
- **Wellenformer für LFOs:** langsames Dreieck an `TRI`, *AC-coupled TRI input* und *AC-coupled output* aus. `ORDER` und `SYMMETRY` ergeben ungewöhnliche Modulationskurven.

---

<a id="pa-hinweise"></a>

## 12. Hinweise und Eigenheiten

- **`ORDER` bewirkt nichts:** An `TRI` fehlt ein Kabel.
- **CV ohne Wirkung:** `ATT` steht in der Mitte (Standard, 0 %).
- **Der Ausgang ist oben flach, die untere Hälfte fehlt:** Das Dreieck hat einen Versatz und *AC-coupled TRI input* ist aus.
- **Nach dem Einstecken an `TRI` dauert es kurz, bis die Kurve in der Mitte sitzt:** Bei einem Dreieck mit Versatz braucht der Hochpass knapp eine Sekunde.
- **`TIMBRE` auf 0 % und trotzdem Obertöne:** Bei `SYMMETRY` nahe am Anschlag oder sehr lautem Signal erreicht der Falter schon die erste Schwelle.
- **Andere Wellenformen an `TRI`:** erlaubt. Der zweite Former achtet nur auf Spannung und Laufrichtung. Säge und Rechteck ergeben raue, wenig vorhersehbare Klänge.
- **LFO als Klangquelle:** Zum Ausprobieren geht das. Ein VCO klingt bei hohen Tönen sauberer.

---

<a id="pa-entscheidungen"></a>

## 13. Designentscheidungen

- **Eigenständiges Modul statt ganzer Oszillator.** Für Rack gibt es sehr gute VCOs. So lassen sich auch ganz andere Quellen formen.
- **Eigene Eingänge für beide Former.** Im Original hängen beide am selben Oszillator. Mit nur `TRI` ist das hier genauso, mit beiden Kabeln werden daraus zwei unabhängige Klänge.
- **`SYMMETRY` bipolar.** Im Original geht der Weg nur in eine Richtung. Die Mitte ist jetzt der symmetrische Klang.
- **`TIMBRE` ohne tote Zone.** Im Original passiert auf dem ersten Stück des Reglers beim zweiten Former nichts.
- **CV ohne Trägheit.** Die Optokoppler des Originals reagieren verzögert. Ohne Verzögerung sind schnelle Modulationen möglich; wer es träger mag, setzt einen Slew davor.
- **Gleichbleibender Pegel beim zweiten Former.** Mit der angenommenen Optokoppler-Kennlinie allein würde er beim Aufdrehen mehr als doppelt so laut. Die Referenzdokumentation nennt aber denselben Pegel an beiden Enden, und so ist er auch leichter zu spielen.
- **Circuit und Clean.** Beide bleiben wählbar. Circuit klingt runder und ist der Standard.
- **Hochpass an `TRI`.** Beim ersten Test hing ein LFO mit 0 bis 10 V am Eingang, und die halbe Welle fehlte. Das soll niemandem sonst passieren.
