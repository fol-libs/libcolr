# Mixing, Gradients, Harmonies, Contrast, Metrics & Palettes

This chapter covers `libcolr`'s perceptual manipulation, color mixing, gradient sampling, color harmony generation, WCAG/APCA accessibility, color-vision deficiency simulation, perceptual Delta-E metrics, simulated-annealing distinct palettes, and random color generators.

## Manipulation on `Color` (`src/color_ops.fol`)

All manipulation receiver methods on `Color` preserve `.a` (alpha), guard non-finite `NaN`/`Inf` arguments by returning `self`, and return a new 8-byte `Color`:

| Method | Space / Behavior |
|---|---|
| `lighten(amt)` / `darken(amt)` | Adjusts HSL lightness `L ± amt`, clamped to `[0, 1]`. |
| `lighten_oklch(amt)` / `darken_oklch(amt)` | Adjusts perceptual OKLCH lightness `L ± amt` with gamut mapping. |
| `saturate(amt)` / `desaturate(amt)` | Adjusts HSL saturation `S ± amt`, clamped to `[0, 1]`. |
| `saturate_oklch(amt)` / `desaturate_oklch(amt)` | Adjusts perceptual OKLCH chroma `C ± amt` (`>= 0`) with gamut mapping. |
| `rotate_hue(deg)` / `rotate_hue_oklch(deg)` | Rotates hue angle in HSL or OKLCH wrapped to `[0, 360)`. |
| `complement()` | Equivalent to `rotate_hue(180.0)`. |
| `grayscale()` | Perceptual OKLab achromatic (`a = 0, b = 0`, preserving OKLab `L`). |
| `grayscale_luma()` | Rec.709 luminance gray (`0.2126 R + 0.7152 G + 0.0722 B`). |
| `invert()` | Channel-wise `255 - c` inversion. |
| `tint(amt)` / `shade(amt)` | OKLab mix toward white (`#ffffff`) or black (`#000000`), preserving alpha even when `a == 0`. |
| `with_alpha(a)` / `fade_in(amt)` / `fade_out(amt)` | Sets or adjusts alpha in `[0.0, 1.0]`. |
| `with_tone(t)` / `with_tone_mode(t, mode)` / `clear_tone()` / `bake_tone()` | Attaches, clears, or offline-bakes an OSC 44105 tone (`0..255`). |

## Multi-Space Mixing & Gradients (`src/color_mix.fol`)

### Mixing Spaces & Hue Interpolation

`color_mix(a, b, frac)` (or `a.mix(b, frac)`) defaults to **OKLab** (`MIX_OKLAB`) with `channel::HUE_SHORTER`. For explicit control, use `color_mix_in(a, b, frac, mix_space, hue_mode)` (or `a.mix_in(...)`):

- **7 Mixing spaces:** `MIX_SRGB` (`0`), `MIX_LINEAR_RGB` (`1`), `MIX_HSL` (`2`), `MIX_LAB` (`3`), `MIX_LCHAB` (`4`), `MIX_OKLAB` (`5`), `MIX_OKLCH` (`6`).
- **4 CSS Color 4 hue interpolation modes** (for polar spaces `MIX_HSL`, `MIX_LCHAB`, `MIX_OKLCH`): `channel::HUE_SHORTER` (`0`), `channel::HUE_LONGER` (`1`), `channel::HUE_INCREASING` (`2`), `channel::HUE_DECREASING` (`3`).
- **CSS Color 4 correctness:**
  - **Premultiplied alpha weighting:** Mixing an opaque color with `rgba(0, 0, 0, 0)` preserves the opaque color's hue/chroma instead of darkening toward black.
  - **Powerless hues:** Achromatic endpoints (white, black, gray, or `alpha == 0`) carry powerless hue so mixing blue with white in OKLCH stays blue rather than sweeping through magenta/red.

### Multi-Stop Gradients

```fol
typ[exp] GradientStop: rec = {
    pos: flt,
    color: Color,
};

typ[exp] Gradient: rec = {
    stops: vec[GradientStop],
    space: u8,
    hue_mode: u8,
};
```

| Function | Behavior |
|---|---|
| `gradient_new(stops, mix_space, hue_mode)` | Insertion-sorts stops by ascending `.pos` so out-of-order inputs sample cleanly. |
| `gradient_linear(a, b, mix_space)` | Shorthand for a two-stop `[0.0, 1.0]` gradient using `HUE_SHORTER`. |
| `gradient_sample([bor]g, pos)` | Samples color at `pos`, clamping outside the first/last stop. |
| `gradient_sample_n([bor]g, count)` | Samples `count` evenly spaced colors from `0.0` to `1.0` (or midpoint `0.5` when `count == 1`). |
| `css_linear_gradient([bor]g, angle_deg)` | Formats a CSS Color 4 `linear-gradient(<angle>deg in <space>[ <hue_mode> hue], ...)` string. |

## Color Harmonies (`src/color_harmony.fol`)

Available in both classic HSL hue wheel and perceptual OKLCH hue wheel:

| Harmony | Classic HSL | Perceptual OKLCH | Output Count |
|---|---|---|---:|
| Complementary | `harmony_complementary(c)` | `harmony_oklch_complementary(c)` | 2 (`0°`, `+180°`) |
| Analogous | `harmony_analogous(c, spread_deg)` | `harmony_oklch_analogous(c, spread_deg)` | 3 (`-s`, `0°`, `+s`) |
| Triadic | `harmony_triadic(c)` | `harmony_oklch_triadic(c)` | 3 (`0°`, `+120°`, `+240°`) |
| Tetradic | `harmony_tetradic(c)` | `harmony_oklch_tetradic(c)` | 4 (`0°`, `+60°`, `+180°`, `+240°`) |
| Square | `harmony_square(c)` | `harmony_oklch_square(c)` | 4 (`0°`, `+90°`, `+180°`, `+270°`) |
| Split-Complementary | `harmony_split_complementary(c, spread_deg)` | `harmony_oklch_split_complementary(c, spread_deg)` | 3 (`0°`, `180°-s`, `180°+s`) |
| Monochromatic | — | `harmony_monochromatic(c, steps)` | `steps` (OKLCH lightness ramp `0.15..0.90`) |

## Contrast, Accessibility & CVD Simulation (`src/color_contrast.fol`)

### WCAG 2.1 & APCA Contrast

| Function | Specification |
|---|---|
| `color_luminance(c)` | WCAG 2.1 relative luminance `0.2126 R + 0.7152 G + 0.0722 B` in linear sRGB (`[0, 1]`). |
| `color_perceived_brightness(c)` | HSP perceived brightness `sqrt(0.299 r² + 0.587 g² + 0.114 b²)` in `[0, 1]`. |
| `color_contrast_ratio(a, b)` | `(L_hi + 0.05) / (L_lo + 0.05) ∈ [1.0, 21.0]`. |
| `wcag_aa(a, b)` / `wcag_aaa(a, b)` / `wcag_aa_large(a, b)` | Threshold predicates for `>= 4.5`, `>= 7.0`, and `>= 3.0`. |
| `color_is_dark(c)` / `color_is_light(c)` | Compares relative luminance against the exact WCAG crossover `0.179128784747792` (`sqrt(1.05 * 0.05) - 0.05`). |
| `color_text_color(bg)` | Returns white (`#ffffff`) on dark backgrounds, black (`#000000`) on light backgrounds. |
| `color_best_contrast(bg, [bor]candidates)` | Picks the candidate maximizing WCAG contrast ratio against `bg` (falls back to `color_text_color(bg)` when empty). |
| `apca_contrast(fg, bg)` | APCA W3 `0.0.98G-4g` polarity-aware lightness contrast (`L^c`). Composites translucent `fg.a < 255` over `bg` first. Positive for dark text on light background (`~+106` for black on white); negative for light text on dark background (`~-108` for white on black). |

### Color-Vision Deficiency Simulation

`simulate_cvd(c: Color, kind: u8, severity: flt): Color` applies linear-sRGB Machado et al. (2009) / luminance matrices interpolated by `severity ∈ [0.0, 1.0]`:

- `CVD_PROTANOPIA` (`0`)
- `CVD_DEUTERANOPIA` (`1`)
- `CVD_TRITANOPIA` (`2`)
- `CVD_ACHROMATOPSIA` (`3`)

## Perceptual Distance Metrics (`src/color_delta_e.fol`)

All 6 standard color-difference formulas are exported on both `Color` and `model::Lab` with overflow-safe scaling up to `DBL_MAX` magnitudes and NaN propagation:

| Metric | `Color` Function | `model::Lab` Function | Notes |
|---|---|---|---|
| **CIE76** | `delta_e_cie76(a, b)` | `lab_delta_e_cie76(a, b)` | Euclidean distance in CIELAB. |
| **CIE94** | `delta_e_cie94(a, b, textiles)` | `lab_delta_e_cie94(a, b, textiles)` | `textiles = false` uses graphic arts weights (`kL=1, K1=0.045, K2=0.015`); `true` uses textiles (`kL=2, K1=0.048, K2=0.014`). |
| **CIEDE2000** | `delta_e_ciede2000(a, b)` | `lab_delta_e_ciede2000(a, b)` / `lab_delta_e_ciede2000_k(a, b, kl, kc, kh)` | Full Sharma, Wu & Dalal (2005) implementation including chroma/hue compensation and `R_T` rotation term; verified against 26 golden Table 1 reference pairs to `< 0.0002`. |
| **OKLab ΔE** | `delta_e_oklab(a, b)` | — | Euclidean distance in OKLab (`0..~1.2`). |
| **HyAB** | `delta_e_hyab(a, b)` | `lab_delta_e_hyab(a, b)` | Hybrid `|ΔL*| + hypot(Δa*, Δb*)` (accurate for large color differences). |
| **CMC(l:c)** | `delta_e_cmc(a, b, l_wt, c_wt)` | `lab_delta_e_cmc(a, b, l_wt, c_wt)` | Typical weights: `CMC(2:1)` for acceptability, `CMC(1:1)` for perceptibility. |

## Distinct Perceptual Palettes (`src/color_distinct.fol`)

Generates `count` maximally separable colors using simulated annealing in OKLCH space while optimizing minimum pairwise perceptual distance:

```fol
typ[exp] DistinctOpts: rec = {
    metric: u8,         // METRIC_CIEDE2000(0) | METRIC_CIE76(1) | METRIC_OKLAB(2)
    seed: int,          // deterministic PRNG seed (default 42)
    iterations: int,    // annealing steps (default 4000)
    min_lightness: flt, // default 0.15
    max_lightness: flt, // default 0.90
    min_chroma: flt,    // default 0.04
    fixed: vec[Color],  // optional pinned colors preserved at indices 0..len(fixed)-1
};
```

- `distinct_opts_default(): DistinctOpts`
- `distinct_colors(count: int, opts[bor]: DistinctOpts): vec[Color]` — pure deterministic function seeded with `opts.seed`.
- `distinct_colors_os(count: int, opts[bor]: DistinctOpts): vec[Color]` — procedure seeded from `std::rand::from_os()`.
- `distinct_min_distance(colors[bor]: vec[Color], metric: u8): flt` — computes the minimum pairwise distance of a palette in the chosen metric's native scale (`0..100+` for CIEDE2000/CIE76, `0..~1.2` for OKLab).

Fixed colors pinned in `opts.fixed` remain untouched while movable colors optimize against both pinned colors and each other (even when `opts.fixed` contains duplicate entries).

## Random Color Strategies (`src/color_random.fol`)

Six strategies are available for deterministic (`random_color(rng, strategy): DrawColor`) and OS-seeded (`random_color_os(strategy): Color`) sampling:

| Constant | Strategy | Sampling Space |
|---|---|---|
| `RAND_VIVID` (`0`) | Saturated hues | HSL `S ∈ [0.70, 0.98]`, `L ∈ [0.45, 0.65]` |
| `RAND_RGB` (`1`) | Uniform sRGB cube | Uniform `r, g, b ∈ 0..255` |
| `RAND_GRAY` (`2`) | Achromatic gray | Uniform `g ∈ 0..255`, `r = g = b` |
| `RAND_LCH_HUE` (`3`) | Perceptual CIE LCh | `L ∈ [45, 75]`, `C ∈ [35, 80]`, uniform hue, gamut-mapped via OKLab |
| `RAND_OKLCH_HUE` (`4`) | Perceptual OKLCH | `L ∈ [0.55, 0.80]`, `C ∈ [0.10, 0.22]`, uniform hue |
| `RAND_PASTEL` (`5`) | Soft pastels | HSL `S ∈ [0.45, 0.75]`, `L ∈ [0.72, 0.86]` |
