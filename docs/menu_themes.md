# In-Game Quick Menu Themes (PlayStation Glass)

Press **`F1`** (or **Guide** / **Select + Start** on a controller) at any time in-game to open the Quick Menu. The menu is rendered directly on the CPU with translucent **PlayStation Glass** cards, rounded active selection pills, accent bars, and keycap badges—completely independent of the game's framebuffer, screenshots, and save states.

Select **`Menu theme`** in the Quick Menu (with **Left** / **Right** or **Enter**) to cycle through all **11** built-in themes live. Your choice is saved automatically to `keys.ini`.

## Available Themes

| Index | `keys.ini` value | Display Name | Style |
| :---: | :--- | :--- | :--- |
| `0` | `dark` | **Dark** | Default PlayStation Glass dark slate with electric blue & gold accent |
| `1` | `light` | **Light** | High-contrast frosted light glass with deep navy typography |
| `2` | `blue` | **Blue** | Deep sapphire glass with cyan-blue highlights |
| `3` | `green` | **Green** | Forest emerald glass with vibrant green accents |
| `4` | `red` | **Red** | Crimson glass with warm coral-red highlights |
| `5` | `purple` | **Purple** | Royal amethyst glass with violet accents |
| `6` | `ps2` | **PS2** | PlayStation 2 heritage midnight indigo & iconic cobalt blue |
| `7` | `ps3` | **PS3** | PlayStation 3 XMB dark charcoal & silver-blue sheen |
| `8` | `ps4` | **PS4** | PlayStation 4 signature deep ocean blue & bright azure |
| `9` | `xbox` | **Xbox** | Xbox dark graphite with signature emerald green accents |
| `10` | `steam` | **Steam** | Steam Deck / Big Picture slate blue-grey with sky-blue highlights |

## Configuration (`keys.ini`)

You can also set the theme directly in `keys.ini`:

```ini
menu_theme = dark
```

Valid values are `dark`, `light`, `blue`, `green`, `red`, `purple`, `ps2`, `ps3`, `ps4`, `xbox`, and `steam` (case-insensitive). Unrecognised values fall back to `dark`.

## Screenshots

All screenshots below are rendered pixel-exact from `quickmenu::Menu::draw()` at `960x720`.

### Dark (Default) — Main Quick Menu
![Dark Theme — Main Quick Menu](images/themes/01-theme-dark-main.png)

### Dark (Default) — Change Keys (3-Column Binding Table)
![Dark Theme — Change Keys](images/themes/02-theme-dark-controls.png)

### Dark (Default) — Trophies (Split-Pane with Metallic Cup Badges)
![Dark Theme — Trophies](images/themes/03-theme-dark-trophies.png)

### Light — Main Quick Menu
![Light Theme — Main Quick Menu](images/themes/04-theme-light-main.png)

### PS2 Heritage — Main Quick Menu
![PS2 Theme — Main Quick Menu](images/themes/05-theme-ps2-main.png)

### Xbox — Main Quick Menu
![Xbox Theme — Main Quick Menu](images/themes/06-theme-xbox-main.png)

### Show Keys — Balanced 3-Column Controls Reference
![Show Keys — Keyboard + Mouse](images/themes/11-show-keys-km.png)

## Achievement Notification Toasts

The active `menu_theme` also styles achievement unlock notification toasts automatically—using the same PlayStation Glass gradient (`panel_top` → `panel_bot`), outer `border`, top `sheen`, rounded icon frame (`card_bg` / `card_border`), typography (`title`, `dim`), and anti-aliased **Segoe UI** font as the Quick Menu.

### Dark Theme — Gold Trophy Toast
![Dark Theme — Gold Trophy Toast](images/themes/07-toast-dark-gold.png)

### Light Theme — Silver Trophy Toast
![Light Theme — Silver Trophy Toast](images/themes/08-toast-light-silver.png)

### PS2 Heritage Theme — Platinum Trophy Toast
![PS2 Heritage Theme — Platinum Trophy Toast](images/themes/09-toast-ps2-platinum.png)

### Xbox Theme — Bronze Trophy Toast
![Xbox Theme — Bronze Trophy Toast](images/themes/10-toast-xbox-bronze.png)

---

## Tutorial: Creating Your Own Theme

Themes are defined statically in C++ as entries in the `kThemes` array inside `host/quickmenu.cpp`. Theme `0` (**Dark**) uses clearly labeled C++20 designated initializers so you can copy it directly as a template.

### Quick Color Guide

Every colour uses `rgba(R, G, B, A)` where each value is between `0` and `255`:
- **R, G, B**: Red, Green, Blue (just like standard RGB color pickers).
- **A (Alpha / Transparency)**: `0` is invisible, `255` is completely solid.
  - Main glass panel (`panel_top`, `panel_bot`): **`230–246`** keeps the frosted glass look readable over any game.
  - Subtle highlights (`sheen`, `divider`): **`55–120`** adds depth without distracting from text.
  - Text (`title`, `text`, `dim`, `pill_text`, `keycap_text`): **`255`** (always solid for crisp legibility).
  - Backdrop scrim (`scrim`): **`140–190`** dims the menu behind confirmation popups.

### Visual Element Map

```
┌───────────────────────────────────────────────┐  ← panel_top (top) → panel_bot (bottom)
│  sheen (top glass edge highlight)             │     border (outer stroke)
│  TITLE                              [ F1 ]    │  ← title | keycap_bg/border/text
├───────────────────────────────────────────────┤  ← divider
│  Option label                         Value   │  ← text | dim
│ ╭───────────────────────────────────────────╮ │
│ │ Selected option                    Value  │ │  ← pill_bg_l → pill_bg_r, pill_border_l/r
│ ╰───────────────────────────────────────────╯ │     pill_text | pill_dim
│  ┌─────────────────────────────────────────┐  │
│  │ Inner card (e.g., Trophy detail pane)   │  │  ← card_bg, card_border
│  │ ████████████░░░░░░░░░░░░░░░░░░░░░░░░░░  │  │  ← prog_fill_l → prog_fill_r / prog_track
│  └─────────────────────────────────────────┘  │
└───────────────────────────────────────────────┘
   Popups: scrim (background veil), popup_top → popup_bot, popup_border
   Key capture countdown: capture_bg, capture_border, capture_text
```

### How Themes Apply to Achievement Notification Toasts

```
┌───────────────────────────────────────────────┐  ← panel_top (top) → panel_bot (bottom)
│  sheen (top glass edge highlight)             │     border (outer stroke)
│ █  ┌──────┐  TROPHY UNLOCKED          [CUP]   │  ← card_bg / card_border (icon frame)
│ █  │ ICON │  Moonlight Warrior                │  ← title (bold Segoe UI)
│ █  └──────┘  Defeat the guardian...           │  ← dim (regular Segoe UI)
└───────────────────────────────────────────────┘
  ↑ Left accent bar & cup badge come from the trophy grade (Bronze / Silver / Gold / Platinum)
```

> **Per-game overrides (`trophy_layout.json`):** If a game's `trophy_layout.json` explicitly specifies a grade `bg`, `border`, `title`, or `desc` colour, that override takes priority for that grade. Otherwise, the active `ThemePalette` from `keys.ini` is used automatically.

### `ThemePalette` Fields

`ThemePalette` (`host/quickmenu.cpp:42-51`) contains **29** RGBA fields:

| Group | Field | Purpose |
| :--- | :--- | :--- |
| **Panel & Chrome** | `panel_top` | Top colour of the main menu glass gradient |
| | `panel_bot` | Bottom colour of the main menu glass gradient |
| | `border` | Outer border stroke around the main panel and footer pill |
| | `sheen` | Subtle top-edge glass highlight strip |
| | `divider` | Horizontal separator lines between grouped rows |
| **Typography** | `title` | Menu title and section header text |
| | `text` | Primary row labels and body text |
| | `dim` | Secondary labels, locked trophy descriptions, muted hints |
| **Active Pill** | `pill_bg_l` | Left colour of the selected row's horizontal gradient |
| | `pill_bg_r` | Right colour of the selected row's horizontal gradient |
| | `pill_border_l` | Left border accent of the selected row pill |
| | `pill_border_r` | Right border accent of the selected row pill |
| | `pill_text` | Primary text inside the selected row pill |
| | `pill_dim` | Secondary/value text inside the selected row pill |
| **Cards & Sub-panes** | `card_bg` | Background fill for inner cards (e.g., Trophy detail pane) |
| | `card_border` | Border stroke around inner cards |
| **Keycaps** | `keycap_bg` | Background of shortcut keycap badges (`F1`, `Esc`, etc.) |
| | `keycap_border` | Border stroke of keycap badges |
| | `keycap_text` | Text inside keycap badges |
| **Capture State** | `capture_bg` | Background of the active "Press input..." countdown pill |
| | `capture_border` | Border stroke of the countdown pill |
| | `capture_text` | Text inside the countdown pill |
| **Modals & Scrim** | `scrim` | Full-screen translucent overlay behind confirmation popups |
| | `popup_top` | Top colour of the modal popup gradient |
| | `popup_bot` | Bottom colour of the modal popup gradient |
| | `popup_border` | Outer border stroke of modal popups |
| **Progress Bar** | `prog_track` | Unfilled track background of the Trophy progress bar |
| | `prog_fill_l` | Left colour of the filled progress gradient |
| | `prog_fill_r` | Right colour of the filled progress gradient |

### Step-by-Step Checklist

Suppose you want to add a new theme called **Cyberpunk** (`keys.ini` word `"cyberpunk"`, index `11`).

#### 1. Increment `kMenuThemeCount` in `host/keymap.hpp`

```cpp
// the quick menu's colour theme (dark, light, ..., steam, cyberpunk)
constexpr int kMenuThemeCount = 12;
```

#### 2. Register the `keys.ini` word and display name in `host/keymap.cpp`

Add `"cyberpunk"` to the theme word table, `"Cyberpunk"` to the display name table, and ensure `menu_theme_word()`, `menu_theme_name()`, and `parse()` all clamp/index up to `kMenuThemeCount - 1`.

#### 3. Add the palette to `host/quickmenu.cpp`

Change `constexpr ThemePalette kThemes[11]` to `constexpr ThemePalette kThemes[12]`, append your starter palette (below), and update the `std::clamp(theme, 0, 10)` call in `palette(int theme)` to `std::clamp(theme, 0, 11)`.

Copy-paste starter palette (dark slate with neon magenta/cyan accents), using the exact same labeled order as `ThemePalette`:

```cpp
    // 11: Cyberpunk
    {
        // Main Glass Panel
        .panel_top      = rgba(18, 12, 28, 236),
        .panel_bot      = rgba(10, 6, 18, 244),
        .border         = rgba(220, 64, 180, 165),
        .sheen          = rgba(110, 240, 255, 68),
        .divider        = rgba(96, 48, 124, 110),
        // Typography
        .title          = rgba(255, 246, 255, 255),
        .text           = rgba(232, 224, 246, 255),
        .dim            = rgba(160, 144, 184, 255),
        // Active Selection Pill (highlighted row)
        .pill_bg_l      = rgba(196, 36, 148, 190),
        .pill_bg_r      = rgba(24, 120, 168, 180),
        .pill_border_l  = rgba(255, 96, 212, 240),
        .pill_border_r  = rgba(72, 236, 255, 240),
        .pill_text      = rgba(255, 255, 255, 255),
        .pill_dim       = rgba(232, 216, 248, 255),
        // Inner Cards (e.g., Trophy detail pane)
        .card_bg        = rgba(24, 16, 38, 215),
        .card_border    = rgba(120, 64, 152, 150),
        // Shortcut Keycap Badges (F1, Esc, etc.)
        .keycap_bg      = rgba(36, 22, 54, 232),
        .keycap_border  = rgba(132, 72, 172, 185),
        .keycap_text    = rgba(226, 212, 248, 255),
        // Key-Capture Countdown Pill ("Press input...")
        .capture_bg     = rgba(168, 72, 28, 215),
        .capture_border = rgba(252, 168, 68, 245),
        .capture_text   = rgba(255, 240, 204, 255),
        // Modal Popups & Backdrop Scrim
        .scrim          = rgba(6, 2, 12, 186),
        .popup_top      = rgba(24, 14, 38, 248),
        .popup_bot      = rgba(12, 8, 22, 252),
        .popup_border   = rgba(220, 72, 184, 220),
        // Trophy Progress Bar
        .prog_track     = rgba(32, 20, 48, 232),
        .prog_fill_l    = rgba(255, 72, 196, 255),
        .prog_fill_r    = rgba(68, 236, 255, 255),
    },
```

#### 4. Update `tests/video_filter_test.cpp`

Add `"cyberpunk"` to the `expected_words` array inside `test_menu_themes()` and update the array length to match `keymap::kMenuThemeCount`.

### Building & Verifying

From the repository root in PowerShell (with the portable toolchain on `PATH`):

```powershell
$env:PATH = "H:\DeepSeekWorkspace\PS2-native-recomp\repo\tools\portable\llvm-mingw\bin;H:\DeepSeekWorkspace\PS2-native-recomp\repo\tools\portable\cmake\bin;H:\DeepSeekWorkspace\PS2-native-recomp\repo\tools\portable\ninja;$env:PATH"
cmake --build build/native-Deus-Ex-The-Conspiracy --target ps2videofiltertest
.\build\native-Deus-Ex-The-Conspiracy\ps2videofiltertest.exe
```

If all checks pass, `ps2videofiltertest.exe` prints `0 failed` and exits with `0`. You can also pass `--dump-themes <out_dir>` to inspect raw RGBA renders of the menu.
