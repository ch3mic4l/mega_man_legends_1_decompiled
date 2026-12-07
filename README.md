![Mega Man Legends 1 Decompiled](docs/images/banner.jpg)

# Mega Man Legends (PS1) decompilation

A **matching decompilation** of *Mega Man Legends* for the PlayStation (NTSC-U, SLUS-00603): C code that
compiles back to byte-identical copies of the game's executable and code overlays, and a **native PC port**
(Linux and Windows) built from the same source.

This branch (`master`) holds only this documentation. The code and its whole history are on the branches below.

**No game data is in this repository or its releases.** You need your own copy of the game as a disc image
(CHD or BIN/CUE), made from a disc you own, to build or play anything. See [LEGAL.md](LEGAL.md).

## Branches

| Branch | What it holds | How it changes |
|---|---|---|
| `master` | this documentation: what the project is, the releases, the branches, the license and the legal note | its own history, shared with no code branch |
| [`mml1-1.0`](../../tree/mml1-1.0) | the matching decompilation and the 1.0 PC port, with the project's whole history; the 1.0 tags are on it | a living branch: 1.0 fixes and source work that changes no bytes of the game (names, promotions, types) |
| [`mml1-2.0`](../../tree/mml1-2.0) | 1.0 plus the 2.0 features, for Linux and Windows | the only 2.0 branch; a difference between systems is a build switch, not a branch |

Merges go one way only: `mml1-1.0` into `mml1-2.0`. Nothing that changes what the game does goes into `mml1-1.0`,
and `master` is never merged with a code branch.

## Releases

| Release | Tag | Contents |
|---|---|---|
| [1.0 Linux](../../releases/tag/v1.0-linux) | `v1.0-linux` | `Mega Man Legends` (x86-64), `THIRD_PARTY_NOTICES.txt`, `LICENSE`, `README-FIRST.txt` |
| [1.0 Windows](../../releases/tag/v1.0-windows) | `v1.0-windows` | `Mega Man Legends.exe` (x86-64), the same notices, license and first-run note |

1.0 plays the unchanged game: every option is off by default and the PS1 rebuild stays byte-identical. The
release programs ask for your disc image on first start; nothing from the game ships with them.

## Getting your own disc image

1. Use your own retail NTSC-U disc of *Mega Man Legends* (SLUS-00603).
2. Make an image of it with a disc-dumping tool on a computer with an optical drive, as CHD or as BIN/CUE.
3. Point the launcher at the image (release programs), or follow `docs/building-from-your-disc.md` on
   `mml1-1.0` to build from source. The build checks the image's hashes and refuses any other version.

The project does not provide, link to or help find disc images.

## Building from source

Check out `mml1-1.0` (or `mml1-2.0`) and follow its `README.md` and `docs/building-from-your-disc.md`.

## License

The project's own work is [MIT-licensed](LICENSE). The license grants no rights to the original game, its data or
third-party components; see [LEGAL.md](LEGAL.md).

## Credits

- The original game: Capcom (1997, 1998). This project is not affiliated with or endorsed by Capcom or Sony.
- Decompilation tools: [maspsx](https://github.com/mkst/maspsx), [asm-differ](https://github.com/simonlindholm/asm-differ),
  [decomp-permuter](https://github.com/simonlindholm/decomp-permuter), [objdiff](https://github.com/encounter/objdiff),
  the [old-gcc](https://github.com/decompals/old-gcc) compiler builds and [mkpsxiso](https://github.com/Lameguy64/mkpsxiso).
- PC port: [SDL3](https://www.libsdl.org/), [Dear ImGui](https://github.com/ocornut/imgui) and
  [libchdr](https://github.com/rtissera/libchdr); each keeps its own license (`THIRD_PARTY_NOTICES.txt` in a release).
- Hardware documentation: [psx-spx](https://psx-spx.consoledev.net/). Behaviour checks: [PCSX-Redux](https://github.com/grumpycoders/pcsx-redux),
  used as a black box.
- Names: [The Cutting Room Floor](https://tcrf.net/)'s published notes on the game, for naming only.
