# Types, Memory Layout & Zero-Alloc Contract

`libcolr` is built on FOL's `memo` memory model (`fol_model = "memo"` in `build.fol`). Its type layout is engineered so downstream TUI grids (`libftui`) and terminal emulators (`term`) can embed `libcolr` types directly inside hot loops and per-cell buffers with zero heap allocation and zero wrapper conversion.

## Package Namespace & the No-`ali[exp]` Rule

In FOL, `ali[exp]` introduces a **nominal** type distinct from its underlying type. If a package wrapped `Color` or `Style` in `ali[exp]` to re-export it from a submodule, values from the submodule and root package would no longer share type identity.

`libcolr` avoids this completely:

- **Canonical root types** (`Color`, `Style`, `StylePatch`, `Rgb8`, `Rgba8`, `Palette`, `TermCaps`, `ColorPolicy`, `ColorTok`, `ColoredString`, `Alpha[C]`, `ColorPair`, `Gradient`, `GradientStop`, `DistinctOpts`, `DrawColor`, `NamedColor`, `NamedMatch`, `ShouldColorize`, `OscReply`, `Osc44100Cmd`, `NsColorEntry`, `NamespacePalette`, `ThemeRegistry`, `ToneLutRow`, `ToneLutCache`, `Osc44105Cmd`, `Osc44101Cmd`, `Osc44001Cmd`, `CellQueryReply`, `RectQueryReply`, `CellEndReply`, `CellSrc`, `RectCellEntry`, `Osc21Entry`) live directly in `src/` (the root `libcolr` package namespace).
- **Leaf color-science submodules** (`src/math/`, `src/channel/`, `src/encoding/`, `src/white_point/`, `src/adapt/`, `src/space/`, `src/model/`) have zero dependency on the root package and are re-exported directly in `src/lib.fol` via `use[exp]`:

```fol
use[exp] math: loc = {"math"};
use[exp] channel: loc = {"channel"};
use[exp] encoding: loc = {"encoding"};
use[exp] white_point: loc = {"white_point"};
use[exp] adapt: loc = {"adapt"};
use[exp] space: loc = {"space"};
use[exp] model: loc = {"model"};
```

Downstream libraries (such as `libftui`) follow the same rule: re-export the package directly (`use[exp] colr: pkg = {"libcolr"};`) and use `colr::Color` / `colr::Style` directly in cell structs.

## Canonical Zero-Alloc Value Records

### `Color` (8 bytes)

Defined in `src/types.fol`:

```fol
typ[exp] Color: rec = {
    kind: u8,       // KIND_DEFAULT(0) | KIND_INDEX(1) | KIND_RGB(2)
    r: u8,          // red channel, or palette index 0..255 when kind == KIND_INDEX
    g: u8,          // green channel
    b: u8,          // blue channel
    a: u8,          // alpha 0..255 (255 = opaque)
    tone_mode: u8,  // TONE_MODE_DEFAULT(0) | OKLAB(1) | OKLCH(2) | SRGB(3)
    tone: u16,      // 1-based OSC 44105 tone: 0 = untouched, 1..256 = tone 0..255
};
```

Key invariants of `Color`:
- **Total size:** 8 bytes (`6 × u8 + 1 × u16`), zero heap fields.
- **Kind tagging:**
  - `KIND_DEFAULT` (`0`): terminal default foreground/background/underline color (`SGR 39/49/59`).
  - `KIND_INDEX` (`1`): ANSI/XTerm palette index `0..255` stored in `.r`. When converted to RGB or formatted as hex/luminance (`color_resolve_rgb8`), indices resolve through `xterm256_u24`.
  - `KIND_RGB` (`2`): 24-bit sRGB (`r`, `g`, `b`) + 8-bit alpha (`a`).
- **1-based `tone` encoding:** `tone == 0` means no tone modifier is attached; `tone == t + 1` (`1..256`) encodes OSC 44105 tone `t ∈ [0, 255]`. This allows tone `0` (pure white in the tone ramp) to remain distinguishable from "no tone".
- **Equality:** `color_eq` compares full value equality (including `a`, `tone`, and `tone_mode` when `tone > 0`). `color_sgr_eq` ignores `a` (since SGR does not encode 8-bit alpha) for terminal diff comparisons.

### `Rgb8` and `Rgba8`

```fol
typ[exp] Rgb8: rec  = { r: u8, g: u8, b: u8 };
typ[exp] Rgba8: rec = { r: u8, g: u8, b: u8, a: u8 };
```

Constructors: `rgb8_new(r, g, b)`, `rgb8_eq(a, b)`, `rgba8_new(r, g, b, a)`.

### `Style` (~32 bytes)

Defined in `src/types.fol`:

```fol
typ[exp] Style: rec = {
    fg: Color,      // 8 B foreground color + optional tone
    bg: Color,      // 8 B background color + optional tone
    ul: Color,      // 8 B underline color + optional tone
    ul_style: u8,   // UL_OFF(0) | SINGLE(1) | DOUBLE(2) | CURLY(3) | DOTTED(4) | DASHED(5)
    ns_slot: u8,    // OSC 44100 slot: NS_NONE(255), 0, or 2..31
    fg_opacity: u8, // OSC 44101 fg opacity: OPACITY_UNSET(255) or 0..100
    bg_opacity: u8, // OSC 44101 bg opacity: OPACITY_UNSET(255) or 0..100
    attrs: u16,     // bitmask of ATTR_* flags
};
```

Attribute bitmask constants (`u16`):

| Constant | Bit Value | SGR On | SGR Off |
|---|---:|---|---|
| `ATTR_NONE` | `0` | — | — |
| `ATTR_BOLD` | `1` | `1` | `22` (shared with dim) |
| `ATTR_DIM` | `2` | `2` | `22` (shared with bold) |
| `ATTR_ITALIC` | `4` | `3` | `23` |
| `ATTR_BLINK` | `8` | `5` | `25` (shared with rapid blink) |
| `ATTR_REVERSE` | `16` | `7` | `27` |
| `ATTR_HIDDEN` / `ATTR_INVISIBLE` | `32` | `8` | `28` |
| `ATTR_STRIKETHROUGH` | `64` | `9` | `29` |
| `ATTR_OVERLINE` | `128` | `53` | `55` |
| `ATTR_RAPID_BLINK` | `256` | `6` | `25` (shared with blink) |

Underline style constants (`u8`): `UL_OFF` (`0`, SGR `24`), `UL_SINGLE` (`1`, SGR `4`), `UL_DOUBLE` (`2`, SGR `4:2`), `UL_CURLY` (`3`, SGR `4:3`), `UL_DOTTED` (`4`, SGR `4:4`), `UL_DASHED` (`5`, SGR `4:5`).

### `StylePatch` (Tri-State Zero-Alloc Delta)

```fol
typ[exp] StylePatch: rec = {
    mask: u16,       // bitmask of PATCH_FG(1) | BG(2) | UL(4) | UL_STYLE(8) | NS(16) | FG_OPACITY(32) | BG_OPACITY(64)
    fg: Color,
    bg: Color,
    ul: Color,
    ul_style: u8,
    ns_slot: u8,
    fg_opacity: u8,
    bg_opacity: u8,
    add_attrs: u16,
    rem_attrs: u16,
};
```

Unlike `style_overlay` (which can only add attributes and replace non-default colors), `StylePatch` distinguishes between **absent** (mask bit `0`), **explicitly reset** (mask bit `1` with `color_default()` / `UL_OFF` / `NS_NONE` / `OPACITY_UNSET`), and **explicitly set**. `style_diff(from, to)` produces an exact patch such that `style_apply_patch(from, style_diff(from, to))` equals `to` (`style_eq`), and `style_patch_merge(base, over)` composes two patches with zero allocations.

### `Palette` (Zero-Alloc Terminal Palette State)

```fol
typ[exp] Palette: rec = {
    has_fg: bol,
    fg: Rgb8,
    has_bg: bol,
    bg: Rgb8,
    has_ansi: arr[bol, 16],
    ansi: arr[Rgb8, 16],
};
```

Tracks known terminal default fg/bg and ANSI `0..15` colors in fixed-size arrays. Companion helpers in `src/ansi.fol` (`palette_set_fg`, `palette_set_bg`, `palette_set_ansi`, `palette_resolve_u24`, `palette_resolve`, `palette_can_blend`, `palette_mix`, `palette_mix_roles`, `palette_fade`, `palette_fade_style`, `palette_flatten`) enable offline blending, fade-to-background transitions, and `ATTR_REVERSE`/`ATTR_DIM` flattening without guessing unknown terminal defaults (returning `nil` / `-1` whenever an unresolved default or ANSI `0..15` slot is encountered).

## Packed `u24` (`0xRRGGBB`) Fast-Path (`src/u24.fol`)

Terminal emulators and GPU/CPU renderers (such as `term`) frequently operate directly on packed 24-bit `0xRRGGBB` integers (`int`, with `-1` as an invalid/unset sentinel). `src/u24.fol` exposes a complete integer fast-path sharing the exact same perceptual math as the typed models:

| Category | Exported Functions |
|---|---|
| **Pack / Unpack / Bridge** | `u24_pack(r, g, b)`, `u24_r(rgb)`, `u24_g(rgb)`, `u24_b(rgb)`, `color_to_u24(c)`, `color_from_u24(rgb)`, `u24_to_rgb(rgb)`, `rgb_to_u24(c)`, `u24_to_xrgb(rgb)`, `u24_pack_with_trans(rgb, trans_100)`, `u24_opacity_to_alpha(opacity_permille)`, `u24_to_argb_premul(rgb, alpha_u8)` |
| **Integer & CPU Blending** | `u24_blend_srgb(fg, bg, pct)` (rounded `0..100`), `u24_blend_dim(fg, bg, pct)` (truncating `0..100`), `u24_blend_u8(src, dst, a)` (`0..255`), `u24_blend_mode_u8(src, dst, a, mode)` (`0`=over, `1`=add, `2`=screen, `3`=multiply, `4`=inv-overlay) |
| **sRGB / Linear LUTs** | `build_srgb_to_lin_lut()` (256-entry `vec[flt]`), `build_lin_to_srgb_lut()` (4096-entry `vec[u8]`), `lin_to_u8_lut([bor]lut, lin)` |
| **OKLab / OKLCH & Gamut** | `u24_to_oklab(rgb)`, `oklab_to_u24(l, a, b)`, `oklch_gamut_u24(target_l, ok_a, ok_b)`, `oklch_from_hue_u24(l, c, ha, hb, rot_deg)` |
| **OSC 44105 Tone Engine** | `u24_tone_srgb_step(base_rgb, t)`, `clamp_wire_tone_mode(mode)`, `apply_color_tone(base_rgb, tone_1based, mode)`, `build_tone_lut_entries(base_rgb, mode)` |
| **Perceptual Transforms & Contrast** | `u24_mix(rgb1, rgb2, t, use_srgb)`, `u24_lighten(rgb, amt)`, `u24_darken(rgb, amt)`, `u24_saturate(rgb, factor)`, `u24_rotate(rgb, deg)`, `u24_luminance(rgb)`, `u24_contrast(rgb1, rgb2)`, `u24_is_dark(rgb)`, `u24_luma_bt601(rgb)`, `u24_is_dark_bt601(rgb)`, `u24_readable_fg(bg, dark_cand, light_cand)` |

## Formal Theorems Verified by `fol code check`

`libcolr` defines four exported theorems checked statically during `oslo make check`:

- `math::clamp_int_bounds(v, lo, hi: int)`: `lo <= hi -> lo <= clamp_int(v, lo, hi) and clamp_int(v, lo, hi) <= hi`
- `ns_slot_one_rejected`: `ns_slot_valid(1) == false`
- `ns_slot_writable_implies_valid(s: int)`: `ns_slot_writable(s) -> ns_slot_valid(s)`
- `tone_bounds_valid(t: int)`: `tone_valid(t) -> 0 <= t and t <= 255`

## Borrowing & Value Semantics in FOL `memo`

- Small value records (`Color`, `Style`, `StylePatch`, `Rgb8`, `Rgba8`, all `model::*` records) are passed by value or `[bor]` reference with no heap overhead.
- Reusable byte buffers (`vec[u8]`) and registries (`ToneLutCache`, `ThemeRegistry`, `Palette`, `TermCaps`) are mutated in place via `[mut, bor]`.
- Functions that can fail (`parse_color`, `mat3_invert`, `ns_use`, `ns_palette_new`, `osc44001_rect`, `format_css_color4`, `tone_query_live_ms`, etc.) use FOL's recoverable error union `/ str`, handled inline with `|| fallback` or `|| on(err) { ... }`.
