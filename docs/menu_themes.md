# In-Game Quick Menu Themes (PlayStation Glass)

Press **`F1`** (or **Guide** / **Select + Start** on a controller) at any time in-game to open the Quick Menu. The menu is rendered directly on the CPU with translucent **PlayStation Glass** cards, rounded active selection pills, accent bars, and keycap badges—completely independent of the game's framebuffer, screenshots, and save states.

Select **`Menu theme`** in the Quick Menu (with **Left** / **Right** or **Enter**) to cycle through all **11** built-in themes live. Your choice is saved automatically to `keys.ini`.

## Available Themes

| Index | `keys.ini` value | Display Name | Style |
| :---: | :--- | :--- | :--- |
| `0` | `dark` | **Dark** | Default PlayStation Glass dark slate with electric blue accent |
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

### Dark (Default) — Change Keys (2-Column Binding Table)
![Dark Theme — Change Keys](images/themes/02-theme-dark-controls.png)

### Light — Main Quick Menu
![Light Theme — Main Quick Menu](images/themes/03-theme-light-main.png)

### PS2 Heritage — Main Quick Menu
![PS2 Theme — Main Quick Menu](images/themes/04-theme-ps2-main.png)

### Xbox — Main Quick Menu
![Xbox Theme — Main Quick Menu](images/themes/05-theme-xbox-main.png)

### Steam — Main Quick Menu
![Steam Theme — Main Quick Menu](images/themes/06-theme-steam-main.png)
