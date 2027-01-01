# Azzardo – Zufallsspannungen

Modul im Plugin *reminiscence of the unattained* · 24 HP · polyphon bis 16 Kanäle · Stand 2026-12-27

> **Hinweis:** Azzardo ist ein eigenständiges Werk, stark inspiriert von der wunderbaren Buchla-Modulwelt. Es besteht keine Verbindung zu Herstellern; alle Marken gehören ihren Inhabern. Grundlage waren Schaltpläne eines analogen Zufallsspannungsmoduls aus der Mitte der 1970er-Jahre (im Folgenden „Referenzdokumentation“ bzw. „Original“).
>
> *Azzardo* ist italienisch für Wagnis, *gioco d'azzardo* ist das Glücksspiel – ein Gegenstück zu den Schachnamen Partita und Scacchi.

---

## Inhalt

1. [Überblick](#az-ueberblick) ([[#1. Überblick|Obsidian]])
2. [Panel](#az-panel) ([[#2. Panel|Obsidian]])
3. [Pulse und Spannungen: Was löst was aus?](#az-pulse) ([[#3. Pulse und Spannungen: Was löst was aus?|Obsidian]])
4. [Quantized](#az-quantized) ([[#4. Quantized|Obsidian]])
5. [Stored](#az-stored) ([[#5. Stored|Obsidian]])
6. [Fluctuating](#az-fluct) ([[#6. Fluctuating|Obsidian]])
7. [Sample & Hold](#az-hold) ([[#7. Sample & Hold|Obsidian]])
8. [Integrator](#az-integrator) ([[#8. Integrator|Obsidian]])
9. [Noise](#az-noise) ([[#9. Noise|Obsidian]])
10. [Polyphonie](#az-poly) ([[#10. Polyphonie|Obsidian]])
11. [Kontextmenü](#az-menu) ([[#11. Kontextmenü|Obsidian]])
12. [Technische Details](#az-technik) ([[#12. Technische Details|Obsidian]])
13. [Patch-Ideen](#az-patches) ([[#13. Patch-Ideen|Obsidian]])
14. [Hinweise und Eigenheiten](#az-hinweise) ([[#14. Hinweise und Eigenheiten|Obsidian]])
15. [Designentscheidungen](#az-entscheidungen) ([[#15. Designentscheidungen|Obsidian]])

---

<a id="az-ueberblick"></a>

## 1. Überblick

Azzardo vereint sechs Bereiche rund um den Zufall:

| Bereich | liefert | braucht einen Puls? |
|---|---|---|
| **Quantized** | Zufallswerte in 2 bis 64 festen Stufen | ja |
| **Stored** | Zufallswerte mit gleichmäßiger oder glockenförmiger Verteilung | ja |
| **Fluctuating 1 / 2** | wandernde oder springende Zufallsspannung, dazu Pulse und Gates | nein, eigener Takt |
| **Sample & Hold** | festgehaltene Werte einer beliebigen Spannung, abwechselnd auf zwei Ausgänge | ja |
| **Integrator** | geglättete Spannung mit einstellbarer Zeit | nein |
| **Noise** | drei Rauschfarben und eine stufenlose Mischung daraus | nein |

Alle Steuerspannungen liegen zwischen 0 und 10 V. Die Bereiche sind intern nicht verbunden, jede Verbindung wird gesteckt. Fluctuating kann mit seinen Pulsen die übrigen Bereiche antreiben, eine externe Clock ist nicht nötig, lässt sich aber anschließen.

---

<a id="az-panel"></a>

## 2. Panel

Eingänge sitzen auf hellem Grund, Ausgänge auf dunklen Platten.

### 2.1 Quantized und Stored

| Element | Funktion |
|---|---|
| `N` | Stufenzahl, 1 bis 6 (Quantized) |
| `DISTRIBUTION` | Lage der Häufung an `BELL` (Stored) |
| `ATT` | bipolarer Abschwächer für `CV`, Mitte = aus |
| `PULSE` | Eingang, erzeugt einen neuen Zufallswert |
| `CV` | steuert `N` bzw. `DISTRIBUTION`, addiert sich zum Regler |
| `2^N`, `N+1` | Ausgänge von Quantized |
| `EVEN`, `BELL` | Ausgänge von Stored |

### 2.2 Fluctuating 1 und 2

| Element | Funktion |
|---|---|
| `ATT` | bipolarer Abschwächer für `CV`, Mitte = aus |
| `RATE` | Takt, 0,05 bis 50 Hz; mit Kabel an `CLOCK` Teiler und Vervielfacher |
| `GATE` (Regler) | Länge des Gates als Anteil am Takt |
| `PROB` | Wahrscheinlichkeit, mit der Puls und Gate kommen |
| `SHAPE` | Verlauf von `OUT`, links weich, rechts harte Stufen |
| `CV` | steuert `RATE`, addiert sich zum Regler |
| `CLOCK` | Eingang für eine externe Clock |
| `GATE` (Buchse), `PULSE`, `STEP`, `OUT` | Ausgänge; `STEP` springt immer in harten Stufen, unabhängig von `SHAPE` |

### 2.3 Sample & Hold, Integrator, Noise

| Element | Funktion |
|---|---|
| Sample & Hold `IN`, `PULSE` | Spannung, die gemessen wird, und Puls, der die Messung auslöst |
| `ALL`, `A`, `B`, `PULSE A`, `PULSE B` | Ausgänge |
| Integrator `TIME`, `ATT` | Zeit und bipolarer Abschwächer für `CV` |
| Integrator `IN`, `CV`, `OUT` | Signal, Zeitsteuerung, Ausgang |
| Noise `WHITE`, `PINK`, `DARK` | Rauschausgänge |
| Noise Schieber | Mischung an `MIX`, links hell, rechts dunkel |
| Noise `ATT`, `CV` | bipolarer Abschwächer und Eingang, steuert den Schieber |
| Noise `MIX` | Ausgang der Mischung |

### 2.4 LEDs

Die roten LEDs zeigen jeweils Kanal 1.

- **Quantized und Stored:** Die LED blitzt bei jedem Puls auf, bei höheren Werten heller. Ohne Pulse bleibt sie dunkel.
- **Fluctuating:** Die LED folgt der Spannung an `OUT`. Unter 2 V ist sie aus, ab 8 V voll hell.

---

<a id="az-pulse"></a>

## 3. Pulse und Spannungen: Was löst was aus?

Azzardo hat zwei Arten von Anschlüssen. **Pulse** bestimmen, *wann* etwas passiert. **Spannungen** sind die Werte selbst und lösen nichts aus.

| Buchse | Art | Funktion |
|---|---|---|
| Fluctuating `CLOCK` | Eingang, Puls | gibt den Takt des Kanals vor (optional) |
| Fluctuating `PULSE` | Ausgang, Puls | meldet jeden Takt des Kanals |
| Fluctuating `GATE` | Ausgang, Gate | beginnt mit dem Puls, Länge am Regler `GATE` |
| Fluctuating `STEP`, `OUT` | Ausgang, Spannung | aktueller Zufallswert als Stufe bzw. mit dem Verlauf von `SHAPE` |
| Quantized `PULSE` | Eingang, Puls | erzeugt neue Zufallswerte |
| Quantized `2^N`, `N+1` | Ausgang, Spannung | aktueller Zufallswert |
| Stored `PULSE` | Eingang, Puls | erzeugt neue Zufallswerte |
| Stored `EVEN`, `BELL` | Ausgang, Spannung | aktueller Zufallswert |
| Sample & Hold `IN` | Eingang, Spannung | Spannung, die gemessen wird |
| Sample & Hold `PULSE` | Eingang, Puls | löst die Messung aus |

Pulseingänge reagieren auf die steigende Flanke (ab 1 V). Wie lang der Puls ist, spielt für das Auslösen keine Rolle. Vor dem nächsten Puls muss die Spannung auf 0,1 V oder darunter fallen.

### Beispiel: zwei Stimmen ohne externe Clock

1. Fluctuating 1 `PULSE` → Stored `PULSE`
2. Fluctuating 1 `PULSE` → Sample & Hold `PULSE` (zweites Kabel vom selben Ausgang)
3. Stored `EVEN` → Sample & Hold `IN`
4. `A` → Tonhöhe von Stimme 1, `B` → Tonhöhe von Stimme 2
5. `PULSE A` → Hüllkurve von Stimme 1, `PULSE B` → Hüllkurve von Stimme 2

Bei jedem Puls erzeugt Stored einen neuen Wert, und Sample & Hold gibt ihn abwechselnd an eine der beiden Stimmen. `RATE` bestimmt das Tempo, `PROB` sorgt für Lücken. Für tonale Melodien gehört zwischen `A` bzw. `B` und den Oszillator ein Quantizer.

---

<a id="az-quantized"></a>

## 4. Quantized

Jeder Puls an `PULSE` erzeugt einen neuen Zufallswert, gleichzeitig für beide Ausgänge. Die Werte liegen auf festen Stufen zwischen 0 und 10 V. `N` bestimmt, wie viele Stufen es gibt:

| N | Stufen an `2^N` | Stufen an `N+1` |
|---|---|---|
| 1 | 2 | 2 |
| 2 | 4 | 3 |
| 3 | 8 | 4 |
| 4 | 16 | 5 |
| 5 | 32 | 6 |
| 6 | 64 | 7 |

- **`2^N`:** Alle Stufen kommen etwa gleich häufig vor.
- **`N+1`:** Mittlere Stufen kommen häufiger vor als die äußeren, etwa wie die Augensumme mehrerer Würfel.

**CV:** Die Spannung an `CV` wird mit `ATT` gewichtet und zum Regler addiert. Die Summe entscheidet:

| Regler (0–10 V) plus CV | N |
|---|---|
| unter 0,2 V | 1 |
| 0,2 – 2,5 V | 2 |
| 2,5 – 4,7 V | 3 |
| 4,7 – 7,0 V | 4 |
| 7,0 – 9,3 V | 5 |
| ab 9,3 V | 6 |

`N` wirkt sofort, nicht erst beim nächsten Puls. Eine Änderung von `N` kann die Ausgänge also auch zwischen zwei Pulsen springen lassen.

**Werteingabe per Rechtsklick:** `N` lässt sich als Zahl von 1 bis 6 eintippen. Der Tooltip zeigt beide Stufenzahlen.

---

<a id="az-stored"></a>

## 5. Stored

Ein Puls an `PULSE` erzeugt einen neuen Zufallswert, gleichzeitig für `EVEN` und `BELL`. Beide Ausgänge halten ihren Wert bis zum nächsten Puls. Ohne Puls bleibt `EVEN` stehen; `BELL` ändert sich dann nur, wenn `DISTRIBUTION` bewegt oder per CV gesteuert wird.

- **`EVEN`:** Alle Werte zwischen 0 und 10 V kommen gleich häufig vor (256 Stufen).
- **`BELL`:** Die Werte häufen sich um einen Bereich, den `DISTRIBUTION` verschiebt. Aufeinanderfolgende Werte liegen oft nah beieinander: `BELL` wandert eher, als zu springen.

| `DISTRIBUTION` | Mittelwert an `BELL` | 80 % der Werte liegen zwischen |
|---|---|---|
| 0 % | 2,3 V | 0,3 und 4,9 V |
| 25 % | 2,4 V | 0,3 und 5,0 V |
| 50 % (Standard) | 4,9 V | 1,6 und 8,2 V |
| 75 % | 7,5 V | 4,8 und 9,6 V |
| 100 % | 7,6 V | 5,1 und 9,6 V |

Die größte Wirkung hat der Regler zwischen 25 und 75 %. Die Spannung an `CV` wird mit `ATT` gewichtet und addiert; 12 V entsprechen dem ganzen Regelweg.

**Breite der Glocke:** In der Grundeinstellung ist die Glocke so breit wie beim Original. In der Mittelstellung streuen die Werte fast über den ganzen Bereich, nur wenig enger als an `EVEN`. Wer eine deutlichere Häufung möchte, wählt im [Kontextmenü](#az-menu) ([[#11. Kontextmenü|Obsidian]]) unter *BELL width* 75 % oder 50 %. Der Schwerpunkt bleibt dabei in der Mitte, und `DISTRIBUTION` behält seinen vollen Weg. 80 % der Werte liegen dann zwischen:

| `DISTRIBUTION` | Original | 75 % | 50 % |
|---|---|---|---|
| 0 % | 0,3 und 4,9 V | 0,2 und 3,8 V | 0,2 und 3,0 V |
| 25 % | 0,3 und 5,0 V | 0,2 und 3,9 V | 0,2 und 3,2 V |
| 50 % | 1,6 und 8,2 V | 2,6 und 7,2 V | 3,4 und 6,5 V |
| 75 % | 4,8 und 9,6 V | 5,9 und 9,7 V | 6,7 und 9,7 V |
| 100 % | 5,1 und 9,6 V | 6,2 und 9,7 V | 7,0 und 9,7 V |

Bei 75 % und 50 % werden außerdem seltene Ausreißer weich zur Mitte herangezogen. In der Mittelstellung bleiben dadurch alle Werte zwischen 0,8 und 9,2 V (75 %) bzw. 2,2 und 7,8 V (50 %).

Die Umstellung wirkt sofort, auch ohne neuen Puls.

### Was zeigt BELL, wenn sich DISTRIBUTION ohne Puls bewegt?

An `BELL` liegt in jedem Moment genau eine Spannung (bei Polyphonie eine je Kanal). Sie hängt von zwei Dingen ab:

1. **vom gespeicherten Zufallswert**, den der letzte Puls gezogen hat. Er bleibt bis zum nächsten Puls fest.
2. **von der momentanen Stellung von `DISTRIBUTION`**, einschließlich CV.

Bewegt sich `DISTRIBUTION`, entsteht also kein neuer Zufallswert. `BELL` zeigt weiter den gespeicherten Wert, umgerechnet mit der aktuellen Stellung. Steht der Regler still, bleibt auch die Spannung stehen; dreht man zurück, kommt wieder dieselbe Spannung heraus.

**Das Fenster:** Man kann sich `DISTRIBUTION` als Fenster vorstellen, das über den gespeicherten Wert gleitet. `BELL` zeigt, auf welcher Höhe im Fenster der Wert gerade liegt: am unteren Rand 0 V, in der Mitte 5 V, am oberen Rand 10 V.

- **Wert im Fenster:** `BELL` steigt beim Aufdrehen gleichmäßig mit, etwa 1,1 V je Volt an `DISTRIBUTION`.
- **Wert außerhalb des Fensters:** `BELL` bleibt nicht bei 0 oder 10 V stehen, sondern wird am Rand **gespiegelt** und läuft zurück. Liegt der Wert ein Stück über dem oberen Rand, zeigt `BELL` entsprechend weniger als 10 V.

**Beispiel:** Der letzte Puls hat einen mittleren Wert gezogen, `DISTRIBUTION` wird langsam von links nach rechts gedreht. `BELL` zeigt nacheinander:

| `DISTRIBUTION` | `BELL` | Lage des Werts |
|---|---|---|
| 0 % | 1,4 V | unter dem Fenster, gespiegelt |
| 12 % | 0 V | am unteren Rand, hier kehrt die Spannung um |
| 25 % | 1,7 V | im Fenster |
| 50 % | 5,0 V | in der Mitte |
| 75 % | 8,3 V | im Fenster |
| 88 % | 10 V | am oberen Rand, hier kehrt die Spannung um |
| 100 % | 8,5 V | über dem Fenster, gespiegelt |

Dazwischen gleitet die Spannung ohne Sprünge. Hat der letzte Puls einen niedrigeren oder höheren Wert gezogen, liegen die Umkehrpunkte an anderen Stellen des Reglers.

**Warum gespiegelt statt begrenzt?** Bei einer Begrenzung würden sich viele Zufallswerte genau bei 0 oder 10 V stauen. Durch das Spiegeln verteilen sie sich wieder im Bereich. Wirklich begrenzt wird nur im Extremfall, wenn ein Wert so weit außerhalb liegt, dass auch das Spiegeln nicht reicht.

Der gespeicherte Wert von `BELL` ist nicht die Spannung an `EVEN`. Derselbe Puls erzeugt beide, sie werden aber unterschiedlich gebildet. `EVEN` reagiert nicht auf `DISTRIBUTION`.

### EVEN und BELL verwenden

`EVEN` und `BELL` sind Steuerspannungen, zum Beispiel für Tonhöhe oder Filter. Sie lösen selbst nichts aus. Soll zu jedem neuen Wert auch eine Hüllkurve starten, kommt derselbe Puls zusätzlich an deren Trigger-Eingang.

---

<a id="az-fluct"></a>

## 6. Fluctuating

Zwei gleiche, voneinander unabhängige Zufallsquellen mit eigenem Takt. Sie laufen ohne jedes Kabel. Auch bei gleicher Einstellung liefern beide verschiedene Verläufe.

### 6.1 Takt: RATE und PULSE

`RATE` und der CV-Eingang bestimmen das Tempo, 0,05 bis 50 Hz. Ein Volt mehr verdoppelt die Frequenz fast genau. Der CV-Eingang wirkt nur, wenn `ATT` aus der Mitte gedreht ist.

Bei jedem Takt gibt `PULSE` einen Trigger von 1 ms aus. Bei fester `RATE` ist der Abstand gleichmäßig. Für den Betrieb mit einer externen Clock siehe 6.5.

### 6.2 PROB

`PROB` legt fest, wie wahrscheinlich Puls und Gate kommen: bei 100 % jedes Mal, bei 50 % im Mittel bei jedem zweiten Takt, bei 0 % nie. Puls und Gate fallen immer gemeinsam aus. Die Spannungen an `OUT` und `STEP` laufen davon unbeeinflusst weiter.

### 6.3 GATE

`GATE` beginnt gleichzeitig mit `PULSE`, bleibt aber länger an, zum Beispiel für Hüllkurven mit Haltezeit. Der Regler `GATE` bestimmt, welchen Teil des Takts das Gate füllt: ganz links 0 % (kein Gate), ganz rechts der ganze Takt bis auf eine Pause von 1 ms. Diese Pause bleibt immer, damit jedes Gate neu auslöst.

Der untere Bereich ist gespreizt, damit sich kurze Gates fein einstellen lassen:

| Reglerweg | Anteil am Takt | bei 0,1 Hz | bei 1,6 Hz | bei 50 Hz |
|---|---|---|---|---|
| 0 % | 0 % | kein Gate | kein Gate | kein Gate |
| 10 % | 1 % | 0,1 s | 6 ms | 1 ms |
| 25 % | 6 % | 0,6 s | 40 ms | 1,2 ms |
| 50 % | 25 % | 2,5 s | 158 ms | 5 ms |
| 71 % (Standard) | 50 % | 5 s | 316 ms | 10 ms |
| 90 % | 81 % | 8,1 s | 512 ms | 16 ms |
| 100 % | ganzer Takt | 10 s | 631 ms | 19 ms |

Ändert sich `RATE`, bleibt der Anteil gleich, das Gate wird also mit dem Takt kürzer oder länger. Das kürzeste Gate dauert 1 ms. Der Tooltip zeigt den Anteil am Takt.

### 6.4 OUT, SHAPE und STEP

Bei jedem Takt wählt Fluctuating einen neuen Zufallswert. `SHAPE` bestimmt, wie `OUT` dorthin kommt:

- **Links (Standard):** `OUT` wandert weich und ohne Sprünge.
- **Mitte:** `OUT` gleitet in etwa einem Drittel des Takts zum neuen Wert und bleibt dort bis zum nächsten Takt.
- **Rechts:** `OUT` springt in harten Stufen, genau gleichzeitig mit `PULSE`.

`OUT` nutzt in jeder Stellung nahezu den ganzen Bereich von 0 bis 10 V. Ab der Mitte schwingt die Spannung nicht über den Zielwert hinaus, das ist günstig für Tonhöhen. Oberhalb von etwa 17 Hz wird `OUT` auch in der weichen Stellung unruhiger.

**`STEP`** gibt denselben Zufallswert immer als harte Stufe aus, egal wie `SHAPE` steht. So sind weicher und harter Verlauf gleichzeitig verfügbar: `STEP` springt mit dem Takt, `OUT` folgt nach. In der weichen Stellung holt `OUT` den Wert oft nicht ganz ein, bevor der nächste kommt; beide bewegen sich ähnlich, treffen aber nicht dieselben Spannungen. Steht `SHAPE` ganz rechts, sind `STEP` und `OUT` gleich.

Lässt `PROB` einen Puls ausfallen, wechseln `OUT` und `STEP` trotzdem zum neuen Wert.

### 6.5 CLOCK: externe Clock

Steckt ein Kabel in `CLOCK`, gibt die externe Clock den Takt vor. Jeder Kanal hat seinen eigenen Eingang: Kanal 1 kann synchron laufen, während Kanal 2 frei bleibt.

**RATE teilt und vervielfacht dann die Clock.** In der Mitte läuft Fluctuating 1:1 mit, nach links langsamer, nach rechts schneller:

| links | | | | | | Mitte | | | | | | rechts |
|---|---|---|---|---|---|---|---|---|---|---|---|---|
| /16 | /8 | /6 | /4 | /3 | /2 | **×1** | ×2 | ×3 | ×4 | ×6 | ×8 | ×16 |

- **Beispiel:** Bei /4 kommt ein Takt auf jeden vierten Clock-Puls, bei ×4 kommen vier gleichmäßig verteilte Takte je Clock-Puls.
- **CV:** `CV` und `ATT` verschieben die Stufe. Mit `ATT` ganz rechts bewegen etwa 0,83 V den Takt um eine Stufe weiter.
- **Wechsel im Raster:** Ein neues Verhältnis gilt ab dem nächsten Clock-Puls.
- **Anzeige:** Der Tooltip zeigt das Verhältnis statt Hertz, zum Beispiel `/4 clock` oder `x2 clock`. Per Rechtsklick lässt es sich auch eintippen (`/4`, `x3`); Zwischenwerte springen auf das nächste vorhandene Verhältnis.

**`GATE`, `PROB` und `SHAPE`** wirken wie gewohnt. Der Takt, auf den sich `GATE` und `SHAPE` beziehen, wird aus dem Abstand der letzten beiden Clock-Pulse gemessen. Bis zum zweiten Puls rechnet Azzardo mit 0,5 s.

**Die Clock stoppt:** Es kommen keine Pulse und Gates mehr. `STEP` hält den letzten Wert, `OUT` läuft noch dorthin und bleibt dann stehen.

**Auf welchen Schlag fällt der geteilte Takt?** Gezählt wird ab dem ersten Clock-Puls, der ankommt. Nach einer Pause von mehr als vier Clock-Abständen beginnt die Zählung neu. Stoppt und startet ein Sequenzer, liegt der geteilte Takt also wieder auf dem ersten Puls. Einen eigenen Reset-Eingang gibt es nicht.

**Unregelmäßige Clock:** Auch Pulse mit wechselndem Abstand sind möglich. Weil Azzardo den nächsten Abstand nicht kennt, richten sich Gate-Länge und vervielfachte Takte nach dem vorigen.

---

<a id="az-hold"></a>

## 7. Sample & Hold

An `IN` liegt die Spannung, aus der Werte entnommen werden: ein Zufallswert, ein LFO, Rauschen oder eine beliebige andere Spannung. `IN` löst nichts aus. Ohne Puls an `PULSE` bleiben alle Ausgänge stehen, egal was an `IN` passiert.

Kommt ein Puls, wird die Spannung an `IN` übernommen und gehalten:

- **`ALL`** zeigt den Wert jedes Pulses.
- **`A`** und **`B`** wechseln sich ab: erster Puls an `A`, zweiter an `B`, dritter an `A`. Jeder hält seinen Wert also über zwei Pulse.
- **`PULSE A`** und **`PULSE B`** geben den Eingangspuls abwechselnd weiter, in seiner ursprünglichen Länge.

**Abtastfenster:** Ab dem Puls folgt der Speicher dem Eingang noch rund 7 ms und hält dann. So wird auch ein Wert erfasst, den derselbe Puls gerade erst erzeugt hat. Für Audiosignale und sehr schnelle Pulse (ab etwa 140 pro Sekunde) gibt es im Kontextmenü ein kurzes Fenster von 0,1 ms.

---

<a id="az-integrator"></a>

## 8. Integrator

Der Integrator begrenzt, wie schnell sich eine Spannung ändern darf. Aus Stufen werden Rampen: Große Sprünge laufen geradlinig, die letzten rund 0,6 V laufen weich aus.

- **`TIME`:** Zeit für einen Weg von 10 V, 10 ms bis 10 s. Kleinere Sprünge brauchen entsprechend weniger Zeit.
- **`CV`:** wird mit `ATT` gewichtet und zum Regler addiert. Höhere Spannung bedeutet eine längere Zeit.

**Schnelle Signale** kommen nur schwach heraus, denn der Integrator wirkt wie ein Tiefpass. Bei `TIME` 10 ms schafft der Ausgang höchstens 1 V pro Millisekunde. Bei 1 kHz kehrt das Signal schon nach einer halben Millisekunde um, bis dahin ist der Ausgang kaum vom Fleck gekommen. Berechnet für einen Sinus mit 5 V Spitze:

| Frequenz | `TIME` 10 ms | `TIME` 0,32 s (Mitte) |
|---|---|---|
| 1 Hz | 5,0 V | 5,0 V |
| 10 Hz | 5,0 V | 0,75 V |
| 100 Hz | 2,4 V | 0,08 V |
| 1 kHz | 0,24 V | 0,007 V |

**Rauschen** besteht vor allem aus schnellen Anteilen. Je dunkler es ist und je kürzer `TIME`, desto mehr bleibt übrig. Berechnet mit dem Rauschen aus Azzardo, etwa 1,7 V Effektivwert am Eingang:

| Rauschen | `TIME` 10 ms | `TIME` 0,32 s (Mitte) | `TIME` 10 s |
|---|---|---|---|
| `WHITE` | 0,16 V | 0,03 V | 0,005 V |
| `PINK` | 1,0 V | 0,42 V | 0,08 V |
| `DARK` | 1,7 V | 0,31 V | 0,03 V |

Für eine kräftige, langsame Zufallsspannung aus Rauschen kommt das Rauschen zuerst an Sample & Hold und dessen Ausgang in den Integrator.

---

<a id="az-noise"></a>

## 9. Noise

| Ausgang | Klang |
|---|---|
| `WHITE` | gleiche Energie pro Hertz, hell |
| `PINK` | gleiche Energie pro Oktave, ausgewogen |
| `DARK` | nur tiefe Frequenzen, fällt mit 6 dB pro Oktave; unter etwa 14 Hz wieder leiser |

Alle drei Ausgänge haben etwa denselben Pegel, rund 1,7 V Effektivwert, unabhängig von der Abtastrate. Anders als die Steuerspannungen ist Noise bipolar.

### MIX: die drei Farben überblenden

Der Schieber blendet stufenlos durch die drei Farben, das Ergebnis liegt an `MIX`. In den Stellungen links, Mitte und rechts steht der Griff genau unter `WHITE`, `PINK` und `DARK`. Außer an den beiden Enden sind immer alle drei beteiligt:

| Schieber | `WHITE` | `PINK` | `DARK` |
|---|---|---|---|
| 0 % (links) | 100 % | – | – |
| 25 % | 56 % | 38 % | 6 % |
| 50 % (Standard) | 25 % | 50 % | 25 % |
| 75 % | 6 % | 38 % | 56 % |
| 100 % (rechts) | – | – | 100 % |

In der Mitte steht also eine Mischung, kein reines Rosa. Das gibt es unverändert an `PINK`.

**Gleiche Leistung (Equal Power):** `MIX` hat in jeder Stellung denselben Effektivwert wie die Einzelausgänge, rund 1,7 V. Beim Überblenden wird es also weder lauter noch leiser im Sinne der Spannung. Für das Ohr klingt die rechte Seite trotzdem leiser, weil der größte Teil von `DARK` unterhalb des Hörbereichs liegt. Das ist an den Einzelbuchsen genauso.

**CV:** Die Spannung an `CV` wird mit `ATT` gewichtet und zum Schieber addiert. 10 V entsprechen dem ganzen Weg. Der Griff selbst bewegt sich dabei nicht.

---

<a id="az-poly"></a>

## 10. Polyphonie

Die Regler gelten für alle Kanäle gemeinsam. **Jeder Kanal hat seinen eigenen Zufall.** Unterschiede in den Einstellungen entstehen über polyphone CV.

**Kanalzahl in der Einstellung Auto:**

| Bereich | richtet sich nach |
|---|---|
| Quantized, Stored | `PULSE` und `CV`, der größeren Kanalzahl |
| Fluctuating | `CV` und `CLOCK` beider Kanäle, gemeinsam für 1 und 2 |
| Sample & Hold | `IN` und `PULSE`, der größeren Kanalzahl |
| Integrator | `IN` und `CV`, der größeren Kanalzahl |
| Noise | `CV` für `MIX`, sonst 1; gilt für alle vier Ausgänge |

Für Quantized, Stored, Fluctuating und Noise lässt sich die Kanalzahl im Kontextmenü fest auf 1 bis 16 stellen. Dann taktet **ein einziger Mono-Puls** alle Kanäle, und jeder liefert eigene Werte, zum Beispiel 16 verschiedene Zufallsspannungen auf einem Kabel.

Ein Mono-Kabel wirkt auf alle Kanäle. Hat ein polyphones Kabel weniger Kanäle, als laufen, bekommen die übrigen 0 V.

---

<a id="az-menu"></a>

## 11. Kontextmenü

| Eintrag | Optionen | Standard |
|---|---|---|
| **BELL width** | Original / 75% / 50% | Original |
| **Sample & hold window** | 7 ms / 0.1 ms | 7 ms |
| **Channels quantized** | Auto / 1–16 | Auto |
| **Channels stored** | Auto / 1–16 | Auto |
| **Channels fluctuating** | Auto / 1–16 | Auto |
| **Channels noise** | Auto / 1–16 | Auto (ohne Kabel an `CV` 1 Kanal) |

Die Einstellungen werden mit dem Patch gespeichert.

---

<a id="az-technik"></a>

## 12. Technische Details

- **Zufall aus Schieberegistern:** Quantized und Stored rechnen wie das Original mit rückgekoppelten Schieberegistern (17 und 15 Bit). Die Folge wiederholt sich nach 131.071 bzw. 32.767 Pulsen, bei einem Puls pro Sekunde nach gut 36 bzw. 9 Stunden. Weil Bits einige Pulse später an anderer Stelle wieder auftauchen, hängen aufeinanderfolgende Werte leicht zusammen. Das gehört zum Charakter.
- **`BELL`:** gewichtete Summe aller 15 Registerstufen, durch eine Faltung wie im Original im Bereich gehalten: Werte jenseits der Grenze werden zurückgeklappt, nicht abgeschnitten. *BELL width* staucht die Summe vor der Faltung um ihren Mittelwert und begrenzt große Abweichungen weich.
- **Fluctuating:** Beide Kanäle tasten dieselbe verrauschte Dreieckschwingung ab, jeder mit eigenem Takt. Danach folgt ein Tiefpass 2. Ordnung, dessen Grenze mit dem Takt wandert; die Verhältnisse stammen aus Datenblattwerten der Optokoppler des Originals. Änderungen der `RATE` wirken leicht träge (2,5 ms aufwärts, 35 ms abwärts).
- **Externe Clock:** Mit Kabel an `CLOCK` zieht jeder Kanal eigene, gleichverteilte Zufallswerte, statt das Dreieck abzutasten. Sonst wären beide Kanäle an derselben Clock identisch. Die Trägheit der `RATE` entfällt.
- **`SHAPE`:** öffnet das Filter exponentiell bis zum Hundertfachen des Takts. Ganz rechts wird der Abtastwert direkt ausgegeben.
- **`STEP`:** der Abtastwert vor dem Filter, 0 bis 10 V. Im Original gibt es diese Spannung nur im Inneren der Schaltung.
- **Spannungsbereich von `OUT`:** Je weicher das Filter, desto kleiner würde die Schwankung. Eine Verstärkung um 5 V gleicht das aus und läuft zu 0 und 10 V hin sanft in die Grenze. Berechnet liegt `OUT` in der weichen Stellung bis etwa 17 Hz 90 % der Zeit zwischen 0,8 und 9,3 V.
- **`MIX`:** Anteile (1−x)², 2x(1−x) und x² für `WHITE`, `PINK` und `DARK`, x ist die Schieberstellung von 0 bis 1. Die drei Farben entstehen aus demselben weißen Rauschen und sind deshalb verwandt; einfach addiert wäre die Summe unterwegs bis zu 2 dB zu laut, bei hohen Abtastraten noch etwas mehr. Azzardo berechnet diese Verwandtschaft für die aktuelle Abtastrate und gleicht sie aus.
- **`GATE`:** Springt `RATE` per CV plötzlich stark nach oben, kann ein Gate bis zu 1 ms nach dem Puls beginnen, damit die Pause erhalten bleibt.
- **Speichern:** Mit dem Patch werden die Registerstände von Quantized und Stored, die Werte von Sample & Hold und der Stand des Integrators gespeichert. Nach dem Laden geht es dort weiter. Fluctuating und Noise starten jedes Mal neu.
- **Neues Modul und Initialize:** starten an einer zufälligen Stelle.
- **Bypass:** Integrator `IN` → `OUT`.

---

<a id="az-patches"></a>

## 13. Patch-Ideen

- **Wandernde Stage-Adresse:** Fluctuating `OUT` (`SHAPE` links, langsame `RATE`) auf den Stage-Address-CV-Eingang von Sofonisba, dazu schnelle Pulse auf Strobe und alle Stages auf Slope. Die Adresse wandert über alle 16 Stages, die Tonhöhe gleitet zwischen benachbarten Stages – ein organischer, streicherartiger Verlauf.
- **Weich und hart aus einer Quelle:** `SHAPE` links, `STEP` über einen Quantizer auf die Tonhöhe, `OUT` auf Filter oder Raumposition. Die Klangfarbe wandert der Melodie hinterher.
- **Zwei Stimmen im Wechsel:** siehe Beispiel in [Pulse und Spannungen: Was löst was aus?](#az-pulse) ([[#3. Pulse und Spannungen: Was löst was aus?|Obsidian]]).
- **Zufallsmelodie mit Artikulation:** Fluctuating `OUT` mit `SHAPE` ab der Mitte über einen Quantizer auf die Tonhöhe, `GATE` auf die Hüllkurve. `GATE` regelt von staccato bis legato, `PROB` setzt Pausen. Die Tonhöhe wechselt auch in den Pausen.
- **Tonhöhe und Hüllkurve gemeinsam aussetzen:** Statt `OUT` den Puls auf Stored `PULSE` und `EVEN` auf die Tonhöhe legen. Fällt ein Puls aus, bleibt auch der Ton stehen.
- **Zufälliges Tempo:** Fluctuating 1 `OUT` auf den `CV`-Eingang von Fluctuating 2, `ATT` etwas auf – der Takt von Kanal 2 wird schneller und langsamer.
- **Zufall im Takt:** Die Clock des Sequenzers an `CLOCK` beider Kanäle, Kanal 1 auf ×1 für schnelle Stufen (`SHAPE` rechts), Kanal 2 auf /8 für eine langsam wandernde Spannung (`SHAPE` links).
- **Rhythmische Wirbel:** Clock an `CLOCK`, `RATE` in der Mitte, eine Zufallsspannung auf `CV` mit wenig `ATT` – der Takt springt zwischen /2, ×1, ×2 und ×3, bleibt aber im Raster. `PULSE` oder `GATE` auf eine kurze Hüllkurve.
- **Stufen mit Glide:** Stored `EVEN` in den Integrator; `TIME` regelt, wie lange die Spannung zum neuen Wert braucht.
- **Akkord aus einem Puls:** **Channels stored** auf 4, ein Mono-Puls an `PULSE`, `EVEN` über einen polyphonen Quantizer auf einen polyphonen Oszillator. Jeder Puls ergibt vier neue Töne.
- **Immer feinere Stufen:** Ein langsamer LFO (0–10 V) auf Quantized `CV`, `N` ganz links, `ATT` ganz rechts – aus zwei Werten werden nach und nach 64.
- **Verschobene Stimmung:** Eine langsame Hüllkurve auf Stored `CV` – `BELL` wandert als Ganzes von tiefen zu hohen Werten.
- **Wind und Brandung:** Fluctuating `OUT` (`SHAPE` links, langsame `RATE`) auf `CV` von Noise, `ATT` etwas auf, `MIX` in ein Filter oder einen VCA – das Rauschen wird von selbst heller und dunkler.
- **Rauschen als Zufallsquelle:** `WHITE` an Sample & Hold `IN`, eine Clock an `PULSE` – das klassische Zufallstreppchen, um 0 V herum.

---

<a id="az-hinweise"></a>

## 14. Hinweise und Eigenheiten

- **Quantized, Stored oder Sample & Hold rühren sich nicht:** Am `PULSE`-Eingang fehlt ein Puls. Diese Bereiche haben keinen eigenen Takt.
- **CV ohne Wirkung:** `ATT` steht in der Mitte (Standard, 0 %).
- **`EVEN` oder `BELL` löst keine Hüllkurve aus:** gewollt, es sind Spannungen. Den Puls zusätzlich an den Trigger-Eingang legen.
- **Bei N = 1 haben `2^N` und `N+1` beide nur zwei Stufen:** Ihre Werte können sich trotzdem unterscheiden.
- **Kein Gate, aber Pulse:** Der Regler `GATE` steht ganz links.
- **Weder Puls noch Gate:** `PROB` steht ganz links.
- **`OUT` bewegt sich, obwohl `PROB` auf 0 steht:** gewollt, `PROB` betrifft nur Puls und Gate.
- **Fluctuating scheint stillzustehen:** Bei kleinster `RATE` dauert ein Takt 20 Sekunden. Steckt ein Kabel in `CLOCK`, läuft der Kanal nur mit Clock-Pulsen.
- **`RATE` zeigt keine Hertz mehr:** In `CLOCK` steckt ein Kabel, der Regler stellt dann das Verhältnis zur Clock ein.
- **Noise durch den Integrator fast stumm:** gewollt, siehe [Integrator](#az-integrator) ([[#8. Integrator|Obsidian]]).
- **`MIX` klingt rechts leiser:** gewollt, die Leistung ist gleich, liegt bei `DARK` aber größtenteils unterhalb des Hörbereichs.
- **`ALL` folgt bei schnellen Pulsen dem Eingang, statt zu halten:** Die Pulse kommen schneller als das Abtastfenster. Im Kontextmenü 0.1 ms wählen.
- **Doppelklick auf `RATE` ergibt 1,58 Hz:** Das ist die Mitte des Regelwegs. Weil der Regler exponentiell läuft, ist sie das geometrische Mittel aus 0,05 und 50 Hz. Glatte Werte lassen sich per Rechtsklick eintippen, auch mit Komma.

---

<a id="az-entscheidungen"></a>

## 15. Designentscheidungen

- **Schieberegister statt einfacher Zufallszahlen.** Die leichten Zusammenhänge zwischen aufeinanderfolgenden Werten machen den Charakter des Originals aus.
- **Echtes Rosa bei `PINK`.** Die aus dem Plan gelesenen Bauteilwerte ergeben ein dunkleres Rauschen als dort bezeichnet; ich habe mich an die Bezeichnung gehalten.
- **`MIX` mit Schieber.** Gibt es im Original nicht. Beim Patchen fehlte mir ein stufenloser Übergang zwischen den drei Farben. Alle drei sind gleichzeitig beteiligt, nicht nur die beiden Nachbarn, und die Leistung bleibt überall gleich.
- **Polyphon mit gemeinsamen Reglern,** ohne Kanalwahl wie bei Minerva oder Partita. Jeder Kanal hat ohnehin eigenen Zufall, Unterschiede kommen über polyphone CV.
- **Bipolare Abschwächer an den CV-Eingängen.** Gibt es im Original nicht, sind aber immer nützlich.
- **`PULSE` und `PROB` an Fluctuating.** Gibt es im Original nicht, angeregt durch ein anderes Rack-Modul. Azzardo braucht dadurch keine externe Clock.
- **`CLOCK` je Kanal, `RATE` als Teiler und Vervielfacher.** Gibt es im Original nicht. So braucht es keinen weiteren Regler, und die Kanäle können in verschiedenen Verhältnissen oder teils frei laufen.
- **`GATE` mit eigenem Regler.** Die Länge ist unabhängig von `RATE` einstellbar, als Anteil am Takt statt in Millisekunden. So passt das Gate bei jedem Tempo, und am Ende bleibt immer eine Triggerbreite Pause.
- **Puls und Gate fallen gemeinsam aus.** `PROB` bestimmt nur die Dichte, nicht die Länge.
- **`SHAPE` von weich bis hart.** Weich ist der Standard; für andere Zwecke wollte ich auch Stufen.
- **`STEP` als eigener Ausgang.** Im Original nicht nach außen geführt, angeregt durch ein anderes Rack-Modul. Weicher und harter Verlauf lassen sich so gleichzeitig verwenden. Dafür ist das Panel von 20 auf 24 HP gewachsen.
- **Voller Spannungsbereich in der weichen Stellung.** Ohne Ausgleich lag `OUT` meist nur zwischen 2 und 8 V. Als Stage-Adresse für Sofonisba erreichte das die äußeren Stages kaum.
- **Abtastfenster von 7 ms wie im Original.** In Rack gleicht es nebenbei die Verzögerung aus, mit der ein neuer Wert über ein Kabel ankommt.
- **`DISTRIBUTION` mit etwas größerem Bereich,** damit die mittige Glocke in der Reglermitte liegt.
- **Breite der Glocke wählbar.** Die Glocke des Originals war mir zu breit. Standard bleibt das Original, damit bestehende Patches gleich klingen.
- **LEDs blitzen, statt die Spannung zu zeigen.** Quantized und Stored halten ihren Wert, eine reine Spannungsanzeige leuchtete dauernd.
