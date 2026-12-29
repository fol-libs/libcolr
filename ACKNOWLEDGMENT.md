# Acknowledgments

`libcolr` is a pure-FOL color science, perceptual manipulation, and terminal
styling library. Its API design, algorithms, and verification suites are
directly inspired by the following open-source projects, researchers, and
standards.

## Library Inspiration

- **[`colored-rs/colored`](https://github.com/colored-rs/colored)** (MPL-2.0,
  Thomas Wickham & contributors) — inspired the fluent `ColoredString` terminal
  styling API, SGR attribute chaining, nested reset restoration, and
  `NO_COLOR` / `CLICOLOR` environment policy semantics (implemented from
  scratch in pure FOL).
- **[`sharkdp/pastel`](https://github.com/sharkdp/pastel)** (MIT / Apache-2.0,
  David Peter & contributors) — inspired the unified `Color` API, universal
  CSS/X11/hex/ANSI parser and formatter, multi-space mixing, gradients, WCAG
  contrast, CVD simulation, perceptual distance metrics, simulated-annealing
  distinct palette generation, and named color dictionaries.
- **[`tylerreisinger/prisma`](https://github.com/tylerreisinger/prisma)** (MIT,
  Tyler Reisinger & contributors) — inspired the typed color-science layer
  (color models, OETF/EOTF transfer encodings, working RGB spaces, CIE
  illuminant white points, chromatic adaptation transforms, gamut mapping, and
  generic `Alpha[C]`).

## Color Science & Protocol Standards

- **Björn Ottosson** (https://bottosson.github.io/posts/oklab/, MIT / Public
  Domain) for the OKLab and OKLCH perceptual color spaces.
- **Gaurav Sharma, Wencheng Wu, & Edul N. Dalal** (*The CIEDE2000 Color-Difference
  Formula: Implementation Notes, Supplementary Test Data, and Mathematical
  Observations*, 2005) for the CIEDE2000 reference test vectors.
- **W3C** CSS Color Module Level 4 and WCAG 2.1 specifications, and **Andrew
  Somers / Myndex** for APCA perceptual contrast concepts.
- **`term` OSC 44XXX Extensions** (`term`, MIT, Copyright (c) 2026 bresilla)
  plus XTerm and Kitty color OSC specifications (`4`, `10..19`, `21`, `104`,
  `110..119`, `30001`, `30101`, `8`, `?2026`).
