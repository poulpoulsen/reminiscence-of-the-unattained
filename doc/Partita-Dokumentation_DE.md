# Partita – 10-Band-Filterbank (mit Expander Campi)

Modul im Plugin *reminiscence of the unattained* · 22 HP · polyphon bis 16 Kanäle · Expander Campi 16 HP · Stand 2026-12-08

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
6. [Campi – Hüllkurvenfolger und Bandbreite](#pa-campi) ([[#6. Campi – Hüllkurvenfolger und Bandbreite|Obsidian]])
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

Zwei polyphone Buchsen bündeln die Bänder auf je ein Kabel: `LVL POLY` steuert die Pegel aller zehn Bänder, `BANDS` gibt die zehn Bandsignale aus. Im Kontextmenü lassen sich die Koppel-Hochpässe abschalten (**DC-coupled**), dann lässt Band A auch Gleichspannung und langsame Steuerspannungen durch.

Der Expander **Campi** liefert für jedes Band eine Hüllkurve als Steuerspannung und trägt die Regler für die **Bandbreite** der Bandpässe B–I (Güte, auch per CV und pro Kanal). Zusammen mit einer zweiten Partita entsteht aus den Hüllkurven ein Vocoder, siehe [Campi – Hüllkurvenfolger und Bandbreite](#pa-campi) ([[#6. Campi – Hüllkurvenfolger und Bandbreite|Obsidian]]).

---

<a id="pa-panel"></a>

## 2. Panel

Alle Ein- und Ausgänge sind polyphon; bei `LVL POLY` und `BANDS` stehen die Kanäle des Kabels allerdings für die Bänder, nicht für Stimmen (siehe 3.7 und 3.8). Die zehn Pegelregler gelten **pro Kanal**, siehe [Polyphonie und Kanalwahl](#pa-poly) ([[#5. Polyphonie und Kanalwahl|Obsidian]]).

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

### 2.3 Eingänge und Ausgänge

| Buchse | Signal |
|---|---|
| `IN` (Rahmen INPUTS) | Audioeingang |
| `LVL POLY` (Rahmen INPUTS) | Pegel aller Bänder über ein Kabel: Kanal 1–10 = Band A–J, wirkt zusätzlich zum Regler, bipolar (siehe 3.7) |
| `BANDS` (dunkle Platte) | Bandsignale A–J der angezeigten Stimme als Kabel mit 10 Kanälen, vor Regler und CV (siehe 3.8) |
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

Die Güte der Bandpässe ist der Originalabgleich. Mit Campi lässt sie sich je Band von ⅛× bis 16× verändern, siehe 6.4.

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

Wer alle zehn Pegel mit einem Kabel steuern oder Bänder über die Reglerstellung hinaus anheben will, nimmt `LVL POLY` (siehe 3.7). `LEVEL CV` wirkt danach weiter abschwächend.

### 3.4 Einzelausgänge `BAND OUT`

Jeder Einzelausgang liefert das Band direkt hinter dem Filter, **vor** Pegelregler und LEVEL CV – wie im Original. So lassen sich einzelne Bänder abgreifen und extern weiterverarbeiten, unabhängig davon, was in der Summe zu hören ist. Die Polarität entspricht der Tabelle in 3.1. Dieselben Signale gibt es gebündelt an `BANDS` (siehe 3.8).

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

Ein- und Ausgang sind wie im Original wechselspannungsgekoppelt (Hochpass je ca. 10 Hz): Gleichanteile werden entfernt. Für Steuerspannungen lässt sich das im Kontextmenü abschalten, siehe 3.9.

### 3.7 LVL POLY (polyphoner Pegel-Eingang)

Buchse `LVL POLY` im Rahmen INPUTS. Ein Kabel steuert die Pegel aller zehn Bänder: Kanal 1 = Band A … Kanal 10 = Band J. Kanäle über 10 werden ignoriert, fehlende Kanäle zählen als 0 V. Ein **Mono-Kabel** wirkt gleich auf alle Bänder.

- **Wirkt zusätzlich zum Regler:** Die Reglerstellung wird in die gleichwertige Steuerspannung umgerechnet (Regler zu = 0 V, 0 dB = 10 V). Dazu kommt die Spannung an `LVL POLY`, die Summe wird auf 0–10 V begrenzt und mit derselben Kennlinie wie `LEVEL CV` in einen Pegel umgesetzt (6 dB pro Volt, siehe 3.3).
- **Bipolar:** Positive Spannung hebt den Pegel an (höchstens bis 0 dB), negative senkt ihn ab. Ohne Kabel oder bei 0 V gilt genau die Reglerstellung.
- **Regler auf null:** Dann steuert `LVL POLY` allein; 10 V ergeben vollen Pegel.
- **Alle Stimmen gleich:** Die Kanäle von `LVL POLY` sind Bänder, nicht Stimmen. Der Wert gilt für alle Stimmen, und `LVL POLY` bestimmt die Stimmenzahl nicht mit (siehe 5).
- Die Einzeleingänge `LEVEL CV` A–J schwächen danach wie gewohnt weiter ab.

| Regler | −3 V | 0 V | +3 V | +10 V |
|---|---|---|---|---|
| 0 dB | −18 dB | 0 dB | 0 dB | 0 dB |
| −20 dB (Mitte) | −39 dB | −20 dB | −2 dB | 0 dB |
| zu | stumm | stumm | −43 dB | 0 dB |

### 3.8 BANDS (polyphoner Ausgang)

Buchse `BANDS` auf der dunklen Platte im Rahmen OUTPUTS. Sie führt die zehn Einzelausgänge A–J als ein Kabel mit 10 Kanälen: Kanal 1 = Band A … Kanal 10 = Band J. Wie `BAND OUT` liegt `BANDS` **vor** Pegelregler und CV; Polarität wie in 3.1.

Da die Kanäle des Kabels hier für die Bänder gebraucht werden, trägt `BANDS` nur **eine Stimme**: die angezeigte, also die mit `CHANNEL` gewählte und mit `ACTIVATE` übernommene. Laufen weniger Stimmen als die angezeigte Nummer, gibt `BANDS` 0 V aus.

### 3.9 DC-Kopplung

Rechtsklick auf das Modul → **DC-coupled (no 10 Hz highpass)**. Die Einstellung wird mit dem Patch gespeichert, Standard ist aus.

Wie die Vorlage hat Partita am Eingang und vor den Summenausgängen je einen Koppelkondensator. Beide wirken als Hochpass bei etwa 10 Hz und halten Gleichspannung und sehr langsame Schwankungen von den Ausgängen fern. Mit **DC-coupled** fallen diese beiden Hochpässe weg; Eingangs- und Ausgangsstufe werden reine Verstärker.

Davon profitiert nur ein Band: **A**, der Tiefpass. Er lässt Gleichspannung und langsame Modulationen durch. Alle anderen Bänder sperren Gleichspannung weiterhin, weil in ihren Filtern selbst ein Kondensator im Signalweg liegt (die Bandpässe B–I und der Hochpass J übertragen bei 0 Hz nichts). Damit lässt sich Partita auch für Steuerspannungen nutzen: Band A und `ODD`/`SUM` geben den langsamen Anteil aus, die übrigen Bänder die schnelleren.

#### Warum bei Gleichspannung am Eingang Spannung an den Ausgängen liegt

Beispiel: 1 V Gleichspannung am Eingang, Pegelregler A auf 0 dB, kein Kabel an `LEVEL CV` A. Dann liegen an

- `BAND OUT` A −1,18 V,
- `ODD` und `SUM` je −1,34 V,
- `EVEN` und allen anderen Einzelausgängen 0 V.

Bei Gleichspannung leiten Kondensatoren keinen Strom. Übrig bleiben die Widerstandsverhältnisse der Verstärkerstufen, die das Signal auf dem Weg vom Eingang zum Ausgang durchläuft:

1. **Eingangsstufe (invertierend):** Verstärkung −39k / 33k = **−1,18**. Aus 1 V werden −1,18 V. Diese Spannung speist die linke Spalte der Filterbank, zu der Band A gehört.
2. **Band A (Tiefpass mit Spannungsfolger):** Bei Gleichspannung fließt kein Strom durch die Filterkondensatoren, an den Widerständen fällt nichts ab, der Folger gibt die Spannung unverändert weiter: Verstärkung **1**. Deshalb liegen an `BAND OUT` A −1,18 V (+1,45 dB). Der Einzelausgang liegt vor Pegelregler und CV, sie haben hier keinen Einfluss.
3. **Alle anderen Bänder:** Die Bandpässe B–I und der Hochpass J haben einen Kondensator im Signalweg und geben bei 0 Hz nichts aus, also **0 V**. Daran ändert die DC-Kopplung nichts, denn diese Kondensatoren gehören zu den Filtern, nicht zu den Koppelstufen.
4. **Summenweg:** Hier kommt bei Gleichspannung nur Band A an. Es durchläuft zwei invertierende Stufen:
   - Summierverstärker: −56k / 33k = **−1,70**
   - Ausgangsstufe: −22k / 33k = **−0,67**
   - zusammen: (−1,70) × (−0,67) = **+1,13**; die beiden Inversionen heben sich auf.
5. **Ergebnis:** `SUM` = −1,18 × 1 × 1,13 = **−1,34 V** (+2,5 dB). Band A gehört zu `ODD` (A C E G I), die übrigen `ODD`-Bänder tragen bei 0 Hz nichts bei, also ist `ODD` = `SUM`. `EVEN` (B D F H J) enthält nur Bänder, die Gleichspannung sperren, und bleibt bei 0 V.

Das **negative Vorzeichen** ist kein Fehler, sondern entspricht der Schaltung: Die linke Spalte wird in der Eingangsstufe einmal invertiert, der Summenweg invertiert zweimal, unterm Strich bleibt eine Inversion (siehe auch die Polarität in 3.1). Wer Steuerspannungen durch Partita schickt, erhält den langsamen Anteil an A, `ODD` und `SUM` also **invertiert** und etwas verstärkt (A ×1,18, `SUM` ×1,34). Pegelregler A und `LEVEL CV` A wirken auf `ODD` und `SUM` wie gewohnt, nicht auf `BAND OUT` A.

Ohne DC-Kopplung sperren die beiden Koppelkondensatoren, und bei Gleichspannung am Eingang liegen an allen Ausgängen 0 V.

**Hinweis:** Mit DC-Kopplung erscheint auch ein Gleichspannungsanteil eines Audiosignals (Offset) an A, `ODD` und `SUM`. Für reine Audioanwendungen die Einstellung daher ausgeschaltet lassen.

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

**Kanalzahl:** Standardmäßig richtet sie sich nach dem Eingang mit den meisten Kanälen – `IN`, einer der zehn `LEVEL CV`-Eingänge oder, bei angedocktem Campi, einer der acht `Q CV`-Eingänge (Auto, mindestens 1). `LVL POLY` zählt nicht mit, denn seine Kanäle sind Bänder. Im Kontextmenü lässt sie sich fest auf 1–16 einstellen.

- Ein Mono-Signal an `IN` geht auf alle Kanäle. Mit einem polyphonen CV-Kabel entstehen so mehrere unterschiedlich gefilterte Fassungen desselben Signals.
- Führt ein polyphones Kabel weniger Kanäle als laufen, bekommen die übrigen 0 V – an `LEVEL CV` heißt das: stumm.

**„(channel n)“ in Tooltips:** Der Tooltip eines Reglers nennt den Kanal, dessen Werte gerade angezeigt werden – nicht, wie viele Kanäle laufen.

**`BANDS` folgt der Anzeige:** Der polyphone Ausgang `BANDS` trägt die Bänder des angezeigten Kanals. Mit `CHANNEL`/`ACTIVATE` wechselt also auch die Stimme an `BANDS`.

**Rechenlast in Vierergruppen:** Partita rechnet intern immer vier Kanäle gleichzeitig. 1–4 Kanäle kosten daher gleich viel, erst ab 5, 9 und 13 Kanälen steigt die Last stufenweise.

---

<a id="pa-campi"></a>

## 6. Campi – Hüllkurvenfolger und Bandbreite

Campi (16 HP) hat zwei Hälften:

- **links** für jedes der zehn Bänder eine Hüllkurve als Steuerspannung. Gemessen wird das Bandsignal direkt hinter dem Filter, also vor Pegelregler und LEVEL CV: Campi zeigt, was im Eingangssignal steckt, unabhängig von der Reglerstellung.
- **rechts** (`BANDWIDTH`) für jeden Bandpass B–I einen Regler und einen CV-Eingang für die Güte, also die Bandbreite, siehe 6.4.

### 6.1 Panel

| Element | Funktion |
|---|---|
| `LINK` | leuchtet, wenn Campi von einer Partita bedient wird |
| **ATTACK** | Anstiegszeit 1–100 ms (Standard 5 ms), für alle Bänder gemeinsam |
| **RELEASE** | Abfallzeit 10 ms–2 s (Standard 100 ms), für alle Bänder gemeinsam |
| `ENVELOPE OUT` A–J | zehn Ausgänge in zwei Spalten: links A C E G I (blau), rechts B D F H J (orange), zeilenweise in Bandreihenfolge (A B / C D / … / I J) |
| `BANDWIDTH` B–I | eine Zeile je Bandpass: Bandname, Regler `Q`, Eingang `Q CV` |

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
- Die Bandbreite wirkt, sobald Campi angedockt ist (`LINK` leuchtet), unabhängig von den Buchsen. Ohne Campi laufen die Bänder mit Originalgüte.

### 6.4 Bandbreite (Güte)

Der Regler `Q` eines Bandes multipliziert die Originalgüte mit einem Faktor. Höhere Güte heißt schmaleres Band: Bei doppelter Güte ist das Band halb so breit. Die Frequenz bleibt dabei fest.

| Reglerstellung | Faktor | Band F (1 kHz): Q | −3-dB-Breite |
|---|---|---|---|
| links | ¼× | 1,5 | ≈ 1 Oktave |
| Mitte (Standard) | 1× | 6,0 | ≈ ¼ Oktave |
| — | 2× | 12 | ≈ ⅛ Oktave |
| rechts | 8× | 48 | ≈ 1/32 Oktave |

Der Tooltip zeigt Faktor und Güte, z. B. `Band F (1 kHz) Q: 2× (Q 12.0)`. Per Rechtsklick lässt sich ein Faktor eintippen (z. B. `3`); **Apply to all 8 bands** überträgt den Wert auf alle Bandpässe (ein Undo-Schritt).

**`Q CV`:**

- bipolar und additiv zum Regler, **1 V = Faktor 2**: +1 V halbiert die Bandbreite, −1 V verdoppelt sie
- ohne Kabel 0 V
- **pro Kanal:** ein polyphones Kabel gibt jeder Stimme ihre eigene Bandbreite, ein Mono-Kabel wirkt auf alle Kanäle
- Regler und CV zusammen sind auf **⅛× bis 16×** begrenzt; der Regler allein reicht von ¼× bis 8×

**Pegel:** Ein schmaleres Band lässt weniger Energie durch. Damit es trotzdem gleich laut wirkt, steigt die Spitze in der Bandmitte standardmäßig um **3 dB je doppelter Güte**. Ein breitbandiges Signal (Rauschen, Sägezahn) bleibt dadurch insgesamt etwa gleich laut, ein Sinus in der Bandmitte wird lauter. Im Kontextmenü von Campi lässt sich das umstellen, siehe [Kontextmenü](#pa-menu) ([[#7. Kontextmenü|Obsidian]]).

| Faktor | Spitze, Standard (+3 dB) | konstant | wie Trimmer (+6 dB) |
|---|---|---|---|
| ¼× | −6 dB | 0 dB | −12 dB |
| 1× | 0 dB | 0 dB | 0 dB |
| 2× | +3 dB | 0 dB | +6 dB |
| 8× | +9 dB | 0 dB | +18 dB |
| 16× | +12 dB | 0 dB | +24 dB |

Die Werte gelten zusätzlich zum Pegel in 3.6 und auch für die Einzelausgänge `BAND OUT`.

**Nachklingen:** Je schmaler das Band, desto länger schwingt es nach einem Impuls nach (Zeitkonstante etwa Q/(π·f)). Bei 8× sind das rund 60 ms bei 200 Hz und 9 ms bei 2 kHz, bei 16× doppelt so viel. Die Bänder schwingen aber nie von selbst – auch bei 16× nicht.

**Summe:** Breite Bänder überlappen stärker. Wegen der wechselnden Polarität (3.1) entstehen dann in der Summe tiefere Senken zwischen den Bändern. Schmale Bänder lassen Lücken und machen den Kammfilter-Charakter deutlicher.

**Campi-Hüllkurven:** Der Bezugspegel der Folger ist für die Originalgüte berechnet. Mit geänderter Güte verschiebt sich die Spannung bei gleichem Signal entsprechend dem Pegel des Bandes.

---

<a id="pa-menu"></a>

## 7. Kontextmenü

| Eintrag | Optionen | Standard |
|---|---|---|
| **Channels** | Auto / 1–16 | Auto |
| **DC-coupled (no 10 Hz highpass)** | an / aus | aus |

Die Einstellungen werden mit dem Patch gespeichert, ebenso der gewählte und der angezeigte Kanal. Zur DC-Kopplung siehe 3.9.

**Campi:**

| Eintrag | Optionen | Standard |
|---|---|---|
| **Band peak level vs. Q** | Constant peak / +3 dB per doubled Q / +6 dB per doubled Q (like the trimmer) | +3 dB per doubled Q |

Gilt für alle Bandpässe, wird mit dem Patch gespeichert. „+6 dB“ entspricht dem Verhalten des Trimmers im Original (Spitze steigt mit der Güte), „Constant peak“ hält die Spitze fest (das Band wird insgesamt leiser, je schmaler es ist).

---

<a id="pa-technik"></a>

## 8. Technische Details

- **Modell:** Jedes Band wird unabhängig gerechnet, die Abgriffe des Eingangsteilers sind ideal (keine Belastung durch die Nachbarbänder). Die Bandpässe sind aktive Filter 3. Ordnung; ihre Übertragungsfunktion stammt aus den Bauteilwerten, die Abgleichwerte der Trimmer aus der Referenzdokumentation. Tief- und Hochpass sind Sallen-Key-Filter 3. Ordnung.
- **Diskretisierung:** Jedes Filter wird in einen Biquad und ein Filter 1. Ordnung zerlegt und bilinear mit Prewarping auf die Bandmitte umgerechnet (Tiefpass auf 100 Hz, Hochpass auf 4 kHz). Bei den Bandpässen B–I läuft der Biquad-Anteil als Trapez-SVF (Zustandsvariablenfilter); bei Originalgüte ist er mathematisch identisch mit dem bilinearen Biquad (gemessen: Unterschied unter −70 dB, reine Rundung). Die sehr hohen Pole der Rückkopplungskondensatoren (28–72 kHz) werden nahe der Nyquistgrenze durch ein angepasstes Filter 1. Ordnung ersetzt, damit bei 44,1/48 kHz kein Höhenverlust bei 15–18 kHz entsteht.
- **Genauigkeit:** Gegen das analoge Modell bei 44,1/48/96/192 kHz bis 0,2 × Abtastrate höchstens 0,9 dB Abweichung, `SUM` bis 15 kHz innerhalb ±0,55 dB; Spitzen auf der Nennfrequenz (±0,3 %).
- **Abweichung vom vollständigen Schaltkreis:** Im echten Gerät belasten sich die Bänder gegenseitig. Gegen eine Analyse des gesamten Kreises weicht das Modell an `SUM` im Mittel um 0,6 dB ab, höchstens um 1,9 dB, vor allem oberhalb 3 kHz und in den Senken.
- **Ein-/Ausgangsstufe:** Eingang −1,18 (+1,45 dB) mit Hochpass ca. 10 Hz; Ausgang mit Koppelhochpass ca. 10 Hz und der im Original vermerkten Pegelkorrektur der letzten Stufe (zusammen ×1,13). Mit **DC-coupled** werden beide Stufen zu reinen Verstärkungen ohne Hochpass (siehe 3.9).
- **Abtastrate:** Bei einem Wechsel werden die Koeffizienten neu berechnet und alle Filterzustände zurückgesetzt. Beim Umschalten von **DC-coupled** werden nur die Koeffizienten neu berechnet; die Filter laufen weiter, damit kein Klick entsteht.
- **Polyphonie:** Die Koeffizienten sind für alle Kanäle gleich; jeder Viererblock von Kanälen hat einen eigenen Zustand und wird mit SIMD gerechnet. Die Reglerkennlinie wird nur bei Änderung neu berechnet; ein LEVEL-CV-Eingang ohne Kabel wird nicht gerechnet.
- **`LVL POLY`:** Zur Reglerstellung wird bei jeder Änderung die gleichwertige Spannung berechnet (Umkehrung der CV-Kennlinie, Regler zu = 0 V). Mit Kabel ergibt sich der Pegel jedes Samples aus Reglerspannung + Poly-CV über die CV-Kennlinie; ohne Kabel wird nichts zusätzlich gerechnet.
- **Bandbreite:** Im SVF bleibt die Frequenz fest, die Güte wird nur über k = 1/Q verändert. Deshalb lässt sie sich jedes Sample und pro Kanal modulieren, ohne Koeffizienten neu zu berechnen, und das Filter bleibt bei jeder Modulation stabil (geprüft mit Zufallssprüngen zwischen ⅛× und 16× bei jedem Sample). Die Spitze bleibt bei allen Faktoren innerhalb von 0,2 % auf der Nennfrequenz. Mehraufwand: mit Campi ohne `Q CV` praktisch keiner, mit CV an allen acht Bändern etwa die Hälfte mehr als ohne.
- **Campi:** Gleichrichter plus Attack/Release-Glättung je Band, danach Logarithmus. Bezugspegel je Band = Spitzenwert des Bandsignals bei 10 Vss-Sinus in der Bandmitte (A: 60 Hz, J: 10 kHz). Campi ist ein reiner Buchsen- und Reglerträger; Folger und Bandbreite rechnet Partita.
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
- **Resonanz-Sweep:** Alle `Q`-Regler weit rechts (z. B. 6×), ein langsamer bipolarer LFO auf mehrere `Q CV` – die Filterbank wechselt zwischen glattem Durchlass und klingelnden Einzeltönen. Mit Impulsen oder kurzen Klicks an `IN` klingt das wie gestimmte Resonatoren.
- **Anschlag breit, Ausklang schmal:** Eine Hüllkurve (z. B. Europa) über einen Abschwächer invertiert auf `Q CV` – der Anschlag ist breitbandig, im Ausklang ziehen sich die Bänder zu.
- **Breite Bänder wie im späteren Nachbau:** Ein späterer Nachbau der Schaltung lässt den Spannungsteiler am Eingang weg; die Bandpässe bekommen dort rund 20 dB mehr Signal und müssen für den gleichen Summenpegel auf etwa Q 1,2–1,4 abgeglichen werden – drei- bis fünfmal so breit wie im Original. Diesen Charakter erreicht man mit Campi: alle `Q`-Regler ganz nach links (¼×, Q etwa 0,9–1,7) und im Campi-Kontextmenü „Constant peak“. Die Bänder überlappen dann stark, Partita klingt eher wie ein grafischer Equalizer als wie ein Kammfilter. Nicht nachgebildet ist das Übersteuern einzelner Bänder bei hohem Pegel, das bei diesem Nachbau auftreten kann.
- **Jede Stimme eigene Bandbreite:** Polyphone Velocity oder Aftertouch auf `Q CV` – fester gespielte Noten klingen schmaler und tonaler.
- **Campi als Modulationsquelle:** Campi J (Höhen) auf einen Trigger- oder Gate-Eingang über einen Komparator – Zischlaute oder Hi-Hats lösen Ereignisse aus. Campi A (Bass) als Ducking-CV für einen VCA.
- **Spektrum mit einem Kabel:** Zehn LFOs oder Stufen eines Sequenzers über ein Merge-Modul zu einem 10-Kanal-Kabel zusammenfassen und an `LVL POLY` – alle Regler auf −20 dB, die Modulation hebt und senkt die Bänder um diese Mitte. Ein Mono-LFO an `LVL POLY` bewegt alle Bänder gemeinsam (Tremolo, das die Reglerverhältnisse behält).
- **Vocoder mit einem Kabel:** Campi A–J über ein Merge-Modul (Kanal 1–10) an `LVL POLY` der zweiten Partita, deren Regler auf null – Campi steuert die Pegel allein.
- **Bänder einzeln weiterverarbeiten:** `BANDS` an einen polyphonen VCA, Hall oder Delay; die zehn Bänder werden dort als zehn Stimmen behandelt, z. B. mit je eigener Modulation. Danach mit einem polyphonen Mixer wieder zusammenführen.
- **Steuerspannung aufteilen:** Mit **DC-coupled** eine zufällige oder verrauschte Steuerspannung an `IN` – Band A liefert den langsamen Verlauf (invertiert, siehe 3.9), die Bänder B–J die schnellen Anteile.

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
- **Keine Steuerspannungen:** Ein- und Ausgang entfernen Gleichanteile (Hochpass ca. 10 Hz). Im Kontextmenü **DC-coupled** einschalten, siehe 3.9.
- **Mit DC-coupled Spannung an A, `ODD` und `SUM`, obwohl am Eingang nur Gleichspannung liegt:** gewollt; Band A lässt Gleichspannung durch, und zwar invertiert und etwas verstärkt (1 V ergibt −1,18 V an A, −1,34 V an `ODD`/`SUM`). Erklärung in 3.9.
- **Offset am Ausgang mit DC-coupled:** Das Audiosignal hat einen Gleichanteil; für Audio die Option ausschalten.
- **`LVL POLY` hebt nicht weiter an:** Bei Regler auf 0 dB ist der Pegel schon am Maximum; positive Spannung wirkt nur unterhalb davon.
- **`LVL POLY` mit zu wenigen Kanälen:** fehlende Bänder bekommen 0 V, also genau die Reglerstellung (nicht stumm wie bei `LEVEL CV`).
- **`BANDS` liefert 0 V:** Die angezeigte Stimme läuft nicht (z. B. Kanal 5 angezeigt, aber nur 4 Stimmen aktiv).
- **„Apply to all 10 bands“, danach „Apply to all 16 channels“, und trotzdem stehen Regler anders:** Der zweite Eintrag betrifft nur ein Band. Für alle 160 Regler „Apply to all bands and channels“.
- **Campi-Regler ohne sichtbare Wirkung:** ATTACK und RELEASE zeigen sich nur bei Pegeländerungen, nicht bei gleichbleibendem Signal.
- **Bandbreite ohne Wirkung:** Campi ist nicht angedockt (`LINK` dunkel) – ohne Campi gilt die Originalgüte. A und J (Tief-/Hochpass) haben keinen Güte-Regler.
- **Band schwingt lange nach:** bei hohem Faktor gewollt, siehe 6.4. Selbst schwingen kann es nicht.
- **Band bei hoher Güte deutlich lauter:** Standardverhalten (+3 dB je doppelter Güte). Für konstante Spitze im Campi-Kontextmenü „Constant peak“ wählen.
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
- **Bandbreite auf Campi.** Im Original bestimmt vor allem ein Trimmer die Güte, verschiebt dabei aber auch Frequenz und Pegel und bringt das Band nahe am Anschlag zum Schwingen. Als Bedienelement wollte ich die Güte allein. Die Regler sitzen auf Campi, der dafür auf 16 HP verbreitert wurde: kein weiterer Expander, keine Kettenerkennung, und Partita bleibt unverändert breit.
- **Ein Güte-Regler pro Band, global; CV pro Kanal.** Acht weitere Regler pro Kanal wären mit `CHANNEL`/`ACTIVATE` kaum zu bedienen. Wer pro Stimme verschiedene Bandbreiten will, nimmt ein polyphones Kabel an `Q CV`.
- **Faktor auf die Originalgüte, ¼× bis 8×, Mitte = Original.** Alte Patches klingen unverändert. Mit CV (1 V = Faktor 2, bipolar, additiv) höchstens ⅛× bis 16× – eine harte Grenze statt Eigenschwingen.
- **Spitzenpegel +3 dB je doppelter Güte als Standard.** Bei konstanter Spitze würden schmale Bänder insgesamt leiser, bei +6 dB (wie der Trimmer) bei hohen Faktoren sehr laut. Der Mittelweg hält Rauschen und obertonreiche Signale etwa gleich laut; die beiden anderen Verhalten sind im Kontextmenü wählbar.
- **Trapez-SVF statt Biquad.** Gleiche Kurve bei Originalgüte, aber die Güte ist pro Sample modulierbar und das Filter bleibt dabei stabil; der Rechenaufwand bleibt praktisch gleich.
- **Andockregel für Campi.** Rechts vor links, eine Partita bedient höchstens einen Campi; dadurch gehört Campi in „Partita 1 | Campi | Partita 2“ eindeutig zur ersten Partita.
- **Ausgänge auf dunkler Platte,** wie bei Europa und Asdrubale; `ODD` und `EVEN` in aufgehellten Sektionsfarben.
- **Bypass `IN` → `SUM`.**
- **DC-Kopplung als Option.** Die Koppel-Hochpässe der Vorlage bleiben Standard; abschaltbar, damit Band A auch langsame Steuerspannungen durchlässt. Die Inversion der linken Spalte habe ich bewusst beibehalten, auch wenn Steuerspannungen dadurch invertiert herauskommen.
- **`LVL POLY` addiert statt abzuschwächen.** Anders als `LEVEL CV` wirkt der Poly-Eingang zusätzlich zur Reglerstellung und bipolar, damit ein Kabel ein ganzes Spektrum anheben oder absenken kann. Die Kanäle stehen für Bänder, daher gilt der Wert für alle Stimmen.
- **`BANDS` für die angezeigte Stimme.** Ein Kabel kann nicht zehn Bänder für sechzehn Stimmen tragen; ich habe mich für die Stimme entschieden, die gerade auf dem Panel zu sehen ist.
