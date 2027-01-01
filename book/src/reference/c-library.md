# Using libcolr from C

The release build also makes a C library. It installs a shared library named
`colr` and its header `colr.h`:

```sh
fol code --profile release build
```

```c
#include <colr.h>
#include <stdio.h>
#include <string.h>

int main(void) {
    const char *name = "rebeccapurple";
    fol_color_t color;
    fol_owned_str_t text;

    fol_status_t status = colr_parse((fol_str_view_t){ (const uint8_t *)name, strlen(name) }, &color, &text);
    if (status == FOL_STATUS_REPORT) {
        puts((const char *)text.ptr);
        colr_free_str(text);
    }
    if (status != FOL_STATUS_OK) return 1;
    if (colr_hex(color, &text) != FOL_STATUS_OK) return 1;
    puts((const char *)text.ptr);
    return colr_free_str(text) != FOL_STATUS_OK;
}
```

## Functions

A color is a plain struct. Every function returns a status, `FOL_STATUS_OK` when
it worked. Results come back through the pointers at the end.

| Function | What it does |
|---|---|
| `colr_parse` | Reads a color from text. For text that is no color it returns `FOL_STATUS_REPORT` and the reason. |
| `colr_hex`, `colr_css_oklch` | The color as `#rrggbb` or as CSS `oklch(...)` text. |
| `colr_mix` | Mixes two colors. |
| `colr_gradient` | A list of colors from the first to the second. |
| `colr_contrast` | WCAG contrast ratio of two colors. |
| `colr_best_contrast` | The candidate that reads best on a background. |
| `colr_difference` | CIEDE2000 difference of two colors. |
| `colr_free_str`, `colr_free_color` | Free the text or the list of colors that a function gave you. |

The functions are declared in `abi/lib.fol`, and `test/c/main.c` is a longer
example.
