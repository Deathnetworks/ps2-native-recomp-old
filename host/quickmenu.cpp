#include "quickmenu.hpp"
#include "overlay_font.hpp"
#include "trophy_toast.hpp"

#include <algorithm>
#include <cstring>

namespace quickmenu {
namespace {

constexpr int kEntries = 17;
constexpr Command kCommands[kEntries] = {
    Command::resume,      Command::save,        Command::load,      Command::look,        Command::scale,
    Command::tex_pack,    Command::sharp_2d,    Command::deinterlace, Command::bilinear,  Command::overscan,
    Command::widescreen,  Command::fullscreen,  Command::theme,     Command::trophies,    Command::keys,
    Command::change_keys, Command::quit};
// the program's key for the same thing, shown as a keycap badge at the right end of the entry
constexpr const char *kKeys[kEntries] = {"F1", "F5", "F8", "F2", "", "", "", "", "", "", "", "F11", "", "", "", "", ""};
constexpr int kVisibleRows = 10;  // lines of the binding/trophies table shown at once; the table scrolls
constexpr int kKeysPageChars = 64;

constexpr std::uint32_t rgba(int r, int g, int b, int a) {
    return static_cast<std::uint32_t>(r) | static_cast<std::uint32_t>(g) << 8 | static_cast<std::uint32_t>(b) << 16 |
           static_cast<std::uint32_t>(a) << 24;
}

struct ThemePalette {
    std::uint32_t panel_top;
    std::uint32_t panel_bot;
    std::uint32_t border;
    std::uint32_t sheen;
    std::uint32_t divider;
    std::uint32_t title;
    std::uint32_t text;
    std::uint32_t dim;
    std::uint32_t pill_bg;
    std::uint32_t pill_border;
    std::uint32_t pill_accent;
    std::uint32_t pill_text;
    std::uint32_t pill_dim;
    std::uint32_t keycap_bg;
    std::uint32_t keycap_border;
    std::uint32_t keycap_text;
    std::uint32_t row_hover;
    std::uint32_t capture_bg;
    std::uint32_t capture_border;
    std::uint32_t capture_text;
    std::uint32_t scrim;
    std::uint32_t popup_top;
    std::uint32_t popup_bot;
    std::uint32_t popup_border;
    std::uint32_t prog_track;
    std::uint32_t prog_fill;
};

constexpr ThemePalette kThemes[11] = {
    // 0: Dark (Theme A — PlayStation Glass: Frosted Obsidian + Sapphire Blue & Warm Gold)
    {
        rgba(14, 18, 28, 228),   rgba(8, 11, 19, 238),    rgba(104, 134, 188, 175), rgba(210, 228, 255, 70),
        rgba(86, 108, 148, 125), rgba(245, 206, 118, 255), rgba(232, 238, 248, 255), rgba(146, 160, 184, 255),
        rgba(38, 86, 168, 220),  rgba(116, 164, 240, 170), rgba(245, 206, 118, 255), rgba(255, 255, 255, 255),
        rgba(208, 224, 250, 255), rgba(28, 36, 54, 220),  rgba(96, 116, 154, 180),  rgba(182, 196, 220, 255),
        rgba(28, 38, 58, 210),   rgba(206, 94, 42, 236),  rgba(255, 168, 104, 230), rgba(255, 255, 255, 255),
        rgba(4, 6, 12, 178),     rgba(20, 26, 40, 246),   rgba(12, 16, 26, 250),    rgba(245, 206, 118, 210),
        rgba(30, 38, 56, 225),   rgba(245, 206, 118, 245),
    },
    // 1: Light (Frosted Alabaster + Cobalt Blue & Dark Slate text)
    {
        rgba(244, 247, 252, 238), rgba(226, 233, 244, 244), rgba(138, 156, 186, 215), rgba(255, 255, 255, 225),
        rgba(170, 184, 208, 185), rgba(24, 76, 168, 255),   rgba(24, 32, 48, 255),    rgba(90, 104, 128, 255),
        rgba(32, 94, 202, 236),   rgba(18, 66, 156, 210),   rgba(14, 46, 118, 255),   rgba(255, 255, 255, 255),
        rgba(218, 232, 255, 255), rgba(210, 220, 236, 235), rgba(154, 170, 198, 220), rgba(40, 52, 74, 255),
        rgba(206, 218, 238, 225), rgba(206, 86, 36, 240),   rgba(156, 56, 18, 230),   rgba(255, 255, 255, 255),
        rgba(18, 26, 40, 140),    rgba(248, 250, 254, 250), rgba(232, 238, 248, 252), rgba(32, 94, 202, 220),
        rgba(196, 208, 228, 235), rgba(32, 94, 202, 245),
    },
    // 2: Blue (Deep Sapphire + Cyan)
    {
        rgba(10, 24, 52, 232),   rgba(6, 14, 34, 242),    rgba(76, 168, 226, 185),  rgba(170, 232, 255, 76),
        rgba(56, 124, 178, 135), rgba(94, 226, 255, 255), rgba(226, 242, 255, 255), rgba(132, 174, 208, 255),
        rgba(18, 98, 166, 228),  rgba(94, 226, 255, 190), rgba(94, 226, 255, 255),  rgba(255, 255, 255, 255),
        rgba(198, 238, 255, 255), rgba(16, 40, 78, 225),  rgba(72, 146, 204, 185),  rgba(168, 218, 248, 255),
        rgba(18, 44, 84, 215),   rgba(206, 94, 42, 236),  rgba(255, 168, 104, 230), rgba(255, 255, 255, 255),
        rgba(4, 10, 22, 180),    rgba(14, 32, 68, 248),   rgba(8, 18, 42, 252),     rgba(94, 226, 255, 210),
        rgba(18, 42, 78, 225),   rgba(94, 226, 255, 245),
    },
    // 3: Green (Emerald Obsidian + Mint)
    {
        rgba(10, 26, 22, 232),   rgba(6, 16, 14, 242),    rgba(78, 178, 138, 180),  rgba(180, 252, 222, 72),
        rgba(56, 128, 98, 135),  rgba(110, 242, 186, 255), rgba(228, 246, 238, 255), rgba(134, 176, 158, 255),
        rgba(20, 110, 78, 228),  rgba(110, 242, 186, 185), rgba(110, 242, 186, 255), rgba(255, 255, 255, 255),
        rgba(204, 248, 228, 255), rgba(16, 44, 36, 225),  rgba(72, 152, 118, 185),  rgba(170, 226, 202, 255),
        rgba(18, 48, 38, 215),   rgba(206, 94, 42, 236),  rgba(255, 168, 104, 230), rgba(255, 255, 255, 255),
        rgba(4, 12, 10, 180),    rgba(14, 36, 30, 248),   rgba(8, 22, 18, 252),     rgba(110, 242, 186, 210),
        rgba(18, 46, 38, 225),   rgba(110, 242, 186, 245),
    },
    // 4: Red (Crimson Obsidian + Ruby)
    {
        rgba(28, 12, 16, 232),   rgba(16, 7, 10, 242),    rgba(194, 86, 104, 180),  rgba(255, 196, 204, 72),
        rgba(138, 62, 76, 135),  rgba(255, 134, 148, 255), rgba(246, 232, 236, 255), rgba(182, 138, 148, 255),
        rgba(148, 30, 48, 228),  rgba(255, 134, 148, 185), rgba(255, 120, 138, 255), rgba(255, 255, 255, 255),
        rgba(252, 210, 218, 255), rgba(48, 20, 28, 225),  rgba(162, 74, 92, 185),   rgba(232, 180, 190, 255),
        rgba(52, 22, 30, 215),   rgba(218, 114, 38, 238), rgba(255, 184, 112, 230), rgba(255, 255, 255, 255),
        rgba(12, 4, 6, 180),     rgba(38, 16, 22, 248),   rgba(22, 10, 14, 252),    rgba(255, 134, 148, 210),
        rgba(48, 20, 28, 225),   rgba(255, 120, 138, 245),
    },
    // 5: Purple (Amethyst Obsidian + Lavender)
    {
        rgba(22, 14, 34, 232),   rgba(13, 8, 22, 242),    rgba(154, 112, 214, 180), rgba(226, 204, 255, 72),
        rgba(112, 80, 158, 135), rgba(206, 164, 255, 255), rgba(238, 232, 248, 255), rgba(164, 144, 192, 255),
        rgba(98, 48, 164, 228),  rgba(206, 164, 255, 185), rgba(206, 164, 255, 255), rgba(255, 255, 255, 255),
        rgba(232, 214, 255, 255), rgba(38, 24, 58, 225),  rgba(134, 96, 188, 185),  rgba(210, 188, 238, 255),
        rgba(42, 28, 64, 215),   rgba(206, 94, 42, 236),  rgba(255, 168, 104, 230), rgba(255, 255, 255, 255),
        rgba(8, 4, 14, 180),     rgba(30, 20, 48, 248),   rgba(18, 12, 30, 252),    rgba(206, 164, 255, 210),
        rgba(38, 24, 58, 225),   rgba(206, 164, 255, 245),
    },
    // 6: PS2 (Midnight Navy BIOS + Electric Cyan & Amber)
    {
        rgba(8, 16, 44, 234),    rgba(4, 8, 24, 244),     rgba(74, 152, 234, 190),  rgba(156, 224, 255, 80),
        rgba(56, 114, 186, 140), rgba(82, 218, 255, 255), rgba(226, 238, 252, 255), rgba(132, 162, 204, 255),
        rgba(20, 68, 154, 230),  rgba(82, 218, 255, 185), rgba(246, 188, 66, 255),  rgba(255, 255, 255, 255),
        rgba(202, 232, 255, 255), rgba(14, 28, 68, 225),  rgba(76, 138, 210, 185),  rgba(174, 214, 248, 255),
        rgba(16, 34, 78, 215),   rgba(208, 104, 34, 238), rgba(255, 188, 96, 230),  rgba(255, 255, 255, 255),
        rgba(2, 6, 18, 185),     rgba(12, 24, 62, 248),   rgba(6, 12, 34, 252),     rgba(82, 218, 255, 215),
        rgba(16, 32, 72, 225),   rgba(246, 188, 66, 245),
    },
    // 7: PS3 (XMB Glossy Onyx + Ice Silver)
    {
        rgba(26, 29, 36, 232),   rgba(10, 12, 16, 244),   rgba(148, 160, 180, 185), rgba(242, 248, 255, 88),
        rgba(104, 114, 130, 135), rgba(228, 238, 250, 255), rgba(224, 228, 236, 255), rgba(144, 152, 166, 255),
        rgba(68, 78, 96, 228),   rgba(196, 210, 230, 190), rgba(220, 234, 252, 255), rgba(255, 255, 255, 255),
        rgba(210, 220, 236, 255), rgba(34, 38, 48, 225),  rgba(124, 134, 152, 185), rgba(196, 206, 220, 255),
        rgba(38, 44, 54, 215),   rgba(206, 94, 42, 236),  rgba(255, 168, 104, 230), rgba(255, 255, 255, 255),
        rgba(4, 6, 8, 185),      rgba(32, 36, 46, 248),   rgba(16, 18, 24, 252),    rgba(210, 224, 242, 210),
        rgba(36, 42, 52, 225),   rgba(220, 234, 252, 245),
    },
    // 8: PS4 (PS4 Dynamic Blue + White & Gold)
    {
        rgba(12, 42, 102, 234),  rgba(6, 22, 62, 244),    rgba(96, 158, 242, 190),  rgba(196, 228, 255, 82),
        rgba(68, 122, 202, 145), rgba(255, 255, 255, 255), rgba(232, 242, 255, 255), rgba(154, 186, 230, 255),
        rgba(28, 98, 202, 232),  rgba(136, 192, 255, 195), rgba(246, 206, 98, 255),  rgba(255, 255, 255, 255),
        rgba(216, 234, 255, 255), rgba(16, 52, 118, 225), rgba(92, 150, 228, 190),  rgba(202, 226, 255, 255),
        rgba(18, 58, 128, 218),  rgba(212, 100, 38, 238), rgba(255, 176, 108, 230), rgba(255, 255, 255, 255),
        rgba(4, 12, 32, 182),    rgba(16, 50, 118, 248),  rgba(8, 28, 72, 252),     rgba(246, 206, 98, 215),
        rgba(18, 54, 120, 225),  rgba(246, 206, 98, 245),
    },
    // 9: Xbox (Matte Graphite + Xbox Emerald)
    {
        rgba(22, 26, 24, 236),   rgba(13, 16, 15, 246),   rgba(86, 164, 96, 185),   rgba(188, 244, 194, 72),
        rgba(64, 118, 72, 140),  rgba(112, 232, 122, 255), rgba(232, 240, 234, 255), rgba(146, 164, 150, 255),
        rgba(16, 124, 16, 234),  rgba(104, 224, 112, 195), rgba(122, 246, 130, 255), rgba(255, 255, 255, 255),
        rgba(206, 244, 208, 255), rgba(32, 38, 34, 225),  rgba(86, 146, 94, 185),   rgba(186, 218, 190, 255),
        rgba(32, 42, 34, 218),   rgba(206, 94, 42, 236),  rgba(255, 168, 104, 230), rgba(255, 255, 255, 255),
        rgba(6, 8, 6, 185),      rgba(26, 32, 28, 248),   rgba(16, 20, 18, 252),    rgba(112, 232, 122, 215),
        rgba(34, 42, 36, 225),   rgba(16, 168, 36, 245),
    },
    // 10: Steam (Steam Deck Slate + Valve Blue)
    {
        rgba(23, 29, 38, 236),   rgba(15, 20, 28, 246),   rgba(86, 142, 190, 185),  rgba(184, 224, 252, 74),
        rgba(64, 104, 142, 140), rgba(102, 192, 244, 255), rgba(226, 234, 242, 255), rgba(140, 158, 178, 255),
        rgba(26, 110, 176, 232), rgba(102, 192, 244, 190), rgba(102, 192, 244, 255), rgba(255, 255, 255, 255),
        rgba(204, 232, 252, 255), rgba(32, 42, 56, 225),  rgba(86, 132, 174, 185),  rgba(184, 210, 232, 255),
        rgba(32, 44, 58, 218),   rgba(206, 94, 42, 236),  rgba(255, 168, 104, 230), rgba(255, 255, 255, 255),
        rgba(6, 10, 14, 185),    rgba(28, 36, 48, 248),   rgba(18, 24, 34, 252),    rgba(102, 192, 244, 215),
        rgba(32, 42, 56, 225),   rgba(102, 192, 244, 245),
    },
};

const ThemePalette &palette_for(int theme_idx) {
    return kThemes[std::clamp(theme_idx, 0, 10)];
}

inline std::uint32_t lerp_rgba(std::uint32_t a, std::uint32_t b, int num, int den) {
    if (den <= 0) return a;
    const int t = std::clamp(num, 0, den);
    const auto mix = [&](int shift) -> std::uint32_t {
        const int ca = static_cast<int>((a >> shift) & 0xFFu);
        const int cb = static_cast<int>((b >> shift) & 0xFFu);
        return static_cast<std::uint32_t>(ca + ((cb - ca) * t) / den);
    };
    return mix(0) | (mix(8) << 8) | (mix(16) << 16) | (mix(24) << 24);
}

inline void blend_pixel(Picture &p, int x, int y, std::uint32_t src) {
    if (x < 0 || y < 0 || x >= p.width || y >= p.height) return;
    const std::uint32_t sa = (src >> 24) & 0xFFu;
    if (sa == 0) return;
    std::uint32_t &dst = p.rgba[static_cast<std::size_t>(y) * p.width + x];
    if (sa == 255 || ((dst >> 24) & 0xFFu) == 0) {
        dst = src;
        return;
    }
    const std::uint32_t da = (dst >> 24) & 0xFFu;
    const std::uint32_t inv = 255u - sa;
    const std::uint32_t out_a = sa + (da * inv + 127u) / 255u;
    if (out_a == 0) {
        dst = 0;
        return;
    }
    const std::uint32_t sr = src & 0xFFu, sg = (src >> 8) & 0xFFu, sb = (src >> 16) & 0xFFu;
    const std::uint32_t dr = dst & 0xFFu, dg = (dst >> 8) & 0xFFu, db = (dst >> 16) & 0xFFu;
    const std::uint32_t r = (sr * sa * 255u + dr * da * inv + out_a * 127u) / (out_a * 255u);
    const std::uint32_t g = (sg * sa * 255u + dg * da * inv + out_a * 127u) / (out_a * 255u);
    const std::uint32_t b = (sb * sa * 255u + db * da * inv + out_a * 127u) / (out_a * 255u);
    dst = std::min(r, 255u) | (std::min(g, 255u) << 8) | (std::min(b, 255u) << 16) | (std::min(out_a, 255u) << 24);
}

inline bool in_rounded_rect(int dx, int dy, int w, int h, int r) {
    if (r <= 0) return true;
    int cx = -1, cy = -1;
    if (dx < r) cx = r - 1;
    else if (dx >= w - r) cx = w - r;
    if (dy < r) cy = r - 1;
    else if (dy >= h - r) cy = h - r;
    if (cx < 0 || cy < 0) return true;
    const int ox = dx - cx;
    const int oy = dy - cy;
    return ox * ox + oy * oy <= r * r;
}

void fill_rounded_rect(Picture &p, int x, int y, int w, int h, int r, std::uint32_t color) {
    if (w <= 0 || h <= 0) return;
    r = std::clamp(r, 0, std::min(w, h) / 2);
    const int y0 = std::max(0, y), y1 = std::min(p.height, y + h);
    const int x0 = std::max(0, x), x1 = std::min(p.width, x + w);
    for (int py = y0; py < y1; ++py) {
        const int dy = py - y;
        for (int px = x0; px < x1; ++px) {
            if (in_rounded_rect(px - x, dy, w, h, r)) blend_pixel(p, px, py, color);
        }
    }
}

void fill_vgradient_rounded_rect(Picture &p, int x, int y, int w, int h, int r, std::uint32_t top, std::uint32_t bot) {
    if (w <= 0 || h <= 0) return;
    r = std::clamp(r, 0, std::min(w, h) / 2);
    const int y0 = std::max(0, y), y1 = std::min(p.height, y + h);
    const int x0 = std::max(0, x), x1 = std::min(p.width, x + w);
    const int den = std::max(1, h - 1);
    for (int py = y0; py < y1; ++py) {
        const int dy = py - y;
        const std::uint32_t col = lerp_rgba(top, bot, dy, den);
        for (int px = x0; px < x1; ++px) {
            if (in_rounded_rect(px - x, dy, w, h, r)) blend_pixel(p, px, py, col);
        }
    }
}

void stroke_rounded_rect(Picture &p, int x, int y, int w, int h, int r, int thickness, std::uint32_t color) {
    if (w <= 0 || h <= 0 || thickness <= 0) return;
    r = std::clamp(r, 0, std::min(w, h) / 2);
    const int iw = w - 2 * thickness;
    const int ih = h - 2 * thickness;
    const int ir = std::max(0, r - thickness);
    const int y0 = std::max(0, y), y1 = std::min(p.height, y + h);
    const int x0 = std::max(0, x), x1 = std::min(p.width, x + w);
    for (int py = y0; py < y1; ++py) {
        const int dy = py - y;
        for (int px = x0; px < x1; ++px) {
            const int dx = px - x;
            if (!in_rounded_rect(dx, dy, w, h, r)) continue;
            const bool inside = iw > 0 && ih > 0 && dx >= thickness && dx < w - thickness &&
                                dy >= thickness && dy < h - thickness &&
                                in_rounded_rect(dx - thickness, dy - thickness, iw, ih, ir);
            if (!inside) blend_pixel(p, px, py, color);
        }
    }
}

void draw_glass_panel(Picture &p, int x, int y, int w, int h, int r, int border_w,
                      std::uint32_t top, std::uint32_t bot, std::uint32_t border, std::uint32_t sheen) {
    fill_vgradient_rounded_rect(p, x, y, w, h, r, top, bot);
    // Subtle 1px top highlight sheen inside the top edge
    const int sheen_y = y + border_w;
    const int sheen_x0 = x + std::max(border_w + 1, r);
    const int sheen_x1 = x + w - std::max(border_w + 1, r);
    for (int px = sheen_x0; px < sheen_x1; ++px) blend_pixel(p, px, sheen_y, sheen);
    stroke_rounded_rect(p, x, y, w, h, r, border_w, border);
}

void draw_active_pill(Picture &p, int x, int y, int w, int h, int r, int accent_w, const ThemePalette &th) {
    fill_rounded_rect(p, x, y, w, h, r, th.pill_bg);
    stroke_rounded_rect(p, x, y, w, h, r, 1, th.pill_border);
    const int bar_h = std::max(2, h - 4);
    fill_rounded_rect(p, x + 2, y + (h - bar_h) / 2, accent_w, bar_h, std::max(1, accent_w / 2), th.pill_accent);
}

void draw_divider(Picture &p, int x, int y, int w, int h, std::uint32_t color) {
    for (int dy = 0; dy < h; ++dy) {
        for (int dx = 0; dx < w; ++dx) blend_pixel(p, x + dx, y + dy, color);
    }
}

void draw_keycap(Picture &p, Canvas &c, int right_x, int y, int bar_h_px, int s,
                 const std::string &key, bool lit, const ThemePalette &th) {
    if (key.empty()) return;
    const int text_w = static_cast<int>(key.size()) * 6 * s - s;
    const int pad_x = std::max(3, 3 * s);
    const int cap_w = text_w + 2 * pad_x;
    const int cap_h = std::min(bar_h_px - 2, 8 * s + std::max(2, 2 * s));
    const int cap_x = right_x - cap_w;
    const int cap_y = y + (bar_h_px - cap_h) / 2;
    const int cap_r = std::max(2, 2 * s);
    const std::uint32_t bg = lit ? rgba(255, 255, 255, 42) : th.keycap_bg;
    const std::uint32_t bd = lit ? rgba(255, 255, 255, 110) : th.keycap_border;
    const std::uint32_t fg = lit ? th.pill_text : th.keycap_text;
    fill_rounded_rect(p, cap_x, cap_y, cap_w, cap_h, cap_r, bg);
    stroke_rounded_rect(p, cap_x, cap_y, cap_w, cap_h, cap_r, 1, bd);
    c.text(cap_x + pad_x, cap_y + (cap_h - 8 * s) / 2, s, key, fg);
}

std::uint32_t trophy_badge_color(const std::string &badge) {
    if (badge == "[B]") return rgba(205, 127, 50, 235);
    if (badge == "[S]") return rgba(186, 196, 210, 235);
    if (badge == "[G]") return rgba(240, 194, 72, 240);
    if (badge == "[P]") return rgba(132, 212, 255, 240);
    return rgba(110, 122, 144, 220);
}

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
    case Command::theme: {
        const std::string name = v.menu_theme_name.empty() ? "Dark" : v.menu_theme_name;
        return "Menu theme:  < " + name + " >";
    }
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
    return c == Command::look || c == Command::scale || c == Command::sharp_2d || c == Command::deinterlace ||
                   c == Command::bilinear || c == Command::overscan || c == Command::widescreen ||
                   c == Command::fullscreen || c == Command::theme || (c == Command::tex_pack && tex_pack_usable_)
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
    const ThemePalette &th = palette_for(values.menu_theme);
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
    out.rgba.assign(static_cast<std::size_t>(out.width) * out.height, 0u);
    Canvas c{out};

    const int outer_r = std::min(12, std::max(4, 6 * s));
    const int pill_r = std::min(7, std::max(3, 3 * s));
    const int accent_w = std::max(2, std::min(4, 2 * s));
    draw_glass_panel(out, 0, 0, out.width, out.height, outer_r, 1, th.panel_top, th.panel_bot, th.border, th.sheen);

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
    c.text(text_x, y, s, kTitleText, th.title);
    if (t_rows > shown) {
        const std::string where = std::to_string(top_ + 1) + "-" + std::to_string(top_ + shown) + " of " + std::to_string(t_rows);
        c.text(out.width - text_x - static_cast<int>(where.size()) * 6 * s + s, y, s, where, th.dim);
    }
    y += 8 * s + 6 * s;
    draw_divider(out, pad * s, y, inner_w, 1, th.divider);
    y += 6 * s;

    entry_x_ = out.x + pad * s;
    entry_w_ = inner_w;
    entry_h_ = bar_h * s;
    header_y_ = out.y + y;

    const auto full_row = [&](int index, const std::string &text, bool subtle_pill) {
        const bool lit = !defaults_popup_ && index == selected_;
        if (lit) {
            draw_active_pill(out, pad * s, y, inner_w, bar_h * s - 1, pill_r, accent_w, th);
        } else if (subtle_pill) {
            fill_rounded_rect(out, pad * s, y, inner_w, bar_h * s - 1, pill_r, th.row_hover);
        }
        c.text(text_x, y + 2 * s, s, fit_text(text, kKeysPageChars), lit ? th.pill_text : th.text);
        y += bar_h * s;
    };

    // Row 0: Input mode selector (rounded header pill)
    full_row(0, "Input mode:  < " + values.input_mode_name + " >", true);
    // Row 1 (Controller mode only): Controller device selector
    if (input_mode_ == 1) {
        const std::string ctrl = values.controller_label.empty() ? "None detected" : values.controller_label;
        full_row(1, "Controller:  < " + ctrl + " >", true);
    }
    y += 4 * s;

    if (input_mode_ == 2) {
        // K+M Passthrough info card
        rows_y_ = out.y + y;
        const int card_h = 6 * bar_h * s;
        fill_rounded_rect(out, pad * s, y, inner_w, card_h, pill_r, th.row_hover);
        stroke_rounded_rect(out, pad * s, y, inner_w, card_h, pill_r, 1, th.divider);
        c.text(text_x, y + 8 * s, s, "K+M Passthrough (PS2 USB HID)", th.title);
        c.text(text_x, y + 22 * s, s, "Keyboard and Mouse are passed directly to the PS2 USB ports.", th.text);
        c.text(text_x, y + 34 * s, s, "Configure controls inside the game.", th.text);
        c.text(text_x, y + 48 * s, s, "Press F1 at any time to release the mouse and open this menu.", th.dim);
        y += card_h;
    } else {
        // 2-column table header
        c.text(text_x, y + 2 * s, s, "Action", th.dim);
        c.text(km_x_rel, y + 2 * s, s, "Keyboard/Mouse", th.dim);
        c.text(pad_x_rel, y + 2 * s, s, "Controller", th.dim);
        y += bar_h * s;
        rows_y_ = out.y + y;

        for (int r = 0; r < shown; ++r) {
            const int action = top_ + r;
            const int idx = h_rows + action;
            const Values::KeyRow &row = values.key_rows[action];
            const bool row_lit = !defaults_popup_ && idx == selected_;
            if (row_lit) fill_rounded_rect(out, pad * s, y, inner_w, bar_h * s - 1, pill_r, th.row_hover);

            const bool cap_km = capturing() && capture_.row == action && capture_.column == CaptureColumn::KeyboardMouse;
            const bool cap_pad = capturing() && capture_.row == action && capture_.column == CaptureColumn::Controller;
            const bool lit_km = row_lit && active_col_ == CaptureColumn::KeyboardMouse;
            const bool lit_pad = row_lit && active_col_ == CaptureColumn::Controller;

            c.text(text_x, y + 2 * s, s, fit_text(row.label, label_chars), row_lit ? th.title : th.text);

            if (cap_km) {
                fill_rounded_rect(out, km_x_rel - 2 * s, y, km_w_px, bar_h * s - 1, pill_r, th.capture_bg);
                stroke_rounded_rect(out, km_x_rel - 2 * s, y, km_w_px, bar_h * s - 1, pill_r, 1, th.capture_border);
                cap_x_ = out.x + km_x_rel - 2 * s;
                cap_y_ = out.y + y;
                cap_w_ = km_w_px;
                cap_h_ = bar_h * s;
                const std::string prompt = "Press input... (" + std::to_string(capture_.last_shown_sec) + ")";
                c.text(km_x_rel, y + 2 * s, s, fit_text(prompt, km_chars), th.capture_text);
            } else {
                if (lit_km) draw_active_pill(out, km_x_rel - 2 * s, y, km_w_px, bar_h * s - 1, pill_r, accent_w, th);
                c.text(km_x_rel, y + 2 * s, s, fit_text(row.keys, km_chars), lit_km ? th.pill_text : th.text);
            }

            if (cap_pad) {
                fill_rounded_rect(out, pad_x_rel - 2 * s, y, pad_w_px, bar_h * s - 1, pill_r, th.capture_bg);
                stroke_rounded_rect(out, pad_x_rel - 2 * s, y, pad_w_px, bar_h * s - 1, pill_r, 1, th.capture_border);
                cap_x_ = out.x + pad_x_rel - 2 * s;
                cap_y_ = out.y + y;
                cap_w_ = pad_w_px;
                cap_h_ = bar_h * s;
                const std::string prompt = "Press input... (" + std::to_string(capture_.last_shown_sec) + ")";
                c.text(pad_x_rel, y + 2 * s, s, fit_text(prompt, pad_chars), th.capture_text);
            } else {
                if (lit_pad) draw_active_pill(out, pad_x_rel - 2 * s, y, pad_w_px, bar_h * s - 1, pill_r, accent_w, th);
                c.text(pad_x_rel, y + 2 * s, s, fit_text(row.pad, pad_chars), lit_pad ? th.pill_text : th.text);
            }
            y += bar_h * s;
        }
    }

    y += 4 * s;
    footer_y_ = out.y + y;
    if (input_mode_ != 2) {
        full_row(h_rows + t_rows, "Restore Defaults", false);
        full_row(h_rows + t_rows + 1, "Back", false);
    } else {
        full_row(h_rows + t_rows, "Back", false);
    }

    y += 5 * s;
    draw_divider(out, pad * s, y, inner_w, 1, th.divider);
    y += 6 * s;
    c.text(text_x, y, s, fit_text(values.key_note, kKeysPageChars), th.title);
    y += 12 * s;
    c.text(text_x, y, s, fit_text(kHint, kKeysPageChars), th.dim);
    y += 12 * s;
    c.text(text_x, y, s, fit_text(kFixed, kKeysPageChars), th.dim);

    // Centered frosted modal confirmation popup for Restore Defaults
    popup_yes_x_ = popup_yes_y_ = popup_yes_w_ = popup_yes_h_ = 0;
    popup_cancel_x_ = popup_cancel_y_ = popup_cancel_w_ = popup_cancel_h_ = 0;
    if (defaults_popup_) {
        fill_rounded_rect(out, 0, 0, out.width, out.height, outer_r, th.scrim);
        const std::string p_title = "Restore Defaults";
        const std::string p_body = "Restore default bindings for the current mode? Are you sure?";
        const int pw = std::min(out.width - 16 * s, static_cast<int>(p_body.size() + 6) * 6 * s);
        const int ph = 68 * s;
        const int px = (out.width - pw) / 2;
        const int py = (out.height - ph) / 2;
        draw_glass_panel(out, px, py, pw, ph, outer_r, 1, th.popup_top, th.popup_bot, th.popup_border, th.sheen);

        c.text(px + 10 * s, py + 10 * s, s, p_title, th.title);
        c.text(px + 10 * s, py + 26 * s, s, fit_text(p_body, static_cast<std::size_t>(std::max(10, pw / (6 * s) - 3))), th.text);

        const int btn_w = 60 * s, btn_h = 14 * s, btn_gap = 16 * s;
        const int btn_y = py + ph - btn_h - 10 * s;
        const int yes_x = px + (pw - (2 * btn_w + btn_gap)) / 2;
        const int cancel_x = yes_x + btn_w + btn_gap;

        const bool yes_lit = defaults_popup_choice_ == 0;
        const bool cancel_lit = defaults_popup_choice_ == 1;
        if (yes_lit) draw_active_pill(out, yes_x, btn_y, btn_w, btn_h, pill_r, accent_w, th);
        else fill_rounded_rect(out, yes_x, btn_y, btn_w, btn_h, pill_r, th.row_hover);
        c.text(yes_x + (btn_w - 3 * 6 * s) / 2, btn_y + 3 * s, s, "Yes", yes_lit ? th.pill_text : th.text);

        if (cancel_lit) draw_active_pill(out, cancel_x, btn_y, btn_w, btn_h, pill_r, accent_w, th);
        else fill_rounded_rect(out, cancel_x, btn_y, btn_w, btn_h, pill_r, th.row_hover);
        c.text(cancel_x + (btn_w - 6 * 6 * s) / 2, btn_y + 3 * s, s, "Cancel", cancel_lit ? th.pill_text : th.text);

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
    const ThemePalette &th = palette_for(values.menu_theme);
    const std::string title_text = values.trophies_available
        ? "Trophies (" + std::to_string(values.trophies_unlocked) + "/" + std::to_string(values.trophies_total) + ") - the game waits"
        : "Trophies: none - the game waits";
    trophy_rows_ = static_cast<int>(values.trophy_rows.size());
    fit();
    const int n = trophy_rows_, shown = std::min(n, kVisibleRows);
    keys_shown_ = shown;
    const int pad = 8, bar_h = 12, bar_pad = 5;
    const int units_w = 2 * pad + 2 * bar_pad + kKeysPageChars * 6;
    const int units_h = pad + 8 + 16 + std::max(1, shown) * bar_h + 3 + bar_h + 11 + 8 + pad;
    const int s = std::clamp(std::min(window_height * 4 / 5 / units_h, window_width * 23 / 25 / units_w), 1, 6);
    out.width = units_w * s;
    out.height = units_h * s;
    out.x = std::max(0, (window_width - out.width) / 2);
    out.y = std::max(0, (window_height - out.height) / 2);
    out.rgba.assign(static_cast<std::size_t>(out.width) * out.height, 0u);
    Canvas c{out};

    const int outer_r = std::min(12, std::max(4, 6 * s));
    const int pill_r = std::min(7, std::max(3, 3 * s));
    const int accent_w = std::max(2, std::min(4, 2 * s));
    draw_glass_panel(out, 0, 0, out.width, out.height, outer_r, 1, th.panel_top, th.panel_bot, th.border, th.sheen);

    const auto fit_text = [](const std::string &t, std::size_t max) { return t.size() <= max ? t : t.substr(0, max - 3) + "..."; };
    const int text_x = (pad + bar_pad) * s, inner_w = out.width - 2 * pad * s;
    int y = pad * s;
    c.text(text_x, y, s, title_text, th.title);
    if (n > shown) {
        const std::string where = std::to_string(top_ + 1) + "-" + std::to_string(top_ + shown) + " of " + std::to_string(n);
        c.text(out.width - text_x - static_cast<int>(where.size()) * 6 * s + s, y, s, where, th.dim);
    }
    y += 8 * s + 4 * s;
    // Compact progress bar (unlocked / total)
    const int prog_h = std::max(3, 3 * s);
    fill_rounded_rect(out, pad * s, y, inner_w, prog_h, prog_h / 2, th.prog_track);
    if (values.trophies_total > 0 && values.trophies_unlocked > 0) {
        const int fill_w = std::clamp(inner_w * values.trophies_unlocked / values.trophies_total, prog_h, inner_w);
        fill_rounded_rect(out, pad * s, y, fill_w, prog_h, prog_h / 2, th.prog_fill);
    }
    y += prog_h + 5 * s;
    draw_divider(out, pad * s, y, inner_w, 1, th.divider);
    y += 4 * s;

    entry_x_ = out.x + pad * s;
    entry_w_ = inner_w;
    entry_h_ = bar_h * s;
    rows_y_ = out.y + y;
    if (n == 0) {
        c.text(text_x, y + 2 * s, s, "No trophies loaded for this game.", th.dim);
        y += bar_h * s;
    } else {
        for (int r = 0; r < shown; ++r) {
            const int index = top_ + r;
            const Values::TrophyRow &row = values.trophy_rows[index];
            const bool lit = index == selected_;
            if (lit) draw_active_pill(out, pad * s, y, inner_w, bar_h * s - 1, pill_r, accent_w, th);

            int cx = text_x;
            const std::uint32_t color = lit ? th.pill_text : (row.unlocked ? th.text : th.dim);
            const std::string mark = row.unlocked ? "[X] " : "[ ] ";
            c.text(cx, y + 2 * s, s, mark, color);
            cx += static_cast<int>(mark.size()) * 6 * s;

            if (!row.badge.empty()) {
                const int bw = static_cast<int>(row.badge.size()) * 6 * s + 2 * s;
                const int bh = std::min(bar_h * s - 2, 8 * s + 2 * s);
                const int by = y + (bar_h * s - bh) / 2;
                fill_rounded_rect(out, cx - s, by, bw, bh, std::max(2, 2 * s), trophy_badge_color(row.badge));
                c.text(cx, by + (bh - 8 * s) / 2, s, row.badge, rgba(16, 18, 24, 255));
                cx += bw + 3 * s;
            }

            std::string line = row.title;
            if (!row.desc.empty()) line += " - " + row.desc;
            const std::size_t rem_chars = static_cast<std::size_t>(std::max(8, (out.width - pad * s - cx) / (6 * s)));
            c.text(cx, y + 2 * s, s, fit_text(line, rem_chars), color);
            y += bar_h * s;
        }
    }
    y += 3 * s;
    footer_y_ = out.y + y;
    const bool back_lit = selected_ == n;
    if (back_lit) draw_active_pill(out, pad * s, y, inner_w, bar_h * s - 1, pill_r, accent_w, th);
    c.text(text_x, y + 2 * s, s, "Back", back_lit ? th.pill_text : th.text);
    y += bar_h * s + 5 * s;
    draw_divider(out, pad * s, y, inner_w, 1, th.divider);
    y += 6 * s;
    c.text(text_x, y, s, kHint, th.dim);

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

        fill_rounded_rect(out, 0, 0, out.width, out.height, outer_r, th.scrim);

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

        draw_glass_panel(out, px0, py0, pw, ph, outer_r, 1, th.popup_top, th.popup_bot, th.popup_border, th.sheen);

        const int ix = px0 + ppad;
        const int iy = py0 + ppad;
        std::vector<std::uint32_t> icon_rgba;
        if (trophy_toast::load_icon_rgba(row.id, !row.unlocked, static_cast<std::uint32_t>(icon_sz), icon_rgba)) {
            for (int dy = 0; dy < icon_sz; ++dy) {
                for (int dx = 0; dx < icon_sz; ++dx) {
                    blend_pixel(out, ix + dx, iy + dy, icon_rgba[static_cast<std::size_t>(dy) * icon_sz + dx]);
                }
            }
        } else {
            fill_rounded_rect(out, ix, iy, icon_sz, icon_sz, pill_r, th.row_hover);
            c.text(ix + icon_sz / 2 - 3 * s, iy + icon_sz / 2 - 4 * s, s, "?", th.dim);
        }

        const int tx = px0 + text_left;
        int ty = py0 + ppad;
        c.text(tx, ty, s, p_title, row.unlocked ? th.title : th.text);
        ty += line_h;
        std::string meta = status_label;
        if (!grade_label.empty()) meta = grade_label + "  |  " + status_label;
        c.text(tx, ty, s, meta, row.unlocked ? th.title : th.dim);
        ty += line_h + 4 * s;
        for (const auto &dl : desc_lines) {
            if (ty + 8 * s > py0 + ph - ppad - 10 * s) break;
            c.text(tx, ty, s, dl, th.text);
            ty += line_h;
        }
        c.text(px0 + ppad, py0 + ph - ppad - 8 * s, s, "Enter / Esc / Circle / Click: close", th.dim);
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
    const ThemePalette &th = palette_for(values.menu_theme);
    static const std::string kTitleText = "Quick menu - the game waits", kHint = "Enter / Cross: OK     F1 / Esc / Circle: back";
    std::string lines[kEntries];
    std::size_t chars = std::max(kTitleText.size(), kHint.size());
    for (int i = 0; i < kEntries; ++i) {
        lines[i] = entry_text(i, values, quit_armed_);
        chars = std::max(chars, lines[i].size() + 7);  // room for the keycap badge at the right end
    }
    // everything in font pixels first; one font pixel is `s` window pixels, as big as fits in about 80 % of the window
    const int pad = 8, bar_h = 13, bar_pad = 6;
    const int units_w = 2 * pad + 2 * bar_pad + static_cast<int>(chars) * 6;
    const int units_h = pad + 8 + 12 + kEntries * bar_h + 11 + 8 + pad;
    const int s = std::clamp(std::min(window_height * 4 / 5 / units_h, window_width * 23 / 25 / units_w), 1, 6);
    out.width = units_w * s;
    out.height = units_h * s;
    out.x = std::max(0, (window_width - out.width) / 2);
    out.y = std::max(0, (window_height - out.height) / 2);
    out.rgba.assign(static_cast<std::size_t>(out.width) * out.height, 0u);
    Canvas c{out};

    const int outer_r = std::min(12, std::max(4, 6 * s));
    const int pill_r = std::min(7, std::max(3, 3 * s));
    const int accent_w = std::max(2, std::min(4, 2 * s));
    draw_glass_panel(out, 0, 0, out.width, out.height, outer_r, 1, th.panel_top, th.panel_bot, th.border, th.sheen);

    int y = pad * s;
    c.text((pad + bar_pad) * s, y, s, kTitleText, th.title);
    y += 8 * s + 6 * s;
    draw_divider(out, pad * s, y, out.width - 2 * pad * s, 1, th.divider);
    y += 6 * s;
    entry_x_ = out.x + pad * s;
    entry_y_ = out.y + y;
    entry_w_ = out.width - 2 * pad * s;
    entry_h_ = bar_h * s;
    for (int i = 0; i < kEntries; ++i) {
        const bool lit = i == selected_;
        if (lit) draw_active_pill(out, pad * s, y, out.width - 2 * pad * s, bar_h * s - 1, pill_r, accent_w, th);
        c.text((pad + bar_pad) * s, y + (bar_h * s - 8 * s) / 2, s, lines[i], lit ? th.pill_text : th.text);
        if (kKeys[i][0] != '\0') {
            draw_keycap(out, c, out.width - (pad + bar_pad - 1) * s, y, bar_h * s - 1, s, kKeys[i], lit, th);
        }
        y += bar_h * s;
    }
    y += 5 * s;
    draw_divider(out, pad * s, y, out.width - 2 * pad * s, 1, th.divider);
    y += 6 * s;
    c.text((pad + bar_pad) * s, y, s, kHint, th.dim);
}

void Menu::draw_note(int window_width, int window_height, const std::string &text, Picture &out) {
    const ThemePalette &th = palette_for(0);
    const int pad_x = 8, pad_y = 5;
    const int units_w = 2 * pad_x + static_cast<int>(text.size()) * 6, units_h = 2 * pad_y + 8;
    const int s = std::clamp(std::min(window_height / 240, window_width * 9 / 10 / units_w), 1, 6);
    out.width = units_w * s;
    out.height = units_h * s;
    out.x = std::max(0, (window_width - out.width) / 2);
    out.y = std::max(0, window_height / 20);
    out.rgba.assign(static_cast<std::size_t>(out.width) * out.height, 0u);
    Canvas c{out};
    const int r = std::min(10, std::max(4, out.height / 2));
    draw_glass_panel(out, 0, 0, out.width, out.height, r, 1, th.panel_top, th.panel_bot, th.border, th.sheen);
    c.text(pad_x * s, pad_y * s, s, text, th.title);
}

}  // namespace quickmenu
