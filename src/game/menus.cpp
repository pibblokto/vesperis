// The overlay screens: the title, help, the menu, the settings and the keys (the surface's play is surface_play.cpp, the
// system list and the data sheet data_sheet.cpp).
#include "game.h"
#include "peoples/plan.h"
#include "ui.h"
#include "core/rng.h"
#include <cmath>
#include <cstdio>
#include <fstream>
#include <sstream>
#include <algorithm>
#include <ctime>

namespace {
// N5-05: the actions a player can rebind (logical key, label)
struct KeyAction { int key; const char* label; };
static const KeyAction KEY_ACTIONS[] = {{KEY_W, "FORWARD / DRIVE"}, {KEY_S, "BACK / REVERSE"}, {KEY_A, "LEFT / STEER"}, {KEY_D, "RIGHT / STEER"}, {KEY_SPACE, "JUMP / BRAKE"},
        {KEY_LEFT_SHIFT, "SPRINT"}, {KEY_E, "USE / VEHICLE"}, {KEY_Q, "BOARD CAPSULE"}, {KEY_B, "BUGGY / SIGNAL RADAR"}, {KEY_C, "CROUCH / CLOUDS"}, {KEY_Z, "STAND TALL / TELESCOPE"},
        {KEY_V, "VIEW / VISION"}, {KEY_X, "CREATURES"}, {KEY_M, "WAYPOINT"}, {KEY_N, "MAP / NEXT STAR (SHIFT: NAME ANIMAL)"}, {KEY_K, "RECALL CAPSULE"}, {KEY_I, "DATA SHEET"}, {KEY_T, "WARP / ALMANAC"},
        {KEY_R, "AIM / SCANNER"}, {KEY_L, "TARGET / MARK"}, {KEY_TAB, "LIST / READINGS"}, {KEY_O, "ORBIT / SAMPLE"}, {KEY_F, "FIELD AMP. / DRONE"}, {KEY_G, "GUIDE"}, {KEY_J, "LOG"}, {KEY_H, "HELP"},
        {KEY_P, "SCREENSHOT"}, {KEY_U, "SHIP LIGHT / LAMP"}};
const int KEY_ACTION_COUNT = (int)(sizeof(KEY_ACTIONS) / sizeof(KEY_ACTIONS[0]));
std::string onOff(bool on) { return on ? "ON" : "OFF"; }
}

// U-03: the Esc menu's rows (R-419 put AUTO-EXPLORE second)
const RowList<MenuRow>& Game::escMenu() {
    static constexpr MenuRow ROWS[] = {
        {"RESUME", [](Game& g) { g.closeScreen(); }},
        {"AUTO-EXPLORE", [](Game& g) { g.openScreen(GameState::AUTO); }},
        {"SAVE EXPEDITION", [](Game& g) { g.openSlots(false); }},
        {"LOAD EXPEDITION", [](Game& g) { g.openSlots(true); }},
        {"SETTINGS", [](Game& g) { g.openScreen(GameState::SETTINGS); }},
        {"HELP", [](Game& g) { g.openScreen(GameState::HELP); }},
        {"NEW EXPEDITION", [](Game& g) { g.newGame(); }},
        {"QUIT TO DESKTOP", [](Game& g) { g.autosave(); g.wantsQuit = true; }},
    };
    static constexpr RowList<MenuRow> LIST = rowsOf(ROWS);
    static_assert(rowsWhole(LIST), "each row its label and its act");
    return LIST;
}

// U-03: the settings' rows (N5-05 added CONTROLS; R-418: its controller's page first when a controller is in use)
const RowList<SettingRow>& Game::settingRows() {
    using S = Settings;
    static constexpr SettingRow ROWS[] = {
        {"MOUSE SENSITIVITY", [](const S& s) { return fmt("%.1f", s.mouseSensitivity); }, [](Game&, S& s, int d) { s.mouseSensitivity += 0.1 * d; }},
        {"INVERT MOUSE Y", [](const S& s) { return onOff(s.invertY); }, [](Game&, S& s, int) { s.invertY = !s.invertY; }},
        {"FIELD OF VIEW", [](const S& s) { return fmt("%.0f%c", s.fovDeg, CH_DEGREE); }, [](Game&, S& s, int d) { s.fovDeg += 5 * d; }},
        {"MASTER VOLUME", [](const S& s) { return fmt("%.0f%%", s.masterVolume * 100); }, [](Game&, S& s, int d) { s.masterVolume += 0.05 * d; }},
        {"SCANLINES", [](const S& s) { return onOff(s.scanlines); }, [](Game&, S& s, int) { s.scanlines = !s.scanlines; }},
        {"WINDOW SIZE", [](const S& s) { return fmt("%dX  (%dX%d)", s.windowScale, 320 * s.windowScale, 200 * s.windowScale); },
         [](Game& g, S& s, int d) { s.windowScale += d; s.clampAll(); g.wantsWindowScale = s.windowScale; }},
        {"RENDER SCALE", [](const S& s) { return fmt("%dX  (%dX%d)", s.renderScale, 320 * s.renderScale, 200 * s.renderScale); },
         [](Game&, S& s, int d) { s.renderScale += d; }},
        {"MUSH FILTER", [](const S& s) -> std::string { return s.mushMode == 0 ? "CLASSIC" : (s.mushMode == 1 ? "SOFT" : (s.mushMode == 2 ? "SHARP" : "FINE")); },
         [](Game&, S& s, int d) { s.mushMode = (s.mushMode + 4 + d) % 4; }},
        {"TERRAIN SHADING", [](const S& s) -> std::string { return s.shadingMode == 0 ? "FLAT CELLS" : (s.shadingMode == 1 ? "STEPPED" : "SMOOTH"); },
         [](Game&, S& s, int d) { s.shadingMode = (s.shadingMode + 3 + d) % 3; }},
        {"CRT SHADER", [](const S& s) { return onOff(s.crt); }, [](Game&, S& s, int) { s.crt = !s.crt; }},
        {"BLOOM", [](const S& s) { return onOff(s.bloom); }, [](Game&, S& s, int) { s.bloom = !s.bloom; }},
        {"CAMERA EFFECT", [](const S& s) -> std::string { return s.cameraEffect == 0 ? "FULL" : (s.cameraEffect == 1 ? "SOFT" : "OFF"); },   // R-457
         [](Game&, S& s, int d) { s.cameraEffect = (s.cameraEffect + 3 + d) % 3; }},
        {"SPRINT KEY", [](const S& s) -> std::string { return s.sprintToggle ? "TOGGLE" : "HOLD"; }, [](Game&, S& s, int) { s.sprintToggle = !s.sprintToggle; }},
        {"SPRINT SPEED", [](const S& s) { return fmt("X%.2f", s.sprintSpeed); }, [](Game&, S& s, int d) { s.sprintSpeed += 0.25 * d; }},
        {"SHIP VIEW", [](const S& s) -> std::string { return s.cabin ? "CABIN" : "COCKPIT"; }, [](Game&, S& s, int) { s.cabin = !s.cabin; }},
        {"CLOCK", [](const S& s) -> std::string { return s.clockMode ? "REAL TIME (UTC)" : "GAME TIME"; }, [](Game&, S& s, int) { s.clockMode = 1 - s.clockMode; }},
        {"ASPECT", [](const S& s) -> std::string { return s.aspect ? "4:3 (TALL PIXELS)" : "SQUARE PIXELS"; }, [](Game&, S& s, int) { s.aspect = 1 - s.aspect; }},
        {"DITHER", [](const S& s) { return onOff(s.dither); }, [](Game&, S& s, int) { s.dither = !s.dither; }},
        {"HUD COLOUR", [](const S& s) -> std::string { return s.hudColor == 0 ? "GREEN" : (s.hudColor == 1 ? "AMBER" : "WHITE"); },
         [](Game&, S& s, int d) { s.hudColor = (s.hudColor + 3 + d) % 3; }},
        {"CONTROLS", [](const S&) -> std::string { return "ENTER TO OPEN"; }, nullptr, [](Game& g) {
             g.keysSel = 0; g.keysPage = g.padInUse() ? 1 : 0; g.openScreen(GameState::KEYS);
         }},
    };
    static constexpr RowList<SettingRow> LIST = rowsOf(ROWS);
    static_assert(rowsWhole(LIST), "each row its label and its act");
    return LIST;
}

namespace { constexpr int HELP_CREDITS = -1; }   // R-455: `helpPage` on the credits, which the title's C opens

// the title: Enter goes on where the expedition was (B-432: the place the title was opened from, through its help and credits:
// the ground, the capsule's way down or up, the probe's screen, else space), N begins afresh over a save, C the credits, H help,
// Esc quits; the ship moves on the real clock meanwhile
void Game::updateTitle(const Input& in, double dt, double realDt) {
    titleYaw += realDt * 0.04;
    titleIdle += realDt; attractT += realDt;
    { bool any = std::fabs(in.mouseDx) + std::fabs(in.mouseDy) > 0; for (int k = 0; k < KEY_MAX && !any; k++) any = in.pressed[k]; if (any) titleIdle = 0; }
    if (in.wasPressed(KEY_C) && !in.ctrl()) { returnState = GameState::TITLE; openScreen(GameState::HELP); helpPage = HELP_CREDITS; }   // credits
    updateShipMotion(realDt);
    if (enterKey(in)) {
        const GameState at = openedFrom[(int)GameState::TITLE];
        state = ((stateHas(at, ST_GROUND) && surf.valid) || (at == GameState::PROBE && probe.active)) ? at : GameState::SPACE;
        status(state == GameState::SURFACE ? "EXPEDITION RESUMED ON THE SURFACE - H FOR HELP" : "STARDRIFTER READY - H FOR HELP", 6);
        if (macHints && !macHintShown) { macHintShown = true; statusNext = "ON A MAC F KEYS NEED FN: USE H, I, P, CTRL+S/L/K/F"; statusNextSecs = 7; }
    }
    if (in.wasPressed(KEY_N) && hasSave) { newGame(); state = GameState::SPACE; }
    if (helpKey(in)) { returnState = GameState::TITLE; openScreen(GameState::HELP); }
    if (in.wasPressed(KEY_ESCAPE)) wantsQuit = true;
}

// U-04: the title's commands (the controller's first page; its name is its context's)
void Game::titlePad(PadMenu& m) const {
    m.item(hasSave ? "CONTINUE" : "BEGIN EXPEDITION", KEY_ENTER);
    if (hasSave) m.item("NEW EXPEDITION", KEY_N);
    m.item("HELP", KEY_H); m.item("CREDITS", KEY_C); m.item("QUIT", KEY_ESCAPE);
}

// R-455: help's pages, a row a key: the key and what it does, a heading, or a note (`HELP_PAGES`)
namespace {
enum HelpKind { HK_KEY = 0, HK_HEAD, HK_NOTE, HK_LINE };   // a key and what it does; a heading; a note; a label and a line of keys
struct HelpRow { const char* key; const char* what; int kind; };
struct HelpPage { const char* title; const HelpRow* rows; int count; };
constexpr HelpRow HELP_ABOARD[] = {
    {"MOUSE", "LOOK AROUND", HK_KEY}, {"W A S D", "WALK", HK_KEY}, {"SHIFT", "RUN", HK_KEY},
    {"E", "USE A CONSOLE, SCREEN OR DEVICE", HK_KEY}, {"PGUP / PGDN", "LIFT TO OBSERVATORY, BACK TO BRIDGE", HK_KEY},
    {"U", "CABIN LIGHTS", HK_KEY}, {"Y", "GLASS HULL", HK_KEY}, {"ARROWS", "TURN THE SHIP", HK_KEY},
    {"M", "STAR MAP (TAB THERE: GALAXY)", HK_KEY}, {"G", "GUIDE: NAMES, TARGETS, CATALOGUE", HK_KEY},
    {"J", "EXPEDITION LOG", HK_KEY}};
constexpr HelpRow HELP_FLIGHT[] = {
    {"R", "AIM AT A STAR: N NEXT, ENTER LOCKS", HK_KEY}, {"R, DIGITS", "JUMP THAT MANY LIGHT YEARS: ENTER", HK_KEY},
    {"V", "VIMANA FLIGHT TO REMOTE TARGET", HK_KEY}, {"L / CLICK", "LOCAL TARGET: BODIES, THEN BELTS", HK_KEY},
    {"TAB", "ANALYZER: BODIES AND BELTS", HK_KEY}, {"ENTER", "FINE APPROACH TO LOCAL TARGET", HK_KEY},
    {"X", "CENTRE ON LOCAL TARGET", HK_KEY}, {"O", "IN ORBIT: SYNCHRONOUS OR FIXED", HK_KEY},
    {"SHIFT+ARROWS", "IN ORBIT: ROUND THE WORLD", HK_KEY}, {"B", "RADAR: HOLD A RISE, ENTER FLIES", HK_KEY},
    {"Z", "TELESCOPE", HK_KEY}, {"F", "FIELD AMPLIFIER", HK_KEY}, {"C", "CAPSULE DOWN (A GIANT: PROBE)", HK_KEY}};
constexpr HelpRow HELP_FOOT[] = {
    {"MOUSE", "LOOK AROUND", HK_KEY}, {"W A S D", "WALK", HK_KEY}, {"SHIFT", "SPRINT (USES STAMINA)", HK_KEY},
    {"SPACE", "JUMP, HOLD IN THE AIR: JETPACK", HK_KEY}, {"C", "CROUCH", HK_KEY}, {"Z (HOLD)", "STAND TALL", HK_KEY},
    {"CTRL", "DIVE WHEN SWIMMING", HK_KEY}, {"1-9 / 0", "AUTOWALK SPEED / STOP", HK_KEY},
    {"E", "TAKE, GET IN, BOARD THE CAPSULE", HK_KEY}, {"Q", "BOARD THE CAPSULE", HK_KEY}, {"K", "CALL THE CAPSULE", HK_KEY},
    {"B / F", "NEW BUGGY / DRONE AT THE CAPSULE", HK_KEY}};
constexpr HelpRow HELP_TOOLS[] = {
    {"N", "SECTOR MAP", HK_KEY}, {"SHIFT+N", "NAME THE ANIMAL AIMED AT", HK_KEY}, {"M", "WAYPOINT AT CROSSHAIR, OR CLEAR", HK_KEY},
    {"L", "MARK A PLACE", HK_KEY}, {"R", "SCANNER MODE", HK_KEY}, {"SHIFT+R", "SCANNER: MARKED PLACES OUT OR IN", HK_KEY},
    {"X", "SHOW CREATURES NEARBY", HK_KEY}, {"TAB", "READINGS: TIME, SUN, AIR, GROUND", HK_KEY}, {"V", "VISION MODES", HK_KEY},
    {"U", "LAMP", HK_KEY}, {"SHIFT+U", "ULTRAVIOLET LAMP", HK_KEY}, {"O", "TAKE A SAMPLE (8 VIALS)", HK_KEY},
    {"SHIFT+O", "ACTIVITY VISION", HK_KEY}};
constexpr HelpRow HELP_VEHICLES[] = {
    {"BUGGY", "", HK_HEAD}, {"W / S", "DRIVE", HK_KEY}, {"A / D", "STEER", HK_KEY}, {"SPACE", "BRAKE", HK_KEY},
    {"DRONE", "", HK_HEAD}, {"SPACE", "LIFT OFF, CLIMB", HK_KEY}, {"SHIFT", "DESCEND, LAND", HK_KEY}, {"W / S", "THRUST", HK_KEY},
    {"A / D", "TURN", HK_KEY}, {"BOTH", "", HK_HEAD}, {"MOUSE", "PAN THE NOSE CAMERA 70 DEG", HK_KEY},
    {"V", "NOSE CAMERA OR OUTSIDE VIEW", HK_KEY}, {"E", "GET OUT", HK_KEY}, {"", "SETTINGS > CAMERA EFFECT SOFTENS THE NOSE CAMERA", HK_NOTE}};
constexpr HelpRow HELP_LAB[] = {
    {"O", "ON FOOT: TAKE A SAMPLE INTO A VIAL", HK_KEY}, {"E", "ABOARD: USE A LAB DEVICE", HK_KEY},
    {"TAB", "MICROSCOPE: SHEET OF CELL AIMED AT", HK_KEY}, {"G", "GUIDE > CATALOGUE: LIFE YOU SAW", HK_KEY}, {"", "", HK_NOTE},
    {"", "LAB DEVICES: MICROSCOPE, INCUBATOR, SEQUENCER,", HK_NOTE}, {"", "GENE EDITOR, TREE OF KIN. DRONE BAY IN HANGAR.", HK_NOTE},
    {"", "EACH SHOWS ITS KEYS ALONG THE BOTTOM.", HK_NOTE}, {"", "", HK_NOTE},
    {"", "THE CATALOGUE KEEPS EVERY SPECIES YOU SAW UNDER", HK_NOTE}, {"", "THE MICROSCOPE AND EVERY ANIMAL YOU SAW ON FOOT.", HK_NOTE}};
constexpr HelpRow HELP_ANYWHERE[] = {
    {"H OR F1", "HELP", HK_KEY}, {"I OR F2", "DATA SHEET", HK_KEY}, {"CTRL+S OR F5", "SAVE", HK_KEY}, {"CTRL+L OR F9", "LOAD", HK_KEY},
    {"CTRL+K OR F10", "SCANLINES ON OR OFF", HK_KEY}, {"CTRL+F OR F11", "FULLSCREEN (ALT+ENTER TOO)", HK_KEY},
    {"P OR F12", "SCREENSHOT", HK_KEY}, {"T", "TIME WARP, X10 A PRESS", HK_KEY}, {"CTRL+T", "ALMANAC", HK_KEY},
    {"CTRL+P", "PHOTO MODE", HK_KEY}, {"CTRL+SHIFT+P", "PANORAMA", HK_KEY}, {"CTRL+R", "RECORD FRAMES", HK_KEY},
    {"ESC", "MENU AND SETTINGS", HK_KEY}, {"", "ON A MAC, HOLD FN FOR F1 TO F12.", HK_NOTE}};
constexpr HelpRow HELP_PAD[] = {
    {"Y", "COMMAND MENU: EVERY ACTION, ANY KEY", HK_KEY}, {"START", "MENU", HK_KEY}, {"SELECT", "TAB", HK_KEY},
    {"D-PAD", "ARROWS", HK_KEY}, {"RIGHT STICK", "LOOK AROUND", HK_KEY}, {"LEFT STICK", "WALK, FLY, DRIVE, ARROWS IN MENUS", HK_KEY},
    {"SCREENS", "A ENTER  B BACK  X SPACE", HK_LINE}, {"", "LB/RB PAGES  LT/RT ZOOM  L3 SHIFT", HK_LINE},
    {"TEXT", "A TYPES  X DELETES  Y SPACE", HK_LINE}, {"", "START DONE", HK_LINE}, {"MAPS", "STICKS MOVE CURSOR  LT/RT ZOOM", HK_LINE},
    {"PLAYING", "A X LB RB LT RT L3 R3: NOTES 1 TO 8", HK_NOTE},
    {"", "SETTINGS > CONTROLS: EACH BUTTON OF A CONTROLLER.", HK_NOTE}, {"", "GAMECONTROLLERDB.TXT BESIDE THE GAME: NEW LAYOUTS.", HK_NOTE}};
constexpr HelpRow HELP_PAD_PLAY[] = {
    {"SHIP", "A APPROACH, LOCK  B LEAVE AIM", HK_LINE}, {"", "X USE  LT TARGET  L3 AIM  R3 CENTRE", HK_LINE},
    {"", "LB/RB ROOF, ZOOM, GAIN", HK_LINE}, {"", "RT+D-PAD ORBIT", HK_LINE},
    {"ON FOOT", "A JUMP  B CROUCH  X USE", HK_LINE}, {"", "LT STAND TALL  RT SPRINT  LB MAP", HK_LINE}, {"", "RB SCANNER  R3 VISION", HK_LINE},
    {"BUGGY", "RT/LT DRIVE  A BRAKE  B VIEW  X OUT", HK_LINE},
    {"DRONE", "A/RT CLIMB  B/LT DESCEND", HK_LINE}, {"", "X OUT  R3 VIEW", HK_LINE}, {"PROBE", "A CHUTE  B CABIN  X CENTRE  RT FAST", HK_LINE}};
template <int N> constexpr HelpPage helpPageOf(const char* title, const HelpRow (&rows)[N]) { return {title, rows, N}; }
constexpr HelpPage HELP_PAGES[] = {
    helpPageOf("ABOARD THE STARDRIFTER", HELP_ABOARD), helpPageOf("FLIGHT", HELP_FLIGHT), helpPageOf("ON FOOT", HELP_FOOT),
    helpPageOf("ON FOOT: LOOKING AND TOOLS", HELP_TOOLS), helpPageOf("BUGGY AND DRONE", HELP_VEHICLES), helpPageOf("LABORATORY", HELP_LAB),
    helpPageOf("KEYS THAT WORK ANYWHERE", HELP_ANYWHERE), helpPageOf("CONTROLLER", HELP_PAD), helpPageOf("CONTROLLER IN PLAY", HELP_PAD_PLAY)};
constexpr int HELP_PAGE_COUNT = (int)(sizeof(HELP_PAGES) / sizeof(HELP_PAGES[0]));
constexpr int HELP_KEY_X = 10, HELP_WHAT_X = 100, HELP_TOP = 24, HELP_ROW = 11;
// every page fits the frame: 14 rows at most, a key of 14 letters, what it does in 35 (a note with no key 50), over the bottom line
constexpr int helpLen(const char* s) { return *s ? 1 + helpLen(s + 1) : 0; }
constexpr bool helpFits(const HelpPage& P) {
    if (P.count > 14 || HELP_TOP + (P.count - 1) * HELP_ROW + FONT_H >= UH - 12) return false;
    for (int i = 0; i < P.count; i++) {
        const HelpRow& r = P.rows[i];
        const int key = helpLen(r.key), what = helpLen(r.what);
        if (key > 14 || (key == 0 && r.kind == HK_NOTE ? HELP_KEY_X : HELP_WHAT_X) + what * FONT_ADV > UW - 8) return false;
    }
    return true;
}
constexpr bool helpAllFit() { for (const HelpPage& P : HELP_PAGES) if (!helpFits(P)) return false; return true; }
static_assert(helpAllFit(), "a help page runs past the frame");
}   // namespace

// U-05: help opens on the page of the scene it is over (R-455: a vehicle's, on foot, else aboard, the flight's in the cockpit); the
// credits turn to theirs
void Game::helpEnter() {
    if (returnState == GameState::SURFACE) helpPage = surf.inVehicle() ? 4 : 2;
    else helpPage = settings.cabin ? 0 : 1;
}

// help: Space, Right and Page Down turn its pages on, Left and Page Up back (not the credits'); any other key closes it
void Game::updateHelp(const Input& in, double dt, double realDt) {
    bool any = false;
    for (int k = 0; k < KEY_MAX; k++) if (in.pressed[k]) any = true;
    const bool on = in.wasPressed(KEY_SPACE) || in.wasPressed(KEY_RIGHT) || in.wasPressed(KEY_PAGE_DOWN), back = in.wasPressed(KEY_LEFT) || in.wasPressed(KEY_PAGE_UP);
    if ((on || back) && helpPage != HELP_CREDITS) { helpPage = (helpPage + (on ? 1 : HELP_PAGE_COUNT - 1)) % HELP_PAGE_COUNT; audio.beep = BEEP_UI; }
    else if (any) closeScreen();
}

// U-04: help's commands (the controller's first page)
void Game::helpPad(PadMenu& m) const {
    m.title = "HELP"; m.item("NEXT PAGE", KEY_SPACE); m.item("PAGE BEFORE", KEY_LEFT); m.item("CLOSE", KEY_ESCAPE);
}

void Game::menuEnter() { menuSel = 0; }   // U-05: the Esc menu opens on its first row

// the Esc menu: Enter does its row's act
void Game::updateMenu(const Input& in, double dt, double realDt) {
    const RowList<MenuRow>& m = escMenu();
    menuStep(in, menuSel, m.count);
    if (in.wasPressed(KEY_ESCAPE)) closeScreen();
    if (enterKey(in) && menuSel >= 0 && menuSel < m.count) m.row[menuSel].act(*this);
}

// the title, over space (the system its camera tours)
void Game::renderTitle() {
    renderSpace();
    blendRectRGB(canvas, 0, 0, UW - 1, UH - 1, rgb(0, 0, 0), 90);
    // the title carries the name and the choices, nothing else
    drawTextCentered(canvas, UW / 2 + 2, 42, "VESPERIS", rgb(20, 40, 30), 4);
    drawTextCentered(canvas, UW / 2, 40, "VESPERIS", HUD_GREEN, 4);
    if (padInUse()) {   // R-418: a controller's own buttons
        drawKeysCentered(canvas, UW / 2, 100, hasSave ? "A: CONTINUE      Y: NEW EXPEDITION, HELP, QUIT" : "A: BEGIN EXPEDITION      Y: HELP, QUIT", HUD_AMBER);
        return;
    }
    drawKeysCentered(canvas, UW / 2, 100, hasSave ? "ENTER: CONTINUE      N: NEW EXPEDITION" : "ENTER: BEGIN EXPEDITION", HUD_AMBER);
    drawKeysCentered(canvas, UW / 2, 112, "H: HELP     C: CREDITS     ESC: QUIT", HUD_DIM);
}

void Game::renderHelp() {
    blendRectRGB(canvas, 0, 0, UW - 1, UH - 1, rgb(0, 0, 0), helpPage == HELP_CREDITS ? 245 : 215);
    if (helpPage == HELP_CREDITS) {
        static const char* const credits[] = {
            "CREDITS", "",
            "VESPERIS",
            "VIBE CODED. HEAVILY INSPIRED BY NOCTIS IV",
            "BY ALESSANDRO GHIGNOLA (2001).", "",
            "C++ AND RAYLIB."};
        const int n = (int)(sizeof(credits) / sizeof(credits[0]));
        for (int i = 0; i < n; i++) if (credits[i][0]) drawText(canvas, 10, 8 + i * 9, credits[i], i == 0 ? HUD_AMBER : HUD_GREEN);
        drawText(canvas, 10, 8 + (n + 1) * 9, "ANY KEY: BACK", HUD_DIM);
        return;
    }
    const HelpPage& P = HELP_PAGES[std::max(0, std::min(HELP_PAGE_COUNT - 1, helpPage))];
    drawText(canvas, HELP_KEY_X, 8, P.title, HUD_AMBER);
    const std::string num = fmt("%d/%d", helpPage + 1, HELP_PAGE_COUNT);
    drawText(canvas, UW - 10 - textWidth(num.c_str()), 8, num.c_str(), HUD_DIM);
    drawLineRGB(canvas, HELP_KEY_X, 18, UW - 10, 18, HUD_DIM);
    for (int i = 0; i < P.count; i++) {
        const HelpRow& r = P.rows[i];
        const int y = HELP_TOP + i * HELP_ROW;
        switch (r.kind) {
            case HK_KEY: drawText(canvas, HELP_KEY_X, y, r.key, HUD_KEY); drawText(canvas, HELP_WHAT_X, y, r.what, HUD_GREEN); break;
            case HK_HEAD: drawText(canvas, HELP_KEY_X, y, r.key, HUD_AMBER); break;
            case HK_NOTE: drawText(canvas, HELP_KEY_X, y, r.key, HUD_AMBER); drawText(canvas, r.key[0] ? HELP_WHAT_X : HELP_KEY_X, y, r.what, HUD_DIM); break;
            case HK_LINE: drawText(canvas, HELP_KEY_X, y, r.key, HUD_AMBER); drawKeys(canvas, HELP_WHAT_X, y, r.what, HUD_GREEN); break;
        }
    }
    drawKeysCentered(canvas, UW / 2, UH - 12, "SPACE NEXT  LEFT BACK  OTHER KEYS CLOSE", HUD_DIM);
}

void Game::renderMenu() {
    const RowList<MenuRow>& m = escMenu();
    // box: title, the rows, one blank line, the hint and the version line (bug B-001: nothing overlaps; U-03: the box sized from
    // the rows, its bottom 28 px under the last)
    const int top = 34, itemY0 = top + 22, rowH = 11, bottom = itemY0 + m.count * rowH + 28;
    drawPanel(canvas, 60, top, UW - 60, bottom, rgb(0, 0, 0), 210);
    drawTextCentered(canvas, UW / 2, top + 8, "STARDRIFTER SYSTEMS", HUD_AMBER);
    for (int i = 0; i < m.count; i++) {
        int y = itemY0 + i * rowH;
        drawTextCentered(canvas, UW / 2, y, m.row[i].label, i == menuSel ? HUD_WHITE : HUD_GREEN);
        if (i == menuSel) drawText(canvas, UW / 2 - 60, y, ">", HUD_AMBER);
    }
    drawKeysCentered(canvas, UW / 2, bottom - 20, "ARROWS + ENTER", HUD_DIM);
    drawTextCentered(canvas, UW / 2, bottom - 10, "VESPERIS", rgb(50, 80, 60));
}

void Game::updateKeysScreen(const Input& in, double dt, double realDt) {
    if (!keymap) keymap = &ownKeymap;
    if (keysPage == 1) { updatePadScreen(in); return; }   // R-418: the controller's page
    if (!keysCapture && in.wasPressed(KEY_TAB)) { keysPage = 1; padUI.screenSel = 0; padUI.capture = -1; audio.beep = BEEP_UI; return; }
    if (keysCapture) {
        if (rawKey == KEY_ESCAPE || (rawKey < 0 && in.wasPressed(KEY_ESCAPE))) { keysCapture = false; return; }   // a controller's B (no key of the keyboard) cancels too
        if (rawKey >= 32 && rawKey < KEY_MAX) {
            int logical = KEY_ACTIONS[keysSel].key;
            keymap->map[rawKey] = logical;   // pressing rawKey now acts as the action's key
            keysCapture = false;
            audio.beep = BEEP_UI;
        }
        return;
    }
    menuStep(in, keysSel, KEY_ACTION_COUNT);
    if (in.wasPressed(KEY_LEFT)) keysSel = std::max(0, keysSel - (KEY_ACTION_COUNT + 1) / 2);
    if (in.wasPressed(KEY_RIGHT)) keysSel = std::min(KEY_ACTION_COUNT - 1, keysSel + (KEY_ACTION_COUNT + 1) / 2);
    if (enterKey(in)) { keysCapture = true; return; }
    if (in.wasPressed(KEY_BACKSPACE)) {   // reset this action: only its own key acts as it
        int logical = KEY_ACTIONS[keysSel].key;
        for (int k = 0; k < KEY_MAX; k++) if (keymap->map[k] == logical && k != logical) keymap->map[k] = k;
        keymap->map[logical] = logical;
        audio.beep = BEEP_UI;
    }
    if (in.wasPressed(KEY_ESCAPE)) {
        keymap->save(keysPath);
        if (padMap.dirty && padMap.save(padPath)) padMap.dirty = false;
        closeScreen();
    }
}

// U-05: the keys screen, from the settings' CONTROLS or the controller's command menu (its page set by the opener)
void Game::keysEnter() { keysCapture = false; padUI.capture = -1; }

void Game::renderKeysScreen() {
    if (!keymap) keymap = &ownKeymap;
    if (keysPage == 1) { renderPadScreen(); return; }
    const int top = 6, bottom = UH - 6;
    drawPanel(canvas, 10, top, UW - 10, bottom, rgb(0, 0, 0), 225);
    drawTextCentered(canvas, UW / 2, top + 6, "CONTROLS  [KEYBOARD]  CONTROLLER", HUD_AMBER);   // R-418: Tab turns to the controller's page
    int half = (KEY_ACTION_COUNT + 1) / 2;
    for (int i = 0; i < KEY_ACTION_COUNT; i++) {
        int col = i / half, row = i % half;
        int x = 16 + col * 152, y = top + 18 + row * 8;
        bool sel = i == keysSel;
        int logical = KEY_ACTIONS[i].key;
        std::string keys;
        for (int k = 32; k < KEY_MAX; k++) if (keymap->map[k] == logical) keys += (keys.empty() ? "" : "/") + keyName(k);
        if (keys.empty()) keys = "-";
        drawText(canvas, x, y, trunc(KEY_ACTIONS[i].label, 15).c_str(), sel ? HUD_WHITE : HUD_GREEN);
        std::string v = (sel && keysCapture) ? "PRESS A KEY" : trunc(keys, 9);
        drawText(canvas, x + 96, y, v.c_str(), (sel && keysCapture) ? HUD_AMBER : (sel ? HUD_WHITE : HUD_CYAN));
        if (sel) drawText(canvas, x - 6, y, ">", HUD_AMBER);
    }
    drawKeysCentered(canvas, UW / 2, bottom - 18, keysCapture ? "PRESS A KEY FOR THIS ACTION (ESC CANCELS)" : "ENTER REBIND  BACKSPACE RESET  TAB CONTROLLER  ESC SAVE", HUD_DIM);
    drawTextCentered(canvas, UW / 2, bottom - 10, "SAVED TO VESPERIS_KEYS.TXT NEXT TO THE GAME", HUD_DIM);
}

void Game::settingsEnter() { settingsSel = 0; }   // U-05: the settings open on their first row

// the settings: a row's change by Left and Right (Enter: Right), the settings applied after; a row that opens a screen opens it
// whichever; BACK after the rows
void Game::updateSettingsScreen(const Input& in, double dt, double realDt) {
    const RowList<SettingRow>& rows = settingRows();
    menuStep(in, settingsSel, rows.count + 1);
    int dir = (in.wasPressed(KEY_RIGHT) ? 1 : 0) - (in.wasPressed(KEY_LEFT) ? 1 : 0);
    if (enterKey(in) && settingsSel < rows.count) dir = 1;
    if (dir != 0 && settingsSel >= 0 && settingsSel < rows.count) {
        const SettingRow& r = rows.row[settingsSel];
        if (r.open) r.open(*this);
        else { r.change(*this, settings, dir); applySettings(); audio.beep = BEEP_UI; }
    }
    if (in.wasPressed(KEY_ESCAPE) || (enterKey(in) && settingsSel == rows.count)) {
        settings.save(settingsPath);
        closeScreen();
    }
}

void Game::renderSettings() {
    const RowList<SettingRow>& rows = settingRows();
    // the rows and BACK at an 8 px pitch, to fit 200 pixel rows (M6-01; R-457's row took the margins in to 2 px)
    const int top = 2, bottom = UH - 2, itemY0 = top + 13, rowH = 8;
    drawPanel(canvas, 30, top, UW - 30, bottom, rgb(0, 0, 0), 215);
    drawTextCentered(canvas, UW / 2, top + 3, "SETTINGS", HUD_AMBER);
    for (int i = 0; i <= rows.count; i++) {
        int y = itemY0 + i * rowH;
        bool sel = i == settingsSel;
        if (i == rows.count) { drawTextCentered(canvas, UW / 2, y + 2, "BACK", sel ? HUD_WHITE : HUD_GREEN); if (sel) drawText(canvas, UW / 2 - 30, y + 2, ">", HUD_AMBER); continue; }
        drawText(canvas, 44, y, rows.row[i].label, sel ? HUD_WHITE : HUD_GREEN);
        std::string v = rows.row[i].value(settings);
        int vx = UW - 44 - textWidth(v.c_str());
        drawText(canvas, vx, y, v.c_str(), sel ? HUD_WHITE : HUD_GREEN);
        if (sel) { drawText(canvas, vx - 12, y, "<", HUD_AMBER); drawText(canvas, UW - 40, y, ">", HUD_AMBER); drawText(canvas, 34, y, ">", HUD_AMBER); }
    }
    drawKeysCentered(canvas, UW / 2, bottom - 10, "UP/DOWN SELECT  LEFT/RIGHT CHANGE  ESC BACK", HUD_DIM);
}
