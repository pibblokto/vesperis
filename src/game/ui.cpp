#include "ui.h"
#include <cstdarg>
#include <cstdio>
#include <cstdlib>
#include <sstream>
#include <cmath>
#include <cctype>
#include <cstring>

std::string fmt(const char* f, ...) {
    char buf[512];
    va_list ap; va_start(ap, f); vsnprintf(buf, sizeof(buf), f, ap); va_end(ap);
    return buf;
}
void drawPanel(RGBCanvas& c, int x0, int y0, int x1, int y1, uint32_t fill, int alpha, uint32_t edge) {
    blendRectRGB(c, x0, y0, x1, y1, fill, alpha);
    drawRectRGB(c, x0, y0, x1, y1, edge);
}

// R-455: whether a word names a key: a letter or digit, a key's name, F1 to F12, a controller's button, or keys joined by / or +
// ("UP/DOWN", "SHIFT+N", "1-6", "+/-")
static bool keyName(const std::string& w) {
    static const char* const NAMES[] = {"ENTER", "ESC", "TAB", "SPACE", "SHIFT", "CTRL", "ALT", "BKSP", "BACKSPACE", "DEL", "DELETE",
                                        "HOME", "END", "PGUP", "PGDN", "ARROWS", "UP", "DOWN", "LEFT", "RIGHT", "WHEEL", "MOUSE", "CLICK",
                                        "DIGITS", "LETTERS", "FN", "LB", "RB", "LT", "RT", "L3", "R3", "START", "SELECT", "D-PAD", "<-", "->"};
    if (w.empty()) return false;
    if (w.size() == 1) return std::isalnum((unsigned char)w[0]) || std::strchr("+-[]=,./;'\\`\x02\x03\x04\x05", w[0]);
    if (w.find_first_not_of("\x02\x03\x04\x05") == std::string::npos) return true;   // the arrows' glyphs together
    for (const char* n : NAMES) if (w == n) return true;
    if (w[0] == 'F' && w.size() <= 3 && std::isdigit((unsigned char)w[1]) && (w.size() == 2 || std::isdigit((unsigned char)w[2]))) return atoi(w.c_str() + 1) >= 1 && atoi(w.c_str() + 1) <= 12;
    if (w.size() == 3 && w[1] == '-' && std::isalnum((unsigned char)w[0]) && std::isalnum((unsigned char)w[2])) return true;   // a range: 1-6, 0-9
    const size_t j = w.find_first_of("/+", 1);   // keys joined: each side a key
    return j != std::string::npos && j + 1 < w.size() && keyName(w.substr(0, j)) && keyName(w.substr(j + 1));
}

// R-455: which letters of a line of keys and what they do are keys. The line is in parts two spaces apart ("ENTER OPEN  TAB PAGE"), and a
// part's first word, when it names a key, is a key: with the words joined to it by / or +, AND or OR, a comma, or PAGE UP and PAGE DOWN. A
// colon ends the keys ("ENTER: CONTINUE"). A prompt ("MICROSCOPE - E TO USE", "BUGGY HERE - E") has its keys after the dash alone.
std::vector<char> keyLetters(const std::string& s) {
    std::vector<char> key(s.size(), 0);
    size_t dash = s.find(" - ");
    while (dash != std::string::npos && (dash + 3 >= s.size() || s[dash + 3] == ' ')) dash = s.find(" - ", dash + 1);   // ("SPACE, -   ENTER OK": a key)
    size_t i = dash == std::string::npos ? 0 : dash + 3;
    while (i < s.size()) {
        while (i < s.size() && s[i] == ' ') i++;
        size_t end = s.find("  ", i);
        if (dash != std::string::npos) end = std::min(end, s.find(" - ", i));
        if (end == std::string::npos) end = s.size();
        std::vector<std::pair<size_t, size_t>> words;   // the part's words
        for (size_t a = i; a < end;) {
            size_t b = s.find(' ', a);
            if (b == std::string::npos || b > end) b = end;
            if (b > a) words.push_back({a, b});
            a = b + 1;
        }
        auto word = [&](size_t k) { return s.substr(words[k].first, words[k].second - words[k].first); };
        auto joins = [&](size_t k) {   // a word that joins the keys either side of it
            const std::string w = word(k);
            return k > 0 && k + 1 < words.size() && (w == "/" || w == "+" || w == "AND" || w == "OR");
        };
        bool joined = true;   // the next word may still be a key
        for (size_t k = 0; k < words.size() && joined; k++) {
            std::string w = word(k);
            bool comma = false, colon = false;
            while (w.size() > 1 && (w.back() == ',' || w.back() == ':')) { (w.back() == ',' ? comma : colon) = true; w.pop_back(); }
            const bool joiner = joins(k);
            const bool page = w == "PAGE" && k + 1 < words.size() && (s.compare(words[k + 1].first, 2, "UP") == 0 || s.compare(words[k + 1].first, 4, "DOWN") == 0);
            if (!joiner && !page && !keyName(w)) break;
            if (!joiner) for (size_t c = 0; c < w.size(); c++) key[words[k].first + c] = 1;
            joined = (joiner || page || comma || (k + 1 < words.size() && joins(k + 1))) && !colon;
        }
        i = end == s.size() ? end : end + (s.compare(end, 3, " - ") == 0 ? 3 : 2);
    }
    return key;
}

void drawKeys(RGBCanvas& c, int x, int y, const std::string& s, uint32_t col, uint32_t keyCol) {
    const std::vector<char> key = keyLetters(s);
    for (size_t a = 0; a < s.size();) {
        size_t b = a;
        while (b < s.size() && key[b] == key[a]) b++;
        drawText(c, x + (int)a * FONT_ADV, y, s.substr(a, b - a).c_str(), key[a] ? keyCol : col);
        a = b;
    }
}
void drawKeysCentered(RGBCanvas& c, int cx, int y, const std::string& s, uint32_t col, uint32_t keyCol) { drawKeys(c, cx - textWidth(s.c_str()) / 2, y, s, col, keyCol); }
void drawKeysShadow(RGBCanvas& c, int x, int y, const std::string& s, uint32_t col, uint32_t shadow, uint32_t keyCol) {
    drawText(c, x + 1, y + 1, s.c_str(), shadow);
    drawKeys(c, x, y, s, col, keyCol);
}

void warmthTyping(const Input& in, std::string& s, double now) {
    const bool minus = !s.empty() && s[0] == '-';
    const int d = digitKey(in);
    if (d >= 0 && (int)s.size() - (minus ? 1 : 0) < 3) s += (char)('0' + d);
    if (in.wasPressed(KEY_MINUS) || in.wasPressed(333)) s = minus ? s.substr(1) : "-" + s;   // 333: GLFW's keypad minus
    if (in.wasPressed(KEY_BACKSPACE) && !s.empty()) s.pop_back();
    const int step = in.wasPressed(KEY_UP) ? 1 : (in.wasPressed(KEY_DOWN) ? -1 : (in.wasPressed(KEY_PAGE_UP) ? 10 : (in.wasPressed(KEY_PAGE_DOWN) ? -10 : 0)));
    if (step) s = std::to_string((s.empty() || s == "-" ? (int)std::lround(now) : atoi(s.c_str())) + step);
}

bool menuStep(const Input& in, int& sel, int n, bool sideways) {
    const bool up = in.wasPressed(KEY_UP) || (sideways && in.wasPressed(KEY_LEFT)), down = in.wasPressed(KEY_DOWN) || (sideways && in.wasPressed(KEY_RIGHT));
    if (up) sel = (sel + n - 1) % n;
    if (down) sel = (sel + 1) % n;
    return up || down;
}

std::string upper(std::string s) { for (char& c : s) c = (char)toupper((unsigned char)c); return s; }
std::string thousands(double v) {   // 13050 -> "13,050" (G-05; C-15's radar)
    const long long n = std::llround(std::fabs(v));
    const std::string d = std::to_string(n);
    std::string out;
    for (size_t i = 0; i < d.size(); i++) { if (i && (d.size() - i) % 3 == 0) out += ','; out += d[i]; }
    return (v < -0.5 ? "-" : "") + out;
}

// Z-05: a span of years as the lab says it, to two figures: "ABOUT 12,000 YEARS", "ABOUT 1.2 MILLION YEARS"
std::string yearsWords(double y) {
    auto two = [](double v) { const double p = std::pow(10.0, std::floor(std::log10(std::max(1.0, v))) - 1); return v < 10 ? fmt("%.2g", v) : thousands(std::round(v / p) * p); };
    if (y >= 1e9) return "ABOUT " + two(y / 1e9) + " BILLION YEARS";   // two figures (Z-06: 230 million, not 2.3e+02)
    if (y >= 1e6) return "ABOUT " + two(y / 1e6) + " MILLION YEARS";
    const double p = std::pow(10.0, std::floor(std::log10(std::max(1.0, y))) - 1);
    return "ABOUT " + thousands(std::max(1.0, std::round(y / p) * p)) + " YEARS";
}

std::string fitText(const std::string& s, int width) {
    if (textWidth(s.c_str()) <= width) return s;
    std::string t = s;
    while (!t.empty() && textWidth((t + ".").c_str()) > width) { const size_t sp = t.find_last_of(' '); t = sp == std::string::npos ? t.substr(0, t.size() - 1) : t.substr(0, sp); }
    return t + ".";
}
// B-443: a look and its world: the world left out before the look is cut
std::string fitHead(const std::string& head, const std::string& tail, int width) {
    const std::string s = head + tail;
    return textWidth(s.c_str()) <= width ? s : fitText(head, width);
}

std::string trunc(const std::string& s, size_t n) { return s.size() <= n ? s : s.substr(0, n - 1) + "."; }
std::vector<std::string> wrapText(const std::string& s, size_t width) {
    std::vector<std::string> out;
    std::string cur;
    std::istringstream is(s);
    std::string w;
    while (is >> w) {
        if (!cur.empty() && cur.size() + 1 + w.size() > width) { out.push_back(cur); cur.clear(); }
        if (!cur.empty()) cur += " ";
        cur += w;
    }
    if (!cur.empty()) out.push_back(cur);
    return out;
}
uint32_t HUD_GREEN = rgb(120, 230, 150), HUD_DIM = rgb(60, 120, 80), HUD_AMBER = rgb(240, 190, 90),
         HUD_WHITE = rgb(230, 235, 240), HUD_RED = rgb(240, 90, 70), HUD_SHADOW = rgb(0, 0, 0), HUD_CYAN = rgb(110, 200, 230),
         HUD_KEY = rgb(225, 240, 205);

void setHudScheme(int scheme) {
    switch (scheme) {
        case 1:   // amber terminal
            HUD_GREEN = rgb(240, 180, 80); HUD_DIM = rgb(130, 90, 40); HUD_AMBER = rgb(255, 230, 150); HUD_CYAN = rgb(240, 210, 130); HUD_WHITE = rgb(255, 245, 220); HUD_RED = rgb(255, 90, 60);
            HUD_KEY = rgb(255, 245, 220);
            break;
        case 2:   // cool white
            HUD_GREEN = rgb(220, 228, 235); HUD_DIM = rgb(110, 120, 135); HUD_AMBER = rgb(255, 240, 200); HUD_CYAN = rgb(160, 210, 240); HUD_WHITE = rgb(255, 255, 255); HUD_RED = rgb(255, 100, 90);
            HUD_KEY = rgb(255, 205, 120);
            break;
        default:  // classic green
            HUD_GREEN = rgb(120, 230, 150); HUD_DIM = rgb(60, 120, 80); HUD_AMBER = rgb(240, 190, 90); HUD_CYAN = rgb(110, 200, 230); HUD_WHITE = rgb(230, 235, 240); HUD_RED = rgb(240, 90, 70);
            HUD_KEY = rgb(225, 240, 205);
            break;
    }
    HUD_SHADOW = rgb(0, 0, 0);
}

const char* shortType(int type) { return type >= 0 && type < PT_COUNT ? KINDS[type].shortName : "?"; }   // P-00: the kind's short name (ten characters)
const char* compassName(double azRad) {
    static const char* const names[] = {"N", "NE", "E", "SE", "S", "SW", "W", "NW"};
    int i = (int)std::floor(wrap2pi(azRad) / TAU * 8 + 0.5) & 7;
    return names[i];
}

uint32_t letterDye(char c, float k) {
    RGB col;
    switch (c) {
        case 'A': col = RGB(0.3f, 0.9f, 0.35f); break;
        case 'C': col = RGB(0.35f, 0.55f, 1.0f); break;
        case 'G': col = RGB(1.0f, 0.75f, 0.2f); break;
        case 'T': col = RGB(1.0f, 0.3f, 0.3f); break;
        case 'Z': col = RGB(0.75f, 0.45f, 1.0f); break;
        case 'P': col = RGB(0.3f, 0.9f, 0.95f); break;
        case 'S': col = RGB(1.0f, 0.5f, 0.75f); break;
        default: col = RGB(0.9f, 0.9f, 0.9f); break;
    }
    return rgb((int)clampd(col.r * k * 255, 0, 255), (int)clampd(col.g * k * 255, 0, 255), (int)clampd(col.b * k * 255, 0, 255));
}
