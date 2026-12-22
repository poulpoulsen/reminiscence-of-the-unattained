#pragma once
#include <algorithm>
#include <cmath>
#include <vector>

// Andockregel fuer Scacchi (siehe Sofonisba.cpp, struct ScacchiWidget).
// Bewusst ohne Rack-Abhaengigkeit, damit sie einzeln testbar ist
// (tests/test_scacchi_dock.cpp).
//
// Rack kennt Expander nur links und rechts. Scacchi sucht deshalb selbst
// nach einer Lucia in der Rack-Reihe direkt darueber oder darunter:
//   1. waagerechte Ueberlappung mindestens 1 HP
//   2. bei mehreren gewinnt die groesste Ueberlappung,
//      bei Gleichstand die obere (danach die linke)
// Gespeichert wird nichts, es zaehlt nur die aktuelle Lage.

struct ScacchiDockRect {
	float x;
	float y;
	float w;
};

// Liefert den Index der passenden Lucia in "lucias" oder -1.
// hp = Rack-Rasterbreite, rowHeight = Hoehe einer Rack-Reihe (beides in px).
inline int scacchiFindDock(const ScacchiDockRect& self, const std::vector<ScacchiDockRect>& lucias,
                           float hp, float rowHeight) {
	// Alle Lagen liegen auf dem Rack-Raster; ein Zehntel HP faengt
	// Rundungsfehler ab.
	const float eps = hp * 0.1f;
	int best = -1;
	float bestOverlap = 0.f;
	for (int i = 0; i < (int) lucias.size(); i++) {
		const ScacchiDockRect& l = lucias[i];
		if (std::fabs(std::fabs(l.y - self.y) - rowHeight) > eps)
			continue;
		float overlap = std::min(self.x + self.w, l.x + l.w) - std::max(self.x, l.x);
		if (overlap < hp - eps)
			continue;
		bool better = false;
		if (best < 0 || overlap > bestOverlap + eps) {
			better = true;
		}
		else if (overlap > bestOverlap - eps) {
			// Gleichstand: obere vor unterer, dann linke vor rechter.
			const ScacchiDockRect& b = lucias[best];
			if (l.y < b.y - eps)
				better = true;
			else if (l.y < b.y + eps && l.x < b.x)
				better = true;
		}
		if (better) {
			best = i;
			bestOverlap = overlap;
		}
	}
	return best;
}
