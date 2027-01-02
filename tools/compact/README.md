# Compact Release Builds

`tools/build-compact.sh` is an opt-in Linux release helper for **Blood `0.0.30`**. It wraps standard supported `blood build` flags, builds into a temporary directory alongside the target path, runs `strip --strip-all` (unless `--no-strip` is passed), and atomically replaces the output binary only after both build and strip succeed.

## Usage

Run from the workspace root:

```sh
./tools/build-compact.sh counter.main -o target/counter-compact
./tools/build-compact.sh --opt z plain_gtk.main -o target/plain-gtk-z
./tools/build-compact.sh --opt 3 showcase.main -o target/showcase-fast
./tools/build-compact.sh --no-strip gir_gallery.main -o target/gir-gallery-unstripped
```

### Flags

| Flag | Description |
| --- | --- |
| `--opt s\|z\|2\|3` | LLVM optimization level passed to `blood build --opt` (default: `s`). Also accepts `--opt=VAL`. |
| `-o PATH`, `--output PATH` | Output executable path (required). Also accepts `-o=PATH` / `--output=PATH`. |
| `--no-strip` | Skip post-link `strip --strip-all` on the output binary. |
| `-h`, `--help` | Show usage text and exit. |

### Underlying command & environment

For every invocation, the helper runs:

```sh
blood build "$entry" --release --opt "$opt" --lto full --strip-blame -o "$tmp/app"
```

- **Atomic replacement:** Output is built and stripped inside a `mktemp -d` staging directory in `dirname "$out"` and moved into place with `mv -fT`, so a failed build or strip never clobbers an existing binary.
- **Safe stripping:** By default, `strip --strip-all` removes remaining symbol tables without touching ELF section headers. Pass `--no-strip` to skip this step.
- **Optional `mold` integration:** If `mold` is on `PATH` and `BLOOD_USE_MOLD` is unset, the script exports `BLOOD_USE_MOLD=1` for Blood's driver (set `BLOOD_USE_MOLD=0` to disable). No custom compiler wrapper is used.
- **Target CPU & parallelism:** Standard Blood environment variables such as `BLOOD_CPU` (e.g. `BLOOD_CPU=native` for local builds, default `x86-64-v3`) and `BLOOD_JOBS` pass through unchanged.
- **Runtime behavior:** Runtime checks, RELRO, immediate binding (`BIND_NOW`), and a non-executable stack remain enabled, and plain GTK4 apps (`plain_gtk.main`) retain zero `libadwaita-1` linkage. Because `--strip-blame` removes blame diagnostics, keep a standard `--release` (or `--dev`) build for debugging.

## Optimization Profiles

| `--opt` | Behavior |
| --- | --- |
| `s` (default) | Balanced size optimization with loop vectorization still available |
| `z` | Smallest code size; may slow compute-heavy loops |
| `2` | Standard speed-oriented optimization |
| `3` | Aggressive loop/inline optimization; larger binary |

## Measured Binary Sizes

Measured on x86-64 Linux (Fedora 45, Clang 23.1.8, GNU binutils 2.47, Blood `0.0.30`, default `x86-64-v3` target) against plain `blood build <entry> --release`:

| Entry | `blood build --release` | `--opt 3` | `--opt 2` | `--opt s` (default) | `--opt z` | `--opt s` vs `--release` |
| --- | ---: | ---: | ---: | ---: | ---: | ---: |
| `plain_gtk.main` | 199,944 B (195.3 KB) | 178,912 B (174.7 KB) | 162,528 B (158.7 KB) | **129,760 B (126.7 KB)** | 121,568 B (118.7 KB) | -35.1% |
| `gir_gallery.main` | 224,520 B (219.3 KB) | 199,392 B (194.7 KB) | 187,104 B (182.7 KB) | **150,240 B (146.7 KB)** | 142,048 B (138.7 KB) | -33.1% |
| `counter.main` | 367,880 B (359.3 KB) | 338,656 B (330.7 KB) | 322,272 B (314.7 KB) | **281,312 B (274.7 KB)** | 256,736 B (250.7 KB) | -23.5% |
| `showcase.main` | 445,704 B (435.3 KB) | 408,288 B (398.7 KB) | 391,904 B (382.7 KB) | **334,560 B (326.7 KB)** | 309,984 B (302.7 KB) | -24.9% |
