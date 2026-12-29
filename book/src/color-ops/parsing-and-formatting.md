# Parsing, Named Colors & Formatting

`libcolr` ships a strict universal parser (`src/parse.fol`), the complete 148-entry CSS Color 4 / X11 named color table (`src/color_named.fol`), and a comprehensive formatter suite (`src/format.fol`).

## Universal Parser (`parse_color` / `parse`)

`libcolr::parse_color(spec: str): Color / str` (and its alias `libcolr::parse`) trims surrounding whitespace and recognizes all of the following syntaxes:

| Format Family | Accepted Examples | Details |
|---|---|---|
| **Hex** (with or without `#`) | `#f0a`, `#f0a8`, `#663399`, `#11223380`, `#fff888000`, `#ffff88880000`, `663399` | Supports 3, 4, 6, 8, 9, and 12 hex digits (`#RGB`, `#RGBA`, `#RRGGBB`, `#RRGGBBAA`, 12-bit/16-bit channels shifted down to 8-bit). |
| **CSS Named & `transparent`** | `rebeccapurple`, `cornflowerblue`, `slategray`, `slategrey`, `transparent` | Case-insensitive lookup across all 148 CSS4/X11 names plus `transparent` (`rgba(0,0,0,0)`). |
| **X11 `rgb:`** | `rgb:f/8/0`, `rgb:ff/88/00`, `rgb:ffff/8888/0000` | 1 to 4 hex digits per channel (`1` repeats nibble, `3`/`4` shifts to top 8 bits). |
| **CSS `rgb()` / `rgba()`** | `rgb(255, 136, 0)`, `rgb(100% 50% 0% / 50%)`, `rgba(10, 20, 30, 0.5)` | Enforces CSS Color 4 grammar: cannot mix commas and `/`, cannot mix percentages and numbers in legacy comma syntax, supports `none` only in modern space-separated syntax. |
| **CSS `hsl()` / `hsla()` / `hsv()` / `hsva()`** | `hsl(120deg 100% 50%)`, `hsl(0.5turn 80% 40% / 0.8)`, `hsla(240, 100%, 50%, 0.5)` | Angle units: bare degrees, `deg`, `rad`, `turn`, `grad`. Legacy comma `hsl()` requires `%` on saturation and lightness. |
| **CSS `hwb()`** | `hwb(210 20% 30%)`, `hwb(0 200% 100%)` | Space-separated CSS Color 4 syntax; normalizes `w + b >= 1`. |
| **CSS `oklab()` / `oklch()` / `oklrab()` / `oklrch()`** | `oklab(0.6 -0.1 -0.1)`, `oklch(68% 0.16 240 / 0.9)`, `oklrch(0.7 0.15 29)` | Space-separated syntax; percentage `a`/`b`/`c` scale by `0.4`, lightness scales by `1.0`. Gamut-mapped into sRGB. |
| **CSS `lab()` / `lch()`** | `lab(50 40 30)`, `lch(60 50 120deg / 0.5)` | D50 illuminant with Bradford D50→D65 adaptation and perceptual OKLCH clipping into sRGB; `%` maps `a`/`b` to `±125` and `c` to `150`. |
| **CSS `cmyk()` / `device-cmyk()`** | `cmyk(0% 100% 67% 0% / 0.5)`, `device-cmyk(0.1, 0.2, 0.3, 0.0)` | Accepts fractions `0..1` or percentages `0%..100%`. |
| **CSS `gray()` / `grey()`** | `gray(50%)`, `grey(0.25 / 0.8)` | Single luminance channel with optional alpha. |
| **CSS Color 4 `color(...)`** | `color(display-p3 0.5 0.5 0.5)`, `color(srgb-linear 0.2 0.4 0.8)`, `color(a98-rgb ...)`, `color(prophoto-rgb ...)`, `color(rec2020 ...)`, `color(xyz ...)`, `color(xyz-d50 ...)`, `color(xyz-d65 ...)` | Performs full space conversion + Bradford white-point adaptation + perceptual gamut mapping into sRGB. |
| **ANSI SGR Escape Sequences** | `\e[31m`, `\e[91:145:1m`, `\e[38;5;196m`, `\e[38;2;10;20;30m`, `\e[38:2::10:20:30:145:1m`, `\e[39m`, `\e[59m`, `\e[m` | Parses standard (`30..37`, `40..47`), bright (`90..97`, `100..107`), default (`39`, `49`, `59`, `0`, empty), 256-color (`38/48/58;5;N`), 24-bit RGB (semicolon and ITU colon with or without colorspace ID), and inline OSC 44105 `:tone[:mode]` sub-parameters. |
| **Kitty `@opacity` Suffix** | `#120c10@800`, `#ff0000@50%`, `#ff0000@0.5` | Any valid color followed by `@<permille|float|pct>` sets `Color.a` accordingly. |

### Specialized Parsers

- `parse_u24(spec: str): int` — Fast packed `0xRRGGBB` parser (returns `-1` on failure; rejects `@opacity` and non-color bare integers like `"300"`). Accepts `#hex`, bare 6-digit hex, X11 `rgb:`, CSS functional forms, and named colors.
- `parse_opacity_permille(spec: str): int` — Extracts `@opacity` as `0..1000` permille (or `-1` if absent/invalid). Accepts percentages (`@50%` → `500`), floats (`@0.5` → `500`), and integers (`@800` → `800`).
- `parse_colored_spec(spec: str): Color / str` — Maps ANSI terminal color names (`black`, `red`, `green`, `yellow`, `blue`, `magenta`, `purple`, `cyan`, `white`, and `bright_*` / `bright *` variants) directly to `KIND_INDEX` (`0..15`), falling back to `parse_color(spec)` for arbitrary specs.
- `parse_tone_mode(spec: str): int` — Maps `"oklab"`/`"lab"`/`"0"` → `WIRE_TONE_OKLAB` (`0`), `"oklch"`/`"lch"`/`"1"` → `WIRE_TONE_OKLCH` (`1`), `"srgb"`/`"rgb"`/`"linear"`/`"2"` → `WIRE_TONE_SRGB` (`2`), or `-1`.
- `parse_uint_strict(s: str): int`, `hex_val_byte(b: int): int`, `is_plain_idx_digits(s: str): bol`, `wire_tone_to_u8(m: int): u8`.

### Universal `/tone` Color Token Parser (`parse_color_token`)

Matches `term`'s universal color token grammar for OSC 44105, borders, layers, and UI widgets:

```fol
typ[exp] ColorTok: rec = {
    kind: u8,       // COL_TOK_NONE(0) | RGB(1) | IDX(2) | DEF(3) | FG(4) | BG(5)
    rgb: int,       // packed 0xRRGGBB when kind == COL_TOK_RGB
    idx: int,       // 0..255 when kind == COL_TOK_IDX, else -1
    delta: int,     // legacy +/-delta (-100..+100) when tone == 0
    tone: int,      // 1-based tone (0 = none, 1..256 = tone 0..255)
    tone_mode: int, // WIRE_TONE_* or -1 when omitted
};
```

Accepted token forms:
- Palette index: `p1/145`, `c1/145`, `color1/145`, `idx:1/145`, `1/145`, `p4/200:oklch`
- Terminal semantic slots: `def/128`, `default/128`, `fg/60`, `bg/220:oklab`
- Explicit RGB: `#e06c75/145`, `rgb:ff/88/00/145:oklch`, `rgb(255 0 0 / 50%)/145`, `000100/128`
- Legacy lightness deltas (when no `/tone` is present): `bg+12`, `fg-20`, `color(display-p3 1 0 0)+10`

## Named Colors (`src/color_named.fol`)

All **148** CSS Color 4 / X11 named colors are compiled in (including both `gray`/`grey` spellings: `darkgray`/`darkgrey`, `darkslategray`/`darkslategrey`, `dimgray`/`dimgrey`, `gray`/`grey`, `lightgray`/`lightgrey`, `lightslategray`/`lightslategrey`, `slategray`/`slategrey`, plus `rebeccapurple`).

| Function | Signature | Description |
|---|---|---|
| `named_u24` | `(low: str): int` | Lowercase exact lookup returning `0xRRGGBB` or `-1`. |
| `named_lookup` | `(name: str): opt[Color]` | Trimmed, case-insensitive lookup returning `opt[Color]`. |
| `color_from_name` | `(name: str): Color / str` | Error-reporting lookup (`"unknown named color"`). |
| `all_named_colors` | `(): vec[NamedColor]` | Returns all 148 `{ name: str, rgb: int }` entries. |
| `nearest_named_color` | `(c: Color): NamedMatch` | Checks exact `u24` match first (`delta_e = 0.0`), then searches all 148 entries by **CIEDE2000** distance and returns `{ name, color, delta_e }`. |

## Formatters (`src/format.fol`)

Every formatter is available both as a free function (`format_*`) and as a receiver method on `Color`:

| Free Function | `Color` Method | Example Output (`#663399`) |
|---|---|---|
| `format_hex(c)` | `c.to_hex()` | `#663399` |
| `format_hex_upper(c)` | `c.to_hex_upper()` | `#663399` (uppercase hex digits) |
| `format_hex_alpha(c)` | `c.to_hex_alpha()` | `#663399ff` |
| `format_hex_short(c)` | `c.to_hex_short()` | `#639` (falls back to 6/8-hex when channels are not multiples of 17) |
| `format_css_rgb(c)` | `c.to_css_rgb()` | `rgb(102, 51, 153)` |
| `format_css_rgba(c)` | `c.to_css_rgba()` | `rgba(102, 51, 153, 1.000)` |
| `format_css_hsl(c)` | `c.to_css_hsl()` | `hsl(270.0, 50.0%, 40.0%)` |
| `format_css_hsla(c)` | `c.to_css_hsla()` | `hsla(270.0, 50.0%, 40.0%, 1.000)` |
| `format_css_hsv(c)` | `c.to_css_hsv()` | `hsv(270.0, 66.7%, 60.0%)` |
| `format_css_hsva(c)` | `c.to_css_hsva()` | `hsva(270.0, 66.7%, 60.0%, 1.000)` |
| `format_css_hwb(c)` | `c.to_css_hwb()` | `hwb(270.0 20.0% 40.0%)` |
| `format_css_oklab(c)` | `c.to_css_oklab()` | `oklab(0.4403 0.0882 -0.1339)` |
| `format_css_oklch(c)` | `c.to_css_oklch()` | `oklch(0.4403 0.1603 303.37)` |
| `format_oklrab(c)` | `c.to_oklrab_str()` | `oklrab(...)` |
| `format_oklrch(c)` | `c.to_oklrch_str()` | `oklrch(...)` |
| `format_css_lab(c)` | `c.to_css_lab()` | `lab(...)` (D50) |
| `format_css_lch(c)` | `c.to_css_lch()` | `lch(...)` (D50) |
| `format_css_cmyk(c)` | `c.to_css_cmyk()` | `cmyk(33.3% 66.7% 0.0% 40.0%)` |
| `format_css_color4(c, space)` | `c.to_css_color4(space)` | `color(display-p3 ...)` (`srgb`, `srgb-linear`, `display-p3`, `a98-rgb`, `prophoto-rgb`, `rec2020`, `xyz`, `xyz-d65`, `xyz-d50`; returns `str / str`) |
| `format_x11_rgb(c)` | `c.to_x11_rgb()` | `rgb:6666/3333/9999` (16-bit X11) |
| `format_ansi_fg_truecolor(c)` | `c.to_ansi_fg_truecolor()` | `\e[38;2;102;51;153m` (or colon syntax when toned, `\e[39m` for default) |
| `format_ansi_bg_truecolor(c)` | `c.to_ansi_bg_truecolor()` | `\e[48;2;102;51;153m` |
| `format_ansi_fg_256(c)` | `c.to_ansi_fg_256()` | `\e[38;5;N m` |
| `format_ansi_bg_256(c)` | `c.to_ansi_bg_256()` | `\e[48;5;N m` |
| `color_to_tok([bor]c)` | `c.to_tok()` | `p4/145:oklch`, `#663399`, `def` |
| `format_color_tok([bor]tok)` | — | Formats any `ColorTok` back to canonical token text. |

Packed `u24` formatters: `format_u24_hex(rgb)`, `format_u24_hex_upper(rgb)`, `format_u24_x11(rgb)`, `hex_byte4(v)`, and `tone_mode_name(mode)`.
