# Credits / Crédits

Disc2Play is free software under the GNU General Public License version 2 (see `LICENSE`).

| Component | Author | License | Use |
|---|---|---|---|
| [PCSX ReARMed](https://github.com/libretro/pcsx_rearmed) (commit e18c574) | notaz, libretro and contributors (based on PCSX) | GPL-2.0 | PS1 emulator core, built unmodified |
| libchdr (in PCSX ReARMed `deps/`) | Romain Tisserand, libretro and contributors | BSD-3-Clause | `.chd` discs |
| LZMA SDK (in libchdr) | Igor Pavlov | Public domain | `.chd` decompression |
| Zstandard (in libchdr) | Meta Platforms | BSD-3-Clause | `.chd` decompression |
| [miniz](https://github.com/richgel999/miniz) 3.1.2 | Rich Geldreich and contributors | MIT | zip support |
| Gontserrat font (`assets/fonts`), derived from Montserrat | Ospiro Enterprises; The Montserrat Project Authors | SIL Open Font License 1.1 | interface text |
| [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain) | OpenOrbis team | GPL-3.0 (tools) | build, `right.sprx` and modules copied from its samples |

Our own code (`frontend/`, `src/`, home screen, USB CD drive backend `frontend/psx-cdrom-ps4.c`, icon) is released under GPL-2.0.
The `union ccb` layout used to talk to the drive follows FreeBSD 9.0 `cam_ccb.h` (BSD license); no FreeBSD file is included.

PlayStation is a trademark of Sony Interactive Entertainment. This project is not affiliated with or endorsed by Sony.
No game, BIOS or copyrighted Sony software is included.
