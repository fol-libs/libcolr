# Testing, Verification & Acknowledgments

## Test Suite Architecture (`test/`)

`test/main.fol` aggregates four comprehensive test suites alongside root checks for `libcolr::VERSION` and generic `Alpha[C]` across `Color` and `model::Rgb`:

| Suite File | Runner Procedure | Coverage |
|---|---|---|
| `test/math_and_models.fol` | `run_math_and_models_tests` | `Mat3` inverse identity (`M * M^-1 == I`), round-trips across all 10 transfer encodings, D65/20000K/6500K CCT continuity, all 5 chromatic adaptation transforms, Display-P3 / ProPhoto / Rec.2020 / ACEScg round-trips, premultiply + Porter-Duff + non-separable blends, round-trips for all 23 color models, Björn Ottosson's OKLab red reference vector, `in_gamut` rejection of out-of-gamut colors, and extreme `NaN` / `±Inf` / `DBL_MAX`-scale overflow safety for `fmod_pos`, `hypot2`, `gamut_map_oklch`, CIEDE2000, CIE94, and CMC. |
| `test/pastel_ops.fol` | `run_pastel_ops_tests` | All **26 Sharma, Wu & Dalal (2005) Table 1 CIEDE2000 golden pairs** (verified within `0.0002`), universal parser coverage (hex 3/6/8/12, X11, CSS4 functions, `display-p3`, named colors, ANSI SGR semicolon/colon/toned, `@opacity`), strict grammar rejection tests, all 148 CSS4/X11 named colors & nearest-name lookup, WCAG 2.1 + APCA contrast (including translucent foreground alpha compositing), powerless-hue & premultiplied-alpha mixing, unsorted gradient stops & CSS output, all 6 Delta-E metrics, harmonies, 4 CVD simulations, simulated-annealing `distinct_colors` (including duplicate pinned colors), and all 6 random strategies. |
| `test/colored_and_diff.fol` | `run_colored_and_diff_tests` | Fluent `ColoredString` & direct `str` chaining, nested reset restoration (bare, compound, closing OSC ordering, private CSI & `38;5;0` skipping), full `NO_COLOR`/`CLICOLOR`/`CLICOLOR_FORCE`/`FORCE_COLOR`/`TERM=dumb`/`isatty`/override matrix, `ShouldColorize` overrides, TrueColor → ANSI256 → ANSI16 downgrade, `Style`/`StylePatch` diff & merge round-trips, `write_style_delta` minimal transitions (paired bold/dim `22m` and blink/rapid-blink `25m`, monochrome under `NO_COLOR`, redundant default elision), `render_with_ns` / `ThemeRegistry` fallback, `Palette` resolution & flattening, `strip_ansi` (7-bit/8-bit/UTF-8 C1), and `visible_len` (ASCII, combining marks, CJK, emoji, ZWJ). |
| `test/osc44_and_term.fol` | `run_osc44_and_term_tests` | OSC 44100 reserved slot `1` rejection + client/server round-trips, OSC 44105 OKLab/OKLCH/sRGB LUT endpoints & integer midpoint parity, 258-slot `ToneLutCache` warm/resolve parity, inline SGR colon & scoped OSC 44105 rendering + `TONE_FALLBACK_BAKE_RGB`, universal `/tone` tokens, OSC 44101 opacity v2 round-trips, OSC 44000/44001 discovery & cell/rect/source decoding + 512-cell limit enforcement, standard XTerm/Kitty OSCs (`4/104`, `10..19/110..119`, `21`, `30001/30101`, `8`), `u24` fast-path helpers, UTF-8 `0x9C` safety, and OSC injection sanitization. |

## Verification Commands

```sh
# Format check + typecheck + formal theorem proofs + full test suite
oslo make verify

# Individual gates
oslo make fmt-check   # verify formatting
oslo make check       # typecheck + prove all thm[exp] theorems
oslo make test        # execute test/main.fol
oslo make build       # compile release library + CLI
```

## Upstream Acknowledgments

`libcolr`'s API design, color science algorithms, and verification suites are directly inspired by the following open-source projects, researchers, and specifications (see `ACKNOWLEDGMENT.md`):

### Library Inspiration

- **[`colored-rs/colored`](https://github.com/colored-rs/colored)** (MPL-2.0, Thomas Wickham & contributors) — inspired the fluent `ColoredString` terminal styling API, SGR attribute chaining, nested reset restoration, and `NO_COLOR` / `CLICOLOR` policy semantics (implemented from scratch in pure FOL).
- **[`sharkdp/pastel`](https://github.com/sharkdp/pastel)** (MIT / Apache-2.0, David Peter & contributors) — inspired the unified `Color` API, universal CSS/X11/hex/ANSI parser and formatter, multi-space mixing, gradients, WCAG contrast, CVD simulation, perceptual distance metrics, simulated-annealing distinct palette generation, and named color dictionaries.
- **[`tylerreisinger/prisma`](https://github.com/tylerreisinger/prisma)** (MIT, Tyler Reisinger & contributors) — inspired the typed color-science layer (color models, OETF/EOTF transfer encodings, working RGB spaces, CIE illuminant white points, chromatic adaptation transforms, gamut mapping, and generic `Alpha[C]`).

### Color Science & Protocol Standards

- **Björn Ottosson** (<https://bottosson.github.io/posts/oklab/>, MIT / Public Domain) — OKLab, OKLCH, and toe-corrected lightness (`OKLrab`/`OKLrch`).
- **Gaurav Sharma, Wencheng Wu, & Edul N. Dalal** (*The CIEDE2000 Color-Difference Formula: Implementation Notes, Supplementary Test Data, and Mathematical Observations*, 2005) — CIEDE2000 reference test vectors.
- **W3C** CSS Color Module Level 4, Compositing and Blending Level 1, and WCAG 2.1 specifications; **Andrew Somers / Myndex** for APCA perceptual contrast.
- **`term` OSC 44xxx Extensions** (`term`, MIT, Copyright (c) 2026 bresilla) plus XTerm and Kitty color OSC specifications (`4`, `10..19`, `21`, `104`, `110..119`, `30001`, `30101`, `8`, `?2026`).

## License

`libcolr` is released under the **MIT License** (Copyright (c) 2026 bresilla). See `LICENSE` in the repository root for the full text.
