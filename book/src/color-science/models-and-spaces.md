# Color Models, Working Spaces & Gamut Mapping

`libcolr`'s color science layer lives in leaf submodules re-exported directly from the root package: `libcolr::model`, `libcolr::space`, and `libcolr::math`. Every color model is a tiny stack-allocated value record implementing both shared protocol standards defined in `src/model/lib.fol`:

```fol
std[exp] GamutCheck: pro = {
    fun in_gamut(): bol;
};

std[exp] ColorModel: pro = {
    fun to_srgb_vec(): math::Vec3;
    fun in_gamut(): bol;
};
```

## All 23 Color Models (`libcolr::model`)

### Device-Dependent RGB & Chromaticity (`src/model/rgb.fol`)

| Type | Fields | Constructors & Conversions | Notes |
|---|---|---|---|
| `Rgb` | `r, g, b: flt` | `rgb_new`, `rgb_from_vec`, `rgb_clamp`, `rgb_to_rgba`, `rgba_to_rgb`, `rgb_to_linear`, `rgb_from_linear` | Encoded sRGB in `[0.0, 1.0]` (unclamped floats allowed for wide-gamut intermediates). |
| `Rgba` | `r, g, b, a: flt` | `rgba_new`, `rgb_to_rgba`, `rgba_to_rgb` | Floating-point sRGB with clamped alpha `a ∈ [0.0, 1.0]`. |
| `Rgb16` | `r, g, b: u16` | `rgb16_new`, `rgb_to_rgb16`, `rgb16_to_rgb` | 16-bit per channel (`0..65535`); always `in_gamut() == true`. |
| `LinearRgb` | `r, g, b: flt` | `linear_rgb_new`, `linear_rgb_to_srgb`, `srgb_to_linear_rgb` | Linear-light sRGB (`EOTF` decoded). |
| `Rgi` | `r, g, i: flt` | `rgi_new`, `rgb_to_rgi`, `rgi_to_rgb` | Normalized chromaticity `(r, g) = (R/(R+G+B), G/(R+G+B))` decoupled from intensity `I = (R+G+B)/3`. |

### Polar Device-Dependent Models (`src/model/polar.fol`)

Hue angles `h` are in degrees wrapped to `[0.0, 360.0)`.

| Type | Fields | Constructors & Conversions | Notes |
|---|---|---|---|
| `Hsv` | `h, s, v: flt` | `hsv_new`, `rgb_to_hsv`, `hsv_to_rgb` | Hexcone Hue-Saturation-Value (`s, v ∈ [0, 1]`). |
| `Hsl` | `h, s, l: flt` | `hsl_new`, `rgb_to_hsl`, `hsl_to_rgb` | Hexcone Hue-Saturation-Lightness (`s, l ∈ [0, 1]`). |
| `Hsi` | `h, s, i: flt` | `hsi_new`, `rgb_to_hsi`, `hsi_to_rgb` | Trigonometric undistorted hue (`atan2`) and average intensity `(R+G+B)/3`. `in_gamut()` verifies the reconstructed RGB lies within `[0, 1]`. |
| `EHsi` | `h, s, i: flt` | `ehsi_new`, `rgb_to_ehsi`, `ehsi_to_rgb` | Extended HSI rescaling saturation by the hue- and intensity-dependent maximum so every `(h, s, i)` with `s, i ∈ [0, 1]` stays strictly inside the RGB cube. |
| `Hwb` | `h, w, b: flt` | `hwb_new`, `rgb_to_hwb`, `hwb_to_rgb` | CSS Color 4 Hue-Whiteness-Blackness; normalizes `w + b >= 1` into achromatic gray `w / (w + b)` with overflow and non-finite guards. |

### Video / Broadcast & Subtractive (`src/model/ycbcr.fol`, `src/model/cmyk.fol`)

| Type | Fields | Supporting Enums & Conversions | Notes |
|---|---|---|---|
| `YCbCr` | `y, cb, cr: flt` | `YCbCrModel` (`Rec601`, `Rec709`, `Rec2020`, `Jpeg`), `YCbCrRange` (`Full`, `Studio`); `ycbcr_new`, `rgb_to_ycbcr`, `ycbcr_to_rgb` | Exact luma weights `(K_R, K_G, K_B)`: Rec.601/JPEG `(0.299, 0.587, 0.114)`, Rec.709 `(0.2126, 0.7152, 0.0722)`, Rec.2020 `(0.2627, 0.6780, 0.0593)`. Studio range maps luma to `16..235` and chroma to `16..240`. `ColorModel` methods default to `Rec601` + `Full`. |
| `Cmyk` | `c, m, y, k: flt` | `cmyk_new`, `rgb_to_cmyk`, `cmyk_to_rgb` | Subtractive device CMYK in `[0, 1]` with pure-black (`k = 1`) zero-division guard. |

### Device-Independent CIE Models (`src/model/cie.fol`)

Uses exact CIE constants `ε = 216/24389` (`0.008856451679035631`) and `κ = 24389/27` (`903.2962962962963`).

| Type | Fields | Constructors & Conversions | Notes |
|---|---|---|---|
| `Xyz` | `x, y, z: flt` | `xyz_new`, `rgb_to_xyz`, `xyz_to_rgb` | CIE 1931 XYZ (sRGB bridge uses D65). |
| `XyY` | `x, y, lum: flt` | `xyy_new`, `xyz_to_xyy(c, wp)`, `xyy_to_xyz`, `rgb_to_xyy`, `xyy_to_rgb` | Chromaticity `(x, y)` + luminance `Y` (`lum`). |
| `Lms` | `l, m, s: flt` | `LmsModel` (`Bradford`, `VonKries`, `HuntPointerEstevez`, `Cat02`, `Cat16`); `lms_new`, `lms_matrix`, `xyz_to_lms`, `lms_to_xyz`, `rgb_to_lms`, `lms_to_rgb` | 5 cone-response matrices; `ColorModel` methods use `Bradford`. |
| `Lab` | `l, a, b: flt` | `lab_new`, `xyz_to_lab_wp`, `lab_to_xyz_wp`, `rgb_to_lab`, `lab_to_rgb`, `rgb_to_lab_d50`, `lab_d50_to_rgb` | Supports arbitrary reference `WhitePoint`. `rgb_to_lab` uses D65; `rgb_to_lab_d50` / `lab_d50_to_rgb` apply Bradford D65↔D50 chromatic adaptation for CSS Color 4 `lab()` / `lch()`. |
| `Lchab` | `l, c, h: flt` | `lchab_new`, `lab_to_lchab`, `lchab_to_lab`, `rgb_to_lchab`, `lchab_to_rgb` | Cylindrical form of CIELAB (`C = hypot(a, b)`, `h = atan2(b, a)`). |
| `Luv` | `l, u, v: flt` | `luv_new`, `xyz_to_luv_wp`, `luv_to_xyz_wp`, `rgb_to_luv`, `luv_to_rgb` | CIE 1976 `L*u*v*` with arbitrary reference `WhitePoint` (default D65). |
| `Lchuv` | `l, c, h: flt` | `lchuv_new`, `luv_to_lchuv`, `lchuv_to_luv`, `rgb_to_lchuv`, `lchuv_to_rgb` | Cylindrical form of CIELUV. |

### Perceptual OKLab & Ottosson Toe-Corrected Models (`src/model/oklab.fol`)

Uses Björn Ottosson's exact M1/M2 matrices (identical to `term`'s dynamic tone engine) and the toe lightness transfer (`math::tone_toe` / `math::tone_toe_inv` with `k1 = 0.206`, `k2 = 0.03`).

| Type | Fields | Constructors & Conversions | Notes |
|---|---|---|---|
| `Oklab` | `l, a, b: flt` | `oklab_new`, `lin_rgb_to_oklab`, `oklab_to_lin_rgb`, `rgb_to_oklab`, `oklab_to_rgb`, `oklab_to_rgb_gamut`, `xyz_to_oklab`, `oklab_to_xyz` | Pure sRGB red `(1, 0, 0)` maps to `(0.62796, 0.22486, 0.12585)`. |
| `Oklch` | `l, c, h: flt` | `oklch_new`, `oklab_to_oklch`, `oklch_to_oklab`, `rgb_to_oklch`, `oklch_to_rgb`, `oklch_to_rgb_gamut` | Polar perceptual lightness, chroma, and hue (degrees). |
| `Oklrab` | `lr, a, b: flt` | `oklrab_new`, `oklab_to_oklrab`, `oklrab_to_oklab`, `rgb_to_oklrab`, `oklrab_to_rgb` | Revised perceptual lightness `Lr = tone_toe(L)` matching `sRGB` mid-gray perception. |
| `Oklrch` | `lr, c, h: flt` | `oklrch_new`, `oklrab_to_oklrch`, `oklrch_to_oklrab`, `rgb_to_oklrch`, `oklrch_to_rgb`, `oklrch_to_rgb_gamut` | Polar form of `Oklrab`. |

## Working RGB Spaces (`libcolr::space`)

`src/space/lib.fol` models any RGB color space as a `RgbSpace` record containing its CIE xy primaries, reference `WhitePoint`, `encoding::TransferKind`, and derived 3×3 `to_xyz` and `from_xyz` matrices (computed via Lindbloom's primary-to-XYZ derivation):

```fol
typ[exp] RgbSpace: rec = {
    rx: flt, ry: flt,
    gx: flt, gy: flt,
    bx: flt, by: flt,
    wp: white_point::WhitePoint,
    transfer: encoding::TransferKind,
    to_xyz: math::Mat3,
    from_xyz: math::Mat3,
};
```

### 8 Preset Working Spaces

| Constructor | White Point | Transfer Encoding | Red Primary `(x, y)` | Green Primary `(x, y)` | Blue Primary `(x, y)` |
|---|---|---|---|---|---|
| `space_srgb()` | D65 | `TransferKind::Srgb` | `(0.64, 0.33)` | `(0.30, 0.60)` | `(0.15, 0.06)` |
| `space_linear_srgb()` | D65 | `TransferKind::Linear` | `(0.64, 0.33)` | `(0.30, 0.60)` | `(0.15, 0.06)` |
| `space_display_p3()` | D65 | `TransferKind::Srgb` | `(0.68, 0.32)` | `(0.265, 0.69)` | `(0.15, 0.06)` |
| `space_adobe_rgb()` | D65 | `TransferKind::AdobeRgb` | `(0.64, 0.33)` | `(0.21, 0.71)` | `(0.15, 0.06)` |
| `space_prophoto_rgb()` | D50 | `TransferKind::ProPhotoRgb` | `(0.7347, 0.2653)` | `(0.1596, 0.8404)` | `(0.0366, 0.0001)` |
| `space_rec709()` | D65 | `TransferKind::Rec709` | `(0.64, 0.33)` | `(0.30, 0.60)` | `(0.15, 0.06)` |
| `space_rec2020()` | D65 | `TransferKind::Rec2020` | `(0.708, 0.292)` | `(0.170, 0.797)` | `(0.131, 0.046)` |
| `space_aces_cg()` | D60 `(0.32168, 0.33767)` | `TransferKind::Linear` | `(0.713, 0.293)` | `(0.165, 0.830)` | `(0.128, 0.044)` |

### Custom RGB Spaces & Cross-Space Conversion

Use `custom_rgb_space(rx, ry, gx, gy, bx, by, wp, transfer)` to derive matrices for any custom display or camera gamut. If primaries are degenerate or non-finite, `custom_rgb_space` safely falls back to identity matrices rather than producing `NaN`.

`convert_rgb_space(rgb, [bor]src, [bor]dst, method)` performs the full pipeline automatically:
1. Decodes `src.transfer` to linear light (`rgb_to_xyz`).
2. Multiplies by `src.to_xyz`.
3. If `src.wp` and `dst.wp` differ, applies chromatic adaptation with `method` (e.g., `AdaptMethod::Bradford`).
4. Multiplies by `dst.from_xyz` and encodes with `dst.transfer` (`xyz_to_rgb`).

```fol
use libcolr: pkg = {"libcolr"};

fun p3_to_srgb_example(): libcolr::math::Vec3 = {
    var p3: libcolr::space::RgbSpace = libcolr::space::space_display_p3();
    var srgb: libcolr::space::RgbSpace = libcolr::space::space_srgb();
    var raw: libcolr::math::Vec3 = libcolr::space::convert_rgb_space(
        libcolr::math::vec3(1.0, 0.0, 0.0),
        [bor]p3,
        [bor]srgb,
        libcolr::adapt::AdaptMethod::Bradford,
    );
    // Out-of-gamut P3 red mapped back into sRGB at constant OKLCH lightness & hue
    return libcolr::space::clip_perceptual(raw, [bor]srgb);
};
```

## Gamut Checking & Perceptual Gamut Mapping (`src/space/gamut.fol`)

Naive channel clamping shifts hues on saturated wide-gamut colors (e.g., turning vivid Display-P3 reds or blues toward yellow/purple). `libcolr::space` provides binary-search constant-lightness, constant-hue OKLCH chroma reduction:

| Function | Behavior |
|---|---|
| `in_gamut_rgb(v)` / `in_gamut_rgb_eps(v, eps)` | Checks `v.x, v.y, v.z ∈ [-eps, 1 + eps]` (default `eps = 1e-6`). |
| `clamp_rgb(v)` | Component-wise `clamp01`. |
| `oklab_to_lin_srgb_vec(ok_l, ok_a, ok_b)` | Converts OKLab directly to linear sRGB `Vec3`. |
| `oklab_in_srgb(l, a, b)` / `oklab_in_srgb_eps(l, a, b, eps)` | Tests whether an OKLab triple maps inside linear sRGB. |
| `gamut_map_oklab_to_lin_srgb(l, a, b, iters)` | Binary-searches chroma scale into linear sRGB (defaults to 16 iterations when `iters <= 0`, capped at 54; guards `NaN`, `±Inf`, and extreme chroma). |
| `gamut_map_oklab_to_srgb(l, a, b)` | Gamut-maps OKLab into encoded sRGB. |
| `gamut_map_oklch(l, c, h_deg, [bor]dst)` | Binary-searches (20 iterations) chroma reduction at constant OKLCH `L` and `h` into **any** target `RgbSpace`, applying Bradford adaptation when `dst.wp != D65` and encoding with `dst.transfer`. |
| `clip_perceptual(srgb_vec, [bor]dst)` | Converts an out-of-gamut encoded sRGB vector to OKLCH and calls `gamut_map_oklch` into `dst`. |

## 3×3 Matrix & Scalar Math Foundation (`libcolr::math`)

`src/math/lib.fol` and `src/math/mat3.fol` supply zero-dependency math primitives built solely on FOL intrinsics:

- **Constants:** `PI`, `TAU`, `DEG_TO_RAD_K`, `RAD_TO_DEG_K`.
- **Scalar helpers:** `clamp_int` (with `thm clamp_int_bounds`), `clamp_flt`, `clamp01`, `abs_flt`, `min_flt`, `max_flt`, `to_u8`, `from_u8`, `to_u16`, `from_u16`, `round_int`, `floor_int`, `ceil_int`, `pow_pos`, `pow_flt`, `cbrt`, `cbrt_signed`, overflow-safe `hypot2`, DBL_MAX-safe `fmod_pos`, `wrap_deg`, `lerp`, `inv_lerp`, `smoothstep`, `deg_to_rad`, `rad_to_deg`, `turn_to_deg`, `grad_to_deg`.
- **Ottosson toe curves:** `tone_toe(x)` (`OKLab L -> Lr`) and `tone_toe_inv(lr)` (`Lr -> OKLab L`).
- **Linear algebra:** `Vec3`, `Mat3`, `vec3`, `mat3`, `mat3_identity`, `mat3_diag`, `mat3_mul_vec`, `mat3_mul_mat`, `mat3_transpose`, `mat3_det`, `mat3_invert([bor]m): Mat3 / str` (analytical cofactor inversion reporting `"singular 3x3 matrix"` on singular or non-finite inputs).
