#include "settings.h"
#include <fstream>
#include <sstream>
#include <algorithm>

void Settings::clampAll() {
    mouseSensitivity = std::max(0.2, std::min(3.0, mouseSensitivity));
    fovDeg = std::max(50.0, std::min(100.0, fovDeg));
    masterVolume = std::max(0.0, std::min(1.0, masterVolume));
    windowScale = std::max(2, std::min(6, windowScale));
    renderScale = std::max(1, std::min(4, renderScale));
    mushMode = std::max(0, std::min(3, mushMode));
    shadingMode = std::max(0, std::min(2, shadingMode));
    sprintSpeed = std::max(2.5, std::min(4.0, sprintSpeed));
    clockMode = std::max(0, std::min(1, clockMode));
    aspect = std::max(0, std::min(1, aspect));
    hudColor = std::max(0, std::min(2, hudColor));
    cameraEffect = std::max(0, std::min(2, cameraEffect));
    padLookSpeed = std::max(0.2, std::min(3.0, padLookSpeed));
    padDeadZone = std::max(0.05, std::min(0.40, padDeadZone));
    autoProfile = std::max(0, std::min(5, autoProfile));
    autoTrack = std::max(0, autoTrack);
    autoTrackAt = std::max(-1.0, autoTrackAt);
}

bool Settings::load(const std::string& path) {
    std::ifstream f(path);
    if (!f) return false;
    std::string line;
    std::getline(f, line);
    if (line.rfind("vesperis-settings", 0) != 0) return false;
    int version = 1;
    { std::istringstream is(line); std::string key; is >> key >> version; }
    while (std::getline(f, line)) {
        std::istringstream is(line);
        std::string key; is >> key;
        int b = 0;
        if (key == "mouse_sensitivity") is >> mouseSensitivity;
        else if (key == "invert_y") { is >> b; invertY = b != 0; }
        else if (key == "fov") is >> fovDeg;
        else if (key == "master_volume") is >> masterVolume;
        else if (key == "scanlines") { is >> b; scanlines = b != 0; }
        else if (key == "window_scale") is >> windowScale;
        else if (key == "render_scale") is >> renderScale;
        else if (key == "mush") is >> mushMode;
        else if (key == "shading") is >> shadingMode;
        else if (key == "crt") { is >> b; crt = b != 0; }
        else if (key == "bloom") { is >> b; bloom = b != 0; }
        else if (key == "sprint_toggle") { is >> b; sprintToggle = b != 0; }
        else if (key == "sprint_speed") is >> sprintSpeed;
        else if (key == "cabin") { is >> b; cabin = b != 0; }
        else if (key == "clock") is >> clockMode;
        else if (key == "aspect") is >> aspect;
        else if (key == "dither") { is >> b; dither = b != 0; }
        else if (key == "hud_color") is >> hudColor;
        else if (key == "pad_look_speed") is >> padLookSpeed;
        else if (key == "pad_invert_y") { is >> b; padInvertY = b != 0; }
        else if (key == "pad_dead_zone") is >> padDeadZone;
        else if (key == "auto_profile") is >> autoProfile;
        else if (key == "auto_music") { is >> b; autoMusic = b != 0; }
        else if (key == "auto_track") is >> autoTrack;
        else if (key == "auto_track_at") is >> autoTrackAt;
        else if (key == "camera_effect") is >> cameraEffect;
    }
    // B-310: a file from before the sharper picture keeps its other settings but takes the new look once
    // (4x with the fine mush, smooth terrain shading); it is saved as version 2 afterwards
    if (version < 2) { renderScale = 4; mushMode = 3; shadingMode = 2; }
    clampAll();
    return true;
}

bool Settings::save(const std::string& path) const {
    std::ofstream f(path);
    if (!f) return false;
    f << "vesperis-settings 2\n";
    f << "mouse_sensitivity " << mouseSensitivity << "\n";
    f << "invert_y " << (invertY ? 1 : 0) << "\n";
    f << "fov " << fovDeg << "\n";
    f << "master_volume " << masterVolume << "\n";
    f << "scanlines " << (scanlines ? 1 : 0) << "\n";
    f << "window_scale " << windowScale << "\n";
    f << "render_scale " << renderScale << "\n";
    f << "mush " << mushMode << "\n";
    f << "shading " << shadingMode << "\n";
    f << "crt " << (crt ? 1 : 0) << "\n";
    f << "bloom " << (bloom ? 1 : 0) << "\n";
    f << "sprint_toggle " << (sprintToggle ? 1 : 0) << "\n";
    f << "sprint_speed " << sprintSpeed << "\n";
    f << "cabin " << (cabin ? 1 : 0) << "\n";
    f << "clock " << clockMode << "\n";
    f << "aspect " << aspect << "\n";
    f << "dither " << (dither ? 1 : 0) << "\n";
    f << "hud_color " << hudColor << "\n";
    f << "pad_look_speed " << padLookSpeed << "\n";
    f << "pad_invert_y " << (padInvertY ? 1 : 0) << "\n";
    f << "pad_dead_zone " << padDeadZone << "\n";
    f << "auto_profile " << autoProfile << "\n";
    f << "auto_music " << (autoMusic ? 1 : 0) << "\n";
    f << "auto_track " << autoTrack << "\n";
    f << "auto_track_at " << autoTrackAt << "\n";
    f << "camera_effect " << cameraEffect << "\n";
    return true;
}
