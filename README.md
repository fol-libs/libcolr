# libcolr

Pure-FOL color science, perceptual color manipulation, terminal styling, and full **OSC 44XXX** protocol library + companion CLI. Zero external dependencies beyond FOL's bundled `std`.

## Pillars

1. **Color Science (`prisma` parity)**
   - **23 color models**: `Rgb`, `Rgba`, `Rgb16`, `LinearRgb`, `Rgi`, `Hsv`, `Hsl`, `Hsi`, `EHsi`, `Hwb`, `YCbCr` (Rec.601 / Rec.709 / Rec.2020 / JPEG, Full & Studio ranges), `Cmyk`, `Xyz`, `XyY`, `Lms` (5 cone matrices), `Lab`, `Lchab`, `Luv`, `Lchuv`, `Oklab`, `Oklch`, `Oklrab`, `Oklrch`.
   - **10 OETF/EOTF transfer encodings**: Linear, sRGB, Rec.709, Rec.2020, AdobeRGB, ProPhotoRGB, PQ (ST 2084), HLG, Gamma, Log10.
   - **12 CIE illuminant white points** + McCamy / Hernandez-Andres Kelvin CCT.
   - **5 chromatic adaptation transforms**: Bradford, Von Kries, XYZ Scaling, CAT02, CAT16.
   - **8 working RGB spaces** + arbitrary primary derivation (`custom_rgb_space`) + OKLCH perceptual gamut mapping.
   - **Generic `Alpha[C]`**, premultiplied alpha, and W3C Porter-Duff / separable blend modes.

2. **Perceptual Color Manipulation & Parsing (`pastel` library parity)**
   - Unified 8-byte `Color` value record with lossless conversions across all models.
   - Universal parser (`parse_color`, `parse_u24`, `parse_color_token`, `parse_opacity_permille`): `#rgb`/`#rgba`/`#rrggbb`/`#rrggbbaa`/12-hex, CSS Color 4 (`rgb`, `hsl`, `hwb`, `lab`, `lch`, `oklab`, `oklch`, `cmyk`, `gray`, `color(display-p3|srgb-linear|a98-rgb|prophoto-rgb|rec2020|xyz-d50|xyz-d65 ...)`), X11 `rgb:RRRR/GGGG/BBBB`, all 148 CSS4/X11 named colors + nearest CIEDE2000 lookup, ANSI SGR sequences, `@opacity` permille, and universal `/tone` tokens.
   - 7-space color mixing + 4 CSS Color 4 hue interpolation modes (`shorter`, `longer`, `increasing`, `decreasing`) + multi-stop `Gradient`.
   - Classic HSL & perceptual OKLCH harmonies, WCAG 2.1 + APCA contrast + readable `color_text_color`, 4 CVD simulations, 6 perceptual distance metrics (CIE76, CIE94, Sharma-verified CIEDE2000, OKLab, HyAB, CMC), simulated-annealing `distinct_colors`, and 6 random color strategies.

3. **Terminal Styling & Zero-Alloc Diff Rendering (`colored` + `libftui` parity)**
   - Fluent `ColoredString` API (`paint("...").red().bold().on_blue()`, all 16 ANSI colors + bright + `purple`, `ansi256`, `truecolor`, `custom_color`, `color_str`, extended underlines `4:1..5` + `58:2` underline color + `53` overline, nested reset restoration, `NO_COLOR`/`CLICOLOR`/`CLICOLOR_FORCE`/`FORCE_COLOR`/`isatty`/override matrix, automatic TrueColor -> ANSI256 -> ANSI16 downgrade).
   - **Zero-alloc `libftui` contract**: `libcolr::Color` (8 B), `libcolr::Style` (~32 B), and `libcolr::StylePatch` are flat value records exported directly from the root package (zero `ali[exp]` wrappers, zero heap fields), with `vec[u8]` serializers (`write_fg`, `write_bg`, `write_ul_color`, `write_ul_style`, `write_style_sgr`, `write_style_delta`) for minimal per-cell diff emission.

4. **Full `term` OSC 44XXX Protocol Suite + `u24` Fast-Path (Bidirectional)**
   - **OSC 44000**: capability discovery (`$TERM_EXT_OSC`, `NO_OSC44XXX`, live PTY `ask`/`have`).
   - **OSC 44001**: cell & rect color introspection (`get`, `rect` <= 512, `fg_src`/`bg_src` with `/<tone>` and `:ns<id>`).
   - **OSC 44100**: Palette Namespaces (`0..31`, slot `1` rejected, `ask`/`set`/`use`/`select`/`end`/`reset`, `NamespacePalette`, OKLCH accent theme derivation).
   - **OSC 44105**: Dynamic Palette Tones (`0..255`, `oklab`/`oklch`/`srgb`, bit-exact client LUT math & 258-slot `ToneLutCache`, inline SGR colon tones `31:145:0m` / `38:5:4:48:1m`, scoped `44105;use`..`end`, live `query`, configurable `tone_fallback` via `TONE_FALLBACK_COLON` / `TONE_FALLBACK_BAKE_RGB` / `TONE_FALLBACK_STRIP`).
   - **OSC 44101**: Per-Cell Opacity v2 (`fg`/`bg` `0..100`, `ask`/`use`/`select`/`end`/`reset`/`refresh`).
   - **Standard XTerm & Kitty Color OSCs**: `4`/`104`, `10..19`/`110..119`, `21` (`@opacity`), `30001`/`30101`, `8`, synchronized update (`?2026`).
   - Packed `0xRRGGBB` `u24` fast-path (`src/u24.fol`) and server-side parsers + reply formatters for direct reuse inside `term`.

## Library Usage

```fol
use libcolr: pkg = {"libcolr"};

// 1. Fluent terminal printing (colored + OSC 44xxx)
var msg: str = libcolr::paint("hello world")
    .ns(4)
    .ansi256(4)
    .tone_oklab(145)
    .fg_opacity(85)
    .bold()
    .render();

// 2. Zero-alloc Style diffing (libftui)
var pol: libcolr::ColorPolicy = libcolr::detect_policy();
var prev: libcolr::Style = libcolr::style_default();
var next: libcolr::Style = libcolr::style_new().red().bold().ns(4).tone_oklab(145);
var[mut] out: vec[u8] = {};
libcolr::write_style_delta([mut, bor]out, [bor]prev, [bor]next, [bor]pol);

// 3. Perceptual color science (pastel + prisma)
var c: libcolr::Color = libcolr::parse_color("oklch(0.68 0.16 240)") || libcolr::color_default();
var opts: libcolr::DistinctOpts = libcolr::distinct_opts_default();
var pal: vec[libcolr::Color] = libcolr::distinct_colors(8, [bor]opts);
```

## Companion CLI

```sh
libcolr info "#663399"
libcolr convert oklch rebeccapurple
libcolr mix "#ff0055" "#00ccff" --space oklch --fraction 0.5
libcolr gradient "#1e1e2e" "#89b4fa" --steps 9 --space oklch
libcolr distinct 6 --seed 42 --metric ciede2000
libcolr contrast "#1e1e2e" "#cdd6f4"
libcolr paint "hello" --fg "#89b4fa" --bg "#1e1e2e" --style bold,italic --force
libcolr tone-ramp 4 --live --mode oklch
libcolr ns-demo
libcolr probe
```

## From C

The release build also installs a shared library and the header `colr.h`. See
[Using libcolr from C](book/src/reference/c-library.md).

## Build & Verification

Managed by [oslo](https://github.com/termworks/oslo) (`.make.lua`):

```sh
oslo make fmt       # format all FOL files
oslo make check     # typecheck + prove all theorems
oslo make test      # run full unit, model, Sharma CIEDE2000, diff, and OSC 44xxx test suite
oslo make verify    # fmt-check + check + test
oslo make build     # build release library + CLI into .fol/install/bin/libcolr
```

## License

MIT. See [LICENSE](LICENSE).
