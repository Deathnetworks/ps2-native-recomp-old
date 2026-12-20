#include "quickmenu.hpp"
#include "overlay_font.hpp"
#include "trophy_toast.hpp"

#include <algorithm>
#include <cmath>
#include <cstdint>
#include <cstring>
#include <string>
#include <unordered_map>
#include <vector>

#ifdef _WIN32
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#ifndef NOMINMAX
#define NOMINMAX
#endif
#include <windows.h>
#endif

namespace quickmenu {
namespace {

constexpr int kEntries = 17;
constexpr Command kCommands[kEntries] = {
    Command::resume,      Command::save,        Command::load,        Command::look,        Command::scale,
    Command::tex_pack,    Command::sharp_2d,    Command::deinterlace, Command::bilinear,    Command::overscan,
    Command::widescreen,  Command::fullscreen,  Command::theme,       Command::trophies,    Command::keys,
    Command::change_keys, Command::quit};
constexpr const char *kKeys[kEntries] = {"F1", "F5", "F8", "F2", "", "", "", "", "", "", "", "F11", "", "", "", "", ""};
constexpr int kVisibleRows = 8;

constexpr std::uint32_t rgba(int r, int g, int b, int a) {
    return static_cast<std::uint32_t>(std::clamp(r, 0, 255)) |
           (static_cast<std::uint32_t>(std::clamp(g, 0, 255)) << 8) |
           (static_cast<std::uint32_t>(std::clamp(b, 0, 255)) << 16) |
           (static_cast<std::uint32_t>(std::clamp(a, 0, 255)) << 24);
}

constexpr ThemePalette kThemes[11] = {
    // 0: Dark (Theme A — PlayStation Glass, default reference template)
    {
        // Main Glass Panel
        .panel_top      = rgba(16, 22, 34, 234),
        .panel_bot      = rgba(10, 14, 23, 242),
        .border         = rgba(96, 118, 154, 155),
        .sheen          = rgba(210, 228, 255, 58),
        .divider        = rgba(84, 102, 134, 95),
        // Typography
        .title          = rgba(248, 250, 255, 255),
        .text           = rgba(226, 232, 244, 255),
        .dim            = rgba(146, 160, 184, 255),
        // Active Selection Pill
        .pill_bg_l      = rgba(44, 96, 188, 185),
        .pill_bg_r      = rgba(32, 46, 72, 175),
        .pill_border_l  = rgba(96, 164, 255, 235),
        .pill_border_r  = rgba(246, 198, 104, 235),
        .pill_text      = rgba(255, 255, 255, 255),
        .pill_dim       = rgba(206, 222, 248, 255),
        // Inner Cards
        .card_bg        = rgba(22, 30, 44, 210),
        .card_border    = rgba(78, 96, 128, 140),
        // Shortcut Keycap Badges
        .keycap_bg      = rgba(32, 40, 56, 230),
        .keycap_border  = rgba(96, 114, 146, 175),
        .keycap_text    = rgba(206, 218, 238, 255),
        // Key-Capture Countdown Pill
        .capture_bg     = rgba(156, 72, 28, 210),
        .capture_border = rgba(244, 156, 68, 240),
        .capture_text   = rgba(255, 234, 200, 255),
        // Modal Popups & Backdrop Scrim
        .scrim          = rgba(4, 6, 12, 182),
        .popup_top      = rgba(20, 26, 40, 248),
        .popup_bot      = rgba(12, 16, 26, 252),
        .popup_border   = rgba(112, 152, 224, 215),
        // Trophy Progress Bar
        .prog_track     = rgba(28, 36, 52, 230),
        .prog_fill_l    = rgba(72, 148, 252, 255),
        .prog_fill_r    = rgba(248, 202, 98, 255),
    },
    // 1: Light
    {rgba(246, 248, 252, 242), rgba(228, 234, 244, 246), rgba(140, 156, 184, 195), rgba(255, 255, 255, 220), rgba(176, 188, 210, 165),
     rgba(18, 28, 48, 255), rgba(26, 36, 56, 255), rgba(90, 104, 128, 255),
     rgba(36, 102, 212, 225), rgba(22, 72, 168, 220), rgba(24, 84, 196, 245), rgba(14, 52, 128, 245), rgba(255, 255, 255, 255), rgba(218, 232, 255, 255),
     rgba(232, 238, 248, 230), rgba(164, 180, 208, 190),
     rgba(214, 224, 238, 235), rgba(154, 170, 198, 210), rgba(36, 48, 72, 255),
     rgba(206, 86, 32, 235), rgba(156, 56, 18, 240), rgba(255, 255, 255, 255),
     rgba(18, 26, 40, 140), rgba(248, 250, 254, 252), rgba(232, 238, 248, 252), rgba(36, 102, 212, 220),
     rgba(196, 208, 228, 235), rgba(36, 102, 212, 255), rgba(218, 154, 34, 255)},
    // 2: Blue
    {rgba(10, 24, 52, 236), rgba(6, 14, 34, 244), rgba(76, 168, 226, 175), rgba(170, 232, 255, 68), rgba(56, 124, 178, 110),
     rgba(232, 246, 255, 255), rgba(218, 238, 255, 255), rgba(132, 174, 208, 255),
     rgba(20, 104, 186, 205), rgba(16, 48, 92, 195), rgba(94, 226, 255, 240), rgba(132, 204, 255, 235), rgba(255, 255, 255, 255), rgba(198, 238, 255, 255),
     rgba(14, 34, 68, 215), rgba(68, 142, 204, 155),
     rgba(18, 42, 82, 230), rgba(72, 146, 204, 180), rgba(176, 224, 252, 255),
     rgba(156, 72, 28, 210), rgba(244, 156, 68, 240), rgba(255, 234, 200, 255),
     rgba(4, 10, 22, 182), rgba(14, 32, 68, 248), rgba(8, 18, 42, 252), rgba(94, 226, 255, 215),
     rgba(18, 42, 78, 230), rgba(64, 184, 255, 255), rgba(132, 242, 255, 255)},
    // 3: Green
    {rgba(10, 26, 22, 236), rgba(6, 16, 14, 244), rgba(78, 178, 138, 175), rgba(180, 252, 222, 64), rgba(56, 128, 98, 110),
     rgba(232, 250, 242, 255), rgba(220, 242, 234, 255), rgba(134, 176, 158, 255),
     rgba(22, 118, 82, 205), rgba(16, 52, 40, 195), rgba(110, 242, 186, 240), rgba(180, 236, 120, 230), rgba(255, 255, 255, 255), rgba(204, 248, 228, 255),
     rgba(14, 38, 30, 215), rgba(68, 152, 118, 155),
     rgba(18, 46, 38, 230), rgba(72, 152, 118, 180), rgba(178, 232, 208, 255),
     rgba(156, 72, 28, 210), rgba(244, 156, 68, 240), rgba(255, 234, 200, 255),
     rgba(4, 12, 10, 182), rgba(14, 36, 30, 248), rgba(8, 22, 18, 252), rgba(110, 242, 186, 215),
     rgba(18, 46, 38, 230), rgba(56, 208, 146, 255), rgba(174, 244, 134, 255)},
    // 4: Red
    {rgba(28, 12, 16, 236), rgba(16, 7, 10, 244), rgba(194, 86, 104, 175), rgba(255, 196, 204, 64), rgba(138, 62, 76, 110),
     rgba(252, 236, 240, 255), rgba(244, 226, 232, 255), rgba(182, 138, 148, 255),
     rgba(156, 34, 54, 205), rgba(68, 22, 32, 195), rgba(255, 120, 138, 240), rgba(252, 196, 108, 230), rgba(255, 255, 255, 255), rgba(252, 210, 218, 255),
     rgba(42, 18, 26, 215), rgba(162, 74, 92, 155),
     rgba(48, 22, 30, 230), rgba(162, 74, 92, 180), rgba(236, 186, 196, 255),
     rgba(156, 72, 28, 210), rgba(244, 156, 68, 240), rgba(255, 234, 200, 255),
     rgba(12, 4, 6, 182), rgba(38, 16, 22, 248), rgba(22, 10, 14, 252), rgba(255, 134, 148, 215),
     rgba(48, 20, 28, 230), rgba(238, 82, 104, 255), rgba(252, 194, 102, 255)},
    // 5: Purple
    {rgba(22, 14, 34, 236), rgba(13, 8, 22, 244), rgba(154, 112, 214, 175), rgba(226, 204, 255, 64), rgba(112, 80, 158, 110),
     rgba(244, 236, 254, 255), rgba(234, 224, 248, 255), rgba(164, 144, 192, 255),
     rgba(104, 52, 178, 205), rgba(44, 24, 72, 195), rgba(206, 164, 255, 240), rgba(252, 176, 226, 230), rgba(255, 255, 255, 255), rgba(232, 214, 255, 255),
     rgba(32, 20, 50, 215), rgba(134, 96, 188, 155),
     rgba(38, 24, 58, 230), rgba(134, 96, 188, 180), rgba(214, 192, 242, 255),
     rgba(156, 72, 28, 210), rgba(244, 156, 68, 240), rgba(255, 234, 200, 255),
     rgba(8, 4, 14, 182), rgba(30, 20, 48, 248), rgba(18, 12, 30, 252), rgba(206, 164, 255, 215),
     rgba(38, 24, 58, 230), rgba(174, 112, 252, 255), rgba(252, 168, 220, 255)},
    // 6: PS2
    {rgba(8, 16, 44, 238), rgba(4, 8, 24, 246), rgba(74, 152, 234, 185), rgba(156, 224, 255, 72), rgba(56, 114, 186, 115),
     rgba(228, 242, 255, 255), rgba(220, 234, 252, 255), rgba(132, 162, 204, 255),
     rgba(18, 86, 182, 215), rgba(14, 34, 78, 205), rgba(82, 218, 255, 245), rgba(246, 196, 94, 240), rgba(255, 255, 255, 255), rgba(204, 234, 255, 255),
     rgba(12, 26, 62, 215), rgba(66, 134, 204, 160),
     rgba(16, 34, 78, 230), rgba(72, 142, 216, 185), rgba(174, 218, 252, 255),
     rgba(156, 72, 28, 210), rgba(244, 156, 68, 240), rgba(255, 234, 200, 255),
     rgba(2, 6, 18, 186), rgba(12, 24, 62, 248), rgba(6, 14, 38, 252), rgba(82, 218, 255, 220),
     rgba(16, 32, 74, 230), rgba(72, 198, 255, 255), rgba(246, 196, 94, 255)},
    // 7: PS3
    {rgba(22, 24, 28, 238), rgba(12, 13, 16, 246), rgba(156, 164, 178, 175), rgba(255, 255, 255, 84), rgba(110, 118, 132, 110),
     rgba(250, 252, 255, 255), rgba(226, 230, 238, 255), rgba(150, 158, 172, 255),
     rgba(82, 92, 110, 205), rgba(38, 42, 52, 195), rgba(220, 230, 246, 240), rgba(146, 192, 252, 230), rgba(255, 255, 255, 255), rgba(214, 222, 236, 255),
     rgba(30, 34, 42, 215), rgba(128, 136, 152, 150),
     rgba(38, 42, 50, 230), rgba(132, 140, 156, 180), rgba(216, 222, 232, 255),
     rgba(156, 72, 28, 210), rgba(244, 156, 68, 240), rgba(255, 234, 200, 255),
     rgba(6, 7, 10, 182), rgba(26, 28, 34, 248), rgba(16, 18, 22, 252), rgba(216, 226, 242, 215),
     rgba(36, 40, 48, 230), rgba(206, 218, 236, 255), rgba(132, 186, 252, 255)},
    // 8: PS4
    {rgba(10, 46, 116, 236), rgba(6, 24, 68, 244), rgba(112, 168, 242, 185), rgba(214, 236, 255, 78), rgba(78, 128, 198, 120),
     rgba(255, 255, 255, 255), rgba(232, 242, 255, 255), rgba(162, 192, 232, 255),
     rgba(28, 98, 214, 215), rgba(18, 56, 132, 205), rgba(255, 255, 255, 240), rgba(248, 208, 104, 240), rgba(255, 255, 255, 255), rgba(218, 234, 255, 255),
     rgba(16, 54, 128, 215), rgba(96, 152, 226, 160),
     rgba(20, 62, 144, 230), rgba(108, 164, 238, 185), rgba(224, 238, 255, 255),
     rgba(156, 72, 28, 210), rgba(244, 156, 68, 240), rgba(255, 234, 200, 255),
     rgba(4, 14, 42, 182), rgba(14, 52, 124, 248), rgba(8, 30, 80, 252), rgba(248, 208, 104, 220),
     rgba(16, 52, 122, 230), rgba(146, 202, 255, 255), rgba(248, 208, 104, 255)},
    // 9: Xbox
    {rgba(20, 24, 22, 238), rgba(12, 15, 14, 246), rgba(76, 178, 86, 175), rgba(190, 248, 194, 60), rgba(62, 118, 68, 110),
     rgba(242, 250, 242, 255), rgba(226, 238, 228, 255), rgba(144, 168, 148, 255),
     rgba(18, 128, 38, 215), rgba(20, 56, 26, 205), rgba(96, 232, 108, 240), rgba(188, 250, 146, 235), rgba(255, 255, 255, 255), rgba(212, 246, 214, 255),
     rgba(24, 34, 26, 215), rgba(68, 146, 76, 150),
     rgba(30, 42, 32, 230), rgba(72, 152, 80, 180), rgba(196, 232, 198, 255),
     rgba(156, 72, 28, 210), rgba(244, 156, 68, 240), rgba(255, 234, 200, 255),
     rgba(6, 10, 6, 182), rgba(22, 28, 24, 248), rgba(14, 18, 16, 252), rgba(96, 232, 108, 215),
     rgba(26, 36, 28, 230), rgba(20, 178, 48, 255), rgba(132, 244, 124, 255)},
    // 10: Steam
    {rgba(23, 30, 40, 238), rgba(14, 19, 26, 246), rgba(90, 134, 174, 175), rgba(192, 224, 252, 62), rgba(66, 98, 128, 110),
     rgba(242, 248, 254, 255), rgba(218, 228, 238, 255), rgba(142, 162, 182, 255),
     rgba(26, 116, 188, 215), rgba(22, 52, 82, 205), rgba(102, 192, 244, 240), rgba(188, 232, 255, 230), rgba(255, 255, 255, 255), rgba(208, 234, 250, 255),
     rgba(26, 36, 48, 215), rgba(78, 120, 158, 150),
     rgba(32, 44, 58, 230), rgba(84, 128, 166, 180), rgba(192, 216, 236, 255),
     rgba(156, 72, 28, 210), rgba(244, 156, 68, 240), rgba(255, 234, 200, 255),
     rgba(6, 10, 16, 182), rgba(26, 36, 48, 248), rgba(16, 22, 30, 252), rgba(102, 192, 244, 215),
     rgba(28, 38, 52, 230), rgba(56, 148, 222, 255), rgba(102, 192, 244, 255)},
};

const ThemePalette &palette(int theme) { return kThemes[std::clamp(theme, 0, 10)]; }

std::uint32_t lerp_color(std::uint32_t a, std::uint32_t b, float t) {
    t = std::clamp(t, 0.0f, 1.0f);
    auto ch = [&](int s) {
        const float ca = static_cast<float>((a >> s) & 0xFFu);
        const float cb = static_cast<float>((b >> s) & 0xFFu);
        return static_cast<int>(ca + (cb - ca) * t + 0.5f);
    };
    return rgba(ch(0), ch(8), ch(16), ch(24));
}

void blend_pixel(Picture &pic, int x, int y, std::uint32_t color, float alpha_mul = 1.0f) {
    if (x < 0 || y < 0 || x >= pic.width || y >= pic.height) return;
    const float sa = (static_cast<float>((color >> 24) & 0xFFu) / 255.0f) * alpha_mul;
    if (sa <= 0.001f) return;
    std::uint32_t &dst = pic.rgba[static_cast<std::size_t>(y) * pic.width + x];
    const float da = static_cast<float>((dst >> 24) & 0xFFu) / 255.0f;
    const float oa = sa + da * (1.0f - sa);
    if (oa <= 0.001f) return;
    auto ch = [&](int s) {
        const float sc = static_cast<float>((color >> s) & 0xFFu);
        const float dc = static_cast<float>((dst >> s) & 0xFFu);
        return static_cast<std::uint32_t>(std::clamp((sc * sa + dc * da * (1.0f - sa)) / oa, 0.0f, 255.0f));
    };
    dst = ch(0) | (ch(8) << 8) | (ch(16) << 16) | (static_cast<std::uint32_t>(std::clamp(oa * 255.0f, 0.0f, 255.0f)) << 24);
}

float rounded_sdf(float px, float py, float x, float y, float w, float h, float r) {
    const float cx = x + w * 0.5f, cy = y + h * 0.5f;
    const float qx = std::fabs(px - cx) - (w * 0.5f - r);
    const float qy = std::fabs(py - cy) - (h * 0.5f - r);
    const float ox = std::max(qx, 0.0f), oy = std::max(qy, 0.0f);
    return std::sqrt(ox * ox + oy * oy) + std::min(std::max(qx, qy), 0.0f) - r;
}

void fill_rounded_rect(Picture &pic, int x, int y, int w, int h, float r, std::uint32_t color) {
    r = std::min(r, std::min(w, h) * 0.5f);
    for (int py = std::max(0, y - 1); py < std::min(pic.height, y + h + 1); ++py) {
        for (int px = std::max(0, x - 1); px < std::min(pic.width, x + w + 1); ++px) {
            const float d = rounded_sdf(px + 0.5f, py + 0.5f, static_cast<float>(x), static_cast<float>(y),
                                        static_cast<float>(w), static_cast<float>(h), r);
            if (d < 0.5f) blend_pixel(pic, px, py, color, std::clamp(0.5f - d, 0.0f, 1.0f));
        }
    }
}

void fill_hgradient_rounded_rect(Picture &pic, int x, int y, int w, int h, float r, std::uint32_t c_left, std::uint32_t c_right) {
    r = std::min(r, std::min(w, h) * 0.5f);
    const float inv_w = w > 1 ? 1.0f / static_cast<float>(w - 1) : 0.0f;
    for (int py = std::max(0, y - 1); py < std::min(pic.height, y + h + 1); ++py) {
        for (int px = std::max(0, x - 1); px < std::min(pic.width, x + w + 1); ++px) {
            const float d = rounded_sdf(px + 0.5f, py + 0.5f, static_cast<float>(x), static_cast<float>(y),
                                        static_cast<float>(w), static_cast<float>(h), r);
            if (d < 0.5f) {
                const float t = static_cast<float>(px - x) * inv_w;
                blend_pixel(pic, px, py, lerp_color(c_left, c_right, t), std::clamp(0.5f - d, 0.0f, 1.0f));
            }
        }
    }
}

void fill_vgradient_rounded_rect(Picture &pic, int x, int y, int w, int h, float r, std::uint32_t c_top, std::uint32_t c_bot) {
    r = std::min(r, std::min(w, h) * 0.5f);
    const float inv_h = h > 1 ? 1.0f / static_cast<float>(h - 1) : 0.0f;
    for (int py = std::max(0, y - 1); py < std::min(pic.height, y + h + 1); ++py) {
        const std::uint32_t row_c = lerp_color(c_top, c_bot, static_cast<float>(py - y) * inv_h);
        for (int px = std::max(0, x - 1); px < std::min(pic.width, x + w + 1); ++px) {
            const float d = rounded_sdf(px + 0.5f, py + 0.5f, static_cast<float>(x), static_cast<float>(y),
                                        static_cast<float>(w), static_cast<float>(h), r);
            if (d < 0.5f) blend_pixel(pic, px, py, row_c, std::clamp(0.5f - d, 0.0f, 1.0f));
        }
    }
}

void stroke_rounded_rect(Picture &pic, int x, int y, int w, int h, float r, std::uint32_t c_left, std::uint32_t c_right, float thickness = 1.2f) {
    r = std::min(r, std::min(w, h) * 0.5f);
    const float inv_w = w > 1 ? 1.0f / static_cast<float>(w - 1) : 0.0f;
    for (int py = std::max(0, y - 2); py < std::min(pic.height, y + h + 2); ++py) {
        for (int px = std::max(0, x - 2); px < std::min(pic.width, x + w + 2); ++px) {
            const float d = rounded_sdf(px + 0.5f, py + 0.5f, static_cast<float>(x), static_cast<float>(y),
                                        static_cast<float>(w), static_cast<float>(h), r);
            const float a = std::clamp(thickness * 0.5f + 0.5f - std::fabs(d), 0.0f, 1.0f);
            if (a > 0.01f) {
                const float t = static_cast<float>(px - x) * inv_w;
                blend_pixel(pic, px, py, lerp_color(c_left, c_right, t), a);
            }
        }
    }
}

void hline(Picture &pic, int x, int y, int w, std::uint32_t color) {
    for (int i = 0; i < w; ++i) blend_pixel(pic, x + i, y, color);
}

void vline(Picture &pic, int x, int y, int h, std::uint32_t color) {
    for (int i = 0; i < h; ++i) blend_pixel(pic, x, y + i, color);
}

void draw_glass_panel(Picture &pic, int x, int y, int w, int h, float r, const ThemePalette &th) {
    fill_vgradient_rounded_rect(pic, x, y, w, h, r, th.panel_top, th.panel_bot);
    stroke_rounded_rect(pic, x, y, w, h, r, th.border, th.border, 1.2f);
    hline(pic, x + static_cast<int>(r), y + 1, std::max(0, w - static_cast<int>(r) * 2), th.sheen);
}

void draw_active_pill(Picture &pic, int x, int y, int w, int h, float r, const ThemePalette &th) {
    fill_hgradient_rounded_rect(pic, x, y, w, h, r, th.pill_bg_l, th.pill_bg_r);
    stroke_rounded_rect(pic, x, y, w, h, r, th.pill_border_l, th.pill_border_r, 1.5f);
}

// --- Smooth anti-aliased Segoe UI font (Win32 GDI glyph cache, 5x8 fallback elsewhere) ---
#ifdef _WIN32
struct Glyph {
    int w = 0, h = 0, advance = 0;
    std::vector<std::uint8_t> alpha;
};

struct FontCache {
    std::unordered_map<std::uint64_t, Glyph> glyphs;
    HDC hdc = nullptr;
    HBITMAP bmp = nullptr;
    void *bits = nullptr;
    int bw = 64, bh = 64;
    std::unordered_map<std::uint32_t, HFONT> fonts;

    FontCache() {
        HDC screen = GetDC(nullptr);
        hdc = CreateCompatibleDC(screen);
        ReleaseDC(nullptr, screen);
        BITMAPINFO bi{};
        bi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bi.bmiHeader.biWidth = bw;
        bi.bmiHeader.biHeight = -bh;
        bi.bmiHeader.biPlanes = 1;
        bi.bmiHeader.biBitCount = 32;
        bi.bmiHeader.biCompression = BI_RGB;
        bmp = CreateDIBSection(hdc, &bi, DIB_RGB_COLORS, &bits, nullptr, 0);
        SelectObject(hdc, bmp);
        SetBkMode(hdc, OPAQUE);
        SetBkColor(hdc, RGB(0, 0, 0));
        SetTextColor(hdc, RGB(255, 255, 255));
    }
    ~FontCache() {
        for (auto &kv : fonts) DeleteObject(kv.second);
        if (bmp) DeleteObject(bmp);
        if (hdc) DeleteDC(hdc);
    }
    HFONT get_font(int size_px, bool bold) {
        const std::uint32_t key = (static_cast<std::uint32_t>(size_px) << 1) | (bold ? 1u : 0u);
        auto it = fonts.find(key);
        if (it != fonts.end()) return it->second;
        HFONT f = CreateFontA(-size_px, 0, 0, 0, bold ? FW_SEMIBOLD : FW_NORMAL, FALSE, FALSE, FALSE,
                              DEFAULT_CHARSET, OUT_DEFAULT_PRECIS, CLIP_DEFAULT_PRECIS, ANTIALIASED_QUALITY,
                              DEFAULT_PITCH | FF_SWISS, "Segoe UI");
        fonts[key] = f;
        return f;
    }
    const Glyph &get(int size_px, bool bold, char ch) {
        const std::uint64_t key = (static_cast<std::uint64_t>(size_px) << 16) | (bold ? 0x100u : 0u) | static_cast<unsigned char>(ch);
        auto it = glyphs.find(key);
        if (it != glyphs.end()) return it->second;
        Glyph g;
        HFONT f = get_font(size_px, bold);
        SelectObject(hdc, f);
        SIZE sz{};
        const char s[2] = {ch, '\0'};
        GetTextExtentPoint32A(hdc, s, 1, &sz);
        g.advance = std::max(1, static_cast<int>(sz.cx));
        g.w = std::min(bw, g.advance + 2);
        g.h = std::min(bh, std::max(1, static_cast<int>(sz.cy)));
        std::memset(bits, 0, static_cast<std::size_t>(bw) * bh * 4);
        TextOutA(hdc, 0, 0, s, 1);
        GdiFlush();
        g.alpha.resize(static_cast<std::size_t>(g.w) * g.h);
        const auto *src = static_cast<const std::uint32_t *>(bits);
        for (int y = 0; y < g.h; ++y) {
            for (int x = 0; x < g.w; ++x) {
                const std::uint32_t p = src[static_cast<std::size_t>(y) * bw + x];
                g.alpha[static_cast<std::size_t>(y) * g.w + x] = static_cast<std::uint8_t>(p & 0xFFu);
            }
        }
        return glyphs.emplace(key, std::move(g)).first->second;
    }
};

FontCache &font_cache() {
    static FontCache fc;
    return fc;
}

int text_width_px(const std::string &s, int size_px, bool bold = false) {
    auto &fc = font_cache();
    int w = 0;
    for (char ch : s) {
        if (static_cast<unsigned char>(ch) < 32) continue;
        w += fc.get(size_px, bold, ch).advance;
    }
    return w;
}

void draw_text_px(Picture &pic, int x, int y, const std::string &s, int size_px, std::uint32_t color, bool bold = false) {
    auto &fc = font_cache();
    int cx = x;
    for (char ch : s) {
        if (static_cast<unsigned char>(ch) < 32) continue;
        const Glyph &g = fc.get(size_px, bold, ch);
        for (int gy = 0; gy < g.h; ++gy) {
            for (int gx = 0; gx < g.w; ++gx) {
                const std::uint8_t a = g.alpha[static_cast<std::size_t>(gy) * g.w + gx];
                if (a > 0) blend_pixel(pic, cx + gx, y + gy, color, static_cast<float>(a) / 255.0f);
            }
        }
        cx += g.advance;
    }
}
#else
int text_width_px(const std::string &s, int size_px, bool = false) {
    const int scale = std::max(1, size_px / 8);
    return static_cast<int>(s.size()) * 6 * scale;
}
void draw_text_px(Picture &pic, int x, int y, const std::string &s, int size_px, std::uint32_t color, bool = false) {
    const int scale = std::max(1, size_px / 8);
    overlay_font::draw_text(pic, x, y, s, color, scale);
}
#endif

std::string clip_text(const std::string &s, int max_w, int size_px, bool bold = false) {
    if (text_width_px(s, size_px, bold) <= max_w) return s;
    std::string out = s;
    while (!out.empty() && text_width_px(out + "...", size_px, bold) > max_w) out.pop_back();
    return out + "...";
}

void draw_keycap(Picture &pic, int x, int y, const std::string &label, int size_px, const ThemePalette &th) {
    const int tw = text_width_px(label, size_px, false);
    const int kw = tw + 12, kh = size_px + 6;
    fill_rounded_rect(pic, x, y, kw, kh, 4.0f, th.keycap_bg);
    stroke_rounded_rect(pic, x, y, kw, kh, 4.0f, th.keycap_border, th.keycap_border, 1.0f);
    draw_text_px(pic, x + 6, y + 2, label, size_px, th.keycap_text, false);
}

// --- Crisp 16x16 icons ---
void draw_icon(Picture &pic, int x, int y, Command cmd, std::uint32_t color) {
    auto px = [&](int dx, int dy, int w = 1, int h = 1) {
        for (int yy = 0; yy < h; ++yy)
            for (int xx = 0; xx < w; ++xx) blend_pixel(pic, x + dx + xx, y + dy + yy, color);
    };
    switch (cmd) {
    case Command::resume:
        for (int i = 0; i < 6; ++i) px(4 + i, 3 + i, 1, 10 - i * 2);
        break;
    case Command::save:
        px(7, 2, 2, 7); px(5, 7, 6, 1); px(6, 8, 4, 1); px(7, 9, 2, 1);
        px(2, 11, 12, 2); px(2, 9, 2, 2); px(12, 9, 2, 2);
        break;
    case Command::load:
        px(7, 4, 2, 7); px(5, 5, 6, 1); px(6, 4, 4, 1); px(7, 3, 2, 1);
        px(2, 11, 12, 2); px(2, 9, 2, 2); px(12, 9, 2, 2);
        break;
    case Command::look:
        stroke_rounded_rect(pic, x + 1, y + 2, 14, 12, 2.0f, color, color, 1.2f);
        px(4, 9, 3, 2); px(6, 7, 3, 4); px(9, 8, 3, 3); px(10, 5, 2, 2);
        break;
    case Command::scale:
    case Command::fullscreen:
        stroke_rounded_rect(pic, x + 1, y + 2, 14, 9, 1.5f, color, color, 1.2f);
        px(6, 11, 4, 2); px(4, 13, 8, 1);
        break;
    case Command::deinterlace:
        px(2, 3, 12, 1); px(2, 6, 12, 1); px(2, 9, 12, 1); px(2, 12, 12, 1);
        break;
    case Command::bilinear:
        stroke_rounded_rect(pic, x + 2, y + 2, 12, 12, 2.0f, color, color, 1.2f);
        px(7, 2, 2, 12); px(2, 7, 12, 2);
        break;
    case Command::trophies:
        px(4, 2, 8, 6); px(2, 3, 2, 3); px(12, 3, 2, 3);
        px(6, 8, 4, 2); px(7, 10, 2, 2); px(4, 12, 8, 2);
        break;
    case Command::keys:
        stroke_rounded_rect(pic, x + 1, y + 4, 14, 8, 2.0f, color, color, 1.2f);
        px(3, 6, 2, 1); px(6, 6, 2, 1); px(9, 6, 2, 1); px(12, 6, 1, 1);
        px(4, 9, 8, 1);
        break;
    case Command::change_keys:
    case Command::input_mode:
    case Command::controller_device:
        stroke_rounded_rect(pic, x + 1, y + 4, 14, 8, 3.0f, color, color, 1.2f);
        px(4, 7, 4, 1); px(5, 6, 1, 3); px(10, 6, 2, 1); px(11, 8, 2, 1);
        break;
    case Command::theme:
        stroke_rounded_rect(pic, x + 2, y + 2, 12, 12, 6.0f, color, color, 1.3f);
        px(6, 5, 2, 2); px(9, 7, 2, 2); px(6, 9, 2, 2);
        break;
    case Command::quit:
        stroke_rounded_rect(pic, x + 2, y + 2, 8, 12, 1.5f, color, color, 1.2f);
        px(7, 7, 7, 2); px(11, 5, 2, 6);
        break;
    default:
        stroke_rounded_rect(pic, x + 2, y + 2, 12, 12, 2.0f, color, color, 1.2f);
        break;
    }
}

void draw_cup_badge(Picture &pic, int x, int y, int sz, std::uint32_t color) {
    if (sz <= 0) return;
    const std::uint32_t shade_dark = lerp_color(color, rgba(20, 22, 28, 255), 0.45f);
    const std::uint32_t shade_hi = lerp_color(color, rgba(255, 255, 255, 255), 0.55f);
    auto metal = [&](float nx) {
        // nx in [-1, 1] across the cup width: specular highlight slightly left of center
        const float spec = std::exp(-std::pow((nx + 0.32f) / 0.38f, 2.0f));
        const float rim_dark = std::clamp((std::fabs(nx) - 0.55f) / 0.45f, 0.0f, 1.0f);
        std::uint32_t c = lerp_color(color, shade_hi, spec * 0.85f);
        return lerp_color(c, shade_dark, rim_dark * 0.65f);
    };
    const float fsz = static_cast<float>(sz);
    for (int py = 0; py < sz; ++py) {
        const float v = (py + 0.5f) / fsz;
        for (int px = 0; px < sz; ++px) {
            const float u = (px + 0.5f) / fsz - 0.5f;
            const float au = std::fabs(u);
            float cov = 0.0f;
            std::uint32_t c = color;

            // 1. Curved chalice bowl (v: 0.09..0.56)
            if (v >= 0.07f && v <= 0.57f) {
                const float t = std::clamp((v - 0.09f) / 0.47f, 0.0f, 1.0f);
                const float hw = 0.27f - 0.16f * std::pow(t, 1.65f);
                const float d = au - hw;
                if (d < 0.025f && v >= 0.085f && v <= 0.56f) {
                    const float a = std::clamp((0.025f - d) / 0.04f, 0.0f, 1.0f);
                    cov = std::max(cov, a);
                    c = metal(hw > 0.01f ? (u / hw) : 0.0f);
                }
            }
            // 2. Top rim lip (v: 0.06..0.125)
            if (v >= 0.055f && v <= 0.13f) {
                const float hw = 0.30f;
                const float d = au - hw;
                if (d < 0.025f) {
                    const float a = std::clamp((0.025f - d) / 0.04f, 0.0f, 1.0f);
                    if (a > cov * 0.9f) {
                        cov = std::max(cov, a);
                        c = lerp_color(metal(u / hw), shade_hi, 0.35f);
                    }
                }
            }
            // 3. Left & right C-handles (v: 0.14..0.44)
            if (v >= 0.12f && v <= 0.46f) {
                const float hx = au - 0.24f;
                const float hy = (v - 0.28f) * 1.15f;
                const float dist = std::sqrt(hx * hx + hy * hy);
                const float ring = std::fabs(dist - 0.145f);
                if (au >= 0.18f && ring < 0.048f) {
                    const float a = std::clamp((0.048f - ring) / 0.03f, 0.0f, 1.0f);
                    if (a > cov) {
                        cov = a;
                        c = lerp_color(color, shade_hi, u < 0.0f ? 0.25f : 0.05f);
                    }
                }
            }
            // 4. Stem & collar ring (v: 0.56..0.76)
            if (v >= 0.55f && v <= 0.77f) {
                const float collar = std::exp(-std::pow((v - 0.63f) / 0.04f, 2.0f));
                const float hw = 0.058f + 0.052f * collar + 0.035f * std::clamp((v - 0.68f) / 0.08f, 0.0f, 1.0f);
                const float d = au - hw;
                if (d < 0.025f) {
                    const float a = std::clamp((0.025f - d) / 0.04f, 0.0f, 1.0f);
                    if (a > cov) {
                        cov = a;
                        c = metal(hw > 0.01f ? (u / hw) : 0.0f);
                    }
                }
            }
            // 5. Tiered pedestal base (v: 0.76..0.94)
            if (v >= 0.755f && v <= 0.945f) {
                const float hw = (v < 0.835f) ? 0.21f : 0.29f;
                const float d = au - hw;
                if (d < 0.025f) {
                    const float a = std::clamp((0.025f - d) / 0.04f, 0.0f, 1.0f);
                    if (a > cov) {
                        cov = a;
                        c = lerp_color(metal(u / hw), shade_dark, (v >= 0.835f && v <= 0.86f) ? 0.35f : 0.10f);
                    }
                }
            }
            if (cov > 0.01f) blend_pixel(pic, x + px, y + py, c, cov);
        }
    }
}

std::uint32_t badge_color(const std::string &badge) {
    if (badge == "P" || badge == "platinum") return rgba(186, 224, 255, 255);
    if (badge == "G" || badge == "gold") return rgba(248, 204, 88, 255);
    if (badge == "S" || badge == "silver") return rgba(204, 214, 228, 255);
    return rgba(206, 134, 78, 255);
}

std::string grade_label(const std::string &badge) {
    if (badge == "P" || badge == "platinum") return "Platinum";
    if (badge == "G" || badge == "gold") return "Gold";
    if (badge == "S" || badge == "silver") return "Silver";
    return "Bronze";
}

void main_row_parts(int i, const Values &v, bool quit_armed, std::string &label, std::string &value, std::string &keycap) {
    label.clear(); value.clear(); keycap = kKeys[i];
    switch (kCommands[i]) {
    case Command::resume: label = "Resume"; break;
    case Command::save: label = "Quick Save"; break;
    case Command::load: label = "Quick Load"; break;
    case Command::look: label = "Picture Look"; value = "< " + v.look + " >"; keycap = "F2"; break;
    case Command::scale:
        label = "Resolution";
        value = v.scale_locked ? (std::to_string(v.scale_now) + "x") : ("< " + std::to_string(v.scale_next) + "x" + (v.scale_next == 4 ? " (4K)" : "") + " >");
        break;
    case Command::tex_pack:
        label = "Texture Pack";
        value = !v.tex_pack_loaded ? "none" : (v.tex_pack_on ? "< on >" : "< off >");
        break;
    case Command::sharp_2d: {
        static const char *const kN[] = {"soft", "sharp", "sharpest"};
        label = "Text & Menus";
        value = std::string("< ") + kN[std::clamp(v.sharp_next, 0, 2)] + " >";
        break;
    }
    case Command::deinterlace: {
        static const char *const kN[] = {"auto", "off", "blend"};
        label = "Deinterlace";
        value = std::string("< ") + kN[std::clamp(v.deinterlace, 0, 2)] + " >";
        break;
    }
    case Command::bilinear: {
        static const char *const kN[] = {"off", "smooth", "sharp"};
        label = "Bilinear Filter";
        value = std::string("< ") + kN[std::clamp(v.bilinear, 0, 2)] + " >";
        break;
    }
    case Command::overscan: {
        static const char *const kN[] = {"off", "3%", "5%", "7%", "10%"};
        label = "Overscan Crop";
        value = std::string("< ") + kN[std::clamp(v.overscan, 0, 4)] + " >";
        break;
    }
    case Command::widescreen:
        label = "Widescreen";
        value = v.widescreen_built ? "16:9 (built in)" : (v.widescreen ? "< 16:9 >" : "< 4:3 >");
        break;
    case Command::fullscreen:
        label = "Full Screen";
        value = v.fullscreen ? "on" : "off";
        break;
    case Command::theme:
        label = "Menu Theme";
        value = "< " + (v.menu_theme_name.empty() ? std::string("Dark") : v.menu_theme_name) + " >";
        break;
    case Command::trophies:
        label = v.trophies_available ? ("Trophies (" + std::to_string(v.trophies_unlocked) + "/" + std::to_string(v.trophies_total) + ")") : "Trophies";
        break;
    case Command::keys: label = "Show Keys"; break;
    case Command::change_keys: label = "Change Keys"; break;
    case Command::quit: label = quit_armed ? "Quit? (Enter to confirm)" : "Quit"; break;
    default: break;
    }
}

void draw_footer_pill(Picture &pic, int center_x, int y, const std::string &k1, const std::string &t1,
                      const std::string &k2, const std::string &t2, const ThemePalette &th,
                      int *r1 = nullptr, int *r2 = nullptr) {
    const int fs = 13;
    const bool has_second = !k2.empty() || !t2.empty();
    const int kw1 = text_width_px(k1, fs - 1) + 12;
    const int tw1 = text_width_px(t1, fs);
    const int kw2 = has_second ? (text_width_px(k2, fs - 1) + 12) : 0;
    const int tw2 = has_second ? text_width_px(t2, fs) : 0;
    const int pw = has_second ? (18 + kw1 + 6 + tw1 + 22 + kw2 + 6 + tw2 + 18) : (18 + kw1 + 6 + tw1 + 18);
    const int ph = 32;
    const int px = center_x - pw / 2;
    draw_glass_panel(pic, px, y, pw, ph, 10.0f, th);
    int cx = px + 18;
    const int x1 = px + 6;
    const int w1 = 12 + kw1 + 6 + tw1 + 8;
    draw_keycap(pic, cx, y + 6, k1, fs - 1, th);
    cx += kw1 + 6;
    draw_text_px(pic, cx, y + 7, t1, fs, th.text);
    if (r1) { r1[0] = pic.x + x1; r1[1] = pic.y + y; r1[2] = w1; r1[3] = ph; }
    if (has_second) {
        cx += tw1 + 22;
        const int x2 = cx - 8;
        const int w2 = 8 + kw2 + 6 + tw2 + 12;
        draw_keycap(pic, cx, y + 6, k2, fs - 1, th);
        cx += kw2 + 6;
        draw_text_px(pic, cx, y + 7, t2, fs, th.text);
        if (r2) { r2[0] = pic.x + x2; r2[1] = pic.y + y; r2[2] = w2; r2[3] = ph; }
    } else if (r2) {
        r2[0] = r2[1] = r2[2] = r2[3] = 0;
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

void Menu::stop_capture() { capture_ = CaptureState{}; }

bool Menu::tick_capture(std::uint32_t now_ms, bool &timed_out) {
    timed_out = false;
    if (!capturing()) return false;
    const std::int32_t rem_ms = static_cast<std::int32_t>(capture_.deadline_ms - now_ms);
    if (rem_ms <= 0) { stop_capture(); timed_out = true; return true; }
    const int sec = std::clamp((rem_ms + 999) / 1000, 1, 3);
    if (sec != capture_.last_shown_sec) { capture_.last_shown_sec = sec; return true; }
    return false;
}

bool Menu::is_in_capture_cell(int x, int y) const {
    return capturing() && cap_w_ > 0 && cap_h_ > 0 &&
           x >= cap_x_ && x < cap_x_ + cap_w_ && y >= cap_y_ && y < cap_y_ + cap_h_;
}

void Menu::defaults_popup_cancel() { defaults_popup_ = false; defaults_popup_choice_ = 1; }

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
    if (page_ == Page::keys && defaults_popup_) { defaults_popup_cancel(); return true; }
    if (page_ != Page::keys && page_ != Page::show_keys && page_ != Page::trophies) return false;
    page_ = Page::main;
    selected_ = main_selected_;
    stop_capture();
    defaults_popup_ = false;
    trophy_popup_open_ = false;
    trophy_popup_index_ = -1;
    return true;
}

const ThemePalette &theme_palette(int theme) {
    return palette(theme);
}

void draw_ui_text(Picture &pic, int x, int y, int px_size, bool bold, const std::string &text, std::uint32_t col, int max_w) {
    const std::string drawn = max_w > 0 ? clip_text(text, max_w, px_size, bold) : text;
    draw_text_px(pic, x, y, drawn, px_size, col, bold);
}

int measure_ui_text(int px_size, bool bold, const std::string &text) {
    return text_width_px(text, px_size, bold);
}

void draw_trophy_cup(Picture &pic, int x, int y, int size, std::uint32_t color) {
    draw_cup_badge(pic, x, y, size, color);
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
    selected_ = 0;
}

void Menu::move(int delta) {
    if (page_ == Page::show_keys) return;
    if (defaults_popup_) { defaults_popup_choice_ = (defaults_popup_choice_ + (delta != 0 ? 1 : 0)) % 2; return; }
    quit_armed_ = false;
    const int n = count();
    if (n <= 0) return;
    selected_ = (selected_ + delta % n + n) % n;
    if (page_ == Page::keys || page_ == Page::trophies) fit();
}

Command Menu::choose() {
    if (page_ == Page::show_keys) {
        back();
        return Command::none;
    }
    if (page_ == Page::trophies) {
        // Right-hand split pane already shows the selected trophy's full details live.
        if (selected_ < trophy_rows_) return Command::none;
        back();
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
        if (input_mode_ != 2 && selected_ == h + t) { defaults_popup_ = true; defaults_popup_choice_ = 1; return Command::none; }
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
        return Command::change_keys;
    }
    if (c == Command::keys) {
        main_selected_ = selected_;
        page_ = Page::show_keys;
        selected_ = 0;
        top_ = 0;
        return Command::none;
    }
    if (c == Command::trophies) {
        main_selected_ = selected_;
        page_ = Page::trophies;
        selected_ = 0;
        top_ = 0;
        trophy_popup_open_ = false;
        trophy_popup_index_ = -1;
        return Command::trophies;
    }
    if (c != Command::quit) { quit_armed_ = false; return c; }
    if (quit_armed_) return Command::quit;
    quit_armed_ = true;
    return Command::none;
}

Command Menu::side(int delta) {
    if (page_ == Page::trophies) return Command::none;
    if (page_ == Page::keys) {
        if (defaults_popup_) { if (delta != 0) defaults_popup_choice_ = (defaults_popup_choice_ + 1) % 2; return Command::none; }
        if (selected_ == 0) return Command::input_mode;
        if (input_mode_ == 1 && selected_ == 1) return Command::controller_device;
        if (key_row() >= 0 && delta != 0) {
            active_col_ = active_col_ == CaptureColumn::KeyboardMouse ? CaptureColumn::Controller : CaptureColumn::KeyboardMouse;
            return Command::none;
        }
        return Command::none;
    }
    const Command c = kCommands[selected_];
    return c == Command::look || c == Command::scale || c == Command::sharp_2d || c == Command::deinterlace ||
                   c == Command::bilinear || c == Command::overscan || c == Command::widescreen ||
                   c == Command::fullscreen || c == Command::theme || (c == Command::tex_pack && tex_pack_usable_)
               ? c
               : Command::none;
}

bool Menu::select_at(int x, int y) {
    if (page_ == Page::show_keys) return false;
    if (page_ == Page::trophies) {
        const int lx = x - entry_x_;
        if (lx < 0 || lx >= entry_w_) return false;
        if (y >= rows_y_ && y < rows_y_ + keys_shown_ * entry_h_) {
            const int row = top_ + (y - rows_y_) / entry_h_;
            if (row < trophy_rows_) { selected_ = row; return true; }
        }
        if (y >= footer_y_ && y < footer_y_ + entry_h_) { selected_ = trophy_rows_; return true; }
        return false;
    }
    if (page_ == Page::keys) {
        if (defaults_popup_) {
            const int hit = defaults_popup_hit(x, y);
            if (hit == 0 || hit == 1) { defaults_popup_choice_ = hit; return true; }
            return false;
        }
        const int h = header_rows(), t = table_rows();
        const int lx = x - entry_x_;
        if (lx < 0 || lx >= entry_w_) return false;
        if (y >= header_y_ && y < header_y_ + h * entry_h_) {
            selected_ = (y - header_y_) / entry_h_;
            return true;
        }
        if (t > 0 && y >= rows_y_ && y < rows_y_ + keys_shown_ * entry_h_) {
            const int row = top_ + (y - rows_y_) / entry_h_;
            if (row < t) {
                selected_ = h + row;
                if (x >= pad_col_x_ && x < pad_col_x_ + pad_col_w_) active_col_ = CaptureColumn::Controller;
                else if (x >= km_col_x_ && x < km_col_x_ + km_col_w_) active_col_ = CaptureColumn::KeyboardMouse;
                return true;
            }
        }
        if (input_mode_ != 2 && x >= footer_btn0_x_ && x < footer_btn0_x_ + footer_btn0_w_ &&
            y >= footer_btn0_y_ && y < footer_btn0_y_ + footer_btn0_h_) {
            selected_ = h + t;
            return true;
        }
        if (x >= footer_btn1_x_ && x < footer_btn1_x_ + footer_btn1_w_ &&
            y >= footer_btn1_y_ && y < footer_btn1_y_ + footer_btn1_h_) {
            selected_ = h + t + (input_mode_ == 2 ? 0 : 1);
            return true;
        }
        return false;
    }
    const int lx = x - entry_x_;
    if (lx < 0 || lx >= entry_w_) return false;
    for (int i = 0; i < kEntries; ++i) {
        if (y >= main_row_y_[i] && y < main_row_y_[i] + entry_h_) {
            selected_ = i;
            return true;
        }
    }
    return false;
}

int Menu::click_delta(int x, int /*y*/) const {
    if (page_ == Page::main) {
        if (selected_ >= 0 && selected_ < kEntries && main_val_w_[selected_] > 0) {
            if (x >= main_val_x_[selected_] - 6 && x < main_val_x_[selected_] + 18) return -1;
        }
    } else if (page_ == Page::keys) {
        if (selected_ >= 0 && selected_ < header_rows() && selected_ < 2 && header_val_w_[selected_] > 0) {
            if (x >= header_val_x_[selected_] - 6 && x < header_val_x_[selected_] + 18) return -1;
        }
    }
    return 1;
}

int Menu::footer_pill_hit(int x, int y) const {
    if (pill1_w_ > 0 && x >= pill1_x_ && x < pill1_x_ + pill1_w_ && y >= pill1_y_ && y < pill1_y_ + pill1_h_) return 1;
    if (pill2_w_ > 0 && x >= pill2_x_ && x < pill2_x_ + pill2_w_ && y >= pill2_y_ && y < pill2_y_ + pill2_h_) return 2;
    return 0;
}

void Menu::draw(int window_width, int window_height, const Values &values, Picture &out) {
    if (page_ == Page::keys) { draw_keys(window_width, window_height, values, out); return; }
    if (page_ == Page::show_keys) { draw_show_keys(window_width, window_height, values, out); return; }
    if (page_ == Page::trophies) { draw_trophies(window_width, window_height, values, out); return; }
    const ThemePalette &th = palette(values.menu_theme);
    const int panel_w = std::clamp(window_width - 80, 380, 440);
    const int row_h = 28;
    const int pad_x = 18;
    const int header_h = 52;
    const int gap_extra = 10;
    const int panel_h = header_h + kEntries * row_h + gap_extra * 2 + 16;
    const int total_h = panel_h + 44;

    out.width = panel_w;
    out.height = total_h;
    out.x = (window_width - panel_w) / 2;
    out.y = std::max(8, (window_height - total_h) / 2);
    out.rgba.assign(static_cast<std::size_t>(out.width) * out.height, 0u);

    draw_glass_panel(out, 0, 0, panel_w, panel_h, 14.0f, th);
    const std::string title = "QUICK MENU";
    const int tw = text_width_px(title, 20, true);
    draw_text_px(out, (panel_w - tw) / 2, 14, title, 20, th.title, true);
    hline(out, pad_x, header_h - 6, panel_w - pad_x * 2, th.divider);

    entry_x_ = out.x + pad_x;
    entry_y_ = out.y + header_h;
    entry_w_ = panel_w - pad_x * 2;
    entry_h_ = row_h;

    int ry = header_h;
    for (int i = 0; i < kEntries; ++i) {
        if (i == 3 || i == 13) {
            hline(out, pad_x + 4, ry + 4, panel_w - pad_x * 2 - 8, th.divider);
            ry += gap_extra;
        }
        main_row_y_[i] = out.y + ry;
        const bool sel = (i == selected_);
        if (sel) draw_active_pill(out, pad_x, ry + 1, panel_w - pad_x * 2, row_h - 2, 7.0f, th);
        const std::uint32_t fg = sel ? th.pill_text : th.text;
        const std::uint32_t dfg = sel ? th.pill_dim : th.dim;
        draw_icon(out, pad_x + 10, ry + (row_h - 16) / 2, kCommands[i], sel ? th.pill_text : (kCommands[i] == Command::trophies ? rgba(248, 202, 92, 255) : th.text));

        std::string label, val, keycap;
        main_row_parts(i, values, quit_armed_, label, val, keycap);
        draw_text_px(out, pad_x + 34, ry + 5, label, 14, fg, sel);
        if (!val.empty()) {
            const int vw = text_width_px(val, 13, false);
            const int vx = panel_w - pad_x - 10 - vw;
            main_val_x_[i] = (val.front() == '<') ? (out.x + vx) : 0;
            main_val_w_[i] = (val.front() == '<') ? vw : 0;
            draw_text_px(out, vx, ry + 6, val, 13, sel ? th.pill_text : dfg, false);
        } else {
            main_val_x_[i] = 0;
            main_val_w_[i] = 0;
            if (!keycap.empty()) {
                const int kw = text_width_px(keycap, 11, false) + 12;
                draw_keycap(out, panel_w - pad_x - 10 - kw, ry + 5, keycap, 11, th);
            }
        }
        ry += row_h;
    }

    int r1[4] = {}, r2[4] = {};
    draw_footer_pill(out, panel_w / 2, panel_h + 10, "Enter", "Select", "Esc", "Close", th, r1, r2);
    pill1_x_ = r1[0]; pill1_y_ = r1[1]; pill1_w_ = r1[2]; pill1_h_ = r1[3];
    pill2_x_ = r2[0]; pill2_y_ = r2[1]; pill2_w_ = r2[2]; pill2_h_ = r2[3];
}

void Menu::draw_keys(int window_width, int window_height, const Values &values, Picture &out) {
    const ThemePalette &th = palette(values.menu_theme);
    const int panel_w = std::clamp(window_width - 60, 560, 700);
    const int row_h = 30;
    const int pad_x = 20;
    const int h_rows = header_rows();
    const int t_rows = table_rows();
    const int shown = std::min(t_rows, kVisibleRows);
    keys_shown_ = shown;
    const int table_h = (t_rows > 0) ? (24 + shown * row_h) : 84;
    const int header_h = 54;
    const int panel_h = header_h + h_rows * (row_h + 4) + 12 + table_h + 14 + 42 + 16;
    const int total_h = panel_h + 44;

    out.width = panel_w;
    out.height = total_h;
    out.x = (window_width - panel_w) / 2;
    out.y = std::max(8, (window_height - total_h) / 2);
    out.rgba.assign(static_cast<std::size_t>(out.width) * out.height, 0u);

    draw_glass_panel(out, 0, 0, panel_w, panel_h, 14.0f, th);
    const std::string title = "CHANGE KEYS";
    draw_text_px(out, (panel_w - text_width_px(title, 20, true)) / 2, 14, title, 20, th.title, true);
    hline(out, pad_x, header_h - 6, panel_w - pad_x * 2, th.divider);

    entry_x_ = out.x + pad_x;
    entry_w_ = panel_w - pad_x * 2;
    entry_h_ = row_h;
    header_y_ = out.y + header_h;

    int ry = header_h;
    for (int i = 0; i < h_rows; ++i) {
        const bool sel = (selected_ == i);
        fill_rounded_rect(out, pad_x, ry, panel_w - pad_x * 2, row_h, 7.0f, th.card_bg);
        if (sel) draw_active_pill(out, pad_x, ry, panel_w - pad_x * 2, row_h, 7.0f, th);
        else stroke_rounded_rect(out, pad_x, ry, panel_w - pad_x * 2, row_h, 7.0f, th.card_border, th.card_border, 1.0f);
        draw_icon(out, pad_x + 10, ry + 7, i == 0 ? Command::input_mode : Command::controller_device, sel ? th.pill_text : th.text);
        const std::string lbl = i == 0 ? "Input Mode" : "Controller";
        const std::string val = i == 0 ? ("< " + (values.input_mode_name.empty() ? std::string("Keyboard + Mouse") : values.input_mode_name) + " >")
                                       : ("< " + (values.controller_label.empty() ? std::string("None detected") : values.controller_label) + " >");
        draw_text_px(out, pad_x + 34, ry + 6, lbl, 14, sel ? th.pill_text : th.text, sel);
        const int vw = text_width_px(val, 13);
        const int vx = panel_w - pad_x - 12 - vw;
        if (i < 2) {
            header_val_x_[i] = out.x + vx;
            header_val_w_[i] = vw;
        }
        draw_text_px(out, vx, ry + 6, val, 13, sel ? th.pill_text : th.dim);
        ry += row_h + 4;
    }
    ry += 10;

    const int col_act_x = pad_x + 10;
    const int col_km_x = pad_x + 210;
    const int col_km_w = 210;
    const int col_pad_x = col_km_x + col_km_w + 10;
    const int col_pad_w = panel_w - pad_x - col_pad_x;
    km_col_x_ = out.x + col_km_x; km_col_w_ = col_km_w;
    pad_col_x_ = out.x + col_pad_x; pad_col_w_ = col_pad_w;
    cap_x_ = cap_y_ = cap_w_ = cap_h_ = 0;

    if (input_mode_ == 2) {
        draw_glass_panel(out, pad_x, ry, panel_w - pad_x * 2, 74, 8.0f, th);
        draw_text_px(out, pad_x + 18, ry + 16, "Keyboard and Mouse are passed directly to the PS2 USB ports.", 14, th.text, true);
        draw_text_px(out, pad_x + 18, ry + 40, "Configure controls inside the game. Press F1 anytime to release cursor.", 13, th.dim);
        ry += 84;
    } else {
        draw_text_px(out, col_act_x, ry, "Action", 13, th.dim, true);
        draw_text_px(out, col_km_x + 8, ry, "Keyboard/Mouse", 13, th.dim, true);
        draw_text_px(out, col_pad_x + 8, ry, "Controller", 13, th.dim, true);
        ry += 22;
        hline(out, pad_x, ry - 2, panel_w - pad_x * 2, th.divider);
        rows_y_ = out.y + ry;
        for (int i = 0; i < shown; ++i) {
            const int ai = top_ + i;
            if (ai >= static_cast<int>(values.key_rows.size())) break;
            const auto &kr = values.key_rows[ai];
            const bool row_sel = (selected_ == h_rows + ai);
            if (row_sel) fill_rounded_rect(out, pad_x, ry + 1, panel_w - pad_x * 2, row_h - 2, 5.0f, th.card_bg);
            draw_text_px(out, col_act_x, ry + 6, kr.label, 13, th.text, row_sel);

            const bool cap_km = capturing() && capture_.row == ai && capture_.column == CaptureColumn::KeyboardMouse;
            const bool cap_pd = capturing() && capture_.row == ai && capture_.column == CaptureColumn::Controller;
            const std::string km_txt = cap_km ? ("Press input... (" + std::to_string(capture_.last_shown_sec) + ")") : kr.keys;
            const std::string pd_txt = cap_pd ? ("Press input... (" + std::to_string(capture_.last_shown_sec) + ")") : kr.pad;

            if (cap_km) {
                fill_rounded_rect(out, col_km_x, ry + 2, col_km_w - 6, row_h - 4, 6.0f, th.capture_bg);
                stroke_rounded_rect(out, col_km_x, ry + 2, col_km_w - 6, row_h - 4, 6.0f, th.capture_border, th.capture_border, 1.3f);
                cap_x_ = out.x + col_km_x; cap_y_ = out.y + ry + 2; cap_w_ = col_km_w - 6; cap_h_ = row_h - 4;
            } else if (row_sel && active_col_ == CaptureColumn::KeyboardMouse) {
                draw_active_pill(out, col_km_x, ry + 2, col_km_w - 6, row_h - 4, 6.0f, th);
            }
            draw_text_px(out, col_km_x + 8, ry + 6, clip_text(km_txt, col_km_w - 22, 13), 13, cap_km ? th.capture_text : th.text, cap_km);

            if (cap_pd) {
                fill_rounded_rect(out, col_pad_x, ry + 2, col_pad_w - 6, row_h - 4, 6.0f, th.capture_bg);
                stroke_rounded_rect(out, col_pad_x, ry + 2, col_pad_w - 6, row_h - 4, 6.0f, th.capture_border, th.capture_border, 1.3f);
                cap_x_ = out.x + col_pad_x; cap_y_ = out.y + ry + 2; cap_w_ = col_pad_w - 6; cap_h_ = row_h - 4;
            } else if (row_sel && active_col_ == CaptureColumn::Controller) {
                draw_active_pill(out, col_pad_x, ry + 2, col_pad_w - 6, row_h - 4, 6.0f, th);
            }
            draw_text_px(out, col_pad_x + 8, ry + 6, clip_text(pd_txt, col_pad_w - 22, 13), 13, cap_pd ? th.capture_text : th.text, cap_pd);

            hline(out, pad_x, ry + row_h - 1, panel_w - pad_x * 2, th.divider);
            ry += row_h;
        }
    }

    ry += 12;
    footer_y_ = out.y + ry;
    const int btn_h = 32;
    if (input_mode_ != 2) {
        const bool sel_def = (selected_ == h_rows + t_rows);
        const bool sel_back = (selected_ == h_rows + t_rows + 1);
        const int bx = panel_w / 2 - 140;
        footer_btn0_x_ = out.x + bx; footer_btn0_y_ = out.y + ry; footer_btn0_w_ = 160; footer_btn0_h_ = btn_h;
        if (sel_def) draw_active_pill(out, bx, ry, 160, btn_h, 7.0f, th);
        else { fill_rounded_rect(out, bx, ry, 160, btn_h, 7.0f, th.card_bg); stroke_rounded_rect(out, bx, ry, 160, btn_h, 7.0f, th.card_border, th.card_border, 1.0f); }
        draw_text_px(out, bx + (160 - text_width_px("Restore Defaults", 13, true)) / 2, ry + 7, "Restore Defaults", 13, sel_def ? th.pill_text : th.text, true);

        const int bx2 = bx + 174;
        footer_btn1_x_ = out.x + bx2; footer_btn1_y_ = out.y + ry; footer_btn1_w_ = 100; footer_btn1_h_ = btn_h;
        if (sel_back) draw_active_pill(out, bx2, ry, 100, btn_h, 7.0f, th);
        else { fill_rounded_rect(out, bx2, ry, 100, btn_h, 7.0f, th.card_bg); stroke_rounded_rect(out, bx2, ry, 100, btn_h, 7.0f, th.card_border, th.card_border, 1.0f); }
        draw_text_px(out, bx2 + (100 - text_width_px("Back", 13, true)) / 2, ry + 7, "Back", 13, sel_back ? th.pill_text : th.text, true);
    } else {
        footer_btn0_x_ = footer_btn0_y_ = footer_btn0_w_ = footer_btn0_h_ = 0;
        const int bx2 = panel_w / 2 - 50;
        footer_btn1_x_ = out.x + bx2; footer_btn1_y_ = out.y + ry; footer_btn1_w_ = 100; footer_btn1_h_ = btn_h;
        draw_active_pill(out, bx2, ry, 100, btn_h, 7.0f, th);
        draw_text_px(out, bx2 + (100 - text_width_px("Back", 13, true)) / 2, ry + 7, "Back", 13, th.pill_text, true);
    }

    int r1[4] = {}, r2[4] = {};
    draw_footer_pill(out, panel_w / 2, panel_h + 10, "Enter", "Assign", "Esc", "Back", th, r1, r2);
    pill1_x_ = r1[0]; pill1_y_ = r1[1]; pill1_w_ = r1[2]; pill1_h_ = r1[3];
    pill2_x_ = r2[0]; pill2_y_ = r2[1]; pill2_w_ = r2[2]; pill2_h_ = r2[3];

    if (defaults_popup_) {
        fill_rounded_rect(out, 0, 0, panel_w, panel_h, 14.0f, th.scrim);
        const int pw = 380, ph = 152;
        const int px = (panel_w - pw) / 2, py = (panel_h - ph) / 2;
        fill_vgradient_rounded_rect(out, px, py, pw, ph, 12.0f, th.popup_top, th.popup_bot);
        stroke_rounded_rect(out, px, py, pw, ph, 12.0f, th.popup_border, th.popup_border, 1.5f);
        const std::string ht = "Restore Defaults";
        draw_text_px(out, px + (pw - text_width_px(ht, 17, true)) / 2, py + 20, ht, 17, th.title, true);
        const std::string bt = "Restore default bindings? Are you sure?";
        draw_text_px(out, px + (pw - text_width_px(bt, 13)) / 2, py + 58, bt, 13, th.text);
        const int bw = 110, bh = 32, by = py + 100;
        popup_yes_x_ = out.x + px + 68; popup_yes_y_ = out.y + by; popup_yes_w_ = bw; popup_yes_h_ = bh;
        popup_cancel_x_ = out.x + px + pw - 68 - bw; popup_cancel_y_ = out.y + by; popup_cancel_w_ = bw; popup_cancel_h_ = bh;
        if (defaults_popup_choice_ == 0) draw_active_pill(out, px + 68, by, bw, bh, 7.0f, th);
        else { fill_rounded_rect(out, px + 68, by, bw, bh, 7.0f, th.card_bg); stroke_rounded_rect(out, px + 68, by, bw, bh, 7.0f, th.card_border, th.card_border, 1.0f); }
        draw_text_px(out, px + 68 + (bw - text_width_px("Yes", 13, true)) / 2, by + 7, "Yes", 13, defaults_popup_choice_ == 0 ? th.pill_text : th.text, true);
        if (defaults_popup_choice_ == 1) draw_active_pill(out, px + pw - 68 - bw, by, bw, bh, 7.0f, th);
        else { fill_rounded_rect(out, px + pw - 68 - bw, by, bw, bh, 7.0f, th.card_bg); stroke_rounded_rect(out, px + pw - 68 - bw, by, bw, bh, 7.0f, th.card_border, th.card_border, 1.0f); }
        draw_text_px(out, px + pw - 68 - bw + (bw - text_width_px("Cancel", 13, true)) / 2, by + 7, "Cancel", 13, defaults_popup_choice_ == 1 ? th.pill_text : th.text, true);
    }
}

void Menu::draw_show_keys(int window_width, int window_height, const Values &values, Picture &out) {
    const ThemePalette &th = palette(values.menu_theme);
    const int panel_w = std::clamp(window_width - 48, 680, 780);
    const int panel_h = 430;
    const int total_h = panel_h + 44;
    const int pad_x = 24;

    out.width = panel_w;
    out.height = total_h;
    out.x = (window_width - panel_w) / 2;
    out.y = std::max(8, (window_height - total_h) / 2);
    out.rgba.assign(static_cast<std::size_t>(out.width) * out.height, 0u);

    draw_glass_panel(out, 0, 0, panel_w, panel_h, 14.0f, th);
    const std::string title = "SHOW KEYS";
    draw_text_px(out, (panel_w - text_width_px(title, 20, true)) / 2, 14, title, 20, th.title, true);

    std::string sub;
    if (values.input_mode == 1) {
        sub = "CONTROLS REFERENCE  -  " + (values.controller_label.empty() ? std::string("CONTROLLER") : values.controller_label);
    } else if (values.input_mode == 2) {
        sub = "CONTROLS REFERENCE  -  K+M PASSTHROUGH";
    } else {
        sub = "CONTROLS REFERENCE  -  KEYBOARD + MOUSE";
    }
    sub = clip_text(sub, panel_w - pad_x * 2, 11, false);
    draw_text_px(out, (panel_w - text_width_px(sub, 11, false)) / 2, 38, sub, 11, th.dim, false);
    hline(out, pad_x, 56, panel_w - pad_x * 2, th.divider);

    auto draw_bind_row = [&](int x, int y, const std::string &key, const std::string &label, int max_key_w = 112) {
        const std::string k = clip_text(key.empty() ? std::string("None") : key, max_key_w, 11, false);
        const int kw = text_width_px(k, 11, false) + 12;
        draw_keycap(out, x, y, k, 11, th);
        draw_text_px(out, x + kw + 8, y + 2, label, 13, th.text, false);
    };

    if (values.input_mode == 2) {
        const int card_w = panel_w - pad_x * 2 - 40;
        const int card_x = (panel_w - card_w) / 2;
        draw_glass_panel(out, card_x, 82, card_w, 86, 10.0f, th);
        const std::string m1 = "Keyboard and Mouse are passed directly to the PS2 USB ports.";
        const std::string m2 = "Configure controls inside the game. Press F1 anytime to release cursor.";
        draw_text_px(out, (panel_w - text_width_px(m1, 14, true)) / 2, 102, m1, 14, th.text, true);
        draw_text_px(out, (panel_w - text_width_px(m2, 13, false)) / 2, 130, m2, 13, th.dim, false);

        const int fx = (panel_w - 180) / 2;
        int fy = 196;
        draw_text_px(out, fx, fy, "Fast Shortcuts", 13, th.title, true);
        fy += 26;
        draw_bind_row(fx, fy, "F1",  "Quick Menu");   fy += 28;
        draw_bind_row(fx, fy, "F2",  "Picture Look"); fy += 28;
        draw_bind_row(fx, fy, "F5",  "Quick Save");   fy += 28;
        draw_bind_row(fx, fy, "F8",  "Quick Load");   fy += 28;
        draw_bind_row(fx, fy, "F11", "Full Screen");
    } else {
        const bool use_pad = (values.input_mode == 1);
        auto find_bind = [&](const std::string &needle, const char *fallback) -> std::string {
            for (const auto &r : values.key_rows) {
                if (r.label.find(needle) != std::string::npos) {
                    const std::string &src = use_pad ? r.pad : r.keys;
                    return src.empty() ? std::string("None") : src;
                }
            }
            return fallback;
        };

        const int col_gap = 20;
        const int col_w = (panel_w - pad_x * 2 - col_gap * 2) / 3;
        const int c1x = pad_x;
        const int c2x = c1x + col_w + col_gap;
        const int c3x = c2x + col_w + col_gap;

        auto draw_cluster = [&](int cx, int top_y, const std::string &up, const std::string &left,
                                const std::string &down, const std::string &right, const std::string &caption) {
            const std::string ku = clip_text(up, 52, 11, false);
            const std::string kl = clip_text(left, 52, 11, false);
            const std::string kd = clip_text(down, 52, 11, false);
            const std::string kr = clip_text(right, 52, 11, false);
            const int wu = text_width_px(ku, 11, false) + 12;
            const int wl = text_width_px(kl, 11, false) + 12;
            const int wd = text_width_px(kd, 11, false) + 12;
            const int wr = text_width_px(kr, 11, false) + 12;
            const int mid_x = cx + col_w / 2;
            draw_keycap(out, mid_x - wu / 2, top_y, ku, 11, th);
            const int row2_w = wl + 6 + wd + 6 + wr;
            int rx = mid_x - row2_w / 2;
            draw_keycap(out, rx, top_y + 26, kl, 11, th); rx += wl + 6;
            draw_keycap(out, rx, top_y + 26, kd, 11, th); rx += wd + 6;
            draw_keycap(out, rx, top_y + 26, kr, 11, th);
            const int cw = text_width_px(caption, 11, false);
            draw_text_px(out, mid_x - cw / 2, top_y + 54, caption, 11, th.dim, false);
        };

        // Column 1: Movement (Left Stick) + Modifiers & System
        const std::string h1 = "Movement";
        draw_text_px(out, c1x + (col_w - text_width_px(h1, 13, true)) / 2, 72, h1, 13, th.title, true);
        draw_cluster(c1x, 96,
                     find_bind("Left stick Up", use_pad ? "LStick Up" : "W"),
                     find_bind("Left stick Left", use_pad ? "LStick Left" : "A"),
                     find_bind("Left stick Down", use_pad ? "LStick Down" : "S"),
                     find_bind("Left stick Right", use_pad ? "LStick Right" : "D"),
                     "Move Character / Left Stick");

        const int bottom_y = 212;
        const int c1b = c1x + 36;
        const int c2b = c2x + 36;

        int y1 = bottom_y;
        draw_text_px(out, c1b, y1, "Modifiers & System", 13, th.title, true);
        y1 += 24;
        draw_bind_row(c1b, y1, find_bind("L1", use_pad ? "LB" : "LShift"), "L1");     y1 += 27;
        draw_bind_row(c1b, y1, find_bind("R1", use_pad ? "RB" : "F"),      "R1");     y1 += 27;
        draw_bind_row(c1b, y1, find_bind("L2", use_pad ? "LT" : "Q"),      "L2");     y1 += 27;
        draw_bind_row(c1b, y1, find_bind("R2", use_pad ? "RT" : "R"),      "R2");     y1 += 27;
        draw_bind_row(c1b, y1, find_bind("Start", use_pad ? "Start" : "Esc"), "Start"); y1 += 27;
        draw_bind_row(c1b, y1, find_bind("Select", use_pad ? "Back" : "Tab"), "Select");

        // Column 2: Camera (Right Stick) + D-Pad & Sticks
        const std::string h2 = "Camera";
        draw_text_px(out, c2x + (col_w - text_width_px(h2, 13, true)) / 2, 72, h2, 13, th.title, true);
        draw_cluster(c2x, 96,
                     find_bind("Right stick Up", use_pad ? "RStick Up" : "None"),
                     find_bind("Right stick Left", use_pad ? "RStick Left" : "None"),
                     find_bind("Right stick Down", use_pad ? "RStick Down" : "None"),
                     find_bind("Right stick Right", use_pad ? "RStick Right" : "None"),
                     "Move Camera / Right Stick");

        int y2 = bottom_y;
        draw_text_px(out, c2b, y2, "D-Pad & Sticks", 13, th.title, true);
        y2 += 24;
        draw_bind_row(c2b, y2, find_bind("D-pad Up", use_pad ? "D-Pad Up" : "Up"),       "D-Pad Up");    y2 += 27;
        draw_bind_row(c2b, y2, find_bind("D-pad Down", use_pad ? "D-Pad Down" : "Down"), "D-Pad Down");  y2 += 27;
        draw_bind_row(c2b, y2, find_bind("D-pad Left", use_pad ? "D-Pad Left" : "Left"), "D-Pad Left");  y2 += 27;
        draw_bind_row(c2b, y2, find_bind("D-pad Right", use_pad ? "D-Pad Right" : "Right"), "D-Pad Right"); y2 += 27;
        draw_bind_row(c2b, y2, find_bind("L3", use_pad ? "L3" : "X"),                    "L3");          y2 += 27;
        draw_bind_row(c2b, y2, find_bind("R3", use_pad ? "R3" : "C"),                    "R3");

        // Column 3: Actions + Fast Shortcuts
        int y3 = 72;
        draw_text_px(out, c3x, y3, "Actions", 13, th.title, true);
        y3 += 24;
        draw_bind_row(c3x, y3, find_bind("Cross", use_pad ? "A" : "Space"),       "Cross");    y3 += 27;
        draw_bind_row(c3x, y3, find_bind("Square", use_pad ? "X" : "LMouse"),     "Square");   y3 += 27;
        draw_bind_row(c3x, y3, find_bind("Triangle", use_pad ? "Y" : "RMouse"),   "Triangle"); y3 += 27;
        draw_bind_row(c3x, y3, find_bind("Circle", use_pad ? "B" : "E"),          "Circle");

        y3 = bottom_y;
        draw_text_px(out, c3x, y3, "Fast Shortcuts", 13, th.title, true);
        y3 += 24;
        draw_bind_row(c3x, y3, "F1",  "Quick Menu");   y3 += 27;
        draw_bind_row(c3x, y3, "F2",  "Picture Look"); y3 += 27;
        draw_bind_row(c3x, y3, "F5",  "Quick Save");   y3 += 27;
        draw_bind_row(c3x, y3, "F8",  "Quick Load");   y3 += 27;
        draw_bind_row(c3x, y3, "F11", "Full Screen");
    }

    int r1[4] = {};
    draw_footer_pill(out, panel_w / 2, panel_h + 10, "Esc", "Back to Menu", "", "", th, r1, nullptr);
    pill1_x_ = pill1_y_ = pill1_w_ = pill1_h_ = 0;
    pill2_x_ = r1[0]; pill2_y_ = r1[1]; pill2_w_ = r1[2]; pill2_h_ = r1[3];
}

void Menu::draw_trophies(int window_width, int window_height, const Values &values, Picture &out) {
    const ThemePalette &th = palette(values.menu_theme);
    const int panel_w = std::clamp(window_width - 60, 620, 740);
    const int panel_h = 440;
    const int total_h = panel_h + 44;
    const int pad_x = 20;

    out.width = panel_w;
    out.height = total_h;
    out.x = (window_width - panel_w) / 2;
    out.y = std::max(8, (window_height - total_h) / 2);
    out.rgba.assign(static_cast<std::size_t>(out.width) * out.height, 0u);

    draw_glass_panel(out, 0, 0, panel_w, panel_h, 14.0f, th);
    const std::string title = "TROPHIES";
    draw_text_px(out, (panel_w - text_width_px(title, 20, true)) / 2, 14, title, 20, th.title, true);
    hline(out, pad_x, 48, panel_w - pad_x * 2, th.divider);

    const std::string prog = std::to_string(values.trophies_unlocked) + " / " + std::to_string(values.trophies_total) + " Unlocked";
    draw_text_px(out, pad_x, 58, prog, 13, th.text, true);
    const int bar_w = panel_w - pad_x * 2;
    fill_rounded_rect(out, pad_x, 80, bar_w, 6, 3.0f, th.prog_track);
    if (values.trophies_total > 0 && values.trophies_unlocked > 0) {
        const int fw = std::max(6, bar_w * values.trophies_unlocked / values.trophies_total);
        fill_hgradient_rounded_rect(out, pad_x, 80, fw, 6, 3.0f, th.prog_fill_l, th.prog_fill_r);
    }

    const int left_w = (panel_w - pad_x * 2 - 18) * 52 / 100;
    const int right_x = pad_x + left_w + 18;
    const int right_w = panel_w - pad_x - right_x;
    const int card_h = 52;
    const int gap = 8;
    const int list_y = 102;
    const int shown = std::min(static_cast<int>(values.trophy_rows.size()), 5);
    keys_shown_ = shown;
    entry_x_ = out.x + pad_x;
    entry_w_ = left_w;
    entry_h_ = card_h + gap;
    rows_y_ = out.y + list_y;
    footer_y_ = out.y + panel_h - 46;

    int cy = list_y;
    for (int i = 0; i < shown; ++i) {
        const int idx = top_ + i;
        if (idx >= static_cast<int>(values.trophy_rows.size())) break;
        const auto &tr = values.trophy_rows[idx];
        const bool sel = (selected_ == idx);
        fill_rounded_rect(out, pad_x, cy, left_w, card_h, 8.0f, sel ? th.pill_bg_l : th.card_bg);
        stroke_rounded_rect(out, pad_x, cy, left_w, card_h, 8.0f, sel ? th.pill_border_l : th.card_border, sel ? th.pill_border_r : th.card_border, sel ? 1.5f : 1.0f);
        draw_cup_badge(out, pad_x + 12, cy + 12, 26, tr.unlocked ? badge_color(tr.badge) : th.dim);
        draw_text_px(out, pad_x + 48, cy + 9, clip_text(tr.title, left_w - 62, 13, true), 13, sel ? th.pill_text : th.text, true);
        draw_text_px(out, pad_x + 48, cy + 28, tr.unlocked ? "Unlocked" : "Locked", 12, sel ? th.pill_dim : th.dim);
        cy += card_h + gap;
    }

    // Right column: live detail preview card
    const int det_h = panel_h - list_y - 22;
    fill_rounded_rect(out, right_x, list_y, right_w, det_h, 10.0f, th.card_bg);
    stroke_rounded_rect(out, right_x, list_y, right_w, det_h, 10.0f, th.card_border, th.card_border, 1.0f);
    const int sel_idx = (selected_ < static_cast<int>(values.trophy_rows.size())) ? selected_ : 0;
    if (sel_idx >= 0 && sel_idx < static_cast<int>(values.trophy_rows.size())) {
        const auto &tr = values.trophy_rows[sel_idx];
        const int icon_sz = 92;
        const int ix = right_x + (right_w - icon_sz) / 2;
        const int iy = list_y + 26;
        std::vector<std::uint32_t> icon;
        if (trophy_toast::load_icon_rgba(tr.id, tr.unlocked, static_cast<unsigned>(icon_sz), icon) && icon.size() == static_cast<std::size_t>(icon_sz) * icon_sz) {
            for (int py = 0; py < icon_sz; ++py)
                for (int px = 0; px < icon_sz; ++px) blend_pixel(out, ix + px, iy + py, icon[static_cast<std::size_t>(py) * icon_sz + px]);
        } else {
            draw_cup_badge(out, ix + 14, iy + 8, 64, tr.unlocked ? badge_color(tr.badge) : th.dim);
        }
        const int ty = iy + icon_sz + 14;
        const std::string tstr = clip_text(tr.title, right_w - 28, 15, true);
        draw_text_px(out, right_x + (right_w - text_width_px(tstr, 15, true)) / 2, ty, tstr, 15, th.title, true);
        const std::string gstr = grade_label(tr.badge) + (tr.unlocked ? "  -  Unlocked" : "  -  Locked");
        draw_text_px(out, right_x + (right_w - text_width_px(gstr, 12)) / 2, ty + 24, gstr, 12, tr.unlocked ? badge_color(tr.badge) : th.dim);
        // Wrap description
        std::string rem = tr.desc;
        int dy = ty + 52;
        for (int line = 0; line < 4 && !rem.empty(); ++line) {
            std::string cur = rem;
            while (text_width_px(cur, 12) > right_w - 32 && cur.find(' ') != std::string::npos) {
                const auto sp = cur.rfind(' ');
                cur = cur.substr(0, sp);
            }
            if (cur.empty()) break;
            draw_text_px(out, right_x + (right_w - text_width_px(cur, 12)) / 2, dy, cur, 12, th.text);
            dy += 18;
            if (cur.size() >= rem.size()) break;
            rem = rem.substr(cur.size());
            while (!rem.empty() && rem[0] == ' ') rem.erase(rem.begin());
        }
    }

    int r2[4] = {};
    draw_footer_pill(out, panel_w / 2, panel_h + 10, "Up/Down", "Browse", "Esc", "Back", th, nullptr, r2);
    pill1_x_ = pill1_y_ = pill1_w_ = pill1_h_ = 0;
    pill2_x_ = r2[0]; pill2_y_ = r2[1]; pill2_w_ = r2[2]; pill2_h_ = r2[3];
}

void Menu::draw_note(int window_width, int window_height, const std::string &text, Picture &out) {
    (void)window_height;
    const ThemePalette &th = palette(0);
    const int tw = text_width_px(text, 13, true);
    out.width = tw + 28;
    out.height = 30;
    out.x = (window_width - out.width) / 2;
    out.y = 14;
    out.rgba.assign(static_cast<std::size_t>(out.width) * out.height, 0u);
    draw_glass_panel(out, 0, 0, out.width, out.height, 10.0f, th);
    draw_text_px(out, 14, 6, text, 13, th.text, true);
}

}  // namespace quickmenu
