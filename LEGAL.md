# Legal note

This project rebuilds *Mega Man Legends*' code from scratch as C. It never contains or distributes the game itself.

## Never in this repository or its releases

- Game bytes of any kind: disc images, extracted files, executables, overlays, textures, models, audio, video, memory
  dumps, emulator save states and memory cards.
- Assembly generated from the game's binaries.
- Sony Psy-Q SDK files (headers, libraries, objects). The project's own SDK headers are written from public
  documentation and observed behaviour.
- BIOS images, retail or otherwise. A BIOS is treated as a black box: only observed results are recorded.
- Leaked Capcom material of any kind. Names from excerpts published by The Cutting Room Floor are used for naming only.
- Code, configs or scripts from repositories without a license; those are used for facts (addresses, formats) only.

The code branches enforce this with git hooks (`tools/check_hygiene.py` on `mml1-1.0`): commits and pushes holding game
data, binaries or generated assembly are refused.

## Third-party components

Third-party tools are pinned submodules or downloads checked by sha256, never copied into the repository. Each keeps its
own license; the full list with terms is `docs/release-audit-1.0.md` on `mml1-1.0`, and every release program ships
`THIRD_PARTY_NOTICES.txt`. No third-party reimplementation of the PlayStation SDK is used, and the PC platform layer is
written from public hardware documentation and from behaviour observed by running the game in an emulator as a black box.

## License

The project adopted the [MIT license](LICENSE) on 2026-11-28. It covers this project's own work: the decompiled C as
written here, the platform layer, the tools and the documentation. It grants no rights to the original game, its data or
third-party components.

*Mega Man Legends* is a trademark of Capcom. This is a fan project, not affiliated with or endorsed by Capcom or Sony.
You need your own legally obtained copy of the game to use it.
