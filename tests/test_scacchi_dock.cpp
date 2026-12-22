// Test der Andockregel von Scacchi (src/ScacchiDock.hpp), ohne Rack:
//   g++ -std=c++11 -Wall -Wextra -o /tmp/test_scacchi_dock tests/test_scacchi_dock.cpp
//   /tmp/test_scacchi_dock
#undef NDEBUG
#include "../src/ScacchiDock.hpp"
#include <cassert>
#include <cstdio>

static const float HP = 15.f;
static const float ROW = 380.f;

static int find(float xHp, int row, std::vector<ScacchiDockRect> l) {
	ScacchiDockRect self = {xHp * HP, row * ROW, 123.f * HP};
	return scacchiFindDock(self, l, HP, ROW);
}

static ScacchiDockRect lucia(float xHp, int row) {
	ScacchiDockRect r = {xHp * HP, row * ROW, 53.f * HP};
	return r;
}

int main() {
	// Nichts da / gleiche Reihe / zwei Reihen entfernt
	assert(find(0, 1, {}) == -1);
	assert(find(0, 1, {lucia(123, 1)}) == -1);
	assert(find(0, 2, {lucia(0, 0)}) == -1);
	// Direkt darueber und direkt darunter
	assert(find(0, 1, {lucia(0, 0)}) == 0);
	assert(find(0, 1, {lucia(0, 2)}) == 0);
	// Genau 1 HP Ueberlappung reicht, reine Beruehrung nicht
	assert(find(0, 1, {lucia(122, 0)}) == 0);
	assert(find(0, 1, {lucia(123, 0)}) == -1);
	assert(find(0, 1, {lucia(-52, 0)}) == 0);
	assert(find(0, 1, {lucia(-53, 0)}) == -1);
	// Groesste Ueberlappung gewinnt, auch wenn sie unten liegt
	assert(find(0, 1, {lucia(100, 0), lucia(0, 2)}) == 1);
	// Gleichstand: obere gewinnt, egal in welcher Reihenfolge
	assert(find(0, 1, {lucia(0, 2), lucia(0, 0)}) == 1);
	assert(find(0, 1, {lucia(0, 0), lucia(0, 2)}) == 0);
	// Gleichstand in derselben Reihe: linke gewinnt
	assert(find(0, 1, {lucia(60, 0), lucia(0, 0)}) == 1);
	// Negative Koordinaten (Rack erlaubt Module links/oberhalb vom Ursprung)
	assert(find(-200, -3, {lucia(-150, -4)}) == 0);
	std::printf("test_scacchi_dock: alle Tests bestanden\n");
	return 0;
}
