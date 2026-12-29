# OSC 44xxx Protocol Suite & XTerm/Kitty Color OSCs

`libcolr` provides **bidirectional** support for `term`'s OSC 44xxx color extensions alongside standard XTerm and Kitty color OSCs: every protocol includes both **client-side emitters** (string and zero-alloc `vec[u8]`) and **server-side parsers + reply formatters** designed for direct reuse inside terminal emulators.

## Common OSC Framing & Live PTY Queries (`src/osc_core.fol`)

Protocol code constants:
- `OSC_CODE_CAPS = 44000`
- `OSC_CODE_CELL_QUERY = 44001`
- `OSC_CODE_PALETTE_NS = 44100`
- `OSC_CODE_OPACITY = 44101`
- `OSC_CODE_TONES = 44105`

Framing, writers, synchronized updates, and reply readers:
- `osc_term(use_bel)` (`BEL` `0x07` or `ST` `\e\\`), `osc_emit(code, body)`, `osc_emit_term(code, body, use_bel)`
- Zero-alloc `vec[u8]` writers: `write_osc_head(w, code, subcmd)`, `write_osc_end(w)`, `write_osc_kv_str(w, key, val)`, `write_osc_kv_int(w, key, val)`
- Synchronized update (`DECSET ?2026`): `sync_begin()` (`\e[?2026h`), `sync_end()` (`\e[?2026l`), `sync_wrap(frame)` — wrap multi-OSC palette uploads atomically to prevent partial-frame tearing.
- Reply decoding: `osc_parse_reply(raw): OscReply` (`{ ok, code, body }`) accepts 7-bit (`ESC ]` ... `ESC \` / `BEL`), 8-bit C1 (`0x9D` ... `0x9C`), and UTF-8 C1 (`C2 9D` ... `C2 9C`), rejecting unterminated frames and guarding UTF-8 multi-byte sequences containing `0x9C`. `osc_kv_get(body, key)` extracts `key=val` pairs from semicolon-delimited payloads.
- Live TTY queries: `osc_read_reply_ms(timeout_ms)`, `osc_query_raw_ms(request, expected_code, timeout_ms)`, and `osc_query_ms(request, expected_code, timeout_ms)` (toggles `std::term::raw_mode` safely and reads UTF-8-safe replies with bounded timeouts).

## OSC 44000 — Capability Discovery (`src/osc_query.fol`, `src/control.fol`)

### Zero-Round-Trip Environment Discovery

`detect_policy()` parses `$TERM_EXT_OSC` (e.g. `44000:1,44001:1,44100:1,44101:1,44105:1`) via `caps_apply_spec([mut, bor]caps, spec)` unless `NO_OSC44XXX` is truthy (`1`/`true`/`yes`/`on`).

### Live In-Band Probe (SSH / Containers)

`probe_term_caps_ms(timeout_ms: int): TermCaps` enters raw mode once, sends `\e]44000;ask\e\\`, and applies the `have;<csv>` reply via `caps_apply_have`. If `44001` is advertised, it follows up with `44001;ask` to detect `v44001_text`. If `44000` does not reply, it falls back to individual `44100;ask`, `44101;ask`, `44105;ask`, and `44001;ask` probes before restoring terminal mode.

Capability queries on `TermCaps`:
- `caps_has_palette_ns([bor]c)`, `caps_has_opacity([bor]c)`, `caps_has_tones([bor]c)`, `caps_has_cell_query([bor]c)`
- Server helpers: `osc44000_ask()`, `parse_osc44000_is_ask(body)`, `format_osc44000_have(spec, use_bel)` (sanitizes control characters and semicolons).

## OSC 44001 — Cell & Rect Color Introspection (`src/osc_query.fol`)

Queries resolved cell colors, opacity, attributes, color sources, layers, and borders from the terminal grid:

- **Client emitters:**
  - `osc44001_ask()`
  - `osc44001_get(x, y, layer, fields, id)` (sanitizes `layer`, `fields`, and `id`)
  - `osc44001_rect(x, y, w, h, layer, fields, id): str / str` — enforces `1 <= w * h <= 512` and valid layer names.
- **Live PTY queries:**
  - `osc44001_query_cell_ms(x, y, layer, fields, timeout_ms): CellQueryReply`
  - `osc44001_query_cell_id_ms(x, y, layer, fields, id, timeout_ms): CellQueryReply`
  - `osc44001_query_cell_all_layers_ms(x, y, fields, id, timeout_ms): vec[CellQueryReply]` (streams until `44001;end` or OOB)
  - `osc44001_query_rect_ms(x, y, w, h, layer, fields, id, timeout_ms): RectQueryReply`
- **Reply & metadata decoders:**
  - `osc44001_parse_cell(body): CellQueryReply` (`ok`, `empty`, `oob`, `id`, `x`, `y`, `layer`, `fg`, `bg`, `fa`, `ba`, `flags`, `fg_src`, `bg_src`, `layers`, `borders`, `ch`, `cp`)
  - `osc44001_parse_end(body): CellEndReply`
  - `osc44001_parse_rect(body): RectQueryReply` (validates `w * h <= 512` and `len(entries) == w * h`)
  - `parse_cell_src(src_str): CellSrc` — decodes `def`, `rgb`, `idx:<n>` with optional `/<tone>` and `:ns<slot>` (e.g., `idx:1/145:ns4`)
  - `parse_rect_entry(entry): RectCellEntry` — decodes `-`, `#rrggbb/#rrggbb`, or `#rrggbb/#rrggbb/<fa>/<ba>`
- **Server helpers:** `parse_osc44001(body): Osc44001Cmd` (`QRY_CMD_NONE/ASK/GET/RECT`), `osc44001_rect_too_large([bor]cmd)`, `format_osc44001_have(allow_text, use_bel)`.

## OSC 44100 — Palette Namespaces (`src/osc_ns.fol`)

32 isolated palette slots (`NS_MAX_SLOTS = 32`, `NS_STACK_MAX = 16`):
- **Slot `0`:** live terminal default palette.
- **Slot `1`:** **reserved and rejected** (`ns_slot_valid(1) == false`, statically proved by `thm ns_slot_one_rejected`). All builders (`ns_palette_new`, `ns_use`, `ns_select`, `ns_set_one`, `ns_set_palette`, `ns_reset_slot`) return `/ str` errors on slot `1` or out-of-range slots.
- **Slots `2..31`:** writable isolated palettes (`ns_slot_writable(s)`).

### `NamespacePalette` Builder & OKLCH Accent Derivation

```fol
use libcolr: pkg = {"libcolr"};

pro[] upload_theme(): non = {
    // Derive a complete 19-entry dark palette (fg, bg, cursor, c0..c15) from one accent
    var pal: libcolr::NamespacePalette = libcolr::ns_palette_from_accent(
        4,
        libcolr::color_rgb(97, 175, 239),
        true,
    ) || return;

    // Upload atomically inside DECSET ?2026 sync brackets
    var seq: str = libcolr::ns_set_palette([bor]pal) || return;
    var _w: str = std::io::write(libcolr::sync_wrap(seq));
    return;
};
```

Builder & registry functions:
- `ns_palette_new(slot): NamespacePalette / str`
- `ns_palette_fg(p, c)`, `ns_palette_bg(p, c)`, `ns_palette_cursor(p, c)`, `ns_palette_color(p, idx, c)`
- `ns_palette_from_accent(slot, accent, is_dark): NamespacePalette / str`
- `ns_palette_lookup_u24([bor]p, key)`, `ns_palette_resolve_color([bor]p, c, is_bg)`
- `ThemeRegistry`: `theme_registry_new()`, `theme_registry_register([mut, bor]reg, pal)`, `theme_registry_remove([mut, bor]reg, slot)`, `theme_registry_resolve_style([bor]reg, [bor]st)`

Client emitters & server parser:
- Strings: `ns_ask()`, `ns_set_one(slot, key, c)`, `ns_set_wildcard(key, c)`, `ns_set_palette([bor]p)`, `ns_set_palette_wildcard([bor]p)`, `ns_retheme([bor]p)`, `ns_use(slot)`, `ns_select(slot)`, `ns_end()`, `ns_reset_slot(slot)`, `ns_reset_all()`, `ns_scoped(slot, content)`
- Zero-alloc `vec[u8]` writers: `write_ns_use`, `write_ns_select`, `write_ns_end`, `write_ns_reset` (pass `slot < 0` to reset all)
- Server side: `parse_osc44100(body): Osc44100Cmd` (`NS_CMD_NONE/ASK/SET/USE/END/RESET/SELECT`; key IDs `0..255`, `NS_KEY_FG = 256`, `NS_KEY_BG = 257`, `NS_KEY_CURSOR = 258`), `format_osc44100_have(use_bel)` (`\e]44100;have;44100;31\e\\`).

## OSC 44101 — Per-Cell Opacity v2 (`src/osc_opacity.fol`)

Controls foreground and background cell opacity (`0..100%`) independently and orthogonally to namespaces and tones:

- **Client emitters (str):** `opacity_ask()`, `opacity_use(fg_pct, bg_pct)` (pass `-1` to omit a side), `opacity_select(fg_pct, bg_pct)`, `opacity_fg(pct)`, `opacity_bg(pct)`, `opacity_end()`, `opacity_reset()`, `opacity_refresh()`, `opacity_scoped(fg_pct, bg_pct, content)`
- **Zero-alloc `vec[u8]` writers:** `write_opacity_use`, `write_opacity_select`, `write_opacity_end`, `write_opacity_reset`
- **Server side:** `parse_osc44101(body): Osc44101Cmd` (`OP_CMD_NONE/ASK/USE/END/RESET/REFRESH/SELECT`; also accepts legacy bare `<0..100>` background opacity), `format_osc44101_have(use_bel)` (`\e]44101;have;1;fg,bg\e\\`).

## OSC 44105 — Dynamic Palette Tones (`src/osc_tone.fol`, `src/u24.fol`)

Supports all four OSC 44105 surfaces with bit-exact mathematical parity with `term`:

### 1. Tone Curves & 258-Slot Lazy LUT Cache

Tone values `t ∈ 0..255` map `0 → #ffffff` (pure white) and `255 → #000000` (pure black):

| Curve | `Color.tone_mode` | Wire ID | Formula |
|---|---|---|---|
| **OKLab** | `TONE_MODE_OKLAB` (`1`) | `WIRE_TONE_OKLAB` (`0`) | `t = 128` is exact base RGB. Interpolates Ottosson toe-corrected `Lr` linearly toward white (`t < 128`) or black (`t > 128`) with `sqrt(u)` chroma scaling and 10-step binary-search sRGB gamut clamp (`oklch_gamut_u24`). |
| **OKLCH** | `TONE_MODE_OKLCH` (`2`) | `WIRE_TONE_OKLCH` (`1`) | Material-style perceptual lightness ramp `Lr = 1 - t/255`, `L = tone_toe_inv(Lr)`, preserving base OKLCH hue & chroma with binary-search sRGB gamut clamping. |
| **sRGB** | `TONE_MODE_SRGB` (`3`) | `WIRE_TONE_SRGB` (`2`) | Exact integer rounding: `((255*(128-t) + c*t + 64)/128)` for `t < 128`, exact base at `t = 128`, `((c*(255-t) + 63)/127)` for `t > 128`. |

API:
- `apply_color_tone(base_rgb: int, tone_1based: int, mode: int): int` (`0` = untouched, `1..256` = tone `0..255`)
- `build_tone_lut_entries(base_rgb: int, mode: int): vec[int]` (256-entry ramp from a single OKLab conversion)
- `ToneLutCache` (`TONE_CACHE_SLOTS = 258`: `0..255` palette + `TONE_SLOT_DEF_FG = 256` + `TONE_SLOT_DEF_BG = 257`): `tone_cache_new()`, `tone_cache_warm([mut, bor]cache, slot, base_rgb, mode)`, `tone_cache_resolve([bor]cache, slot, base_rgb, tone_1based, mode)`
- `tone_ramp_colors(base: Color, steps: int, wire_mode: int): vec[Color]`

### 2. Inline SGR Colon Tones & Configurable Fallback

- Zero-alloc writers: `write_sgr_toned_index(w, kind, idx, tone, tone_mode)`, `write_sgr_toned_default(w, code, tone, tone_mode)`
- String helpers: `sgr_fg_toned(idx, tone, tone_mode)`, `sgr_bg_toned`, `sgr_ul_toned`, `sgr_ansi_toned(sgr_code, tone, tone_mode)`
- Fallback policies in `ColorPolicy.tone_fallback`:
  - `TONE_FALLBACK_COLON` (`0`, default): emits `38:5:<idx>:<tone>[:<mode>]` so non-44105 terminals degrade cleanly to palette index `<idx>`.
  - `TONE_FALLBACK_BAKE_RGB` (`1`): when `caps_has_tones == false`, pre-computes `bake_tone()` offline and emits 24-bit RGB SGR (`38:2::R:G:B`).
  - `TONE_FALLBACK_STRIP` (`2`): strips tone sub-parameters when `caps_has_tones == false`.

### 3. Scoped OSC 44105 & Live Query

- Client emitters (str): `tone_ask()`, `tone_mode_seq(wire_mode)`, `tone_use(fg_spec, bg_spec, wire_mode)`, `tone_select(fg_spec, bg_spec, wire_mode)`, `tone_end()`, `tone_reset()`, `tone_scoped(fg_spec, bg_spec, wire_mode, content)`, `tone_query_seq(spec, wire_mode)`
- Zero-alloc `vec[u8]` writers: `write_tone_use`, `write_tone_select`, `write_tone_end`, `write_tone_reset`, `write_tone_mode`
- Live query & parser: `tone_parse_query_reply(body): Color / str`, `tone_query_live_ms(spec, wire_mode, timeout_ms): Color / str`
- Server side: `parse_osc44105(body): Osc44105Cmd` (`TONE_CMD_NONE/ASK/USE/SELECT/END/RESET/MODE/QUERY`, preserving per-side `fg_mode` and `bg_mode`), `format_osc44105_have(use_bel)` (`\e]44105;have;1;oklab,oklch,srgb\e\\`), `format_osc44105_color(spec, rgb, use_bel)`.

### 4. Universal `/tone` Tokens

Parsed by `parse_color_token` and formatted by `format_color_tok` / `color_to_tok` (see [Parsing, Named Colors & Formatting](../color-ops/parsing-and-formatting.md)).

## Standard XTerm & Kitty Color OSCs (`src/osc_xterm.fol`)

| Protocol | Client Emitters | Reply Parsers & Server Formatters |
|---|---|---|
| **OSC 4 / 104** (256-color palette) | `osc4_set(idx, c)`, `osc4_set_multi([bor]indices, [bor]colors)`, `osc4_query(idx)`, `osc104_reset(idx)`, `osc104_reset_multi([bor]indices)`, `osc104_reset_all()` | `parse_osc4_reply(raw): Color / str`, `format_osc4_reply(idx, rgb, use_bel)` |
| **OSC 10..19 / 110..119** (default fg/bg/cursor/selection) | `osc_fg_set`/`query`/`reset` (`10`/`110`), `osc_bg_set`/`query`/`reset` (`11`/`111`), `osc_cursor_set`/`query`/`reset` (`12`/`112`), `osc_sel_bg_set`/`query`/`reset` (`17`/`117`), `osc_sel_fg_set`/`query`/`reset` (`19`/`119`), `osc10_chain([bor]specs)` | `parse_osc_rgb_reply(raw): Color / str`, `format_osc_rgb(code, rgb)`, `format_osc_rgb_term(code, rgb, use_bel)` |
| **OSC 21** (Kitty unified color control) | `osc21_set(key, c)`, `osc21_query(key)`, `osc21_reset(key)`, `osc21_unset(key)`, `osc21_batch([bor]items)`, `osc21_transparent_bg(slot_1_to_7, c, opacity_permille)` | `parse_osc21_reply(raw): vec[Osc21Entry] / str`, `format_osc21_reply([bor]items, use_bel)` |
| **OSC 30001 / 30101** (Kitty color stack) | `osc30001_push_colors()`, `osc30101_pop_colors()`, `osc30001_push_slot(slot)`, `osc30101_pop_slot(slot)` (`slot` clamped `0..10`) | — |
| **OSC 8** (Hyperlinks) | `osc8_open(url, id)`, `osc8_close()`, `osc8_link(text, url, id)` (sanitizes C0/C1 control bytes and ID delimiters `:`, `;`; preserves UTF-8) | — |
