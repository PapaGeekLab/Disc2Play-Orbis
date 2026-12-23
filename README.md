# Disc2Play

*Dépôt Disc2Play-Orbis, un projet [PapaGeekLab](https://papageeklab.com).*

**Français** · [English](#english)

## Français

**Disc2Play** joue tes **disques PlayStation 1 originaux** sur une **PS4 jailbreakée**, avec un **lecteur CD USB** branché sur la console.
Tu mets le disque, le jeu démarre. À notre connaissance, c'est la première appli PS4 qui lit les disques PS1 en direct.

Elle lit aussi tes jeux PS1 en fichiers (sauvegardes de tes propres disques).

- Lecture du disque en direct : données, **pistes audio CD**, **sous-piste** (protection LibCrypt des jeux européens, non testée faute de jeu protégé).
- **Changement de disque** en pleine partie : on éjecte, on remet, le jeu continue.
- Jeux en fichiers : `.chd`, `.cue`/`.bin`, `.pbp`, `.m3u` (plusieurs disques), `.iso`.
- Pause par le **pavé tactile** : sauvegarde rapide, chargement, recommencer, format d'image, filtre, quitter.
- Une carte mémoire par jeu.
- Son à 48 kHz, jeux européens (50 Hz) et américains/japonais (60 Hz).
- Émulateur : [PCSX ReARMed](https://github.com/libretro/pcsx_rearmed) (interpréteur, image logicielle).
- **Aucun jeu ni BIOS fourni.** **Jailbreak obligatoire** (paquet homebrew, ne tourne pas sur une PS4 non modifiée). Testé sur PS4 « Fat », firmware 11.00, GoldHEN.

### Installation

1. Télécharger `Disc2Play-v01.05.pkg` dans les [Releases](https://github.com/PapaGeekLab/Disc2Play-Orbis/releases), puis l'installer avec l'installateur de paquets de la PS4 jailbreakée.
2. Lancer **Disc2Play** une fois : il crée `/data/disc2play/`.
3. Facultatif mais conseillé : copier **le BIOS de ta PS1** (par exemple `scph5501.bin`, `scph5502.bin`, `scph1001.bin`) dans `/data/disc2play/bios/`. Sans BIOS, l'émulateur utilise son BIOS intégré : la plupart des jeux marchent, certains refusent.
4. Pour les jeux en fichiers : les copier (par FTP) dans `/data/disc2play/jeux/`.

Les menus sont en français si la PS4 est réglée en français, sinon en anglais (depuis la v01.04 ; la v01.05 se souvient du dernier jeu lancé).

| Dossier | Contenu |
|---|---|
| `/data/disc2play/bios/` | BIOS de ta PS1 (facultatif) |
| `/data/disc2play/jeux/` | jeux en fichiers |
| `/data/disc2play/psx/cartes/` | cartes mémoire (une par jeu) |
| `/data/disc2play/psx/etats/` | sauvegardes rapides |
| `/data/disc2play/log.txt` | journal (utile pour signaler un problème) |

### Utilisation

| Écran d'accueil | Action |
|---|---|
| Gauche | zone du **disque** |
| Droite | zone des **jeux en fichiers**, puis Haut / Bas pour choisir |
| Croix | jouer |

Mettre un disque PS1 pendant que l'appli est ouverte le lance tout seul.
En jeu, le **pavé tactile** ouvre la pause ; « Quitter le jeu » revient à l'accueil.
Un CD de musique s'ouvre aussi (Croix) : il joue dans le lecteur CD audio du BIOS PS1.

### Lecteurs CD

Testé avec un lecteur CD/DVD USB externe ordinaire (alimenté). La PS4 le voit comme `/dev/cd1`.
L'appli lit le disque en brut (commande SCSI READ CD par le pilote CAM de la PS4) ; GoldHEN est nécessaire pour ouvrir le lecteur.
Merci de signaler (issue) les lecteurs qui marchent ou pas, et les jeux testés.

### Compiler

Windows, [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain), LLVM/clang, le code de PCSX ReARMed (commit `e18c574`) et miniz 3.1.2 :

```powershell
.\build.ps1 -PcsxRearmed C:\src\pcsx_rearmed -Miniz C:\src\miniz
```

### Signaler un problème

Ouvrez une [issue](https://github.com/PapaGeekLab/Disc2Play-Orbis/issues) avec le modèle du lecteur CD, le jeu testé et le fichier `/data/disc2play/log.txt`.
**Ne joignez jamais de jeu, de BIOS ni de lien vers un jeu.**

Plus de projets et de tutos : [papageeklab.com](https://papageeklab.com)

### Licence

GPL-2.0 (voir `LICENSE`), comme PCSX ReARMed. Crédits dans `NOTICE.md`.

---

## English

**Disc2Play** plays your **original PlayStation 1 discs** on a **jailbroken PS4**, using a **USB CD drive** plugged into the console.
Insert the disc, the game starts. As far as we know, it is the first PS4 app that boots PS1 discs directly.

It also plays your PS1 games as files (backups of your own discs).

- Direct disc reading: data, **CD audio tracks**, **subchannel** (LibCrypt protection of European games, untested for lack of a protected game).
- **Disc swap** mid-game: eject, reinsert, the game goes on.
- Game files: `.chd`, `.cue`/`.bin`, `.pbp`, `.m3u` (multi-disc), `.iso`.
- Pause with the **touchpad**: quick save, load, restart, picture format, filter, quit.
- One memory card per game.
- 48 kHz sound, European (50 Hz) and US/Japanese (60 Hz) games.
- Emulator: [PCSX ReARMed](https://github.com/libretro/pcsx_rearmed) (interpreter, software renderer).
- **No games or BIOS included.** **Jailbreak required** (homebrew package). Tested on a PS4 "Fat", firmware 11.00, GoldHEN.

### Install

1. Download `Disc2Play-v01.05.pkg` from the [Releases](https://github.com/PapaGeekLab/Disc2Play-Orbis/releases), then install it with the package installer of your jailbroken PS4.
2. Start **Disc2Play** once: it creates `/data/disc2play/`.
3. Optional but recommended: copy **your PS1 BIOS** (e.g. `scph5501.bin`, `scph5502.bin`, `scph1001.bin`) to `/data/disc2play/bios/`. Without it, the built-in HLE BIOS is used: most games work, some refuse.
4. Game files go (via FTP) to `/data/disc2play/jeux/`.

The menus are in English, or in French when the PS4 system language is French (since v01.04; v01.05 remembers the last game launched).

Saves: memory cards in `/data/disc2play/psx/cartes/`, quick saves in `/data/disc2play/psx/etats/`, log in `/data/disc2play/log.txt`.

### Use

Home screen: **Left** = disc area, **Right** = game files (then Up / Down), **Cross** = play.
Inserting a PS1 disc while the app is open starts it automatically. In game, the **touchpad** opens the pause menu; "Quitter le jeu" goes back home.
The interface is in French for now.

### CD drives

Tested with a common external USB CD/DVD drive (powered). The PS4 sees it as `/dev/cd1`; sectors are read raw (SCSI READ CD through the PS4 CAM driver). GoldHEN is needed to open the drive.
Please report (issues) which drives and games work.

### Build

Windows, [OpenOrbis PS4 Toolchain](https://github.com/OpenOrbis/OpenOrbis-PS4-Toolchain), LLVM/clang, PCSX ReARMed source (commit `e18c574`) and miniz 3.1.2:

```powershell
.\build.ps1 -PcsxRearmed C:\src\pcsx_rearmed -Miniz C:\src\miniz
```

### Reporting a problem

Open an [issue](https://github.com/PapaGeekLab/Disc2Play-Orbis/issues) with your CD drive model, the game you tried and `/data/disc2play/log.txt`.
**Never attach a game, a BIOS or a link to a game.**

More projects and guides: [papageeklab.com](https://papageeklab.com)

### License

GPL-2.0 (see `LICENSE`), like PCSX ReARMed. Credits in `NOTICE.md`.
