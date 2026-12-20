#define SDL_MAIN_HANDLED
#include <SDL.h>

#include "keymap.hpp"
#include "quickmenu.hpp"
#include "trophy_toast.hpp"
#include "ps2/video.hpp"

#include <cstdio>
#include <cstring>
#include <fstream>
#include <string>
#include <vector>

namespace {

int g_checks = 0;
int g_failed = 0;

void check(bool cond, const char *msg) {
    ++g_checks;
    if (!cond) {
        std::fprintf(stderr, "FAIL: %s\n", msg);
        ++g_failed;
    }
}

void test_keymap_deinterlace_and_bilinear() {
    const auto def = keymap::defaults();
    check(def.deinterlace == 0, "default deinterlace is 0 (auto)");
    check(def.bilinear == 1, "default bilinear is 1 (smooth)");

    const std::string base = "# keys.ini\n";
    for (int mode = 0; mode < 3; ++mode) {
        const std::string text = keymap::with_bilinear(keymap::with_deinterlace(base, mode), mode);
        auto cfg = keymap::defaults();
        std::vector<std::string> problems;
        keymap::parse(text, cfg, problems);
        check(problems.empty(), "round-trip produces no problems");
        check(cfg.deinterlace == mode, "deinterlace round-trips");
        check(cfg.bilinear == mode, "bilinear round-trips");
    }

    auto bad = keymap::defaults();
    std::vector<std::string> problems;
    keymap::parse("deinterlace = bogus\nbilinear = bogus\n", bad, problems);
    check(problems.size() == 2, "invalid deinterlace and bilinear report problems");
    check(bad.deinterlace == 0, "invalid deinterlace keeps default");
    check(bad.bilinear == 1, "invalid bilinear keeps default");
}

void test_runtime_deinterlace_clamping() {
    ps2::set_deinterlace_mode(-1);
    check(ps2::deinterlace_mode() == 0, "deinterlace clamps -1 to 0");
    ps2::set_deinterlace_mode(0);
    check(ps2::deinterlace_mode() == 0, "deinterlace sets 0");
    ps2::set_deinterlace_mode(1);
    check(ps2::deinterlace_mode() == 1, "deinterlace sets 1");
    ps2::set_deinterlace_mode(2);
    check(ps2::deinterlace_mode() == 2, "deinterlace sets 2");
    ps2::set_deinterlace_mode(99);
    check(ps2::deinterlace_mode() == 2, "deinterlace clamps 99 to 2");
    ps2::set_deinterlace_mode(0);
}

void test_quickmenu_rows() {
    quickmenu::Menu m;
    m.open();
    quickmenu::Values v;
    v.look = "Sharp + smooth edges";
    v.scale_now = v.scale_next = 1;
    v.sharp_now = v.sharp_next = 1;
    v.deinterlace = 2;
    v.bilinear = 1;

    bool saw_deinterlace = false;
    bool saw_bilinear = false;
    bool saw_theme = false;
    for (int i = 0; i < 20; ++i) {
        const auto c = m.side();
        if (c == quickmenu::Command::deinterlace) saw_deinterlace = true;
        if (c == quickmenu::Command::bilinear) saw_bilinear = true;
        if (c == quickmenu::Command::theme) saw_theme = true;
        m.move(1);
    }
    check(saw_deinterlace, "Quick Menu exposes Command::deinterlace");
    check(saw_bilinear, "Quick Menu exposes Command::bilinear");
    check(saw_theme, "Quick Menu exposes Command::theme");

    quickmenu::Picture pic;
    m.draw(960, 720, v, pic);
    check(pic.width > 0 && pic.height > 0, "Quick Menu draws with deinterlace and bilinear rows");
}

void test_menu_themes() {
    const auto def = keymap::defaults();
    check(def.menu_theme == 0, "default menu_theme is 0 (dark)");
    check(keymap::kMenuThemeCount == 11, "kMenuThemeCount is 11");

    const char *expected_words[11] = {
        "dark", "light", "blue", "green", "red", "purple",
        "ps2", "ps3", "ps4", "xbox", "steam"
    };

    const std::string base = "# keys.ini\n";
    for (int t = 0; t < keymap::kMenuThemeCount; ++t) {
        check(std::string(keymap::menu_theme_word(t)) == expected_words[t], "menu_theme_word matches expected");
        check(keymap::menu_theme_name(t) != nullptr && keymap::menu_theme_name(t)[0] != '\0', "menu_theme_name non-empty");

        const std::string text = keymap::with_menu_theme(base, t);
        auto cfg = keymap::defaults();
        std::vector<std::string> problems;
        keymap::parse(text, cfg, problems);
        check(problems.empty(), "menu_theme round-trip produces no problems");
        check(cfg.menu_theme == t, "menu_theme round-trips");

        quickmenu::Menu m;
        m.open();
        quickmenu::Values v;
        v.look = "Sharp + smooth edges";
        v.scale_now = v.scale_next = 2;
        v.sharp_now = v.sharp_next = 1;
        v.deinterlace = 0;
        v.bilinear = 1;
        v.widescreen = true;
        v.menu_theme = t;
        v.menu_theme_name = keymap::menu_theme_name(t);

        quickmenu::Picture pic;
        m.draw(960, 720, v, pic);
        check(pic.width > 0 && pic.height > 0, "Quick Menu draws cleanly for theme");
        check(pic.rgba.size() == static_cast<std::size_t>(pic.width) * static_cast<std::size_t>(pic.height),
              "Quick Menu RGBA buffer matches dimensions");
    }

    auto bad = keymap::defaults();
    std::vector<std::string> problems;
    keymap::parse("menu_theme = nonexistent\n", bad, problems);
    check(problems.size() == 1, "invalid menu_theme reports a problem");
    check(bad.menu_theme == 0, "invalid menu_theme keeps default");
}

bool has_visible_pixel(const quickmenu::Picture &pic) {
    for (std::uint32_t px : pic.rgba) {
        if ((px >> 24) != 0) return true;
    }
    return false;
}

void test_menu_themes_all_pages() {
    const auto def = keymap::defaults();
    for (int t = 0; t < keymap::kMenuThemeCount; ++t) {
        quickmenu::Values v;
        v.look = "Sharp + smooth edges";
        v.scale_now = v.scale_next = 2;
        v.sharp_now = v.sharp_next = 1;
        v.deinterlace = 0;
        v.bilinear = 1;
        v.widescreen = true;
        v.menu_theme = t;
        v.menu_theme_name = keymap::menu_theme_name(t);
        v.trophies_available = true;
        v.trophies_unlocked = 1;
        v.trophies_total = 3;
        v.trophy_rows = {
            {1, "B", "First Steps", "Complete the prologue.", true, false},
            {2, "S", "Hidden Vault", "Discover the secret room.", false, false},
            {3, "P", "Legend", "Unlock every trophy.", false, false},
        };
        v.input_mode = 1;
        v.input_mode_name = "Controller";
        v.controller_label = "DualSense Wireless Controller (1/1)";
        for (int a = 0; a < keymap::kChangeableCount; ++a) {
            v.key_rows.push_back({
                keymap::action_label(a),
                keymap::keys_text(def, a),
                keymap::pad_bind_name(def.pad_inputs[a])
            });
        }

        // Main page
        {
            quickmenu::Menu m;
            m.open();
            quickmenu::Picture pic;
            m.draw(960, 720, v, pic);
            check(pic.width > 0 && pic.height > 0 && has_visible_pixel(pic), "main page renders visible pixels");
        }

        // Keys (Change Keys) page
        {
            quickmenu::Menu m;
            m.open();
            m.set_key_rows(static_cast<int>(v.key_rows.size()));
            m.set_input_mode(v.input_mode);
            for (int i = 0; i < 20; ++i) {
                if (m.choose() == quickmenu::Command::change_keys) break;
                m.move(1);
            }
            quickmenu::Picture pic;
            m.draw(960, 720, v, pic);
            check(pic.width > 0 && pic.height > 0 && has_visible_pixel(pic), "keys page renders visible pixels");
        }

        // Trophies page
        {
            quickmenu::Menu m;
            m.open();
            m.set_trophy_rows(static_cast<int>(v.trophy_rows.size()));
            for (int i = 0; i < 20; ++i) {
                if (m.choose() == quickmenu::Command::trophies) break;
                m.move(1);
            }
            quickmenu::Picture pic;
            m.draw(960, 720, v, pic);
            check(pic.width > 0 && pic.height > 0 && has_visible_pixel(pic), "trophies page renders visible pixels");
        }

        // draw_note
        {
            quickmenu::Picture pic;
            quickmenu::Menu::draw_note(960, 720, "Theme test note", pic);
            check(pic.width > 0 && pic.height > 0 && has_visible_pixel(pic), "draw_note renders visible pixels");
        }

        // Achievement notification toast preview
        {
            quickmenu::Picture pic;
            trophy_toast::draw_preview(960, 720, "Moonlight Warrior", "Defeat the guardian of the ancient temple.", "gold", t, pic);
            check(pic.width > 0 && pic.height > 0 && has_visible_pixel(pic), "trophy toast renders visible pixels");
        }
    }
}

void test_quickmenu_hit_testing_and_pages() {
    const auto def = keymap::defaults();
    quickmenu::Values v;
    v.look = "Sharp + smooth edges";
    v.scale_now = v.scale_next = 2;
    v.sharp_now = v.sharp_next = 1;
    v.deinterlace = 0;
    v.bilinear = 1;
    v.widescreen = true;
    v.menu_theme = 0;
    v.menu_theme_name = keymap::menu_theme_name(0);
    v.trophies_available = true;
    v.trophies_unlocked = 1;
    v.trophies_total = 3;
    v.trophy_rows = {
        {1, "B", "First Steps", "Complete the prologue.", true, false},
        {2, "S", "Hidden Vault", "Discover the secret room.", false, false},
        {3, "P", "Legend", "Unlock every trophy.", false, false},
    };
    v.input_mode = 0;
    v.input_mode_name = "Keyboard + Mouse";
    for (int a = 0; a < keymap::kChangeableCount; ++a) {
        v.key_rows.push_back({
            keymap::action_label(a),
            keymap::keys_text(def, a),
            keymap::pad_bind_name(def.pad_inputs[a])
        });
    }

    // 1. Main menu mouse hit-testing around the second divider (row 12 = Menu Theme, row 13 = Trophies)
    {
        quickmenu::Menu m;
        m.open();
        quickmenu::Picture pic;
        m.draw(960, 720, v, pic);
        const int center_x = pic.x + pic.width / 2;
        const int header_h = 52;
        const int row_h = 28;
        const int gap_extra = 10;
        // Lower half of row 12 (Menu Theme, after first gap at row 3, before second gap at row 13)
        const int row12_y = pic.y + header_h + gap_extra + 12 * row_h + 22;
        check(m.select_at(center_x, row12_y), "main menu hit-tests row 12 (Menu Theme)");
        check(m.side(0) == quickmenu::Command::theme, "lower half of Menu Theme selects Command::theme");
        // Row 13 (Trophies, after second gap)
        const int row13_y = pic.y + header_h + gap_extra * 2 + 13 * row_h + 14;
        check(m.select_at(center_x, row13_y), "main menu hit-tests row 13 (Trophies)");
        check(m.choose() == quickmenu::Command::trophies, "row 13 selects Command::trophies");
    }

    // 2. Show Keys Glass page opens via choose() and renders visible pixels
    {
        quickmenu::Menu m;
        m.open();
        quickmenu::Picture pic;
        m.draw(960, 720, v, pic);
        const int center_x = pic.x + pic.width / 2;
        const int row14_y = pic.y + 52 + 20 + 14 * 28 + 14;
        check(m.select_at(center_x, row14_y), "main menu hit-tests row 14 (Show Keys)");
        check(m.choose() == quickmenu::Command::none, "Show Keys opens internally without Win32 dialog");
        check(m.on_show_keys_page(), "Show Keys page is active");
        m.draw(960, 720, v, pic);
        check(pic.width > 0 && pic.height > 0 && has_visible_pixel(pic), "Show Keys page renders visible pixels (K+M)");
        for (int mode = 1; mode <= 2; ++mode) {
            auto vm = v;
            vm.input_mode = mode;
            vm.controller_label = "DualSense Wireless Controller (1/1)";
            m.draw(960, 720, vm, pic);
            check(pic.width > 0 && pic.height > 0 && has_visible_pixel(pic), "Show Keys page renders visible pixels for input mode");
        }
        check(m.back() && !m.on_show_keys_page(), "Back from Show Keys returns to main menu");
    }

    // 3. Change Keys horizontal footer buttons (Restore Defaults vs Back)
    {
        quickmenu::Menu m;
        m.open();
        m.set_key_rows(static_cast<int>(v.key_rows.size()));
        m.set_input_mode(0);
        for (int i = 0; i < 20; ++i) {
            if (m.choose() == quickmenu::Command::change_keys) break;
            m.move(1);
        }
        check(m.on_keys_page(), "Change Keys page is active");
        quickmenu::Picture pic;
        m.draw(960, 720, v, pic);
        // header_h(54) + 1*(30+4) + 10 + table_hdr(22) + 8*row_h(30) + 12 = 372; btn_h = 32
        const int btn_y = pic.y + 372 + 16;
        // Left button: Restore Defaults (bx = panel_w/2 - 140, w = 160)
        const int def_x = pic.x + pic.width / 2 - 60;
        // Right button: Back (bx2 = panel_w/2 + 34, w = 100)
        const int back_x = pic.x + pic.width / 2 + 84;
        check(m.select_at(def_x, btn_y), "Change Keys hit-tests Restore Defaults button");
        check(m.select_at(back_x, btn_y), "Change Keys hit-tests Back button");
        m.choose();
        check(!m.on_keys_page(), "clicking Back on Change Keys returns to main menu");
    }

    // 4. Trophies choose() does not freeze navigation
    {
        quickmenu::Menu m;
        m.open();
        m.set_trophy_rows(3);
        for (int i = 0; i < 20; ++i) {
            if (m.choose() == quickmenu::Command::trophies) break;
            m.move(1);
        }
        check(m.on_trophies_page(), "Trophies page is active");
        check(m.choose() == quickmenu::Command::none, "choosing a trophy row does not error");
        m.move(1);
        m.move(1);
        m.move(1); // advances to Back row (index 3)
        m.choose();
        check(!m.on_trophies_page(), "Trophies navigation stays responsive after choose() and Back returns to main");
    }
}

void write_raw_rgba(const std::string &path, const quickmenu::Picture &pic) {
    std::ofstream f(path, std::ios::binary);
    if (!f) return;
    const std::int32_t hdr[4] = {pic.width, pic.height, pic.x, pic.y};
    f.write(reinterpret_cast<const char *>(hdr), sizeof(hdr));
    f.write(reinterpret_cast<const char *>(pic.rgba.data()),
            static_cast<std::streamsize>(pic.rgba.size() * sizeof(std::uint32_t)));
}

void dump_toast_screenshots(const std::string &dir) {
    const struct { const char *name; int theme; const char *grade; const char *title; const char *desc; } shots[] = {
        {"07-toast-dark-gold.rgba",     0, "gold",     "Moonlight Warrior",  "Defeat the guardian of the ancient temple."},
        {"08-toast-light-silver.rgba",  1, "silver",   "First Contact",      "Reach the lower city checkpoint."},
        {"09-toast-ps2-platinum.rgba",  6, "platinum", "Legend of the Realm","Unlock every single trophy in the game."},
        {"10-toast-xbox-bronze.rgba",   9, "bronze",   "First Steps",        "Complete the opening prologue."},
    };
    for (const auto &s : shots) {
        quickmenu::Picture pic;
        trophy_toast::draw_preview(960, 720, s.title, s.desc, s.grade, s.theme, pic);
        write_raw_rgba(dir + "/" + s.name, pic);
    }
}

void dump_show_keys_screenshots(const std::string &dir) {
    const auto def = keymap::defaults();
    for (int mode = 0; mode <= 1; ++mode) {
        quickmenu::Values v;
        v.menu_theme = 0;
        v.menu_theme_name = keymap::menu_theme_name(0);
        v.input_mode = mode;
        v.controller_label = "DualSense Wireless Controller (1/1)";
        for (int a = 0; a < keymap::kChangeableCount; ++a) {
            v.key_rows.push_back({
                keymap::action_label(a),
                keymap::keys_text(def, a),
                keymap::pad_bind_name(def.pad_inputs[a])
            });
        }
        quickmenu::Menu m;
        m.open();
        quickmenu::Picture pic;
        m.draw(960, 720, v, pic);
        const int row14_y = pic.y + 52 + 20 + 14 * 28 + 14;
        m.select_at(pic.x + pic.width / 2, row14_y);
        m.choose();
        m.draw(960, 720, v, pic);
        write_raw_rgba(dir + (mode == 0 ? "/11-show-keys-km.rgba" : "/12-show-keys-controller.rgba"), pic);
    }
}

void dump_theme_screenshots(const std::string &dir) {
    auto make_values = [](int theme) {
        quickmenu::Values v;
        v.look = "Sharp + smooth edges";
        v.scale_now = v.scale_next = 2;
        v.sharp_now = v.sharp_next = 1;
        v.tex_pack_loaded = true;
        v.tex_pack_on = true;
        v.deinterlace = 0;
        v.bilinear = 1;
        v.widescreen = true;
        v.fullscreen = false;
        v.menu_theme = theme;
        v.menu_theme_name = keymap::menu_theme_name(theme);
        v.trophies_available = true;
        v.trophies_unlocked = 12;
        v.trophies_total = 35;
        v.input_mode = 1;
        v.input_mode_name = "Controller";
        v.controller_label = "DualSense Wireless Controller (1/1)";
        const auto def = keymap::defaults();
        for (int a = 0; a < keymap::kChangeableCount; ++a) {
            v.key_rows.push_back({
                keymap::action_label(a),
                keymap::keys_text(def, a),
                keymap::pad_bind_name(def.pad_inputs[a])
            });
        }
        return v;
    };

    const struct { const char *name; int theme; bool controls; } shots[] = {
        {"01-theme-dark-main.rgba", 0, false},
        {"02-theme-dark-controls.rgba", 0, true},
        {"03-theme-light-main.rgba", 1, false},
        {"04-theme-ps2-main.rgba", 6, false},
        {"05-theme-xbox-main.rgba", 9, false},
        {"06-theme-steam-main.rgba", 10, false},
    };

    for (const auto &s : shots) {
        quickmenu::Menu m;
        m.open();
        auto v = make_values(s.theme);
        if (s.controls) {
            m.set_key_rows(static_cast<int>(v.key_rows.size()));
            m.set_input_mode(v.input_mode);
            // Navigate to Change Keys and open it
            for (int i = 0; i < 20; ++i) {
                if (m.choose() == quickmenu::Command::change_keys) break;
                m.move(1);
            }
            m.move(2); // highlight a binding row
        } else {
            // Highlight Menu theme row
            for (int i = 0; i < 20; ++i) {
                if (m.side() == quickmenu::Command::theme) break;
                m.move(1);
            }
        }
        quickmenu::Picture pic;
        m.draw(960, 720, v, pic);
        write_raw_rgba(dir + "/" + s.name, pic);
    }
}

}  // namespace

int main(int argc, char **argv) {
    if (argc == 3 && std::strcmp(argv[1], "--dump-themes") == 0) {
        dump_theme_screenshots(argv[2]);
        return 0;
    }
    if (argc == 3 && std::strcmp(argv[1], "--dump-toasts") == 0) {
        dump_toast_screenshots(argv[2]);
        return 0;
    }
    if (argc == 3 && std::strcmp(argv[1], "--dump-show-keys") == 0) {
        dump_show_keys_screenshots(argv[2]);
        return 0;
    }
    test_keymap_deinterlace_and_bilinear();
    test_runtime_deinterlace_clamping();
    test_quickmenu_rows();
    test_menu_themes();
    test_menu_themes_all_pages();
    test_quickmenu_hit_testing_and_pages();
    std::printf("video filter test: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed == 0 ? 0 : 1;
}
