#define SDL_MAIN_HANDLED
#include <SDL.h>

#include "keymap.hpp"
#include "quickmenu.hpp"
#include "ps2/video.hpp"

#include <cstdio>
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
    for (int i = 0; i < 16; ++i) {
        const auto c = m.side();
        if (c == quickmenu::Command::deinterlace) saw_deinterlace = true;
        if (c == quickmenu::Command::bilinear) saw_bilinear = true;
        m.move(1);
    }
    check(saw_deinterlace, "Quick Menu exposes Command::deinterlace");
    check(saw_bilinear, "Quick Menu exposes Command::bilinear");

    quickmenu::Picture pic;
    m.draw(960, 720, v, pic);
    check(pic.width > 0 && pic.height > 0, "Quick Menu draws with deinterlace and bilinear rows");
}

}  // namespace

int main(int, char **) {
    test_keymap_deinterlace_and_bilinear();
    test_runtime_deinterlace_clamping();
    test_quickmenu_rows();
    std::printf("video filter test: %d checks, %d failed\n", g_checks, g_failed);
    return g_failed == 0 ? 0 : 1;
}
