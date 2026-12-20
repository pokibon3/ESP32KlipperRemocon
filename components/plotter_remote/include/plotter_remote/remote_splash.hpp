// Splash screen of the remotes: the name drawn in by a plotter pen over a
// blueprint grid, then the steps of the start (as ESP32Klipper's start-up
// screen: microSD, WiFi, the plotter) as chips under it.  It lies on the
// top layer, over the plotter's screen built before it, and slides away
// once every step is done (or after a timeout: the plotter's screen then
// says what is missing).  A tap skips it.
//
// LVGL task only.
//
// This file may be distributed under the terms of the GNU GPLv3 license.
#pragma once

#include <cstdint>
#include <functional>
#include <string>
#include <vector>

namespace rsplash {

enum State {
    WAIT, // in progress
    OK,
    SKIP, // nothing to do (no card): counts as done, in grey
    FAIL, // counts as done, in red
};

struct Step {
    std::string name;
    // Called every 100 ms: the state, and a line for it in *text
    std::function<State(std::string *text)> poll;
};

struct Config {
    // The name: the business card's "Pochitron2" logo (a picture in its
    // font, tools/mklogo.py), or with logo = false title in Montserrat
    bool logo = true;
    std::string title = "Pochitron2";
    std::string subtitle = "REMOTE";
    std::string version; // top right ("v1.0.0")
    std::string footer_left, footer_right;
    std::vector<Step> steps;
    uint32_t min_ms = 2800;      // the animation runs at least this long
    uint32_t timeout_ms = 20000; // then it goes, done or not
    // Every step done (not on a timeout): a sound
    std::function<void()> on_ready;
};

void show(const Config &cfg);
bool visible();

} // namespace rsplash
