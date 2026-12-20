// Pochitron2 Remote on the Guition JC3248W535: the plotter's touch screen
// (kl::PlotterUi, as on a JC3248W535 that runs the plotter itself) driving
// the plotter over WiFi through its Moonraker API.  G-code files on the
// board's microSD card show as the folder "microSD" on the Files tab:
// printed or copied by an upload to the plotter; plotter files are copied
// to the card.  The speaker clicks on touches and plays a tune when a
// print is done.  A splash screen shows the start (microSD, WiFi, the
// plotter) and goes once the plotter answers.
//
// This file may be distributed under the terms of the GNU GPLv3 license.
#include <cstdio>

#include "esp_app_desc.h"
#include "esp_event.h"
#include "esp_log.h"
#include "nvs_flash.h"

#include "jc3248_board/jc3248_display.hpp"
#include "jc3248_sound/jc3248_sound.hpp"
#include "lvgl.h"
#include "plotter_remote/remote_backend.hpp"
#include "plotter_remote/remote_chime.hpp"
#include "plotter_remote/remote_splash.hpp"
#include "plotter_remote/remote_wifi.hpp"
#include "ui/plotter_ui.hpp"

static RemoteBackend backend("JC3248W535");
static bool sd_mounted;

// The fanfare once a print is done and the head has stopped
static void
watch_print(lv_timer_t *)
{
    if (rchime::print_done(backend.snapshot()))
        rchime::fanfare([](int hz, int ms, int v) { jc3248::beep(hz, ms, v); });
}

// Over the plotter's screen until the plotter answers
static void
show_splash()
{
    using namespace rsplash;
    Config c;
    c.logo_img = large_logo(); // 480x320
    c.version = std::string("v") + esp_app_get_description()->version;
    c.footer_left = "JC3248W535";
    c.footer_right = "ESP32Klipper";
    c.steps.push_back({"microSD", [](std::string *t) {
        *t = sd_mounted ? "Card mounted" : "No card";
        return sd_mounted ? OK : SKIP;
    }});
    c.steps.push_back({"WiFi", [](std::string *t) {
        if (!rwifi::connected()) {
            *t = "Joining " + rwifi::ssid() + "...";
            return WAIT;
        }
        *t = rwifi::ssid() + "  " + rwifi::ip();
        return OK;
    }});
    c.steps.push_back({"Plotter", [](std::string *t) {
        kl::PrinterSnapshot s = backend.snapshot();
        *t = s.state_message.empty() ? "Connecting to the plotter..."
                                     : s.state_message;
        return s.ready ? OK : WAIT;
    }});
    c.on_ready = [] {
        rchime::ready([](int hz, int ms, int v) { jc3248::beep(hz, ms, v); });
    };
    show(c);
}

extern "C" void
app_main()
{
    esp_err_t e = nvs_flash_init();
    if (e == ESP_ERR_NVS_NO_FREE_PAGES || e == ESP_ERR_NVS_NEW_VERSION_FOUND) {
        nvs_flash_erase();
        nvs_flash_init();
    }
    esp_event_loop_create_default();
    printf("Pochitron2 Remote v%s (JC3248W535)\n",
           esp_app_get_description()->version);
    // The card on SPI3, the display on its own bus
    sd_mounted = jc3248::mount_sd("/sd");
    if (sd_mounted)
        backend.set_local_files("/sd", "microSD");
    rwifi::start();
    backend.start();
    jc3248::sound_init();
    jc3248::UiTaskConfig cfg;
    cfg.on_click = [] { jc3248::beep(4000, 3, 60); };
    jc3248::start_ui([] {
        static kl::PlotterUi ui(backend);
        ui.create();
        lv_timer_create(watch_print, 250, nullptr);
        show_splash();
    }, cfg);
}
