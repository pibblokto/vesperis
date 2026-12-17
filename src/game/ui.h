// Small text and HUD helpers shared by the game files.
#pragma once
#include "core/font.h"
#include "core/input.h"
#include "galaxy/system.h"
#include <string>
#include <vector>

std::string fmt(const char* f, ...);
std::string upper(std::string s);
std::string trunc(const std::string& s, size_t n);
std::vector<std::string> wrapText(const std::string& s, size_t width);
const char* shortType(int type);
const char* compassName(double azRad);
// O2 (R-301): surface sectors are the 1 x 1 degree cells of the latitude/longitude grid, named LON:LAT with the
// longitude index 0..359 from 180 W and the latitude index 0..179 from 90 S; the landing map, the surface HUD and
// the sector map all use these names
inline void sectorIndexOf(double latDeg, double lonDeg, int& sx, int& sy) {
    sx = ((int)std::floor(lonDeg + 180.0) % 360 + 360) % 360;
    sy = std::max(0, std::min(179, (int)std::floor(latDeg + 90.0)));
}
inline std::string sectorName(double latDeg, double lonDeg) { int sx, sy; sectorIndexOf(latDeg, lonDeg, sx, sy); return fmt("%03d:%03d", sx, sy); }
// metres as "420 M" or "8.4 KM"
inline std::string metresString(double m) { return m < 1000 ? fmt("%.0f M", m) : fmt("%.1f KM", m / 1000.0); }
std::string thousands(double v);   // 13050 -> "13,050" (G-05, C-15)
std::string fitText(const std::string& s, int width);   // Z-06: a line cut at a word with a stop to fit a width (a name and its world)
std::string fitHead(const std::string& head, const std::string& tail, int width);   // B-443: both where they fit, else the head alone, cut
std::string yearsWords(double years);   // Z-05: "ABOUT 12,000 YEARS", "ABOUT 1.2 MILLION YEARS"
// Up and Down (and Left and Right, `sideways`) step a list's choice round its n rows; true when one was pressed
bool menuStep(const Input& in, int& sel, int n, bool sideways = false);

// Z-06: a letter's dye: ours as a sequencer's four (A green, C blue, G amber, T red), Benner's Z and P violet and cyan, hachimoji's S and B rose
// and white (Y-02: the gene editor's letters too)
uint32_t letterDye(char c, float k = 1);
// HUD colours; `setHudScheme` (M6-01) picks the classic green, amber or a cool white scheme
extern uint32_t HUD_GREEN, HUD_DIM, HUD_AMBER, HUD_WHITE, HUD_RED, HUD_SHADOW, HUD_CYAN, HUD_KEY;
void setHudScheme(int scheme);
// a screen's panel: `fill` blended at `alpha` (0..255) over x0..x1 by y0..y1 (inclusive), its edge drawn round the same box
void drawPanel(RGBCanvas& c, int x0, int y0, int x1, int y1, uint32_t fill, int alpha, uint32_t edge = HUD_DIM);
// R-455: a line of keys and what they do ("ENTER OPEN  TAB PAGE  ESC BACK"), each part's key in `keyCol` and the rest in `col`; which letters
// are keys (`keyLetters`: 1 a key's)
std::vector<char> keyLetters(const std::string& s);
void drawKeys(RGBCanvas& c, int x, int y, const std::string& s, uint32_t col, uint32_t keyCol = HUD_KEY);
void drawKeysCentered(RGBCanvas& c, int cx, int y, const std::string& s, uint32_t col, uint32_t keyCol = HUD_KEY);
void drawKeysShadow(RGBCanvas& c, int x, int y, const std::string& s, uint32_t col, uint32_t shadow, uint32_t keyCol = HUD_KEY);

// Key twins (B-002): every F-key function has a letter or control-key alternative.
inline bool helpKey(const Input& in) { return in.wasPressed(KEY_F1) || (in.wasPressed(KEY_H) && !in.ctrl()) || (in.wasPressed(KEY_SLASH) && in.shift()); }
inline bool dataKey(const Input& in) { return in.wasPressed(KEY_F2) || (in.wasPressed(KEY_I) && !in.ctrl()); }
inline bool saveKey(const Input& in) { return in.wasPressed(KEY_F5) || (in.ctrl() && in.wasPressed(KEY_S)); }
inline bool loadKey(const Input& in) { return in.wasPressed(KEY_F9) || (in.ctrl() && in.wasPressed(KEY_L)); }
inline bool enterKey(const Input& in) { return in.wasPressed(KEY_ENTER) && !in.alt(); }   // Alt+Enter is fullscreen
// R-435: a digit typed (the row's or the keypad's, GLFW's 320 on), else -1
inline int digitKey(const Input& in) { for (int d = 0; d < 10; d++) if (in.wasPressed(KEY_0 + d) || in.wasPressed(320 + d)) return d; return -1; }
// R-435: a warmth typed into `s`: a digit (three at most), the minus sign (- turns it, the keypad's too), Backspace; Up and Down a degree, Page
// Up and Down ten, from `now` while nothing is typed
void warmthTyping(const Input& in, std::string& s, double now);
