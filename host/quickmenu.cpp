#include "quickmenu.hpp"
#include "overlay_font.hpp"
#include "trophy_toast.hpp"

#include <algorithm>
#include <cstring>

namespace quickmenu {
namespace {

constexpr int kEntries = 16;
constexpr Command kCommands[kEntries] = {Command::resume,      Command::save,       Command::load,        Command::look,       Command::scale,
                                         Command::tex_pack,    Command::sharp_2d,   Command::deinterlace, Command::bilinear,   Command::overscan,
                                         Command::widescreen,  Command::fullscreen, Command::trophies,    Command::keys,       Command::change_keys, Command::quit};
// the program's key for the same thing, shown dim at the right end of the entry
constexpr const char *kKeys[kEntries] = {"F1", "F5", "F8", "F2", "", "", "", "", "", "", "", "F11", "", "", "", ""};
constexpr int kVisibleRows = 10;  // lines of the binding/trophies table shown at once; the table scrolls
constexpr int kKeysPageChars = 64;

constexpr std::uint32_t rgba(int r, int g, int b, int a) {
    return static_cast<std::uint32_t>(r) | static_cast<std::uint32_t>(g) << 8 | static_cast<std::uint32_t>(b) << 16 | static_cast<std::uint32_t>(a) << 24;
}
constexpr std::uint32_t kPanel = rgba(12, 14, 20, 215), kFrame = rgba(96, 104, 124, 255), kTitle = rgba(240, 200, 110, 255),
                        kText = rgba(226, 229, 236, 255), kBar = rgba(236, 190, 88, 248), kBarText = rgba(16, 16, 20, 255),
                        kDim = rgba(140, 146, 162, 255), kBarDim = rgba(84, 62, 24, 255),
                        kRowHighlight = rgba(36, 42, 58, 235), kCaptureBar = rgba(196, 92, 52, 248),
                        kScrim = rgba(6, 8, 12, 190), kPopupBg = rgba(20, 24, 34, 248);

std::string entry_text(int i, const Values &v, bool quit_armed) {
    switch (kCommands[i]) {
    case Command::resume: return "Resume";
    case Command::save: return "Quick save";
    case Command::load: return "Quick load";
    case Command::look: return "Picture look:  < " + v.look + " >";
    case Command::scale: {
        const char *label = v.scale_next == 1 ? "1x (480p)" : v.scale_next == 2 ? "2x (720p)" : v.scale_next == 3 ? "3x (1080p)" : "4x (4K)";
        return std::string("Resolution:  < ") + label + " >";
    }
    case Command::tex_pack:
        if (!v.tex_pack_loaded) return "Texture pack: none in use";
        return std::string("Texture pack:  < ") + (v.tex_pack_on ? "on" : "off") + " >  this run";
    case Command::sharp_2d: {
        static const char *const kNames[] = {"soft", "sharp", "sharpest"};
        const auto name = [](int n) { return kNames[n >= 0 && n <= 2 ? n : 1]; };
        if (v.sharp_locked) return std::string("Text and menus: ") + name(v.sharp_now) + " (set by PS2_SHARP_2D)";
        return std::string("Text and menus:  < ") + name(v.sharp_next) + " >" + (v.sharp_next != v.sharp_now ? "  at the next start" : "");
    }
    case Command::deinterlace: {
        static const char *const kNames[] = {"auto", "off", "blend"};
        return std::string("Deinterlace:  < ") + kNames[std::clamp(v.deinterlace, 0, 2)] + " >";
    }
    case Command::bilinear: {
        static const char *const kNames[] = {"off", "smooth", "sharp"};
        return std::string("Bilinear filter:  < ") + kNames[std::clamp(v.bilinear, 0, 2)] + " >";
    }
    case Command::overscan: {
        static const char *const kCrop[] = {"off", "3%", "5%", "7%", "10%"};
        return std::string("Overscan crop:  < ") + kCrop[v.overscan >= 0 && v.overscan <= 4 ? v.overscan : 0] + " >";
    }
    case Command::widescreen:
        if (v.widescreen_built) return "Widescreen: 16:9 (built into this game)";
        return std::string("Widescreen:  < ") + (v.widescreen ? "16:9" : "4:3") + " >";
    case Command::fullscreen: return std::string("Full screen: ") + (v.fullscreen ? "on" : "off");
    case Command::trophies:
        if (!v.trophies_available) return "Trophies: none";
        return "Trophies (" + std::to_string(v.trophies_unlocked) + "/" + std::to_string(v.trophies_total) + ")";
    case Command::keys: return "Show keys";
    case Command::change_keys: return "Change keys";
    case Command::quit: return quit_armed ? "Really quit?  Enter / Cross again" : "Quit the game";
    default: return "";
    }
}

}  // namespace

int Menu::count() const {
    if (page_ == Page::trophies) return trophy_rows_ + 1;
    if (page_ != Page::keys) return kEntries;
    return header_rows() + table_rows() + footer_rows();
}

void Menu::set_input_mode(int mode) {
    input_mode_ = std::clamp(mode, 0, 2);
    if (input_mode_ == 1) active_col_ = CaptureColumn::Controller;
    else if (input_mode_ == 0) active_col_ = CaptureColumn::KeyboardMouse;
    const int n = count();
    if (selected_ >= n) selected_ = std::max(0, n - 1);
    fit();
}

int Menu::key_row() const {
    if (page_ != Page::keys) return -1;
    const int h = header_rows(), t = table_rows();
    if (selected_ >= h && selected_ < h + t) return selected_ - h;
    return -1;
}

void Menu::start_capture(CaptureColumn col, int action_row, std::uint32_t now_ms) {
    capture_.column = col;
    capture_.row = action_row;
    capture_.deadline_ms = now_ms + 3000u;
    capture_.last_shown_sec = 3;
}

void Menu::stop_capture() {
    capture_ = CaptureState{};
}

bool Menu::tick_capture(std::uint32_t now_ms, bool &timed_out) {
    timed_out = false;
    if (!capturing()) return false;
    const std::int32_t rem_ms = static_cast<std::int32_t>(capture_.deadline_ms - now_ms);
    if (rem_ms <= 0) {
        stop_capture();
        timed_out = true;
        return true;
    }
    const int sec = std::clamp((rem_ms + 999) / 1000, 1, 3);
    if (sec != capture_.last_shown_sec) {
        capture_.last_shown_sec = sec;
        return true;
    }
    return false;
}

bool Menu::is_in_capture_cell(int x, int y) const {
    return capturing() && cap_w_ > 0 && cap_h_ > 0 &&
           x >= cap_x_ && x < cap_x_ + cap_w_ && y >= cap_y_ && y < cap_y_ + cap_h_;
}

void Menu::defaults_popup_cancel() {
    defaults_popup_ = false;
    defaults_popup_choice_ = 1;
}

int Menu::defaults_popup_hit(int x, int y) const {
    if (!defaults_popup_) return -1;
    if (x >= popup_yes_x_ && x < popup_yes_x_ + popup_yes_w_ && y >= popup_yes_y_ && y < popup_yes_y_ + popup_yes_h_) return 0;
    if (x >= popup_cancel_x_ && x < popup_cancel_x_ + popup_cancel_w_ && y >= popup_cancel_y_ && y < popup_cancel_y_ + popup_cancel_h_) return 1;
    return -1;
}

void Menu::fit() {
    if (page_ == Page::trophies) {
        const int shown = std::min(trophy_rows_, kVisibleRows);
        if (selected_ < trophy_rows_) {
            if (selected_ < top_) top_ = selected_;
            if (selected_ >= top_ + shown) top_ = selected_ - shown + 1;
        }
        top_ = std::clamp(top_, 0, std::max(0, trophy_rows_ - shown));
        return;
    }
    const int t = table_rows();
    const int shown = std::min(t, kVisibleRows);
    const int row = key_row();
    if (row >= 0) {
        if (row < top_) top_ = row;
        if (row >= top_ + shown) top_ = row - shown + 1;
    }
    top_ = std::clamp(top_, 0, std::max(0, t - shown));
}

bool Menu::back() {
    if (page_ == Page::trophies && trophy_popup_open_) {
        trophy_popup_open_ = false;
        trophy_popup_index_ = -1;
        return true;
    }
    if (page_ == Page::keys && defaults_popup_) {
        defaults_popup_cancel();
        return true;
    }
    if (page_ != Page::keys && page_ != Page::trophies) return false;
    page_ = Page::main;
    selected_ = main_selected_;
    stop_capture();
    defaults_popup_ = false;
    trophy_popup_open_ = false;
    trophy_popup_index_ = -1;
    return true;
}

void Menu::open() {
    open_ = true;
    quit_armed_ = false;
    page_ = Page::main;
    stop_capture();
    defaults_popup_ = false;
    defaults_popup_choice_ = 1;
    trophy_popup_open_ = false;
    trophy_popup_index_ = -1;
    top_ = 0;
    selected_ = 0;  // always starts on Resume, so a second press of the key that opened it gives the game back
}

void Menu::move(int delta) {
    if (page_ == Page::trophies && trophy_popup_open_) return;
    if (defaults_popup_) {
        defaults_popup_choice_ = (defaults_popup_choice_ + (delta != 0 ? 1 : 0)) % 2;
        return;
    }
    quit_armed_ = false;
    const int n = count();
    if (n <= 0) return;
    selected_ = (selected_ + delta % n + n) % n;
    if (page_ == Page::keys || page_ == Page::trophies) fit();
}

Command Menu::choose() {
    if (page_ == Page::trophies) {
        if (trophy_popup_open_) {
            trophy_popup_open_ = false;
            trophy_popup_index_ = -1;
            return Command::none;
        }
        if (selected_ == trophy_rows_) {
            back();
            return Command::none;
        }
        if (selected_ >= 0 && selected_ < trophy_rows_) {
            trophy_popup_open_ = true;
            trophy_popup_index_ = selected_;
        }
        return Command::none;
    }
    if (page_ == Page::keys) {
        if (defaults_popup_) {
            const bool yes = defaults_popup_choice_ == 0;
            defaults_popup_cancel();
            return yes ? Command::key_defaults : Command::none;
        }
        if (selected_ == 0) return Command::input_mode;
        if (input_mode_ == 1 && selected_ == 1) return Command::controller_device;
        const int h = header_rows(), t = table_rows();
        if (selected_ >= h && selected_ < h + t) return Command::key_edit;
        const int f_idx = selected_ - (h + t);
        if (input_mode_ != 2 && f_idx == 0) {
            defaults_popup_ = true;
            defaults_popup_choice_ = 1;  // default to Cancel for safety
            return Command::none;
        }
        back();
        return Command::none;
    }
    const Command c = kCommands[selected_];
    if (c == Command::change_keys) {
        main_selected_ = selected_;
        page_ = Page::keys;
        selected_ = 0;
        top_ = 0;
        stop_capture();
        defaults_popup_ = false;
        return c;
    }
    if (c == Command::trophies) {
        main_selected_ = selected_;
        page_ = Page::trophies;
        selected_ = 0;
        top_ = 0;
        stop_capture();
        defaults_popup_ = false;
        return c;
    }
    if (c != Command::quit) return c;
    if (quit_armed_) return c;
    quit_armed_ = true;  // asks once
    return Command::none;
}

Command Menu::side(int delta) {
    if (page_ == Page::trophies) return Command::none;
    if (page_ == Page::keys) {
        if (defaults_popup_) {
            if (delta != 0) defaults_popup_choice_ = (defaults_popup_choice_ + 1) % 2;
            return Command::none;
        }
        if (selected_ == 0) return Command::input_mode;
        if (input_mode_ == 1 && selected_ == 1) return Command::controller_device;
        if (key_row() >= 0 && delta != 0) {
            active_col_ = active_col_ == CaptureColumn::KeyboardMouse ? CaptureColumn::Controller : CaptureColumn::KeyboardMouse;
            return Command::none;
        }
        return Command::none;
    }
    const Command c = kCommands[selected_];
    return c == Command::look || c == Command::scale || c == Command::sharp_2d || c == Command::deinterlace || c == Command::bilinear || c == Command::overscan || c == Command::widescreen ||
                   c == Command::fullscreen || (c == Command::tex_pack && tex_pack_usable_)
               ? c
               : Command::none;
}

bool Menu::select_at(int x, int y) {
    if (page_ == Page::trophies) {
        if (trophy_popup_open_) return true;
        if (entry_h_ <= 0 || x < entry_x_ || x >= entry_x_ + entry_w_) return false;
        int now = -1;
        if (y >= rows_y_ && y < rows_y_ + keys_shown_ * entry_h_) now = top_ + (y - rows_y_) / entry_h_;
        else if (y >= footer_y_ && y < footer_y_ + entry_h_) now = trophy_rows_;
        if (now < 0) return false;
        selected_ = now;
        return true;
    }
    if (page_ == Page::keys) {
        if (defaults_popup_) {
            const int hit = defaults_popup_hit(x, y);
            if (hit < 0) return false;
            defaults_popup_choice_ = hit;
            return true;
        }
        if (capturing() || entry_h_ <= 0 || x < entry_x_ || x >= entry_x_ + entry_w_) return false;
        const int h = header_rows(), t = table_rows(), f = footer_rows();
        int now = -1;
        if (y >= header_y_ && y < header_y_ + h * entry_h_) {
            now = (y - header_y_) / entry_h_;
        } else if (t > 0 && y >= rows_y_ && y < rows_y_ + keys_shown_ * entry_h_) {
            now = h + top_ + (y - rows_y_) / entry_h_;
            if (x >= pad_col_x_ && x < pad_col_x_ + pad_col_w_) active_col_ = CaptureColumn::Controller;
            else if (x >= km_col_x_ && x < km_col_x_ + km_col_w_) active_col_ = CaptureColumn::KeyboardMouse;
        } else if (y >= footer_y_ && y < footer_y_ + f * entry_h_) {
            now = h + t + (y - footer_y_) / entry_h_;
        }
        if (now < 0) return false;
        selected_ = now;
        return true;
    }
    if (entry_h_ <= 0 || x < entry_x_ || x >= entry_x_ + entry_w_ || y < entry_y_ || y >= entry_y_ + kEntries * entry_h_) return false;
    const int now = (y - entry_y_) / entry_h_;
    if (now != selected_) quit_armed_ = false;
    selected_ = now;
    return true;
}

void Menu::draw_keys(int window_width, int window_height, const Values &values, Picture &out) {
    static const std::string kTitleText = "Controls - the game waits";
    static const std::string kHint = "Enter/click: bind  Left/Right: mode/col  Esc/Circle: back";
    static const std::string kFixed = "Not usable: F1 F2 F5 F8 F9 F11 (the program's)";
    input_mode_ = std::clamp(values.input_mode, 0, 2);
    key_rows_ = static_cast<int>(values.key_rows.size());
    fit();
    const int h_rows = header_rows();
    const int t_rows = table_rows();
    const int f_rows = footer_rows();
    const int shown = std::min(t_rows, kVisibleRows);
    keys_shown_ = shown;

    const int pad = 8, bar_h = 12, bar_pad = 5;
    const int label_chars = 18, km_chars = 22, pad_chars = 18;
    const int body_units_h = input_mode_ == 2 ? (6 * bar_h) : (bar_h + shown * bar_h);
    const int units_w = 2 * pad + 2 * bar_pad + kKeysPageChars * 6;
    const int units_h = pad + 8 + 12 + h_rows * bar_h + 4 + body_units_h + 4 + f_rows * bar_h + 11 + 12 + 12 + 8 + pad;
    const int s = std::clamp(std::min(window_height * 4 / 5 / units_h, window_width * 23 / 25 / units_w), 1, 6);

    out.width = units_w * s;
    out.height = units_h * s;
    out.x = std::max(0, (window_width - out.width) / 2);
    out.y = std::max(0, (window_height - out.height) / 2);
    out.rgba.assign(static_cast<std::size_t>(out.width) * out.height, kPanel);
    Canvas c{out};
    const int frame = std::max(1, s / 2);
    c.fill(0, 0, out.width, frame, kFrame);
    c.fill(0, out.height - frame, out.width, frame, kFrame);
    c.fill(0, 0, frame, out.height, kFrame);
    c.fill(out.width - frame, 0, frame, out.height, kFrame);

    const auto fit_text = [](const std::string &t, std::size_t max) { return t.size() <= max ? t : t.substr(0, max - 3) + "..."; };
    const int text_x = (pad + bar_pad) * s, inner_w = out.width - 2 * pad * s;
    const int km_x_rel = text_x + (label_chars + 1) * 6 * s;
    const int km_w_px = (km_chars + 1) * 6 * s;
    const int pad_x_rel = km_x_rel + km_w_px;
    const int pad_w_px = std::max(1, out.width - pad * s - pad_x_rel);
    km_col_x_ = out.x + km_x_rel;
    km_col_w_ = km_w_px;
    pad_col_x_ = out.x + pad_x_rel;
    pad_col_w_ = pad_w_px;
    cap_x_ = cap_y_ = cap_w_ = cap_h_ = 0;

    int y = pad * s;
    c.text(text_x, y, s, kTitleText, kTitle);
    if (t_rows > shown) {
        const std::string where = std::to_string(top_ + 1) + "-" + std::to_string(top_ + shown) + " of " + std::to_string(t_rows);
        c.text(out.width - text_x - static_cast<int>(where.size()) * 6 * s + s, y, s, where, kDim);
    }
    y += 8 * s + 6 * s;
    c.fill(pad * s, y, inner_w, std::max(1, s / 2), kFrame);
    y += 6 * s;

    entry_x_ = out.x + pad * s;
    entry_w_ = inner_w;
    entry_h_ = bar_h * s;
    header_y_ = out.y + y;

    const auto full_row = [&](int index, const std::string &text) {
        const bool lit = !defaults_popup_ && index == selected_;
        if (lit) c.fill(pad * s, y, inner_w, bar_h * s, kBar);
        c.text(text_x, y + 2 * s, s, fit_text(text, kKeysPageChars), lit ? kBarText : kText);
        y += bar_h * s;
    };

    // Row 0: Input mode selector
    full_row(0, "Input mode:  < " + values.input_mode_name + " >");
    // Row 1 (Controller mode only): Controller device selector
    if (input_mode_ == 1) {
        const std::string ctrl = values.controller_label.empty() ? "None detected" : values.controller_label;
        full_row(1, "Controller:  < " + ctrl + " >");
    }
    y += 4 * s;

    if (input_mode_ == 2) {
        // K+M Passthrough info card
        rows_y_ = out.y + y;
        const int card_h = 6 * bar_h * s;
        c.fill(pad * s, y, inner_w, card_h, kRowHighlight);
        c.fill(pad * s, y, inner_w, frame, kFrame);
        c.fill(pad * s, y + card_h - frame, inner_w, frame, kFrame);
        c.text(text_x, y + 8 * s, s, "K+M Passthrough (PS2 USB HID)", kTitle);
        c.text(text_x, y + 22 * s, s, "Keyboard and Mouse are passed directly to the PS2 USB ports.", kText);
        c.text(text_x, y + 34 * s, s, "Configure controls inside the game.", kText);
        c.text(text_x, y + 48 * s, s, "Press F1 at any time to release the mouse and open this menu.", kDim);
        y += card_h;
    } else {
        // 2-column table header
        c.text(text_x, y + 2 * s, s, "Action", kDim);
        c.text(km_x_rel, y + 2 * s, s, "Keyboard/Mouse", kDim);
        c.text(pad_x_rel, y + 2 * s, s, "Controller", kDim);
        y += bar_h * s;
        rows_y_ = out.y + y;

        for (int r = 0; r < shown; ++r) {
            const int action = top_ + r;
            const int idx = h_rows + action;
            const Values::KeyRow &row = values.key_rows[action];
            const bool row_lit = !defaults_popup_ && idx == selected_;
            if (row_lit) c.fill(pad * s, y, inner_w, bar_h * s, kRowHighlight);

            const bool cap_km = capturing() && capture_.row == action && capture_.column == CaptureColumn::KeyboardMouse;
            const bool cap_pad = capturing() && capture_.row == action && capture_.column == CaptureColumn::Controller;
            const bool lit_km = row_lit && active_col_ == CaptureColumn::KeyboardMouse;
            const bool lit_pad = row_lit && active_col_ == CaptureColumn::Controller;

            c.text(text_x, y + 2 * s, s, fit_text(row.label, label_chars), row_lit ? kTitle : kText);

            if (cap_km) {
                c.fill(km_x_rel - 2 * s, y, km_w_px, bar_h * s, kCaptureBar);
                cap_x_ = out.x + km_x_rel - 2 * s;
                cap_y_ = out.y + y;
                cap_w_ = km_w_px;
                cap_h_ = bar_h * s;
                const std::string prompt = "Press input... (" + std::to_string(capture_.last_shown_sec) + ")";
                c.text(km_x_rel, y + 2 * s, s, fit_text(prompt, km_chars), kText);
            } else {
                if (lit_km) c.fill(km_x_rel - 2 * s, y, km_w_px, bar_h * s, kBar);
                c.text(km_x_rel, y + 2 * s, s, fit_text(row.keys, km_chars), lit_km ? kBarText : kText);
            }

            if (cap_pad) {
                c.fill(pad_x_rel - 2 * s, y, pad_w_px, bar_h * s, kCaptureBar);
                cap_x_ = out.x + pad_x_rel - 2 * s;
                cap_y_ = out.y + y;
                cap_w_ = pad_w_px;
                cap_h_ = bar_h * s;
                const std::string prompt = "Press input... (" + std::to_string(capture_.last_shown_sec) + ")";
                c.text(pad_x_rel, y + 2 * s, s, fit_text(prompt, pad_chars), kText);
            } else {
                if (lit_pad) c.fill(pad_x_rel - 2 * s, y, pad_w_px, bar_h * s, kBar);
                c.text(pad_x_rel, y + 2 * s, s, fit_text(row.pad, pad_chars), lit_pad ? kBarText : kText);
            }
            y += bar_h * s;
        }
    }

    y += 4 * s;
    footer_y_ = out.y + y;
    if (input_mode_ != 2) {
        full_row(h_rows + t_rows, "Restore Defaults");
        full_row(h_rows + t_rows + 1, "Back");
    } else {
        full_row(h_rows + t_rows, "Back");
    }

    y += 5 * s;
    c.fill(pad * s, y, inner_w, std::max(1, s / 2), kFrame);
    y += 6 * s;
    c.text(text_x, y, s, fit_text(values.key_note, kKeysPageChars), kTitle);
    y += 12 * s;
    c.text(text_x, y, s, fit_text(kHint, kKeysPageChars), kDim);
    y += 12 * s;
    c.text(text_x, y, s, fit_text(kFixed, kKeysPageChars), kDim);

    // Centered modal confirmation popup for Restore Defaults
    popup_yes_x_ = popup_yes_y_ = popup_yes_w_ = popup_yes_h_ = 0;
    popup_cancel_x_ = popup_cancel_y_ = popup_cancel_w_ = popup_cancel_h_ = 0;
    if (defaults_popup_) {
        c.fill(0, 0, out.width, out.height, kScrim);
        const std::string p_title = "Restore Defaults";
        const std::string p_body = "Restore default bindings for the current mode? Are you sure?";
        const int pw = std::min(out.width - 16 * s, static_cast<int>(p_body.size() + 6) * 6 * s);
        const int ph = 68 * s;
        const int px = (out.width - pw) / 2;
        const int py = (out.height - ph) / 2;
        c.fill(px, py, pw, ph, kPopupBg);
        c.fill(px, py, pw, frame, kTitle);
        c.fill(px, py + ph - frame, pw, frame, kTitle);
        c.fill(px, py, frame, ph, kTitle);
        c.fill(px + pw - frame, py, frame, ph, kTitle);

        c.text(px + 10 * s, py + 10 * s, s, p_title, kTitle);
        c.text(px + 10 * s, py + 26 * s, s, fit_text(p_body, static_cast<std::size_t>(std::max(10, pw / (6 * s) - 3))), kText);

        const int btn_w = 60 * s, btn_h = 14 * s, btn_gap = 16 * s;
        const int btn_y = py + ph - btn_h - 10 * s;
        const int yes_x = px + (pw - (2 * btn_w + btn_gap)) / 2;
        const int cancel_x = yes_x + btn_w + btn_gap;

        const bool yes_lit = defaults_popup_choice_ == 0;
        const bool cancel_lit = defaults_popup_choice_ == 1;
        c.fill(yes_x, btn_y, btn_w, btn_h, yes_lit ? kBar : kRowHighlight);
        c.text(yes_x + (btn_w - 3 * 6 * s) / 2, btn_y + 3 * s, s, "Yes", yes_lit ? kBarText : kText);
        c.fill(cancel_x, btn_y, btn_w, btn_h, cancel_lit ? kBar : kRowHighlight);
        c.text(cancel_x + (btn_w - 6 * 6 * s) / 2, btn_y + 3 * s, s, "Cancel", cancel_lit ? kBarText : kText);

        popup_yes_x_ = out.x + yes_x;
        popup_yes_y_ = out.y + btn_y;
        popup_yes_w_ = btn_w;
        popup_yes_h_ = btn_h;
        popup_cancel_x_ = out.x + cancel_x;
        popup_cancel_y_ = out.y + btn_y;
        popup_cancel_w_ = btn_w;
        popup_cancel_h_ = btn_h;
    }
}

void Menu::draw_trophies(int window_width, int window_height, const Values &values, Picture &out) {
    static const std::string kHint = "Up / Down: scroll     Esc / Circle: back";
    const std::string title_text = values.trophies_available
        ? "Trophies (" + std::to_string(values.trophies_unlocked) + "/" + std::to_string(values.trophies_total) + ") - the game waits"
        : "Trophies: none - the game waits";
    trophy_rows_ = static_cast<int>(values.trophy_rows.size());
    fit();
    const int n = trophy_rows_, shown = std::min(n, kVisibleRows);
    keys_shown_ = shown;
    const int pad = 8, bar_h = 12, bar_pad = 5;
    const int units_w = 2 * pad + 2 * bar_pad + kKeysPageChars * 6;
    const int units_h = pad + 8 + 12 + std::max(1, shown) * bar_h + 3 + bar_h + 11 + 8 + pad;
    const int s = std::clamp(std::min(window_height * 4 / 5 / units_h, window_width * 23 / 25 / units_w), 1, 6);
    out.width = units_w * s;
    out.height = units_h * s;
    out.x = std::max(0, (window_width - out.width) / 2);
    out.y = std::max(0, (window_height - out.height) / 2);
    out.rgba.assign(static_cast<std::size_t>(out.width) * out.height, kPanel);
    Canvas c{out};
    const int frame = std::max(1, s / 2);
    c.fill(0, 0, out.width, frame, kFrame);
    c.fill(0, out.height - frame, out.width, frame, kFrame);
    c.fill(0, 0, frame, out.height, kFrame);
    c.fill(out.width - frame, 0, frame, out.height, kFrame);
    const auto fit_text = [](const std::string &t, std::size_t max) { return t.size() <= max ? t : t.substr(0, max - 3) + "..."; };
    const int text_x = (pad + bar_pad) * s, inner_w = out.width - 2 * pad * s;
    int y = pad * s;
    c.text(text_x, y, s, title_text, kTitle);
    if (n > shown) {
        const std::string where = std::to_string(top_ + 1) + "-" + std::to_string(top_ + shown) + " of " + std::to_string(n);
        c.text(out.width - text_x - static_cast<int>(where.size()) * 6 * s + s, y, s, where, kDim);
    }
    y += 8 * s + 6 * s;
    c.fill(pad * s, y, inner_w, std::max(1, s / 2), kFrame);
    y += 6 * s;
    entry_x_ = out.x + pad * s;
    entry_w_ = inner_w;
    entry_h_ = bar_h * s;
    rows_y_ = out.y + y;
    if (n == 0) {
        c.text(text_x, y + 2 * s, s, "No trophies loaded for this game.", kDim);
        y += bar_h * s;
    } else {
        for (int r = 0; r < shown; ++r) {
            const int index = top_ + r;
            const Values::TrophyRow &row = values.trophy_rows[index];
            const bool lit = index == selected_;
            if (lit) c.fill(pad * s, y, inner_w, bar_h * s, kBar);
            std::string line = row.unlocked ? "[X] " : "[ ] ";
            if (!row.badge.empty()) line += row.badge + " ";
            line += row.title;
            if (!row.desc.empty()) line += " - " + row.desc;
            const std::uint32_t color = lit ? kBarText : (row.unlocked ? kText : kDim);
            c.text(text_x, y + 2 * s, s, fit_text(line, kKeysPageChars), color);
            y += bar_h * s;
        }
    }
    y += 3 * s;
    footer_y_ = out.y + y;
    const bool back_lit = selected_ == n;
    if (back_lit) c.fill(pad * s, y, inner_w, bar_h * s, kBar);
    c.text(text_x, y + 2 * s, s, "Back", back_lit ? kBarText : kText);
    y += bar_h * s + 5 * s;
    c.fill(pad * s, y, inner_w, std::max(1, s / 2), kFrame);
    y += 6 * s;
    c.text(text_x, y, s, kHint, kDim);

    if (trophy_popup_open_ && trophy_popup_index_ >= 0 && trophy_popup_index_ < n) {
        const Values::TrophyRow &row = values.trophy_rows[trophy_popup_index_];
        const bool masked = row.hidden && !row.unlocked;
        const std::string p_title = masked ? "Hidden Trophy" : row.title;
        const std::string p_desc = masked ? "Hidden Trophy" : row.desc;
        std::string grade_label;
        if (row.badge == "[B]") grade_label = "BRONZE";
        else if (row.badge == "[S]") grade_label = "SILVER";
        else if (row.badge == "[G]") grade_label = "GOLD";
        else if (row.badge == "[P]") grade_label = "PLATINUM";
        const std::string status_label = row.unlocked ? "UNLOCKED" : "LOCKED";

        // Dim backdrop over the trophy list
        for (std::uint32_t &px : out.rgba) {
            const std::uint32_t r = (px & 0xFFu) / 2u;
            const std::uint32_t g = ((px >> 8) & 0xFFu) / 2u;
            const std::uint32_t b = ((px >> 16) & 0xFFu) / 2u;
            px = r | (g << 8) | (b << 16) | (px & 0xFF000000u);
        }

        const int pw = std::min(out.width - 2 * pad * s, std::max(280, out.width * 4 / 5));
        const int ppad = 8 * s;
        const int icon_sz = std::min(64, std::max(32, pw / 4));
        const int text_left = ppad + icon_sz + ppad;
        const int wrap_w = std::max(1, pw - text_left - ppad);
        const int char_w = 6 * s;
        const int max_chars = std::max(12, wrap_w / std::max(1, char_w));

        auto wrap_text = [&](const std::string &src) {
            std::vector<std::string> lines;
            if (src.empty()) return lines;
            std::size_t pos = 0;
            while (pos < src.size()) {
                if (src.size() - pos <= static_cast<std::size_t>(max_chars)) {
                    lines.push_back(src.substr(pos));
                    break;
                }
                std::size_t cut = pos + static_cast<std::size_t>(max_chars);
                std::size_t sp = src.rfind(' ', cut);
                if (sp != std::string::npos && sp > pos) {
                    lines.push_back(src.substr(pos, sp - pos));
                    pos = sp + 1;
                } else {
                    lines.push_back(src.substr(pos, static_cast<std::size_t>(max_chars)));
                    pos += static_cast<std::size_t>(max_chars);
                }
            }
            return lines;
        };

        const auto desc_lines = wrap_text(p_desc);
        const int line_h = 10 * s;
        const int header_lines = 2;  // title + grade/status
        const int body_h = std::max(icon_sz, (header_lines + static_cast<int>(desc_lines.size())) * line_h + 4 * s);
        const int ph = std::min(out.height - 2 * pad * s, ppad + body_h + 6 * s + 8 * s + ppad);
        const int px0 = (out.width - pw) / 2;
        const int py0 = (out.height - ph) / 2;

        c.fill(px0, py0, pw, ph, kPanel);
        c.fill(px0, py0, pw, frame, kFrame);
        c.fill(px0, py0 + ph - frame, pw, frame, kFrame);
        c.fill(px0, py0, frame, ph, kFrame);
        c.fill(px0 + pw - frame, py0, frame, ph, kFrame);

        const int ix = px0 + ppad;
        const int iy = py0 + ppad;
        std::vector<std::uint32_t> icon_rgba;
        if (trophy_toast::load_icon_rgba(row.id, !row.unlocked, static_cast<std::uint32_t>(icon_sz), icon_rgba)) {
            for (int dy = 0; dy < icon_sz; ++dy) {
                const int ry = iy + dy;
                if (ry < 0 || ry >= out.height) continue;
                for (int dx = 0; dx < icon_sz; ++dx) {
                    const int rx = ix + dx;
                    if (rx < 0 || rx >= out.width) continue;
                    const std::uint32_t src = icon_rgba[static_cast<std::size_t>(dy) * icon_sz + dx];
                    const std::uint32_t sa = (src >> 24) & 0xFFu;
                    if (sa == 0) continue;
                    std::uint32_t &dst = out.rgba[static_cast<std::size_t>(ry) * out.width + rx];
                    if (sa == 255) {
                        dst = src;
                    } else {
                        const std::uint32_t inv = 255u - sa;
                        const std::uint32_t r = ((src & 0xFFu) * sa + (dst & 0xFFu) * inv + 127u) / 255u;
                        const std::uint32_t g = (((src >> 8) & 0xFFu) * sa + ((dst >> 8) & 0xFFu) * inv + 127u) / 255u;
                        const std::uint32_t b = (((src >> 16) & 0xFFu) * sa + ((dst >> 16) & 0xFFu) * inv + 127u) / 255u;
                        dst = r | (g << 8) | (b << 16) | 0xFF000000u;
                    }
                }
            }
        } else {
            c.fill(ix, iy, icon_sz, icon_sz, 0xFF282E3Au);
            c.text(ix + icon_sz / 2 - 3 * s, iy + icon_sz / 2 - 4 * s, s, "?", kDim);
        }

        const int tx = px0 + text_left;
        int ty = py0 + ppad;
        c.text(tx, ty, s, p_title, row.unlocked ? kTitle : kText);
        ty += line_h;
        std::string meta = status_label;
        if (!grade_label.empty()) meta = grade_label + "  |  " + status_label;
        c.text(tx, ty, s, meta, row.unlocked ? kTitle : kDim);
        ty += line_h + 4 * s;
        for (const auto &dl : desc_lines) {
            if (ty + 8 * s > py0 + ph - ppad - 10 * s) break;
            c.text(tx, ty, s, dl, kText);
            ty += line_h;
        }
        c.text(px0 + ppad, py0 + ph - ppad - 8 * s, s, "Enter / Esc / Circle / Click: close", kDim);
    }
}

void Menu::draw(int window_width, int window_height, const Values &values, Picture &out) {
    if (page_ == Page::keys) {
        draw_keys(window_width, window_height, values, out);
        return;
    }
    if (page_ == Page::trophies) {
        draw_trophies(window_width, window_height, values, out);
        return;
    }
    static const std::string kTitleText = "Quick menu - the game waits", kHint = "Enter / Cross: OK     F1 / Esc / Circle: back";
    std::string lines[kEntries];
    std::size_t chars = std::max(kTitleText.size(), kHint.size());
    for (int i = 0; i < kEntries; ++i) {
        lines[i] = entry_text(i, values, quit_armed_);
        chars = std::max(chars, lines[i].size() + 5);  // room for the dim key at the right end
    }
    // everything in font pixels first; one font pixel is `s` window pixels, as big as fits in about 80 % of the window
    const int pad = 8, bar_h = 14, bar_pad = 5;
    const int units_w = 2 * pad + 2 * bar_pad + static_cast<int>(chars) * 6;
    const int units_h = pad + 8 + 12 + kEntries * bar_h + 11 + 8 + pad;
    const int s = std::clamp(std::min(window_height * 4 / 5 / units_h, window_width * 23 / 25 / units_w), 1, 6);
    out.width = units_w * s;
    out.height = units_h * s;
    out.x = std::max(0, (window_width - out.width) / 2);
    out.y = std::max(0, (window_height - out.height) / 2);
    out.rgba.assign(static_cast<std::size_t>(out.width) * out.height, kPanel);
    Canvas c{out};
    const int frame = std::max(1, s / 2);
    c.fill(0, 0, out.width, frame, kFrame);
    c.fill(0, out.height - frame, out.width, frame, kFrame);
    c.fill(0, 0, frame, out.height, kFrame);
    c.fill(out.width - frame, 0, frame, out.height, kFrame);
    int y = pad * s;
    c.text((pad + bar_pad) * s, y, s, kTitleText, kTitle);
    y += 8 * s + 6 * s;
    c.fill(pad * s, y, out.width - 2 * pad * s, std::max(1, s / 2), kFrame);
    y += 6 * s;
    entry_x_ = out.x + pad * s;
    entry_y_ = out.y + y;
    entry_w_ = out.width - 2 * pad * s;
    entry_h_ = bar_h * s;
    for (int i = 0; i < kEntries; ++i) {
        const bool lit = i == selected_;
        if (lit) c.fill(pad * s, y, out.width - 2 * pad * s, bar_h * s, kBar);
        c.text((pad + bar_pad) * s, y + 3 * s, s, lines[i], lit ? kBarText : kText);
        const std::string key = kKeys[i];
        c.text(out.width - (pad + bar_pad) * s - static_cast<int>(key.size()) * 6 * s + s, y + 3 * s, s, key, lit ? kBarDim : kDim);
        y += bar_h * s;
    }
    y += 5 * s;
    c.fill(pad * s, y, out.width - 2 * pad * s, std::max(1, s / 2), kFrame);
    y += 6 * s;
    c.text((pad + bar_pad) * s, y, s, kHint, kDim);
}

void Menu::draw_note(int window_width, int window_height, const std::string &text, Picture &out) {
    const int pad = 5;
    const int units_w = 2 * pad + static_cast<int>(text.size()) * 6, units_h = 2 * pad + 8;
    const int s = std::clamp(std::min(window_height / 240, window_width * 9 / 10 / units_w), 1, 6);
    out.width = units_w * s;
    out.height = units_h * s;
    out.x = std::max(0, (window_width - out.width) / 2);
    out.y = std::max(0, window_height / 20);
    out.rgba.assign(static_cast<std::size_t>(out.width) * out.height, kPanel);
    Canvas c{out};
    const int frame = std::max(1, s / 2);
    c.fill(0, 0, out.width, frame, kFrame);
    c.fill(0, out.height - frame, out.width, frame, kFrame);
    c.fill(0, 0, frame, out.height, kFrame);
    c.fill(out.width - frame, 0, frame, out.height, kFrame);
    c.text(pad * s, pad * s, s, text, kTitle);
}

}  // namespace quickmenu
