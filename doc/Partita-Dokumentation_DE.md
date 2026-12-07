# Partita – 10-Band-Filterbank (mit Expander Campi)

Modul im Plugin *reminiscence of the unattained* · 22 HP · polyphon bis 16 Kanäle · Expander Campi 8 HP · Stand 2026-12-07

> **Hinweis:** Partita ist ein eigenständiges Werk, stark inspiriert von der wunderbaren Buchla-Modulwelt. Es besteht keine Verbindung zu Herstellern; alle Marken gehören ihren Inhabern. Grundlage waren der Schaltplan einer festen Filterbank mit zehn Kanälen aus den frühen 1970er-Jahren sowie eine veröffentlichte Analyse ihrer Bandpässe (im Folgenden „Referenzdokumentation“ bzw. „Original“).
>
> Der Name stammt von Sofonisbas Gemälde „Die Schachpartie“, auf dem ihre Schwestern Lucia, Minerva und Europa Schach spielen – die ungeraden und geraden Bänder sind auf dem Panel wie ein Schachbrett eingefärbt. Der Expander **Campi** ist nach Bernardino Campi benannt, Sofonisbas erstem Lehrer.

---

## Inhalt

1. [Überblick](#pa-ueberblick) ([[#1. Überblick|Obsidian]])
2. [Panel](#pa-panel) ([[#2. Panel|Obsidian]])
3. [Bänder und Signalfluss](#pa-baender) ([[#3. Bänder und Signalfluss|Obsidian]])
4. [Wellenform und Phase](#pa-phase) ([[#4. Wellenform und Phase|Obsidian]])
5. [Polyphonie und Kanalwahl](#pa-poly) ([[#5. Polyphonie und Kanalwahl|Obsidian]])
6. [Campi – Hüllkurvenfolger](#pa-campi) ([[#6. Campi – Hüllkurvenfolger|Obsidian]])
7. [Kontextmenü](#pa-menu) ([[#7. Kontextmenü|Obsidian]])
8. [Technische Details](#pa-technik) ([[#8. Technische Details|Obsidian]])
9. [Patch-Ideen](#pa-patches) ([[#9. Patch-Ideen|Obsidian]])
10. [Hinweise und Eigenheiten](#pa-hinweise) ([[#10. Hinweise und Eigenheiten|Obsidian]])
11. [Designentscheidungen](#pa-entscheidungen) ([[#11. Designentscheidungen|Obsidian]])

---

<a id="pa-ueberblick"></a>

## 1. Überblick

Partita teilt ein Signal in zehn feste Frequenzbänder auf: einen Tiefpass (A), acht Bandpässe von 200 Hz bis 3,2 kHz (B–I) und einen Hochpass (J). Jedes Band hat

- einen **Pegelregler** (Audio-Kennlinie, wie ein logarithmisches Poti),
- einen **LEVEL-CV-Eingang**, der den Regler per Spannung abschwächt,
- einen **Einzelausgang** (`BAND OUT`), der das Band unabhängig vom Regler liefert.

Die Summe aller Bänder liegt an `SUM`, zusätzlich getrennt an `ODD` (Bänder A C E G I) und `EVEN` (Bänder B D F H J). Mit allen Reglern auf Maximum entspricht das Spektrum an `SUM` weitgehend dem Eingang. Senkt man einzelne Bänder ab, entstehen Kerben im Spektrum – daher die Verwandtschaft zu Kammfiltern. Werden die Bänder per CV bewegt, entstehen sprechende, formantartige Klangfarben.

Alle Filter sind aus den Bauteilwerten des Originals berechnet, einschließlich der wechselnden Polarität der Bänder und der Ein- und Ausgangsstufen.

Der Expander **Campi** liefert für jedes Band eine Hüllkurve als Steuerspannung. Zusammen mit einer zweiten Partita entsteht daraus ein Vocoder, siehe [Campi – Hüllkurvenfolger](#pa-campi) ([[#6. Campi – Hüllkurvenfolger|Obsidian]]).

---

<a id="pa-panel"></a>

## 2. Panel

Alle Ein- und Ausgänge sind polyphon. Die zehn Pegelregler gelten **pro Kanal**, siehe [Polyphonie und Kanalwahl](#pa-poly) ([[#5. Polyphonie und Kanalwahl|Obsidian]]).

### 2.1 Kopfzeile

| Element | Funktion |
|---|---|
| `CHANNEL` (links) | wählt den Kanal 1–16, dessen Werte die Regler zeigen sollen; Ziffer grün = wird angezeigt, amber = noch nicht übernommen |
| `ACTIVATE` (rechts) | übernimmt die Kanalwahl: die Regler springen auf die gespeicherten Werte dieses Kanals |

### 2.2 Bandspalten A–J

Zehn Spalten im 10-mm-Raster. Die Bänder A C E G I sind blau beschriftet (Farbe von Section A), B D F H J orange (Farbe von Section B) – wie die Felder eines Schachbretts und passend zu den Ausgängen `ODD` und `EVEN`.

Von oben nach unten:

| Zeile | Funktion |
|---|---|
| Buchstabe und Frequenz | Bandname A–J und Nennfrequenz wie auf dem Original-Panel (`100` … `7k`) |
| Pegelregler | Pegel des Bandes in `SUM`/`ODD`/`EVEN`, Anzeige in dB, links = stumm (`-inf`), Mitte = −20 dB, rechts = 0 dB (Standard) |
| `LEVEL CV` | Steuerspannung für den Pegel des Bandes, schwächt den Regler ab (0–10 V) |
| `BAND OUT` (dunkle Platte) | Bandsignal, **vor** Regler und CV |

**Werteingabe per Rechtsklick:** Der Pegel lässt sich in dB eintippen (z. B. `-6` oder `-12,5`); Werte unter −120 dB oder `-inf` ergeben Stille.

### 2.3 Eingang und Ausgänge

| Buchse | Signal |
|---|---|
| `IN` (Rahmen INPUT) | Audioeingang |
| `ODD` (dunkle Platte) | Summe der Bänder A C E G I, nach Regler und CV |
| `EVEN` (dunkle Platte) | Summe der Bänder B D F H J, nach Regler und CV |
| `SUM` (dunkle Platte) | Summe aller Bänder: `ODD` + `EVEN` |

---

<a id="pa-baender"></a>

## 3. Bänder und Signalfluss

### 3.1 Die zehn Bänder

| Band | Art | Nennfrequenz | Güte Q | Polarität |
|---|---|---|---|---|
| A | Tiefpass 3. Ordnung | 100 Hz (−3 dB bei ≈ 160 Hz) | – | invertiert |
| B | Bandpass | 200 Hz | 4,5 | invertiert |
| C | Bandpass | 350 Hz | 5,4 | nicht invertiert |
| D | Bandpass | 500 Hz | 5,9 | invertiert |
| E | Bandpass | 700 Hz | 5,4 | nicht invertiert |
| F | Bandpass | 1 kHz | 6,0 | invertiert |
| G | Bandpass | 1,4 kHz | 5,2 | nicht invertiert |
| H | Bandpass | 2 kHz | 7,0 | invertiert |
| I | Bandpass | 3,2 kHz | 3,7 | nicht invertiert |
| J | Hochpass 3. Ordnung | 7 kHz laut Panel (−3 dB bei ≈ 3,9 kHz) | – | nicht invertiert |

Die Panel-Beschriftung von A und J folgt dem Original und ist nur grob: Der Tiefpass reicht etwas höher, der Hochpass setzt deutlich früher ein als angegeben. Die Bandpässe liegen genau auf ihrer Nennfrequenz.

**Polarität:** Wie im Original hängen A, B, D, F und H am Eingangssignal, C, E, G, I und J an einer invertierten Kopie. Benachbarte Bänder haben dadurch meist entgegengesetzte Polarität (Ausnahmen: A/B und I/J). Das glättet die Summe in den Übergängen und gehört zum Klang, siehe [Wellenform und Phase](#pa-phase) ([[#4. Wellenform und Phase|Obsidian]]).

### 3.2 Pegelregler

Die Regler haben eine Audio-Kennlinie wie das logarithmische Poti des Originals: Verstärkung = Stellung^3,32. Damit liegt die Mitte bei −20 dB, ein Viertel bei −40 dB. Der Tooltip zeigt den Wert in dB.

| Stellung | Pegel |
|---|---|
| 100 % | 0 dB (Standard) |
| 75 % | −8,3 dB |
| 50 % | −20 dB |
| 25 % | −40 dB |
| 0 % | stumm |

Die Regler wirken auf `SUM`, `ODD` und `EVEN`, **nicht** auf die Einzelausgänge.

### 3.3 LEVEL CV

Die Spannung an `LEVEL CV` schwächt den Regler ab – der Regler ist der Höchstpegel:

- **10 V** = Reglerwert (keine Abschwächung)
- **ohne Kabel** = wie 10 V
- **0 V oder negativ** = stumm
- dazwischen exponentiell, etwa **6 dB pro Volt**

| Spannung | Abschwächung |
|---|---|
| 10 V | 0 dB |
| 9 V | −6 dB |
| 8 V | −12 dB |
| 5 V | −30 dB |
| 1 V | ≈ −60 dB |
| 0 V | stumm |

Die Kurve ist so verschoben, dass sie bei 0 V genau auf null endet; oberhalb von etwa 1 V ist sie praktisch eine reine 6-dB-pro-Volt-Kennlinie. Dieselbe Kennlinie haben die Ausgänge von Campi – Campi A–J auf LEVEL CV A–J überträgt Pegelunterschiede deshalb im richtigen Maß.

Ein Mono-Kabel an `LEVEL CV` wirkt auf alle Kanäle.

### 3.4 Einzelausgänge `BAND OUT`

Jeder Einzelausgang liefert das Band direkt hinter dem Filter, **vor** Pegelregler und LEVEL CV – wie im Original. So lassen sich einzelne Bänder abgreifen und extern weiterverarbeiten, unabhängig davon, was in der Summe zu hören ist. Die Polarität entspricht der Tabelle in 3.1.

### 3.5 ODD, EVEN und SUM

`ODD` (A C E G I) und `EVEN` (B D F H J) sind zwei ineinander verzahnte Teilsummen, jeweils nach Regler und CV. `SUM` ist genau `ODD` + `EVEN`.

Mit allen Reglern auf Maximum zeigt der Frequenzgang von `ODD` und `EVEN` Kerben von etwa 14–18 dB zwischen den eigenen Bändern – dort liegt jeweils ein Band der anderen Gruppe. Auf zwei Kanäle verteilt (z. B. `ODD` links, `EVEN` rechts) entsteht ein breites Stereobild, das sich in Mono wieder zum vollen Spektrum ergänzt.

Der Summenfrequenzgang ist nicht ganz glatt: Zwischen 150 Hz und 4 kHz schwankt er um einige dB. Das gehört zur Bauart (siehe 4).

### 3.6 Pegel

Partita ist kein Abschwächer: In der Bandmitte liegen die Bänder etwas **über** dem Eingangspegel. Berechnet mit der Engine bei 48 kHz, Sinus mit 5 V Spitze, alle Regler auf Maximum:

| Band (Messfrequenz) | `BAND OUT` | `SUM` |
|---|---|---|
| A (60 Hz) | +0,2 dB | +1,5 dB |
| B (200 Hz) | +3,3 dB | +4,9 dB |
| C – G | +1,9 dB | +1,9 … +2,5 dB |
| H (2 kHz) | +3,4 dB | +1,6 dB |
| I (3,2 kHz) | +1,8 dB | +4,8 dB |
| J (10 kHz) | −0,2 dB | +0,8 dB |

Ein Signal mit 10 Vss kommt also mit bis zu knapp 18 Vss an `SUM` heraus. Es gibt keine Begrenzung; der nachfolgende Mixer oder VCA sollte das vertragen.

Ein- und Ausgang sind wie im Original wechselspannungsgekoppelt (Hochpass je ca. 10 Hz): Gleichanteile werden entfernt, Partita eignet sich nicht für Steuerspannungen.

---

<a id="pa-phase"></a>

## 4. Wellenform und Phase

Partita verändert die Form einer Wellenform auch dann deutlich, wenn alle Regler auf Maximum stehen und das Spektrum am SUM-Ausgang dem Eingang weitgehend entspricht. Ein Sägezahn kommt zum Beispiel nicht als Sägezahn heraus: Die steile Flanke verschwindet, stattdessen entstehen Zacken mit kurzem Nachschwingen.

Das ist kein Fehler, sondern eine Eigenschaft jeder Filterbank dieser Bauart:

- **Phasendrehung je Band:** Jeder Bandpass verschiebt die Phase der Obertöne in seinem Bereich um mehr als 180°. Obertöne zwischen zwei Bändern erhalten Anteile aus beiden Bändern mit unterschiedlicher Phase.
- **Wechselnde Polarität:** Benachbarte Bänder haben überwiegend entgegengesetzte Polarität (wie in der Vorlage, siehe 3.1). In den Übergängen addieren oder subtrahieren sich die Anteile, daher auch die Welligkeit von einigen dB im Summenfrequenzgang.
- **Unterschiedliche Laufzeiten:** Schmale Bandpässe bei tiefen Frequenzen verzögern stärker als die hohen. Grob gilt für die Laufzeit in der Bandmitte Q/(π·f): etwa 7 ms bei 200 Hz, 2 ms bei 1 kHz, 0,4 ms bei 3,2 kHz. Die Grundwelle kommt also später an als die hohen Obertöne.

Eine Wellenform wie der Sägezahn entsteht nur, wenn alle Obertöne in einer bestimmten Phasenlage zueinander stehen. Verschiebt sich diese Lage, ändert sich die Kurvenform, obwohl die Lautstärke jedes Obertons fast gleich bleibt. Ein Spektrumanalysator zeigt daher kaum einen Unterschied, ein Oszilloskop einen deutlichen.

Ein Sinus bleibt ein Sinus, er wird nur verschoben und je nach Frequenz etwas lauter oder leiser.

Das Gehör ist für gleichbleibende Phasenverschiebungen wenig empfindlich, deshalb klingt das Signal bei voll aufgedrehten Reglern trotzdem nahe am Original. Hörbar wird der Charakter der Filterbank, sobald Bänder abgesenkt oder per CV moduliert werden.

---

<a id="pa-poly"></a>

## 5. Polyphonie und Kanalwahl

Partita verarbeitet bis zu 16 Kanäle. Jeder Kanal hat eigene Werte für alle zehn Pegelregler (160 Regler insgesamt) – z. B. für jede Stimme eine andere Klangfarbe.

**Bedienung wie bei Minerva:**

1. Mit `CHANNEL` den gewünschten Kanal wählen (Ziffer wird amber).
2. `ACTIVATE` drücken – die Regler zeigen jetzt die Werte dieses Kanals (Ziffer grün).
3. Regler einstellen; sie wirken nur auf diesen Kanal.

**Rechtsklick auf einen Pegelregler** bietet drei Einträge, jeweils ein Undo-Schritt:

| Eintrag | überträgt den Wert auf |
|---|---|
| **Apply to all 16 channels** | dasselbe Band in allen Kanälen |
| **Apply to all 10 bands** | alle Bänder des angezeigten Kanals |
| **Apply to all bands and channels** | alle 160 Regler |

Nacheinander „bands“ und „channels“ erreicht **nicht** alle Regler, denn „channels“ betrifft nur das Band des angeklickten Reglers. Für „alles auf einen Wert“ den dritten Eintrag nehmen.

**Kanalzahl:** Standardmäßig richtet sie sich nach dem Eingang mit den meisten Kanälen – `IN` oder einer der zehn `LEVEL CV`-Eingänge (Auto, mindestens 1). Im Kontextmenü lässt sie sich fest auf 1–16 einstellen.

- Ein Mono-Signal an `IN` geht auf alle Kanäle. Mit einem polyphonen CV-Kabel entstehen so mehrere unterschiedlich gefilterte Fassungen desselben Signals.
- Führt ein polyphones Kabel weniger Kanäle als laufen, bekommen die übrigen 0 V – an `LEVEL CV` heißt das: stumm.

**„(channel n)“ in Tooltips:** Der Tooltip eines Reglers nennt den Kanal, dessen Werte gerade angezeigt werden – nicht, wie viele Kanäle laufen.

**Rechenlast in Vierergruppen:** Partita rechnet intern immer vier Kanäle gleichzeitig. 1–4 Kanäle kosten daher gleich viel, erst ab 5, 9 und 13 Kanälen steigt die Last stufenweise.

---

<a id="pa-campi"></a>

## 6. Campi – Hüllkurvenfolger

Campi (8 HP) liefert für jedes der zehn Bänder eine Hüllkurve als Steuerspannung. Gemessen wird das Bandsignal direkt hinter dem Filter, also vor Pegelregler und LEVEL CV: Campi zeigt, was im Eingangssignal steckt, unabhängig von der Reglerstellung.

### 6.1 Panel

| Element | Funktion |
|---|---|
| `LINK` | leuchtet, wenn Campi von einer Partita bedient wird |
| **ATTACK** | Anstiegszeit 1–100 ms (Standard 5 ms), für alle Bänder gemeinsam |
| **RELEASE** | Abfallzeit 10 ms–2 s (Standard 100 ms), für alle Bänder gemeinsam |
| `ENVELOPE OUT` A–J | zehn Ausgänge in zwei Spalten: links A C E G I (blau), rechts B D F H J (orange), zeilenweise in Bandreihenfolge (A B / C D / … / I J) |

### 6.2 Ausgänge

- **Logarithmisch, 1 V entspricht 6 dB.** Ein voll ausgesteuertes Band (Sinus mit 10 Vss in der Bandmitte) ergibt knapp 10 V, 6 dB leiser 1 V weniger, Stille 0 V. Mit langer Attack folgt die Spannung eher dem Mittelwert als den Spitzen (bis etwa 0,65 V weniger).
- Die Kennlinie passt zu den LEVEL-CV-Eingängen von Partita: Campi-Ausgang A–J einer Partita auf LEVEL CV A–J einer zweiten Partita überträgt das Spektrum des ersten Signals auf das zweite (Vocoder).
- **Polyphon:** so viele Kanäle wie die Partita.
- ATTACK und RELEASE wirken nur bei Pegeländerungen. Bei gleichbleibendem Signal steht die Spannung ruhig (z. B. 6,2 V bei einem Sägezahn), und die Regler zeigen keine sichtbare Wirkung.

### 6.3 Andocken

- Campi **rechts** neben einer Partita gehört immer zu ihr.
- Campi **links** neben einer Partita gehört zu ihr, wenn links vom Campi keine weitere Partita steht und die Partita rechts keinen eigenen Campi hat.
- Eine Partita bedient höchstens einen Campi.
- In der Reihe „Partita 1 | Campi | Partita 2“ gehört Campi zu Partita 1 – das ist der übliche Vocoder-Aufbau.
- Ohne Partita liegen an allen Ausgängen 0 V, `LINK` ist dunkel.
- Die Folger werden nur gerechnet, wenn mindestens eine Campi-Buchse belegt ist. Beim Einstecken des ersten Kabels starten sie bei 0 V.

---

<a id="pa-menu"></a>

## 7. Kontextmenü

| Eintrag | Optionen | Standard |
|---|---|---|
| **Channels** | Auto / 1–16 | Auto |

Die Einstellung wird mit dem Patch gespeichert, ebenso der gewählte und der angezeigte Kanal.

---

<a id="pa-technik"></a>

## 8. Technische Details

- **Modell:** Jedes Band wird unabhängig gerechnet, die Abgriffe des Eingangsteilers sind ideal (keine Belastung durch die Nachbarbänder). Die Bandpässe sind aktive Filter 3. Ordnung; ihre Übertragungsfunktion stammt aus den Bauteilwerten, die Abgleichwerte der Trimmer aus der Referenzdokumentation. Tief- und Hochpass sind Sallen-Key-Filter 3. Ordnung.
- **Diskretisierung:** Jedes Filter wird in einen Biquad und ein Filter 1. Ordnung zerlegt und bilinear mit Prewarping auf die Bandmitte umgerechnet (Tiefpass auf 100 Hz, Hochpass auf 4 kHz). Die sehr hohen Pole der Rückkopplungskondensatoren (28–72 kHz) werden nahe der Nyquistgrenze durch ein angepasstes Filter 1. Ordnung ersetzt, damit bei 44,1/48 kHz kein Höhenverlust bei 15–18 kHz entsteht.
- **Genauigkeit:** Gegen das analoge Modell bei 44,1/48/96/192 kHz bis 0,2 × Abtastrate höchstens 0,9 dB Abweichung, `SUM` bis 15 kHz innerhalb ±0,55 dB; Spitzen auf der Nennfrequenz (±0,3 %).
- **Abweichung vom vollständigen Schaltkreis:** Im echten Gerät belasten sich die Bänder gegenseitig. Gegen eine Analyse des gesamten Kreises weicht das Modell an `SUM` im Mittel um 0,6 dB ab, höchstens um 1,9 dB, vor allem oberhalb 3 kHz und in den Senken.
- **Ein-/Ausgangsstufe:** Eingang −1,18 (+1,45 dB) mit Hochpass ca. 10 Hz; Ausgang mit Koppelhochpass ca. 10 Hz und der im Original vermerkten Pegelkorrektur der letzten Stufe.
- **Abtastrate:** Bei einem Wechsel werden die Koeffizienten neu berechnet und alle Filterzustände zurückgesetzt.
- **Polyphonie:** Die Koeffizienten sind für alle Kanäle gleich; jeder Viererblock von Kanälen hat einen eigenen Zustand und wird mit SIMD gerechnet. Die Reglerkennlinie wird nur bei Änderung neu berechnet; ein LEVEL-CV-Eingang ohne Kabel wird nicht gerechnet.
- **Campi:** Gleichrichter plus Attack/Release-Glättung je Band, danach Logarithmus. Bezugspegel je Band = Spitzenwert des Bandsignals bei 10 Vss-Sinus in der Bandmitte (A: 60 Hz, J: 10 kHz). Campi ist ein reiner Buchsen- und Reglerträger; die Folger rechnet Partita.
- **Bypass:** `IN` → `SUM`.

---

<a id="pa-patches"></a>

## 9. Patch-Ideen

- **Vocoder:** Partita 1 | Campi | Partita 2 nebeneinander. Sprache oder Drumloop an `IN` von Partita 1, Campi A–J auf `LEVEL CV` A–J von Partita 2, an `IN` von Partita 2 ein obertonreicher Träger (Sägezahn, Rauschen, Akkord). `SUM` von Partita 2 klingt mit dem Spektrum des ersten Signals. ATTACK kurz (2–5 ms) für Verständlichkeit, RELEASE 50–150 ms.
- **Sprechende Klangfarben:** Sägezahn an `IN`, einige Bänder abgesenkt, langsame LFOs (mit Offset, 0–10 V) auf zwei oder drei benachbarte `LEVEL CV` – die Formanten wandern.
- **Spektral-Sequenzer:** Ausgänge von Sofonisba oder Lucia (0–10 V) auf mehrere `LEVEL CV`. Jede Stage ergibt eine andere Klangfarbe; mit Slope gleiten die Übergänge.
- **Hüllkurve auf die Höhen:** Eine Hüllkurve (z. B. Europa) auf `LEVEL CV` H, I und J – der Anschlag ist hell, der Ausklang dunkel. Die tiefen Bänder bleiben ohne Kabel auf Reglerpegel.
- **Breites Stereo:** `ODD` links, `EVEN` rechts. In Mono ergänzt sich das wieder zum vollen Spektrum.
- **Zehn Stimmen aus Rauschen:** Rauschen an `IN`, die Einzelausgänge `BAND OUT` an zehn VCAs oder Lowpass-Gates (z. B. Anna-Maria) – jedes Band wird eine eigene, gestimmte Rauschstimme.
- **Kammfilter-Effekt:** Jedes zweite Band ganz absenken (oder nur `ODD` bzw. `EVEN` abhören) – das Spektrum bekommt regelmäßige Lücken.
- **Jede Stimme eigene Farbe:** Polyphones Signal an `IN`, pro Kanal andere Reglerwerte über `CHANNEL`/`ACTIVATE`.
- **Campi als Modulationsquelle:** Campi J (Höhen) auf einen Trigger- oder Gate-Eingang über einen Komparator – Zischlaute oder Hi-Hats lösen Ereignisse aus. Campi A (Bass) als Ducking-CV für einen VCA.

---

<a id="pa-hinweise"></a>

## 10. Hinweise und Eigenheiten

- **Wellenform am Oszilloskop verändert, Spektrum gleich:** gewollt, siehe [Wellenform und Phase](#pa-phase) ([[#4. Wellenform und Phase|Obsidian]]).
- **Einzelausgang reagiert nicht auf den Regler:** gewollt, `BAND OUT` liegt vor Regler und CV.
- **Band stumm, obwohl der Regler offen ist:** An `LEVEL CV` steckt ein Kabel mit 0 V oder negativer Spannung – oder ein polyphones Kabel mit weniger Kanälen als laufen.
- **Bipolarer LFO an `LEVEL CV`:** Die negative Hälfte schaltet das Band stumm. Für ein gleichmäßiges Pendeln einen unipolaren LFO (0–10 V) oder einen Offset verwenden.
- **Ohne Kabel = 10 V:** Ein Band ohne CV-Kabel klingt mit dem Reglerwert.
- **A und J reichen anders als beschriftet:** Der Tiefpass A hat −3 dB bei etwa 160 Hz, der Hochpass J bei etwa 3,9 kHz (Panel: 100 bzw. 7k, wie im Original).
- **`SUM` lauter als der Eingang:** bis etwa +5 dB in der Bandmitte, siehe 3.6.
- **Keine Steuerspannungen:** Ein- und Ausgang entfernen Gleichanteile (Hochpass ca. 10 Hz).
- **„Apply to all 10 bands“, danach „Apply to all 16 channels“, und trotzdem stehen Regler anders:** Der zweite Eintrag betrifft nur ein Band. Für alle 160 Regler „Apply to all bands and channels“.
- **Campi-Regler ohne sichtbare Wirkung:** ATTACK und RELEASE zeigen sich nur bei Pegeländerungen, nicht bei gleichbleibendem Signal.
- **Campi liefert 0 V, `LINK` dunkel:** Kein passender Nachbar, oder die Partita bedient schon einen anderen Campi (siehe 6.3).

---

<a id="pa-entscheidungen"></a>

## 11. Designentscheidungen

- **Vereinfachtes Modell mit unabhängigen Bändern.** Der vollständige Kreis wäre ein gekoppeltes System mit zwölf Zuständen je Bus, drei- bis viermal so rechenintensiv und schwerer zu testen und zu erweitern. Die Abweichung am `SUM` liegt im Mittel bei 0,6 dB. Vorlage ist der Originalplan mit Spannungsteiler am Eingang, nicht ein späterer Nachbau ohne Teiler (dort sind die Bänder deutlich breiter).
- **Abgleich nach der Referenzdokumentation.** Die Trimmerwerte stammen aus einer veröffentlichten Analyse; damit liegen alle Bandpässe auf ihrer Nennfrequenz mit der Güte des Originals.
- **Polarität wie im Original.** Die wechselnde Polarität der Bänder bleibt erhalten, auch wenn sie die Wellenform verändert (siehe 4). Ein Phasenausgleich per Allpass wäre nicht originalgetreu und ist nicht vorgesehen.
- **CV schwächt ab, Regler = Höchstpegel.** 10 V entspricht dem Reglerwert, ohne Kabel gilt 10 V. So bleibt ein Band ohne Kabel bedienbar wie gewohnt, und eine Modulationsquelle kann es nie über den eingestellten Pegel heben.
- **CV-Kennlinie exponentiell, 6 dB pro Volt,** bei 0 V ganz aus. Lineare CV hätte den musikalisch wichtigen Bereich zwischen −20 und −60 dB auf wenige hundert Millivolt zusammengedrückt.
- **Pegelregler mit Audio-Kennlinie,** wie das logarithmische Poti des Originals; Mitte −20 dB. Drehregler statt Schieberegler, Standard 0 dB.
- **Einzelausgänge vor Regler und CV,** wie im Original.
- **Zusätzliche Ausgänge `ODD` und `EVEN`.** Gibt es im Original nicht. Die ineinander verzahnten Teilsummen sind für Stereo und Kammfilter-Effekte nützlich; `SUM` bleibt genau ihre Summe.
- **Polyphon im Minerva-Muster.** Bis 16 Kanäle, alle Pegelregler pro Kanal über `CHANNEL`/`ACTIVATE`. Zusätzlich zu „Apply to all 16 channels“ wollte ich „Apply to all 10 bands“; weil die beiden nacheinander nicht alle Regler erreichen, kam „Apply to all bands and channels“ dazu.
- **Hüllkurvenfolger als eigener Expander (Campi).** Angeregt durch einen Folger-Expander eines anderen Filterbank-Moduls in Rack. Gemeinsame ATTACK/RELEASE-Regler statt zehn Paaren, logarithmischer Ausgang passend zu `LEVEL CV`, damit Partita → Campi → Partita ohne Umrechnung ein Vocoder ist. Campi rechnet nichts selbst (wie Bianca), die Folger laufen in Partita und nur, wenn eine Campi-Buchse belegt ist.
- **Andockregel für Campi.** Rechts vor links, eine Partita bedient höchstens einen Campi; dadurch gehört Campi in „Partita 1 | Campi | Partita 2“ eindeutig zur ersten Partita.
- **Ausgänge auf dunkler Platte,** wie bei Europa und Asdrubale; `ODD` und `EVEN` in aufgehellten Sektionsfarben.
- **Bypass `IN` → `SUM`.**
