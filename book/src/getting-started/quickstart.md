# Quickstart

This page walks through the four primary usage patterns in `libcolr`: fluent terminal styling, color parsing and conversion, perceptual manipulation and palettes, and zero-allocation diff rendering for TUI frame loops.

## 1. Fluent Terminal Styling

Start from `libcolr::paint(text)` or call color methods directly on a `str`. Methods return a `ColoredString` value; call `.render()` to respect `NO_COLOR`, `CLICOLOR`, `CLICOLOR_FORCE`, `FORCE_COLOR`, `TERM`, `COLORTERM`, `isatty`, and `$TERM_EXT_OSC`, or `.render_with([bor]pol)` for explicit policy control.

```fol
use std: pkg = {"std"};
use libcolr: pkg = {"libcolr"};

pro[] print_banner(): non = {
    // Direct str chaining or libcolr::paint(...)
    var title: str = "Build succeeded".green().bold().render();
    var _0: str = std::io::echo_str(title);

    // Combine truecolor, extended underlines, OSC 8 links, and OSC 44xxx extensions
    var msg: str = libcolr::paint("hello world")
        .ns(4)
        .ansi256(4)
        .tone_oklab(145)
        .fg_opacity(85)
        .bold()
        .underline_curly()
        .underline_rgb(137, 180, 250)
        .link("https://example.com")
        .render();
    var _1: str = std::io::echo_str(msg);
    return;
};
```

Nested resets are restored automatically:

```fol
var pol: libcolr::ColorPolicy = libcolr::policy_truecolor();
var inner: str = libcolr::paint("world").green().render_with([bor]pol);
var outer: str = libcolr::paint("hello " + inner + "!").red().bold().render_with([bor]pol);
// Outer bold red resumes immediately after inner's \e[0m before "!"
```

## 2. Parsing, Inspecting & Converting Colors

`libcolr::parse_color` (aliased as `libcolr::parse`) accepts hex, CSS Color 4 functions, `color(<space> ...)`, X11 `rgb:`, all 148 CSS4/X11 named colors, ANSI SGR sequences, and `@opacity` suffixes. It returns `Color / str`.

```fol
use libcolr: pkg = {"libcolr"};

fun demo_convert(): str = {
    var c: libcolr::Color = libcolr::parse_color("oklch(0.68 0.16 240)")
        || libcolr::color_default();

    // Lossless conversions to any of the 23 typed color models
    var ok: libcolr::model::Oklch = c.to_oklch();
    var lab: libcolr::model::Lab = c.to_lab_d50();
    var p3: libcolr::math::Vec3 = c.to_display_p3();

    // Perceptual transforms (all return new 8-byte Color values)
    var accent: libcolr::Color = c.lighten_oklch(0.08).rotate_hue_oklch(25.0);

    // Format back to hex, CSS4, X11, or ANSI SGR
    return accent.to_hex() + " / " + accent.to_css_oklch();
};
```

## 3. Contrast, Mixing, Gradients & Distinct Palettes

```fol
use libcolr: pkg = {"libcolr"};

fun demo_palettes(): vec[libcolr::Color] = {
    var bg: libcolr::Color = libcolr::color_rgb(30, 30, 46);
    var fg: libcolr::Color = libcolr::color_rgb(205, 214, 244);

    // Accessibility checks (WCAG 2.1 + APCA Lc)
    var ratio: flt = libcolr::color_contrast_ratio(fg, bg);
    var passes_aaa: bol = libcolr::wcag_aaa(fg, bg);
    var apca_lc: flt = libcolr::apca_contrast(fg, bg);
    var readable: libcolr::Color = libcolr::color_text_color(bg);

    // Perceptual OKLCH gradient with CSS Color 4 hue interpolation
    var grad: libcolr::Gradient = libcolr::gradient_new(
        {
            { pos = 0.0, color = libcolr::color_rgb(255, 0, 85) },
            { pos = 1.0, color = libcolr::color_rgb(0, 204, 255) },
        },
        libcolr::MIX_OKLCH,
        libcolr::channel::HUE_SHORTER,
    );
    var ramp: vec[libcolr::Color] = libcolr::gradient_sample_n([bor]grad, 8);

    // Simulated-annealing distinct palette (deterministic with seed)
    var opts: libcolr::DistinctOpts = libcolr::distinct_opts_default();
    return libcolr::distinct_colors(8, [bor]opts);
};
```

## 4. Zero-Alloc Diff Rendering (`libftui` Pattern)

For frame-buffered TUI renderers, store `libcolr::Style` directly inside each cell and stream minimal escape transitions into a single reusable `vec[u8]` buffer per frame:

```fol
use std: pkg = {"std"};
use libcolr: pkg = {"libcolr"};

pro[] render_cells(): non = {
    var pol: libcolr::ColorPolicy = libcolr::detect_policy();
    var[mut] out: vec[u8] = {};
    out.reserve(4096);

    var s0: libcolr::Style = libcolr::style_default();
    var s1: libcolr::Style = libcolr::style_new()
        .red()
        .bold()
        .ns(4)
        .fg_opacity(80)
        .tone_oklab(145);
    var s2: libcolr::Style = s1.green();

    // Emits OSC 44100 select, OSC 44101 select, toned SGR 31:145:0m, and bold 1m
    libcolr::write_style_delta([mut, bor]out, [bor]s0, [bor]s1, [bor]pol);
    libcolr::buf_push_str([mut, bor]out, "ERR ");

    // Only fg changed -> emits minimal "\e[32m" without re-emitting ns/opacity/bold
    libcolr::write_style_delta([mut, bor]out, [bor]s1, [bor]s2, [bor]pol);
    libcolr::buf_push_str([mut, bor]out, "OK");

    // Reset back to default style
    libcolr::write_style_delta([mut, bor]out, [bor]s2, [bor]s0, [bor]pol);

    var _w: str = std::io::write(.str_from_bytes(out));
    return;
};
```

## 5. Companion CLI

Every major capability is also exposed via the `libcolr` CLI:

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
libcolr probe --live
```
