# PS1 metadata snapshot for the native PC build

The native PC build (`tools/pc/configure_pc.py` and the tools it drives) historically reads artifacts produced by the
Linux PS1 matching build: `build/us/main.elf`, `build/us/ovl/<id>.elf`, the first word of `build/us/ovl/<id>.bin`
and `objdiff.json`. A macOS host without the MIPS toolchain or a matching build cannot produce those files.

The metadata layer replaces those reads with a deterministic, committed JSON snapshot that contains **no game bytes**:
only symbol names, addresses, sizes, bind/type/section kind, generated data-symbol slots, aliases, crt0 bss bounds,
overlay ids/windows/payload sizes/tag words/functions/pending-R4 entry addresses, objdiff's unit/source mapping and
the function-tier classification captured from the C sources.

**The snapshot is committed at `config/ps1_metadata.us.json`** (compact schema-v1 JSON, about 1.8 MiB; generated from
the US matching build). Regenerate it from a clean Linux matching build (`make`, `make expected`) when units, symbols,
overlays or tiers change:

```sh
.venv/bin/python tools/pc/ps1_metadata.py --build-dir build/us --out config/ps1_metadata.us.json
```

Commit only `config/ps1_metadata.us.json` (metadata, no game bytes). The extractor refuses to write anything if a
symbol/alias/overlay range or collision check fails, reads only the first 4 bytes of each overlay `.bin` for its tag
word, and validates the document with the same strict schema as the loader. To keep the committed snapshot compact it
keeps main's global/weak symbols, overlay function/data fields, and only configured alias symbol rows; local splat
labels are omitted (they are not consumed by the PC build).

## Format (`schema: "mml-pc-ps1-metadata"`, `schema_version: 1`)

Top-level keys are exact (the loader rejects unknown keys, so no payload blob can be smuggled in):

- `main`: `symbols` (`[name, address, size, bind, type, shndx]` for named `FUNC`/`OBJECT`/`NOTYPE` symbols),
  `functions` (`[name, address, size]`), `data_symbols` (`{name: address}`), `data_skipped` (counts by skip reason),
  `bss` (`{start, end}` or `null`).
- `overlays`: `{id: {window, size, tag, symbols, functions, data_symbols, data_skipped, r4_entries}}`; `tag` is the
  chunk id word from the overlay payload's first 4 bytes; `r4_entries` are `[address, function]` pending `FORWARD`
  dual-entry addresses from `tools/dualentry.py`.
- `aliases`: `[[alias, target], ...]` from `config/link_aliases.<ver>.txt`.
- `units`: `[{name, category, source}, ...]` (the objdiff unit list).
- `tiers`: `{link: {function: "asm"|"functional"|"matching"|"fakematch"}}` for `main`, each overlay and `logo`.

## Loader and tool support

- `tools/pc/pc_metadata.py` is the loader/validator API (`load`, `Ps1Metadata`).
- `tools/pc/gen_syms.py --metadata FILE` reads data symbols, overlay slots, aliases and bss bounds from the snapshot
  (the existing `--elf` / `--overlay-elf` path is unchanged). Both source paths also write the Mach-O assembly output with
  `--format macho` (weak definitions plus the `arena_macho.S` provider; issue #3). When `--metadata` is used without
  `--aliases`, the snapshot's own alias list is used.
- `tools/pc/closure.py --metadata FILE` reads main/overlay functions and addresses, data slots, tiers, overlay
  windows/tags and pending R4 entries from the snapshot instead of main ELF, overlay ELF/.bin and `objdiff.json`
  (the existing path is unchanged). It still needs `libgame.a`, `libpcrt.a`, the PC source tree and overlay object
  files, which are built natively.
- `tools/pc/ovl_link.py --metadata FILE --id <id>` reads the overlay's own function names (the names its undefined
  references may be prefixed with) from the snapshot instead of `build/us/ovl/<id>.elf`; `--elf` is unchanged and
  mutually exclusive with `--metadata`.
- `tools/pc/configure_pc.py --metadata FILE` writes the ninja file from the snapshot: the source-to-unit mapping comes
  from the snapshot's `units` (instead of `objdiff.json`), `compilers.yaml`'s per-file overrides are validated against
  the snapshot's unit sources (instead of splat's generated linker scripts), and the `gensyms`, `ovl_link`, `closure`
  rules invoke their tools with `--metadata FILE`. No `build/us/main.elf`, `build/us/ovl/*.elf`, `build/us/ovl/*.bin`,
  `objdiff.json` or splat link script is then an input or checked for existence. Without `--metadata`, Linux output is
  byte-identical and still reads the matching build (`--elf`, default `build/us/main.elf`).
- `tools/pc/ps1_metadata.py` extracts the snapshot where the matching build exists.

## Build commands

The committed snapshot is `config/ps1_metadata.us.json`. If it needs regeneration on a Linux machine with the disc
image and matching build (`make`, `make expected`):

```sh
make && make expected
.venv/bin/python tools/pc/ps1_metadata.py --build-dir build/us --out config/ps1_metadata.us.json
git add config/ps1_metadata.us.json && git commit -m '[pc] commit PS1 metadata snapshot'
```

The extractor validates the document with the loader's schema and writes only metadata (no game bytes or code/data
words); commit the JSON only.

On macOS (or any host without the matching build), with the committed snapshot and the SDL3 source from `make tools`:

```sh
.venv/bin/python tools/pc/configure_pc.py --metadata config/ps1_metadata.us.json
nice -n 19 ninja -f build/pc/build.ninja -j16
# or one target, e.g. the native game executable:
nice -n 19 ninja -f build/pc/build.ninja build/pc/pc_game
```

`configure_pc.py` detects Darwin (or pass `--platform darwin`) and writes the Mach-O build. `ninja -f
build/pc/build.ninja libs` builds the archives and `syms.s` without SDL3. The native build still compiles the PC
sources; only the PS1 matching-build artifacts are replaced by the snapshot.

For the complete macOS prerequisites, metadata snapshot, build, app bundle, release package and Linux-only steps,
see [Building and playing on macOS](building-macos.md).
