# libcolr

`libcolr` (`v0.1.0`) is a pure-FOL color science, perceptual color manipulation, terminal styling, and **OSC 44xxx** protocol library with a companion CLI. It compiles under FOL's `memo` memory model with zero external dependencies beyond FOL's bundled `std`.

The library serves as the single color and terminal styling source of truth across the FOL ecosystem—covering CLI applications, TUI renderers such as `libftui`, and terminal emulators such as `term`.

## Four Pillars

`libcolr` ships all four layers unconditionally with no feature gates or stripped subsets:

| Pillar | Scope | Key Modules |
|---|---|---|
| **1. Color Science** | 23 typed color models (`Rgb` through `Oklrch`), 10 OETF/EOTF transfer encodings, 12 CIE standard illuminants + Kelvin CCT, 5 chromatic adaptation transforms, 8 preset working RGB spaces + `custom_rgb_space`, constant-hue OKLCH gamut mapping, generic `Alpha[C]`, and 13 Porter-Duff + 16 W3C blend modes. | `math`, `channel`, `encoding`, `white_point`, `adapt`, `space`, `model` |
| **2. Perceptual Operations & Parsing** | Unified 8-byte `Color` value record, universal parser (hex, CSS Color 4, X11 `rgb:`, 148 named colors, ANSI SGR, `@opacity`, `/tone` tokens), 7-space mixing with 4 CSS hue interpolation modes, multi-stop `Gradient`, HSL & OKLCH harmonies, WCAG 2.1 + APCA contrast, 4 CVD simulations, 6 perceptual Delta-E metrics (including Sharma 2005-verified CIEDE2000), simulated-annealing `distinct_colors`, and 6 random color strategies. | `color_ops`, `color_mix`, `color_harmony`, `color_contrast`, `color_delta_e`, `color_distinct`, `color_random`, `color_named`, `parse`, `format` |
| **3. Terminal Styling & Zero-Alloc Diffing** | Fluent `ColoredString` and direct `str` chaining (`"error".red().bold()`), 16 ANSI + bright colors, ANSI 256, 24-bit RGB, extended underlines (`4:1..5`), `58:2` underline color, `53` overline, nested reset restoration, `NO_COLOR`/`CLICOLOR`/`CLICOLOR_FORCE`/`FORCE_COLOR`/`isatty` policy matrix, automatic profile downgrade, and zero-alloc `vec[u8]` diff serialization (`write_style_delta`). | `types`, `ansi`, `control`, `style_ops`, `style_write`, `colored` |
| **4. Bidirectional `term` OSC 44xxx & `u24` Fast-Path** | Full client emitters and server-side parsers/reply formatters for OSC 44000 (capability discovery), OSC 44001 (cell/rect introspection), OSC 44100 (32-slot palette namespaces), OSC 44101 (per-cell opacity v2), OSC 44105 (dynamic palette tones + 258-slot lazy LUT cache + inline SGR colon syntax + `/tone` tokens), standard XTerm/Kitty OSCs (`4/104`, `10..19/110..119`, `21`, `30001/30101`, `8`, `?2026`), plus a packed `0xRRGGBB` `u24` integer fast-path. | `u24`, `osc_core`, `osc_ns`, `osc_tone`, `osc_opacity`, `osc_query`, `osc_xterm` |

## Core Design Principles

### Zero-Allocation Value Types

Hot-path terminal types are flat, fixed-size stack records with zero `str`, `vec`, or heap-allocated fields:

- `libcolr::Color` is an **8-byte** value record (`kind`, `r`, `g`, `b`, `a`, `tone_mode`, `tone`) representing `KIND_DEFAULT`, `KIND_INDEX` (`0..255`), or `KIND_RGB` (24-bit RGB + alpha) alongside an optional 1-based OSC 44105 tone (`0` = untouched, `1..256` = tone `0..255`) and curve mode.
- `libcolr::Style` is a **~32-byte** value record carrying `fg`, `bg`, `ul`, `ul_style`, `ns_slot`, `fg_opacity`, `bg_opacity`, and a 16-bit `attrs` bitmask.
- `libcolr::StylePatch` is a flat tri-state delta record (`mask`, color/field payloads, `add_attrs`, `rem_attrs`) for zero-alloc style diffing and merging.
- `libcolr::Palette` stores terminal default fg/bg and 16 ANSI colors in fixed `arr[Rgb8, 16]` arrays with zero heap allocations.

TUI cell grids embed `libcolr::Style` directly per cell and emit minimal escape transitions into a reusable `vec[u8]` buffer via `write_style_delta`.

### Canonical Root Namespace (No `ali[exp]` Wrappers)

In FOL, `ali[exp]` creates a nominal type distinct from its target. To preserve type identity across package boundaries, `libcolr` defines `Color`, `Style`, `StylePatch`, `Rgb8`, `Rgba8`, `Palette`, `TermCaps`, `ColorPolicy`, `ColorTok`, `ColoredString`, and `Alpha[C]` directly in the root `libcolr` package namespace. Leaf color-science submodules (`math`, `channel`, `encoding`, `white_point`, `adapt`, `space`, `model`) are re-exported directly through `use[exp]` in `src/lib.fol` without wrapper aliases.

### Pure Functions vs Effectful Procedures

All color math, space conversions, parsing, formatting, mixing, contrast, Delta-E, and string/record builders are pure `fun[exp]` routines. Procedures (`pro[exp]`) are used strictly where mutation or host I/O occurs:

- Writing bytes into a caller-supplied `[mut, bor] vec[u8]` buffer (`write_style_delta`, `write_fg`, `buf_push_str`, etc.).
- Mutating cache or registry structures (`tone_cache_warm`, `palette_set_fg`, `theme_registry_register`).
- Inspecting environment variables, TTY status, OS randomness, or performing live PTY OSC probes (`detect_policy`, `probe_term_caps_ms`, `random_color_os`, `distinct_colors_os`).

### Statically Verified Invariants

`libcolr` embeds formal `thm[exp]` proofs verified by `fol code check` for critical bounds and protocol constraints:

- `math::clamp_int_bounds` proves `lo <= hi -> lo <= clamp_int(v, lo, hi) <= hi`.
- `ns_slot_one_rejected` proves reserved namespace slot `1` is rejected (`ns_slot_valid(1) == false`).
- `ns_slot_writable_implies_valid` proves every writable namespace slot (`2..31`) is valid.
- `tone_bounds_valid` proves `tone_valid(t)` implies `0 <= t <= 255`.

## Where to Go Next

- [Installation & Build Recipes](getting-started/installation.md) — set up the Nix dev shell, add `libcolr` to `build.fol`, and run `oslo make`.
- [Quickstart](getting-started/quickstart.md) — copy-ready FOL examples for fluent terminal styling, color science, and zero-alloc diff rendering.
- [Architecture](architecture/types-and-memory.md) — deep dive into `Color`, `Style`, `StylePatch`, `u24`, and the `libftui` / `term` ecosystem contract.
