# Transfer Encodings, White Points, Adaptation & Alpha

This chapter documents `libcolr::encoding`, `libcolr::white_point`, `libcolr::adapt`, `libcolr::channel`, and the root generic `libcolr::Alpha[C]`.

## Transfer Encodings (`libcolr::encoding`)

`src/encoding/lib.fol` implements 10 OETF (linear → encoded) and EOTF (encoded → linear) transfer functions behind the algebraic `TransferKind` sum type:

```fol
typ[exp] TransferKind: ent = {
    con Linear;
    con Srgb;
    con Gamma: flt;
    con Rec709;
    con Rec2020;
    con AdobeRgb;
    con ProPhotoRgb;
    con Bt2100Pq;
    con Bt2100Hlg;
    con Log;
};

typ[exp] EncodedRgb: rec = {
    r: flt,
    g: flt,
    b: flt,
    enc: TransferKind,
};
```

### Supported Encodings

| `TransferKind` | Direct Functions | Standard / Formula |
|---|---|---|
| `Linear` | — | Identity (`c -> c`). |
| `Srgb` | `linear_to_srgb`, `srgb_to_linear` | IEC 61966-2-1 piecewise (`0.0031308` / `0.04045`, slope `12.92`, exponent `2.4`), sign-preserving for extended negative values. |
| `Gamma(g)` | — | Pure power law (`c^(1/g)` encode, `c^g` decode), sign-preserving; guards non-finite, zero, or subnormal `g`. |
| `Rec709` | `rec709_encode`, `rec709_decode` | ITU-R BT.709 piecewise (`0.018` / `0.081`, slope `4.5`, exponent `0.45`). |
| `Rec2020` | `rec2020_encode`, `rec2020_decode` | ITU-R BT.2020 high-precision constants (`α = 1.09929682680944`, `β = 0.018053968510807`). |
| `AdobeRgb` | `adobe_encode`, `adobe_decode` | Adobe RGB (1998) pure gamma `563/256` (`≈ 2.19921875`). |
| `ProPhotoRgb` | `prophoto_encode`, `prophoto_decode` | ROMM / ProPhoto RGB gamma `1.8` with linear toe (`Et = 1/512`, slope `16`). |
| `Bt2100Pq` | `pq_encode`, `pq_decode` | SMPTE ST 2084 Perceptual Quantizer (normalized `0..1` where `1.0 = 10,000 nits`). |
| `Bt2100Hlg` | `hlg_encode`, `hlg_decode` | ARIB STD-B67 Hybrid Log-Gamma (scene-referred `0..1`, `a = 0.17883277`, `b = 0.28466892`, `c = 0.55991073`). |
| `Log` | `log_encode`, `log_decode` | Base-10 logarithmic encoding (`log10(1 + 9v)` / `(10^v - 1)/9`). |

### Dispatch & Tagged RGB Helpers

- `encode_channel(c: flt, kind[bor]: TransferKind): flt`
- `decode_channel(c: flt, kind[bor]: TransferKind): flt`
- `encode_rgb(r, g, b: flt, enc: TransferKind): EncodedRgb`
- `decode_rgb_vec(rgb[bor]: EncodedRgb): math::Vec3`

## CIE Standard White Points & Kelvin CCT (`libcolr::white_point`)

`src/white_point/lib.fol` defines `WhitePoint { x, y, z: flt }` and `Chromaticity { x, y: flt }`, with `wp(x, y, z)`, `from_xy(x, y)` (normalizing `Y = 1.0`), and `to_xy(w)`.

### 12 CIE 1931 2° Illuminant Presets

| Function | Illuminant | `X` | `Y` | `Z` | Typical Use |
|---|---|---:|---:|---:|---|
| `d50()` | CIE D50 | `0.96422` | `1.0` | `0.82521` | Print, CSS Color 4 `lab()`/`lch()`, ProPhoto RGB |
| `d55()` | CIE D55 | `0.95682` | `1.0` | `0.92149` | Mid-morning / mid-afternoon daylight |
| `d65()` | CIE D65 | `0.95047` | `1.0` | `1.08883` | sRGB, Display P3, Rec.709, Rec.2020, OKLab |
| `d75()` | CIE D75 | `0.94972` | `1.0` | `1.22638` | North-sky daylight |
| `ill_a()` | CIE A | `1.09850` | `1.0` | `0.35585` | Incandescent tungsten (~2856K) |
| `ill_b()` | CIE B | `0.99072` | `1.0` | `0.85223` | Direct sunlight (~4874K) |
| `ill_c()` | CIE C | `0.98074` | `1.0` | `1.18232` | Legacy daylight (~6774K) |
| `ill_e()` | CIE E | `1.00000` | `1.0` | `1.00000` | Equal-energy radiator |
| `f2()` | CIE F2 | `0.99186` | `1.0` | `0.67393` | Cool white fluorescent |
| `f7()` | CIE F7 | `0.95041` | `1.0` | `1.08747` | Broadband D65 fluorescent simulator |
| `f11()` | CIE F11 | `1.00962` | `1.0` | `0.64350` | Narrowband tri-band fluorescent |
| `icc_d50()` | ICC PCS D50 | `0.96420` | `1.0` | `0.82490` | ICC profile connection space |

### Correlated Color Temperature (CCT)

| Function | Algorithm | Range / Behavior |
|---|---|---|
| `cct_to_xy(kelvin)` | Kang et al. (2002) Planckian locus | Clamps input to `1667K..25000K` and returns `Chromaticity`. |
| `cct_to_xyz(kelvin)` | Kang et al. + `from_xy` | Returns `WhitePoint` (`Y = 1.0`). |
| `xy_to_cct_mccamy(x, y)` | McCamy (1992) cubic polynomial | Best accuracy at warm/neutral temperatures (`<= 3500K`). |
| `xy_to_cct_hernandez(x, y)` | Hernandez-Andres et al. (1999) | Tracks `3000K..50000K+` (with a second exponential regime above `50000K`). |
| `xyz_to_cct(w)` | Hybrid smoothstep blend | Uses McCamy `<= 3500K`, Hernandez-Andres `>= 5000K`, and `math::smoothstep` between `3500K` and `5000K` for smooth continuity (e.g., D65 evaluates near `6504K`). |

## Chromatic Adaptation Transforms (`libcolr::adapt`)

`src/adapt/lib.fol` adapts CIE XYZ tristimulus values between any two illuminants using cone-response diagonal scaling:

$$M_{\text{adapt}} = M^{-1} \cdot \operatorname{diag}\!\left(\frac{L_d}{L_s}, \frac{M_d}{M_s}, \frac{S_d}{S_s}\right) \cdot M$$

Five standard cone matrices are available via `AdaptMethod`:

- `AdaptMethod::Bradford` (default across CSS Color 4, ICC, and `libcolr` space bridges)
- `AdaptMethod::VonKries`
- `AdaptMethod::XyzScaling` (identity cone matrix)
- `AdaptMethod::Cat02` (CIECAM02)
- `AdaptMethod::Cat16` (CAM16)

Exported API:
- `cone_matrix(method: AdaptMethod): math::Mat3`
- `adapt_matrix(src_wp, dst_wp: white_point::WhitePoint, method: AdaptMethod): math::Mat3`
- `adapt_xyz(v: math::Vec3, src_wp, dst_wp: white_point::WhitePoint, method: AdaptMethod): math::Vec3`

```fol
use libcolr: pkg = {"libcolr"};

fun adapt_d65_to_d50(v: libcolr::math::Vec3): libcolr::math::Vec3 = {
    return libcolr::adapt::adapt_xyz(
        v,
        libcolr::white_point::d65(),
        libcolr::white_point::d50(),
        libcolr::adapt::AdaptMethod::Bradford,
    );
};
```

## Generic `Alpha[C]`, Channel Utilities & W3C Compositing

### Root Generic `Alpha[C]` (`src/lib.fol`)

Any color type—whether canonical `Color` or any of the 23 `model::*` structs—can be paired with a clamped `[0.0, 1.0]` alpha channel:

```fol
typ[exp] Alpha(C): rec = {
    color: C,
    alpha: flt,
};

var a_col = libcolr::alpha_new(libcolr::color_rgb(51, 102, 204), 0.5);
var a_oklch = libcolr::alpha_opaque(libcolr::model::oklch_new(0.68, 0.16, 240.0));
```

### Channel Normalization & Hue Interpolation (`src/channel/lib.fol`)

- Normalization: `u8_to_flt`, `flt_to_u8`, `u16_to_flt`, `flt_to_u16`, `u8_to_u16`, `u16_to_u8`.
- Angular math: `wrap_hue_deg(deg)`, `shortest_hue_delta(h1, h2)`, and `interp_hue(h1, h2, t, mode)` supporting all four CSS Color 4 hue interpolation constants:
  - `channel::HUE_SHORTER` (`0`)
  - `channel::HUE_LONGER` (`1`)
  - `channel::HUE_INCREASING` (`2`)
  - `channel::HUE_DECREASING` (`3`)

### Premultiplied Alpha, Porter-Duff & W3C Blend Modes (`src/channel/alpha.fol`)

`src/channel/alpha.fol` provides straight (`RgbaCh`) and premultiplied (`PremulRgba`) 4-channel records along with `premultiply` and `unpremultiply`.

#### 16 W3C Blend Modes (`composite(src, dst, mode)` / `blend(src, dst, mode)`)

- **12 Separable modes:** `BLEND_SOURCE_OVER` (`0`), `BLEND_MULTIPLY` (`1`), `BLEND_SCREEN` (`2`), `BLEND_OVERLAY` (`3`), `BLEND_DARKEN` (`4`), `BLEND_LIGHTEN` (`5`), `BLEND_COLOR_DODGE` (`6`), `BLEND_COLOR_BURN` (`7`), `BLEND_HARD_LIGHT` (`8`), `BLEND_SOFT_LIGHT` (`9`), `BLEND_DIFFERENCE` (`10`), `BLEND_EXCLUSION` (`11`). Single-channel blending is also exposed via `blend_sep_channel(cb, cs, mode)`.
- **4 Non-separable W3C HSL-luminosity modes:** `BLEND_HUE` (`12`), `BLEND_SATURATION` (`13`), `BLEND_COLOR` (`14`), `BLEND_LUMINOSITY` (`15`).

#### 13 W3C Porter-Duff Compositing Operators (`porter_duff(src, dst, op)`)

`PD_CLEAR` (`0`), `PD_COPY` (`1`), `PD_DESTINATION` (`2`), `PD_SOURCE_OVER` (`3`), `PD_DESTINATION_OVER` (`4`), `PD_SOURCE_IN` (`5`), `PD_DESTINATION_IN` (`6`), `PD_SOURCE_OUT` (`7`), `PD_DESTINATION_OUT` (`8`), `PD_SOURCE_ATOP` (`9`), `PD_DESTINATION_ATOP` (`10`), `PD_XOR` (`11`), `PD_LIGHTER` (`12`).

```fol
use libcolr: pkg = {"libcolr"};

fun blend_example(): libcolr::channel::RgbaCh = {
    var src: libcolr::channel::RgbaCh = { r = 1.0, g = 0.0, b = 0.0, a = 0.5 };
    var dst: libcolr::channel::RgbaCh = { r = 0.0, g = 0.0, b = 1.0, a = 1.0 };
    return libcolr::channel::composite(src, dst, libcolr::channel::BLEND_SOURCE_OVER);
};
```
