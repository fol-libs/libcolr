# Companion CLI

`libcolr` builds a standalone zero-dependency CLI binary (`cmd/main.fol`, `cmd/cli.fol`, `cmd/app.fol`) into `.fol/install/bin/libcolr` via `oslo make build` (or run directly with `oslo make run <subcommand> ...`).

All color output automatically respects `NO_COLOR`, `CLICOLOR`, `CLICOLOR_FORCE`, `FORCE_COLOR`, `TERM`, `COLORTERM`, `$TERM_EXT_OSC`, `NO_OSC44XXX`, and `isatty(STDOUT)`. Commands exit `0` on success and `2` on usage, flag, or parse errors.

## Global Commands & Flags

```sh
libcolr help | --help | -h
libcolr version | --version | -V
```

Every subcommand also accepts `--help` / `-h`.

## Subcommands

### `info` — Inspect a Color

```sh
libcolr info <color>
```

Parses any color supported by `parse_color` and displays a rendered color swatch, nearest CSS4/X11 named color (with CIEDE2000 distance), Hex (6- and 8-digit), RGB, HSL, HSV, HWB, OKLab, OKLCh, CIE Lab (D50), CIE LCh (D50), CIE XYZ (D65), CMYK, X11 16-bit `rgb:`, nearest ANSI 256 index, WCAG relative luminance, and contrast ratios against white and black.

```sh
libcolr info "#663399"
libcolr info "oklch(0.68 0.16 240)"
```

### `convert` — Convert Between Formats

```sh
libcolr convert <format> <color>
```

Supported `<format>` values:

| Group | Accepted `<format>` Names |
|---|---|
| **Hex** | `hex`, `hex-upper`, `hex-alpha`, `hex-short` |
| **CSS RGB / Polar** | `rgb`, `rgba`, `hsl`, `hsla`, `hsv`, `hsva`, `hwb` |
| **Perceptual / CIE** | `oklab`, `oklch`, `oklrab`, `oklrch`, `lab`, `lch` |
| **CSS Color 4 `color(...)`** | `srgb`, `srgb-linear`, `display-p3`, `a98-rgb`, `prophoto-rgb`, `rec2020`, `xyz`, `xyz-d65`, `xyz-d50` |
| **Print / X11** | `cmyk`, `x11` |
| **Terminal / ANSI** | `ansi-fg`, `ansi-bg`, `ansi256-fg`, `ansi256-bg`, `ansi256`, `ansi16` |

```sh
libcolr convert oklch rebeccapurple
libcolr convert display-p3 "#ff0055"
libcolr convert x11 "#120c10"
```

### `mix` — Mix Two Colors

```sh
libcolr mix <c1> <c2> [--space <space>] [--hue <mode>] [--fraction <0.0..1.0>]
```

- `--space`: `oklab` (default), `oklch`, `lab`, `lch` (`lchab`), `hsl`, `srgb` (`rgb`), `linear` (`linear-rgb`)
- `--hue`: `shorter` (default), `longer`, `increasing`, `decreasing`
- `--fraction`: finite float in `0.0..1.0` (default `0.5`)

```sh
libcolr mix "#ff0055" "#00ccff" --space oklch --hue longer --fraction 0.5
```

### `gradient` — Sample a Color Gradient

```sh
libcolr gradient <c1> <c2> [--steps <2..64>] [--space <space>] [--hue <mode>]
```

- `--steps`: integer in `2..64` (default `8`)
- `--space`: same options as `mix` (default `oklch`)
- `--hue`: same options as `mix` (default `shorter`)

```sh
libcolr gradient "#1e1e2e" "#89b4fa" --steps 9 --space oklch
```

### `distinct` — Generate Perceptually Distinct Colors

```sh
libcolr distinct <N> [--seed <int>] [--metric ciede2000|cie76|oklab]
```

- `<N>`: integer in `1..32`
- `--seed`: signed integer PRNG seed (default `42`)
- `--metric`: `ciede2000` (default), `cie76`, `oklab`

```sh
libcolr distinct 6 --seed 42 --metric ciede2000
```

### `contrast` — WCAG 2.1 & APCA Contrast Check

```sh
libcolr contrast <fg> <bg>
```

Prints a live preview swatch, WCAG 2.1 contrast ratio (`:1`) with `AA` / `AAA` pass flags, and polarity-aware APCA `Lc` score.

```sh
libcolr contrast "#cdd6f4" "#1e1e2e"
```

### `paint` — Style Text with SGR & OSC 44xxx

```sh
libcolr paint [--] <text> \
  [--fg <color>] [--bg <color>] \
  [--style <csv>] \
  [--tone <0..255>] [--tone-mode oklab|oklch|srgb] \
  [--bg-tone <0..255>] [--bg-tone-mode oklab|oklch|srgb] \
  [--ns <0|2..31>] \
  [--fg-alpha <0..100>] [--bg-alpha <0..100>] \
  [--force]
```

- Use `--` before `<text>` if `<text>` starts with `-`.
- `--fg` / `--bg` accept `def`/`default`, palette indices (`0..99`, `pN`, `colorN`, `idx:N`), ANSI names (`red`, `bright_blue`, etc.), or any `parse_color` specification.
- `--style` accepts comma-separated tokens: `bold`, `dim`/`dimmed`, `italic`, `underline`, `double`, `curly`, `dotted`, `dashed`, `blink`, `rapid_blink`/`rapid-blink`, `reverse`/`reversed`, `hidden`/`invisible`, `strike`/`strikethrough`, `overline`.
- `--tone-mode` requires `--tone`; `--bg-tone-mode` requires `--bg-tone`.
- `--ns` validates slot `0` or `2..31` (rejects reserved slot `1`).
- `--force` renders unconditionally with `policy_term_full()`, even when stdout is piped.

```sh
libcolr paint "hello" --fg "#89b4fa" --bg "#1e1e2e" --style bold,italic --force
libcolr paint "toned" --fg p4 --tone 145 --tone-mode oklab --ns 4 --fg-alpha 85 --force
```

### `tone-ramp` — Preview OSC 44105 Tone Ramps

```sh
libcolr tone-ramp <color|idx|def|fg|bg> [--mode oklab|oklch|srgb] [--live] [--force]
```

- Offline mode (default): parses `<color>` and computes a 9-step tone ramp via `tone_ramp_colors`.
- `--live`: emits live OSC 44105 toned cells (inline SGR colon syntax for palette indices `0..255`, `pN`, `cN`, `idx:N`, `colorN`, `def`/`default`, or scoped `OSC 44105;use` for `fg` / `bg`).
- `--mode`: `oklab` (default), `oklch`, `srgb`.
- `--force`: renders with `policy_term_full()`.

```sh
libcolr tone-ramp "#61afef" --mode oklch
libcolr tone-ramp 4 --live --mode oklch
```

### `ns-demo` — Interactive OSC 44100 / 44105 / 44101 Showcase

```sh
libcolr ns-demo [--reset] [--force]
```

Derives two OKLCH accent themes for namespace slots `4` (Blue) and `5` (Rose), uploads them atomically inside `DECSET ?2026` sync brackets when OSC 44100 is available (falling back to local `render_with_ns` RGB rendering otherwise), renders OKLab and OKLCh tone ramps (`0..255`), and demonstrates foreground and background opacity badges. Pass `--reset` to reset slots `4` and `5` afterward.

### `probe` — Inspect Terminal Capabilities & Environment

```sh
libcolr probe [--live]
```

Prints detected `enabled`, `profile`, `isatty`, relevant environment variables (`TERM`, `COLORTERM`, `NO_COLOR`, `CLICOLOR`, `CLICOLOR_FORCE`, `FORCE_COLOR`, `TERM_EXT_OSC`, `NO_OSC44XXX`), and `TermCaps` versions (`44100`, `44101`, `44105`, `44001`, `text`). Pass `--live` to run an in-band `probe_term_caps_ms(120)` query over the live TTY.
