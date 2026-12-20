// Splash screen of the remotes (see remote_splash.hpp).
//
// Fades are made with text and border opacity only, and the screen leaves
// by sliding up: an opacity on a whole object would need a layer buffer,
// which a board without PSRAM may not have room for.
//
// This file may be distributed under the terms of the GNU GPLv3 license.
#include "plotter_remote/remote_splash.hpp"

#include "lvgl.h"

extern "C" const lv_img_dsc_t splash_logo;   // splash_logo.c
extern "C" const lv_img_dsc_t splash_logo_l; // splash_logo_l.c

namespace rsplash {
namespace {

constexpr uint32_t kBg = 0x05080c, kBgLow = 0x0d1824;
constexpr uint32_t kGrid = 0x1b3a52;
constexpr uint32_t kCyan = 0x29b6f6, kGreen = 0x66bb6a, kRed = 0xef5350;
constexpr uint32_t kGrey = 0x78909c, kDim = 0x546e7a;

constexpr int kInkMs = 900;     // the pen draws the line under the name
int track_w, seg_w;             // loader, the segment running in it

Config cfg;
lv_obj_t *page, *title, *subtitle, *ink, *pen, *detail, *track, *seg;
lv_obj_t *foot_l, *foot_r, *ver;
std::vector<lv_obj_t *> chips;
std::vector<State> shown;
lv_timer_t *timer;
uint32_t started, done_at;
int ink_w;
enum { RUNNING, READY, TIMED_OUT } phase;

const char *
symbol(State s)
{
    switch (s) {
    case OK: return LV_SYMBOL_OK;
    case FAIL: return LV_SYMBOL_CLOSE;
    case SKIP: return LV_SYMBOL_MINUS;
    default: return LV_SYMBOL_REFRESH;
    }
}

uint32_t
color(State s)
{
    switch (s) {
    case OK: return kGreen;
    case FAIL: return kRed;
    case SKIP: return kDim;
    default: return kCyan;
    }
}

// '#' starts a colour in a recoloured label
std::string
plain(const std::string &s)
{
    std::string o;
    for (char c : s)
        o += c == '#' ? ' ' : c;
    return o;
}

// Animations ---------------------------------------------------------

void
fade_exec(void *o, int32_t v)
{
    lv_obj_set_style_text_opa((lv_obj_t *)o, (lv_opa_t)v, 0);
    lv_obj_set_style_border_opa((lv_obj_t *)o, (lv_opa_t)(v * 3 / 5), 0);
    lv_obj_set_style_img_opa((lv_obj_t *)o, (lv_opa_t)v, 0);
}

void
rise_exec(void *o, int32_t v)
{
    lv_obj_set_style_translate_y((lv_obj_t *)o, v, 0);
}

// The line grows under the pen; the pen rides on its tip
void
ink_exec(void *, int32_t v)
{
    lv_obj_set_width(ink, v);
    lv_obj_set_x(pen, lv_obj_get_x(ink) + v - 4);
}

void
seg_exec(void *o, int32_t v)
{
    lv_obj_set_x((lv_obj_t *)o, v);
}

void
width_exec(void *o, int32_t v)
{
    lv_obj_set_width((lv_obj_t *)o, v);
}

void
page_exec(void *o, int32_t v)
{
    lv_obj_set_y((lv_obj_t *)o, v);
}

void
anim(void *var, lv_anim_exec_xcb_t exec, int32_t from, int32_t to,
     uint32_t ms, uint32_t delay, lv_anim_path_cb_t path)
{
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, var);
    lv_anim_set_exec_cb(&a, exec);
    lv_anim_set_values(&a, from, to);
    lv_anim_set_time(&a, ms);
    lv_anim_set_delay(&a, delay);
    lv_anim_set_path_cb(&a, path);
    lv_anim_start(&a);
}

// Fade in and rise a few pixels
void
appear(lv_obj_t *o, uint32_t delay, int rise = 10)
{
    fade_exec(o, 0);
    anim(o, fade_exec, 0, 255, 450, delay, lv_anim_path_ease_out);
    if (rise)
        anim(o, rise_exec, rise, 0, 500, delay, lv_anim_path_ease_out);
}

// Build ---------------------------------------------------------------

lv_obj_t *
label(lv_obj_t *parent, const lv_font_t *font, uint32_t col,
      const char *text)
{
    lv_obj_t *l = lv_label_create(parent);
    lv_obj_set_style_text_font(l, font, 0);
    lv_obj_set_style_text_color(l, lv_color_hex(col), 0);
    lv_label_set_text(l, text);
    return l;
}

lv_obj_t *
rect(lv_obj_t *parent, int w, int h, uint32_t col)
{
    lv_obj_t *r = lv_obj_create(parent);
    lv_obj_remove_style_all(r);
    lv_obj_set_size(r, w, h);
    lv_obj_set_style_bg_color(r, lv_color_hex(col), 0);
    lv_obj_set_style_bg_opa(r, LV_OPA_COVER, 0);
    lv_obj_clear_flag(r, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    return r;
}

// The plotter's bed: a faint grid, brighter every fourth line
void
grid(int w, int h)
{
    int step = h / 12;
    for (int i = 1, x = step; x < w; i++, x += step) {
        lv_obj_t *l = rect(page, 1, h, kGrid);
        lv_obj_set_pos(l, x, 0);
        lv_obj_set_style_bg_opa(l, i % 4 ? LV_OPA_20 : LV_OPA_40, 0);
    }
    for (int i = 1, y = step; y < h; i++, y += step) {
        lv_obj_t *l = rect(page, w, 1, kGrid);
        lv_obj_set_pos(l, 0, y);
        lv_obj_set_style_bg_opa(l, i % 4 ? LV_OPA_20 : LV_OPA_40, 0);
    }
}

void
set_chip(size_t i, State s)
{
    lv_obj_t *c = chips[i];
    lv_label_set_text_fmt(c, "#%06x %s# %s", (unsigned)color(s), symbol(s),
                          plain(cfg.steps[i].name).c_str());
    lv_obj_set_style_border_color(c, lv_color_hex(color(s)), 0);
    lv_obj_set_style_text_color(c, lv_color_hex(s == SKIP ? kGrey : 0xeceff1),
                                0);
}

void close_now();

void
finish(bool ready)
{
    phase = ready ? READY : TIMED_OUT;
    done_at = lv_tick_get();
    lv_anim_del(seg, seg_exec);
    lv_obj_set_x(seg, 0);
    lv_obj_set_style_bg_color(seg, lv_color_hex(ready ? kGreen : kGrey), 0);
    lv_obj_set_style_shadow_color(seg, lv_color_hex(ready ? kGreen : kGrey),
                                  0);
    anim(seg, width_exec, lv_obj_get_width(seg), track_w, 350, 0,
         lv_anim_path_ease_out);
    if (ready) {
        lv_label_set_text(detail, "#66bb6a READY#");
        lv_obj_set_style_text_letter_space(detail, 4, 0);
        if (cfg.on_ready)
            cfg.on_ready();
    }
}

void
poll(lv_timer_t *)
{
    uint32_t age = lv_tick_elaps(started);
    if (phase != RUNNING) {
        if (lv_tick_elaps(done_at) >= (phase == READY ? 900u : 1500u))
            close_now();
        return;
    }
    bool all = true;
    std::string line;
    for (size_t i = 0; i < cfg.steps.size(); i++) {
        std::string t;
        State s = cfg.steps[i].poll ? cfg.steps[i].poll(&t) : OK;
        if (s != shown[i]) {
            shown[i] = s;
            set_chip(i, s);
        }
        if (s == WAIT) {
            all = false;
            if (line.empty())
                line = t;
        } else if (s == FAIL && line.empty()) {
            line = "#ef5350 " + plain(t) + "#";
        }
    }
    if (line.empty() || line[0] != '#')
        line = plain(line);
    if (age > 600) // after the name is in
        lv_label_set_text(detail, line.c_str());
    if (age < cfg.min_ms)
        return;
    if (all)
        finish(true);
    else if (age >= cfg.timeout_ms)
        finish(false);
}

void
close_now()
{
    if (!page || !timer)
        return;
    lv_timer_del(timer);
    timer = nullptr;
    lv_anim_del(seg, nullptr);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, page);
    lv_anim_set_exec_cb(&a, page_exec);
    lv_anim_set_values(&a, 0, -(int32_t)LV_VER_RES);
    lv_anim_set_time(&a, 380);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in);
    lv_anim_set_ready_cb(&a, [](lv_anim_t *a) {
        lv_obj_t *p = (lv_obj_t *)a->var;
        page = nullptr;
        chips.clear();
        lv_obj_del_async(p);
    });
    lv_anim_start(&a);
}

} // namespace

void
show(const Config &c)
{
    if (page)
        return;
    cfg = c;
    const int w = LV_HOR_RES, h = LV_VER_RES, cy = h / 2;
    // Offsets made for 240 lines, and the fonts, grow with the screen
    auto sc = [h](int v) { return v * h / 240; };
    const bool big = h >= 300;
    const lv_font_t *small_font = big ? &lv_font_montserrat_20
                                      : &lv_font_montserrat_14;
    const lv_img_dsc_t *img = cfg.logo_img
                                  ? (const lv_img_dsc_t *)cfg.logo_img
                                  : &splash_logo;
    page = lv_obj_create(lv_layer_top());
    lv_obj_remove_style_all(page);
    lv_obj_set_size(page, w, h);
    lv_obj_set_style_bg_color(page, lv_color_hex(kBg), 0);
    lv_obj_set_style_bg_grad_color(page, lv_color_hex(kBgLow), 0);
    lv_obj_set_style_bg_grad_dir(page, LV_GRAD_DIR_VER, 0);
    lv_obj_set_style_bg_opa(page, LV_OPA_COVER, 0);
    lv_obj_add_flag(page, LV_OBJ_FLAG_CLICKABLE); // the screen below waits
    lv_obj_clear_flag(page, LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_add_event_cb(
        page,
        [](lv_event_t *) {
            if (lv_tick_elaps(started) > 800)
                close_now();
        },
        LV_EVENT_CLICKED, nullptr);
    grid(w, h);

    // The name, and the pen drawing a line under it
    if (cfg.logo) {
        // 8-bit alpha: drawn in the recolour colour
        title = lv_img_create(page);
        lv_img_set_src(title, img);
        lv_obj_set_style_img_recolor(title, lv_color_white(), 0);
        lv_obj_set_style_img_recolor_opa(title, LV_OPA_COVER, 0);
        lv_obj_align(title, LV_ALIGN_TOP_MID, 0,
                     cy - sc(38) - (int)img->header.h);
    } else {
        title = label(page, &lv_font_montserrat_28, 0xffffff,
                      cfg.title.c_str());
        lv_obj_set_style_text_letter_space(title, 2, 0);
        lv_obj_align(title, LV_ALIGN_TOP_MID, 0, cy - sc(72));
    }
    appear(title, 100, 14);

    ink_w = cfg.logo ? (int)img->header.w : w * 3 / 5;
    ink = rect(page, 0, 2, kCyan);
    lv_obj_set_pos(ink, (w - ink_w) / 2, cy - sc(34));
    lv_obj_set_style_shadow_color(ink, lv_color_hex(kCyan), 0);
    lv_obj_set_style_shadow_width(ink, 8, 0);
    pen = rect(page, 8, 8, 0xffffff);
    lv_obj_set_style_radius(pen, LV_RADIUS_CIRCLE, 0);
    lv_obj_set_style_shadow_color(pen, lv_color_hex(kCyan), 0);
    lv_obj_set_style_shadow_width(pen, 14, 0);
    lv_obj_set_style_shadow_spread(pen, 2, 0);
    lv_obj_set_pos(pen, (w - ink_w) / 2 - 4, cy - sc(34) - 3);
    anim(ink, ink_exec, 0, ink_w, kInkMs, 350, lv_anim_path_ease_in_out);

    subtitle = label(page, small_font, kCyan,
                     cfg.subtitle.c_str());
    lv_obj_set_style_text_letter_space(subtitle, 8, 0);
    lv_obj_align(subtitle, LV_ALIGN_TOP_MID, 4, cy - sc(24));
    appear(subtitle, 350 + kInkMs - 200, 0);

    // The steps
    lv_obj_t *row = lv_obj_create(page);
    lv_obj_remove_style_all(row);
    lv_obj_set_size(row, w, LV_SIZE_CONTENT);
    lv_obj_set_flex_flow(row, LV_FLEX_FLOW_ROW);
    lv_obj_set_flex_align(row, LV_FLEX_ALIGN_CENTER, LV_FLEX_ALIGN_CENTER,
                          LV_FLEX_ALIGN_CENTER);
    lv_obj_set_style_pad_column(row, sc(6), 0);
    lv_obj_clear_flag(row, LV_OBJ_FLAG_CLICKABLE | LV_OBJ_FLAG_SCROLLABLE);
    lv_obj_align(row, LV_ALIGN_TOP_MID, 0, cy + sc(10));
    chips.clear();
    shown.assign(cfg.steps.size(), WAIT);
    for (size_t i = 0; i < cfg.steps.size(); i++) {
        lv_obj_t *ch = label(row, small_font, 0xeceff1, "");
        lv_label_set_recolor(ch, true);
        lv_obj_set_style_border_width(ch, 1, 0);
        lv_obj_set_style_radius(ch, sc(10), 0);
        lv_obj_set_style_pad_hor(ch, sc(8), 0);
        lv_obj_set_style_pad_ver(ch, sc(3), 0);
        chips.push_back(ch);
        set_chip(i, WAIT);
        appear(ch, 1100 + 120 * i, 8);
    }

    detail = label(page, small_font, kGrey, "");
    lv_label_set_recolor(detail, true);
    lv_label_set_long_mode(detail, LV_LABEL_LONG_DOT);
    lv_obj_set_width(detail, w - 24);
    lv_obj_set_style_text_align(detail, LV_TEXT_ALIGN_CENTER, 0);
    lv_obj_align(detail, LV_ALIGN_TOP_MID, 0, cy + sc(44));
    appear(detail, 1400, 0);

    // Loader: a glowing segment running in a track
    track_w = w * 9 / 16;
    seg_w = track_w * 4 / 15;
    track = rect(page, track_w, 3, 0x1c2a36);
    lv_obj_set_style_radius(track, 2, 0);
    lv_obj_align(track, LV_ALIGN_TOP_MID, 0, cy + sc(72));
    seg = rect(track, seg_w, 3, kCyan);
    lv_obj_set_style_radius(seg, 2, 0);
    lv_obj_set_style_shadow_color(seg, lv_color_hex(kCyan), 0);
    lv_obj_set_style_shadow_width(seg, 6, 0);
    lv_anim_t a;
    lv_anim_init(&a);
    lv_anim_set_var(&a, seg);
    lv_anim_set_exec_cb(&a, seg_exec);
    lv_anim_set_values(&a, 0, track_w - seg_w);
    lv_anim_set_time(&a, 750);
    lv_anim_set_playback_time(&a, 750);
    lv_anim_set_repeat_count(&a, LV_ANIM_REPEAT_INFINITE);
    lv_anim_set_path_cb(&a, lv_anim_path_ease_in_out);
    lv_anim_start(&a);

    foot_l = label(page, &lv_font_montserrat_14, kDim,
                   cfg.footer_left.c_str());
    lv_obj_align(foot_l, LV_ALIGN_BOTTOM_LEFT, 6, -4);
    foot_r = label(page, &lv_font_montserrat_14, kDim,
                   cfg.footer_right.c_str());
    lv_obj_align(foot_r, LV_ALIGN_BOTTOM_RIGHT, -6, -4);
    ver = label(page, &lv_font_montserrat_14, kGrey, cfg.version.c_str());
    lv_obj_align(ver, LV_ALIGN_TOP_RIGHT, -6, 4);
    appear(ver, 1500, 0);
    appear(foot_l, 1500, 0);
    appear(foot_r, 1500, 0);

    started = lv_tick_get();
    phase = RUNNING;
    timer = lv_timer_create(poll, 100, nullptr);
}

const void *
large_logo()
{
    return &splash_logo_l;
}

bool
visible()
{
    return page != nullptr;
}

} // namespace rsplash
