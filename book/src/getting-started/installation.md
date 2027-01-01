# Installation & Build Recipes

`libcolr` is a pure-FOL library and CLI package with zero external dependencies beyond FOL's bundled `std`.

## Adding `libcolr` as a Dependency

In your project's `build.fol`, add `libcolr` as a package dependency and import it in FOL source files:

```fol
// build.fol
build.add_dep({ alias = "libcolr", source = "path", target = "../libcolr" });
```

Then import the root package in your `.fol` sources:

```fol
use libcolr: pkg = {"libcolr"};
```

> **Type-identity rule for downstream libraries:** If your library re-exports `libcolr` types (for example, a TUI framework embedding `libcolr::Color` and `libcolr::Style` in its cell grid), re-export the package namespace directly with `use[exp]` rather than creating `ali[exp]` aliases. In FOL, `ali[exp]` defines a nominal type distinct from its target, which would break zero-conversion interop with callers that also import `libcolr`.

### Exported Artifacts in `build.fol`

`libcolr`'s own `build.fol` configures the `memo` memory model and builds three targets:

| Target | Kind | Root File | Description |
|---|---|---|---|
| `root` | Module (`export_module`) | `src/lib.fol` | Pure-FOL library module imported by consumers. |
| `libcolr` | Static library (`export_artifact`) | `src/lib.fol` | Static library installed into `.fol/install/lib/`. |
| `libcolr` | Executable (`add_exe`, `add_run`) | `cmd/main.fol` | Companion CLI installed into `.fol/install/bin/libcolr`. |
| `libcolr-test` | Test suite (`add_test`) | `test/main.fol` | Full unit, reference-vector, diff, and OSC 44xxx test suite. |

## Development Shell (Nix Flake)

`libcolr` ships a `flake.nix` providing `fol`, `clang`, `mold`, `pkg-config`, `git-cliff`, and musl cross-linking environment variables (`MUSL_CC`, `MUSL_CLANG`):

```sh
nix develop
```

The flake configures `extra-substituters = [ "https://cache.bresilla.com/bresilla" ]` so prebuilt `fol` toolchains can be fetched without rebuilding from source.

## Build & Verification with `oslo make`

Project workflows are defined in `.make.lua` for [oslo](https://github.com/termworks/oslo). Run `oslo make` to list available recipes, or `oslo make -n <recipe>` to preview commands.

| Recipe | Alias | Description |
|---|---|---|
| `oslo make build` | `b` | Compiles library and CLI using `fol code --profile $PROFILE build` (defaults to `PROFILE=release`) and reports binary size and static/dynamic linkage. |
| `oslo make run [args...]` | `r` | Runs the companion CLI via `fol code run -- ...`. Pass flag arguments using `--args "--flag val"`. |
| `oslo make test` | `t` | Executes the complete test suite (`fol code test`). |
| `oslo make check` | `vet` | Typechecks all modules and verifies every `thm[exp]` proof without compiling (`fol code check`). |
| `oslo make fmt` | — | Formats `build.fol` and all `.fol` files under `src/`, `cmd/`, and `test/`. |
| `oslo make fmt-check` | — | Fails if any `.fol` file differs from `fol tool format` output. |
| `oslo make verify` | `v` | Runs the complete local gate: `fmt-check`, `check`, and `test`. |
| `oslo make clean` | — | Runs `fol tool clean` and removes `.fol/` and any top-level `libcolr` binary. |
| `oslo make compile` | `c` | Runs `clean` followed by `build`. |
| `oslo make install` | — | Builds and installs `.fol/install/bin/libcolr` to `$PREFIX/bin/libcolr` (defaults to `$HOME/.local/bin`). |
| `oslo make uninstall` | — | Removes `$PREFIX/bin/libcolr`. |
| `oslo make version` | — | Prints the current checkout version (`libcolr v0.1.1`). |
| `oslo make release --type <kind>` | — | Cuts a release via `git-rel` (`patch`, `minor`, `major`, or `M.m.p`). |
| `oslo make changelog` | — | Regenerates `CHANGELOG.md` via `git-cliff`. |

### Common Workflows

```sh
# Run the full local verification gate (formatting, typecheck + proofs, all tests)
oslo make verify

# Build a release binary and install to ~/.local/bin/libcolr
oslo make install

# Run a debug build
PROFILE=debug oslo make build

# Run the companion CLI directly from source
oslo make run info "#663399"
oslo make run mix "#ff0055" "#00ccff" --args "--space oklch --fraction 0.5"
```
