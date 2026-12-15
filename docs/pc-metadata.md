# PS1 metadata snapshot for the native PC build

The native PC build (`tools/pc/configure_pc.py` and the tools it drives) historically reads artifacts produced by the
Linux PS1 matching build: `build/us/main.elf`, `build/us/ovl/<id>.elf`, the first word of `build/us/ovl/<id>.bin`
and `objdiff.json`. A macOS host without the MIPS toolchain or a matching build cannot produce those files.

The metadata layer replaces those reads with a deterministic, committed JSON snapshot that contains **no game bytes**:
only symbol names, addresses, sizes, bind/type/section kind, generated data-symbol slots, aliases, crt0 bss bounds,
overlay ids/windows/payload sizes/tag words/functions/pending-R4 entry addresses, objdiff's unit/source mapping and
the function-tier classification captured from the C sources.

**No snapshot is committed in this tree.** This workstation has no disc image and no matching-build artifacts, and the
snapshot must not be invented. Generate it once on Linux from a clean matching build (`make`, `make expected`):

```sh
.venv/bin/python tools/pc/ps1_metadata.py --build-dir build/us --out config/ps1_metadata.us.json
```

Commit only `config/ps1_metadata.us.json` (metadata, no game bytes). The extractor refuses to write anything if a
symbol/alias/overlay range or collision check fails, reads only the first 4 bytes of each overlay `.bin` for its tag
word, and validates the document with the same strict schema as the loader.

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
  `--format macho` (weak definitions plus the `arena_macho.s` provider; issue #3).
- `tools/pc/closure.py --metadata FILE` reads main/overlay functions and addresses, data slots, tiers, overlay
  windows/tags and pending R4 entries from the snapshot instead of main ELF, overlay ELF/.bin and `objdiff.json`
  (the existing path is unchanged). It still needs `libgame.a`, `libpcrt.a`, the PC source tree and overlay object
  files, which are built natively.
- `tools/pc/ps1_metadata.py` extracts the snapshot where the matching build exists.
- `tools/pc/configure_pc.py` is intentionally not edited here: issue #2 wires `--metadata` into the ninja generator.
