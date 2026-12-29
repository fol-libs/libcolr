# Terminal Styling, Environment Policy & Zero-Alloc Diffing

`libcolr` unifies fluent CLI string styling (`ColoredString`), environment-driven color control (`ColorPolicy` / `ShouldColorize`), ANSI text inspection (`strip_ansi`, `visible_len`), and zero-allocation per-cell diff emission (`write_style_delta`) over a single canonical `Style` record.

## Fluent Styling API (`Style` & `ColoredString`)

Every styling method exists on **both** the zero-alloc `Style` record (`src/style_ops.fol`) and `ColoredString` (`src/colored.fol`), and the most common methods are also forwarded directly on `str` (e.g., `"ok".green().bold().render()`).

### Constructors & Entry Points

- `style_default()` / `style_new()` — empty plain `Style`
- `style_fg(c)`, `style_bg(c)`, `style_fg_bg(fg, bg)`
- `paint(text: str): ColoredString` / `text.colored(): ColoredString`

### Color Methods

| Category | Methods |
|---|---|
| **Foreground ANSI 16** | `black`, `red`, `green`, `yellow`, `blue`, `magenta`, `purple` (alias of `magenta`), `cyan`, `white`, `bright_black`, `bright_red`, `bright_green`, `bright_yellow`, `bright_blue`, `bright_magenta`, `bright_purple`, `bright_cyan`, `bright_white` |
| **Background ANSI 16** | `on_black`, `on_red`, `on_green`, `on_yellow`, `on_blue`, `on_magenta`, `on_purple`, `on_cyan`, `on_white`, `on_bright_black`, `on_bright_red`, `on_bright_green`, `on_bright_yellow`, `on_bright_blue`, `on_bright_magenta`, `on_bright_purple`, `on_bright_cyan`, `on_bright_white` |
| **Dynamic / Indexed / RGB** | `with_fg(c)`, `with_bg(c)`, `with_ul(c)`, `color(c)`, `on_color(c)`, `underline_color(c)`, `ansi256(idx)`, `on_ansi256(idx)`, `truecolor(r, g, b)`, `on_truecolor(r, g, b)`, `custom_color(rgb8)`, `on_custom_color(rgb8)`, `color_str(spec)`, `on_color_str(spec)`, `hex(spec)`, `on_hex(spec)`, `underline_rgb(r, g, b)`, `underline_ansi256(idx)` |
| **Text Attributes** | `bold`, `dimmed`, `italic`, `blink`, `rapid_blink`, `reversed`, `hidden`, `strikethrough`, `overline` |
| **Extended Underlines** | `underline` (`4m`), `underline_double` (`4:2m`), `underline_curly` (`4:3m`), `underline_dotted` (`4:4m`), `underline_dashed` (`4:5m`) |
| **Clearing & Inspection** | `normal` / `clear_style` (clears attrs & underline style while preserving colors), `clear` (resets everything), `clear_fg` / `clear_fgcolor`, `clear_bg` / `clear_bgcolor`, `clear_ul`, `clear_tone`, `clear_ns`, `clear_opacity`, `is_plain` |
| **OSC 8 Hyperlinks (`ColoredString`)** | `link(url)`, `link_id(url, id)` (strips control bytes and delimiters from IDs, preserves UTF-8) |
| **OSC 44xxx Modifiers** | `ns(slot)`, `tone(t)`, `on_tone(t)`, `ul_tone(t)`, `tone_mode(m)`, `tone_oklab(t)`, `tone_oklch(t)`, `tone_srgb(t)`, `on_tone_oklab(t)`, `on_tone_oklch(t)`, `on_tone_srgb(t)`, `fg_opacity(pct)`, `bg_opacity(pct)`, `opacity(fg_pct, bg_pct)`, plus `ColoredString`-only `scoped_tone()` and `scoped_tone_spec(fg_spec, bg_spec, wire_mode)` |

### Rendering & Output Methods (`ColoredString`)

| Procedure | Behavior |
|---|---|
| `cs.render()` | Detects environment policy (`detect_policy()`) and renders SGR + OSC sequences (or raw `cs.input` when disabled/plain). |
| `cs.render_with([bor]pol)` | Renders under an explicit `ColorPolicy`. |
| `cs.render_with_ns([bor]pol, [bor]pal)` | If terminal lacks OSC 44100 (`caps_has_palette_ns == false`), resolves indexed/default colors and scoped `/tone` specs against the local `NamespacePalette` and emits direct RGB SGR instead. |
| `cs.render_with_registry([bor]pol, [bor]reg)` | Same local fallback across a multi-slot `ThemeRegistry`. |
| `cs.render_forced()` | Renders unconditionally with `policy_term_full()`. |
| `cs.print()`, `cs.println()`, `cs.eprint()`, `cs.eprintln()` | Writes rendered output to stdout or stderr. |

## Nested Reset Restoration & ANSI Utilities (`src/ansi.fol`)

When styled strings are interpolated inside an outer styled string, inner `\e[0m` (or `\e[m` / compound `\e[0;32m`) resets would normally strip the outer style from trailing text. `escape_inner_reset_sequences(input, outer_prefix)` handles this automatically during `style_paint_with` and `ColoredString.render_with`:

- Re-emits `outer_prefix` after bare resets (`\e[m`, `\e[0m`, `\e[00m`).
- Splits compound resets (`\e[0;32m` → `\e[0m<outer_prefix>\e[32m`) so trailing inner parameters are preserved.
- Skips `0` inside extended color payloads (`\e[38;5;0m`, `\e[38;2;255;0;128m`) and private CSI sequences (`\e[>4;0m`).
- Orders closing OSC tags (`\e]8;;\e\\`, `\e]44105;end\e\\`, `\e]44101;end\e\\`, `\e]44100;end\e\\`, and UTF-8 C1 equivalents) before re-emitting the outer style.

Additional ANSI and terminal width utilities in `src/ansi.fol`:
- `strip_ansi(s: str): str` — strips 7-bit ESC, 8-bit C1 (`0x9B`/`0x9D`/etc.), and UTF-8 C1 (`C2 9B`/`C2 9D`/etc.) CSI, OSC, DCS, APC, PM, SOS, and nF sequences while preserving valid UTF-8 text (including UTF-8 sequences containing byte `0x9C`).
- `utf8_char_width(cp: int): int` — returns `0`, `1`, or `2` terminal cell columns for a Unicode scalar value.
- `visible_len(s: str): int` — strips ANSI sequences and computes display column width across ASCII, accented characters, combining marks, CJK wide glyphs, emoji, skin-tone modifiers, and ZWJ sequences.
- `xterm256_u24(idx)`, `xterm256_color(idx)`, `rgb8_to_ansi256_fast(rgb8)` (O(1) Euclidean RGB cube/gray quantization), `color_to_ansi256(c)` (perceptual OKLab nearest index `16..255`), `color_to_ansi16(c)` (perceptual OKLab nearest index `0..15`).

## Environment Policy & Profile Downgrade (`src/control.fol`)

### `ColorPolicy` & `ShouldColorize`

```fol
typ[exp] ColorPolicy: rec = {
    enabled: bol,
    profile: u8,       // PROFILE_NONE(0) | ANSI16(1) | ANSI256(2) | TRUECOLOR(3)
    sgr_mode: u8,      // SGR_COLON(0) | SGR_LEGACY(1)
    tone_fallback: u8, // TONE_FALLBACK_COLON(0) | BAKE_RGB(1) | STRIP(2)
    caps: TermCaps,
};
```

Presets: `policy_plain()`, `policy_truecolor()`, `policy_term_full()`.

`detect_policy_from_env(...)` implements deterministic evaluation without touching process environment state, and `detect_policy()` feeds it live `std::os::env` + `std::term::isatty(STDOUT)`:

1. **OSC 44xxx capability discovery:** If `NO_OSC44XXX` is truthy (`1`/`true`/`yes`/`on`), disables 44xxx; otherwise parses `$TERM_EXT_OSC`.
2. **Color profile detection (`detect_profile_from_env`):**
   - `TERM == "dumb"` → `PROFILE_NONE`
   - `COLORTERM` contains `truecolor` or `24bit` → `PROFILE_TRUECOLOR`
   - Empty `TERM` → `PROFILE_NONE` (promoted to `PROFILE_TRUECOLOR` if `$TERM_EXT_OSC` reports capabilities and `TERM != "dumb"`)
   - `TERM` contains `direct` or `kitty` → `PROFILE_TRUECOLOR`
   - `TERM` contains `256color` → `PROFILE_ANSI256`
   - Otherwise → `PROFILE_ANSI16`
3. **Color enablement precedence (lowest → highest):**
   - Default: `is_tty and profile != PROFILE_NONE`
   - `CLICOLOR == "0"` → disables
   - `NO_COLOR` non-empty → disables
   - `CLICOLOR_FORCE` non-empty and `!= "0"`, or truthy `FORCE_COLOR` → enables (promoting `PROFILE_NONE` to `PROFILE_TRUECOLOR`)
   - Programmatic override (`OVERRIDE_FORCE_ON` / `OVERRIDE_FORCE_OFF`, or `ShouldColorize.set_override(bol)` / `unset_override()`) → highest precedence.

### Automatic Profile Downgrade

| Target Profile | `KIND_RGB` Emission | `KIND_INDEX (16..255)` Emission | Underline Color (`58`) | Inline Colon Tone |
|---|---|---|---|---|
| `PROFILE_TRUECOLOR` | `38:2::R:G:B` (or `38;2;R;G;B` in `SGR_LEGACY`) | `38:5:N` (or `38;5;N`) | Emitted | Emitted (unless `SGR_LEGACY` or `TONE_FALLBACK_STRIP`) |
| `PROFILE_ANSI256` | Quantized via `rgb8_to_ansi256_fast` → `38:5:N` | `38:5:N` | Emitted | Per `tone_fallback` |
| `PROFILE_ANSI16` | Quantized via `color_to_ansi16` → `30..37`/`90..97` | `color_to_ansi16` → `30..37`/`90..97` | Suppressed | Stripped (never leaks `58:` or `38:5:N:T`) |
| `PROFILE_NONE` / disabled | Suppressed | Suppressed | Suppressed | Suppressed |

## Zero-Alloc Byte Writers & Minimal Per-Cell Diffing (`src/style_write.fol`)

Every serializer appends directly into a caller-owned `[mut, bor] vec[u8]` buffer using zero-alloc primitives (`buf_push_byte`, `buf_push_str`, `buf_push_uint`, `buf_push_hex2`, `buf_push_hex_rgb`):

| Procedure | Purpose |
|---|---|
| `write_fg(w, [bor]col, [bor]pol)` | Emits single foreground SGR (`\e[...m`). |
| `write_bg(w, [bor]col, [bor]pol)` | Emits single background SGR. |
| `write_ul(w, [bor]col, [bor]pol)` / `write_ul_color` / `write_ul_color_opts(..., workarounds)` | Emits underline color SGR (`58:...m`; `workarounds = true` forces colon syntax for `58:2::R:G:B` even in `SGR_LEGACY`). |
| `write_ul_style(w, ul_style)` | Emits `\e[24m`, `\e[4m`, or `\e[4:2..5m`. |
| `write_style(w, [bor]st, [bor]pol)` / `write_style_sgr` | Emits one combined SGR sequence (`\e[1;3;31;44m`) for all active attributes and colors. |
| `write_style_delta(w, [bor]cur, [bor]next, [bor]pol)` | Emits only the minimal escape transitions from `cur` to `next`. |
| `write_style_delta_opts(w, [bor]cur, [bor]next, [bor]pol, monochrome_on_no_color, workarounds)` | Full control over monochrome attribute emission when colors are disabled and legacy underline workarounds. |

### `write_style_delta` Guarantees

- **Zero allocations per cell:** Operates purely on stack scalars and pushes bytes into `w`.
- **Idempotent no-op:** Returns immediately with 0 bytes written when `style_eq(cur, next)` is true, or when transitioning between semantically identical defaults (`NS_NONE ↔ 0`, `OPACITY_UNSET ↔ 100`, or `tone_mode` differences when `tone == 0`).
- **Paired attribute reset accuracy:** Handles shared SGR reset codes correctly:
  - `ATTR_BOLD` (`1`) and `ATTR_DIM` (`2`) share reset `22m`; turning off bold while dim remains active emits `\e[22m\e[2m`.
  - `ATTR_BLINK` (`5`) and `ATTR_RAPID_BLINK` (`6`) share reset `25m`; turning off blink while rapid blink stays active emits `\e[25m\e[6m`.
- **Monochrome under `NO_COLOR`:** By default (`monochrome_on_no_color = true`), `write_style_delta` suppresses color and OSC 44xxx output when `pol.enabled == false` while still emitting bold, italic, underline, reverse, strikethrough, and overline transitions so TUIs remain legible under `NO_COLOR=1`.
- **Direct OSC 44100 / 44101 transitions:** Emits `44100;select;<slot>` and `44101;select;[fg=<p>][;bg=<p>]` (stack-free direct selection) only when namespace slot or opacity actually changes and the corresponding capability bit is active in `pol.caps`.

String-returning wrappers `style_to_sgr([bor]st)`, `style_to_sgr_with([bor]st, [bor]pol)`, `style_paint([bor]st, text)`, and `style_paint_with([bor]st, text, [bor]pol)` layer directly on top of the byte writers.
