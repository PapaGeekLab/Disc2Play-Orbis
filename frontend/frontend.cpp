// Frontend libretro commun (E1) : un programme du PKG par console (/app0/nes.bin, /app0/gb.bin…), chacun compilé
// avec son cœur d'émulation (FCEUmm pour la NES, Gambatte pour le Game Boy…) et deux réglages :
//   CONSOLE_ID  (dossier : "nes", "gb"…)   et   CONSOLE_NOM (journal et messages : "NES", "Game Boy"…).
// Il charge le jeu (fichier ou .zip), affiche l'image, joue le son, lit la manette.
// Lancé par l'interface avec l'argument « rom=<chemin> » ; le pavé tactile ouvre le menu de pause (reprendre, sauvegarde rapide, charger, recommencer, quitter).
// Le menu de pause règle aussi, pour toute la console (E5) : taille de l'image, filtre (net, adouci, lignes de télé) et boutons inversés.

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <pthread.h>
#include <time.h>
#include <sys/stat.h>
#include <dirent.h>
#include <orbis/AudioOut.h>
#include "../src/gfx.h"
#include "../src/relais.h"
#include "libretro.h"
#include "miniz.h"

// La console est choisie à la compilation (build.ps1) : -DCONSOLE_GB, sinon NES.
#if defined(CONSOLE_C64) || defined(CONSOLE_VIC20) || defined(CONSOLE_PLUS4) || defined(CONSOLE_PET)
#define VICE_COEUR 1                                   // les quatre Commodore : même émulateur VICE, mêmes réglages
#endif
#if defined(CONSOLE_COLECO) || defined(CONSOLE_INTV) || defined(CONSOLE_O2) || defined(CONSOLE_VECTREX) || defined(CONSOLE_CHANNELF) \
    || defined(CONSOLE_WSWAN) || defined(CONSOLE_NGP) || defined(CONSOLE_VB) || defined(CONSOLE_POKEMINI) || defined(CONSOLE_SUPERVISION) || defined(CONSOLE_MEGADUCK) || defined(CONSOLE_GW) \
    || defined(CONSOLE_MSX) || defined(CONSOLE_ZXS) || defined(CONSOLE_ZX81) || defined(CONSOLE_THOMSON) \
    || defined(CONSOLE_DOOM) || defined(CONSOLE_ARDUBOY) || defined(CONSOLE_UZEBOX) \
    || defined(CONSOLE_SGX) || defined(CONSOLE_LUTRO) || defined(CONSOLE_TIC80) \
    || defined(CONSOLE_DOS) || defined(CONSOLE_AMIGA) || defined(CONSOLE_NDS) || defined(CONSOLE_JAGUAR) \
    || defined(CONSOLE_NEOCD) || defined(CONSOLE_3DO) || defined(CONSOLE_PCFX) || defined(CONSOLE_X68000) || defined(CONSOLE_PC98) || defined(CONSOLE_ATARIST)
#define NOUVELLE_CONSOLE 1                             // paquets « faciles » : boutons et réglages comme le groupe 2
#endif
#if defined(CONSOLE_GB)
#define CONSOLE_ID  "gb"
#define CONSOLE_NOM "Game Boy"
#elif defined(CONSOLE_GBA)
#define CONSOLE_ID  "gba"
#define CONSOLE_NOM "Game Boy Advance"
#elif defined(CONSOLE_SNES)
#define CONSOLE_ID  "snes"
#define CONSOLE_NOM "Super Nintendo"
#elif defined(CONSOLE_MD)
#define CONSOLE_ID  "megadrive"                     // un seul programme pour Mega Drive, Master System et Game Gear
#define CONSOLE_NOM "Sega"
#elif defined(CONSOLE_ARCADE)
#define CONSOLE_ID  "arcade"                        // un seul programme pour l'arcade, la Neo Geo et les CPS1/2/3
#define CONSOLE_NOM "Arcade"
#elif defined(CONSOLE_PSX)
#define CONSOLE_ID  "psx"
#define CONSOLE_NOM "PlayStation"
#elif defined(CONSOLE_PCE)
#define CONSOLE_ID  "pcengine"
#define CONSOLE_NOM "PC Engine"
#elif defined(CONSOLE_A2600)
#define CONSOLE_ID  "atari2600"
#define CONSOLE_NOM "Atari 2600"
#elif defined(CONSOLE_A7800)
#define CONSOLE_ID  "atari7800"
#define CONSOLE_NOM "Atari 7800"
#elif defined(CONSOLE_LYNX)
#define CONSOLE_ID  "lynx"
#define CONSOLE_NOM "Atari Lynx"
#elif defined(CONSOLE_CPC)
#define CONSOLE_ID  "amstradcpc"
#define CONSOLE_NOM "Amstrad CPC"
#elif defined(CONSOLE_32X)
#define CONSOLE_ID  "sega32x"
#define CONSOLE_NOM "Sega 32X"
#elif defined(CONSOLE_A5200)
#define CONSOLE_ID  "atari5200"
#define CONSOLE_NOM "Atari 5200"
#elif defined(CONSOLE_A800)
#define CONSOLE_ID  "atari800"
#define CONSOLE_NOM "Atari 800"
#elif defined(CONSOLE_C64)
#define CONSOLE_ID  "c64"
#define CONSOLE_NOM "Commodore 64"
#elif defined(CONSOLE_COLECO)
#define CONSOLE_ID  "colecovision"
#define CONSOLE_NOM "ColecoVision"
#elif defined(CONSOLE_INTV)
#define CONSOLE_ID  "intellivision"
#define CONSOLE_NOM "Intellivision"
#elif defined(CONSOLE_O2)
#define CONSOLE_ID  "odyssey2"
#define CONSOLE_NOM "Odyssey 2 / Videopac"
#elif defined(CONSOLE_VECTREX)
#define CONSOLE_ID  "vectrex"
#define CONSOLE_NOM "Vectrex"
#elif defined(CONSOLE_CHANNELF)
#define CONSOLE_ID  "channelf"
#define CONSOLE_NOM "Channel F"
#elif defined(CONSOLE_WSWAN)
#define CONSOLE_ID  "wonderswan"
#define CONSOLE_NOM "WonderSwan"
#elif defined(CONSOLE_NGP)
#define CONSOLE_ID  "ngp"
#define CONSOLE_NOM "Neo Geo Pocket"
#elif defined(CONSOLE_VB)
#define CONSOLE_ID  "virtualboy"
#define CONSOLE_NOM "Virtual Boy"
#elif defined(CONSOLE_POKEMINI)
#define CONSOLE_ID  "pokemini"
#define CONSOLE_NOM "Pokemon Mini"
#elif defined(CONSOLE_SUPERVISION)
#define CONSOLE_ID  "supervision"
#define CONSOLE_NOM "Supervision"
#elif defined(CONSOLE_MEGADUCK)
#define CONSOLE_ID  "megaduck"
#define CONSOLE_NOM "Mega Duck"
#elif defined(CONSOLE_GW)
#define CONSOLE_ID  "gameandwatch"
#define CONSOLE_NOM "Game & Watch"
#elif defined(CONSOLE_MSX)
#define CONSOLE_ID  "msx"
#define CONSOLE_NOM "MSX"
#elif defined(CONSOLE_ZXS)
#define CONSOLE_ID  "zxspectrum"
#define CONSOLE_NOM "ZX Spectrum"
#elif defined(CONSOLE_ZX81)
#define CONSOLE_ID  "zx81"
#define CONSOLE_NOM "ZX81"
#elif defined(CONSOLE_THOMSON)
#define CONSOLE_ID  "thomson"
#define CONSOLE_NOM "Thomson MO/TO"
#elif defined(CONSOLE_DOOM)
#define CONSOLE_ID  "doom"
#define CONSOLE_NOM "Doom"
#elif defined(CONSOLE_ARDUBOY)
#define CONSOLE_ID  "arduboy"
#define CONSOLE_NOM "Arduboy"
#elif defined(CONSOLE_UZEBOX)
#define CONSOLE_ID  "uzebox"
#define CONSOLE_NOM "Uzebox"
#elif defined(CONSOLE_SGX)
#define CONSOLE_ID  "supergrafx"
#define CONSOLE_NOM "PC Engine SuperGrafx"
#elif defined(CONSOLE_LUTRO)
#define CONSOLE_ID  "lutro"
#define CONSOLE_NOM "Lutro"
#elif defined(CONSOLE_TIC80)
#define CONSOLE_ID  "tic80"
#define CONSOLE_NOM "TIC-80"
#elif defined(CONSOLE_DOS)
#define CONSOLE_ID  "dos"
#define CONSOLE_NOM "DOS"
#elif defined(CONSOLE_AMIGA)
#define CONSOLE_ID  "amiga"
#define CONSOLE_NOM "Amiga"
#elif defined(CONSOLE_NDS)
#define CONSOLE_ID  "nds"
#define CONSOLE_NOM "Nintendo DS"
#elif defined(CONSOLE_JAGUAR)
#define CONSOLE_ID  "jaguar"
#define CONSOLE_NOM "Atari Jaguar"
#elif defined(CONSOLE_NEOCD)
#define CONSOLE_ID  "neocd"
#define CONSOLE_NOM "Neo Geo CD"
#elif defined(CONSOLE_3DO)
#define CONSOLE_ID  "3do"
#define CONSOLE_NOM "3DO"
#elif defined(CONSOLE_PCFX)
#define CONSOLE_ID  "pcfx"
#define CONSOLE_NOM "PC-FX"
#elif defined(CONSOLE_X68000)
#define CONSOLE_ID  "x68000"
#define CONSOLE_NOM "Sharp X68000"
#elif defined(CONSOLE_PC98)
#define CONSOLE_ID  "pc98"
#define CONSOLE_NOM "NEC PC-98"
#elif defined(CONSOLE_ATARIST)
#define CONSOLE_ID  "atarist"
#define CONSOLE_NOM "Atari ST"
#elif defined(CONSOLE_VIC20)
#define CONSOLE_ID  "vic20"
#define CONSOLE_NOM "Commodore VIC-20"
#elif defined(CONSOLE_PLUS4)
#define CONSOLE_ID  "plus4"
#define CONSOLE_NOM "Commodore Plus/4"
#elif defined(CONSOLE_PET)
#define CONSOLE_ID  "pet"
#define CONSOLE_NOM "Commodore PET"
#else
#define CONSOLE_ID  "nes"
#define CONSOLE_NOM "NES"
#endif
#define TAG CONSOLE_NOM " "                         // préfixe des lignes du journal
// Langue : l'appli à part (Disc2Play) parle français si la PS4 est en français, sinon anglais.
#if defined(PS1_DISQUE)
static bool g_anglais = false;
#define LG(fr, en) (g_anglais ? (en) : (fr))
#else
#define LG(fr, en) (fr)
#endif
static const char *DOSSIER_CONSOLE = DOSSIER_DATA "/" CONSOLE_ID;
static struct retro_system_info g_sys;              // ce que le cœur accepte (extensions, besoin du fichier)

// ---------- Jeu : le fichier directement, ou dans un .zip le premier fichier qu'accepte le cœur ----------
static uint8_t *g_rom = NULL;
static size_t   g_romSize = 0;
static char     g_romName[256] = "";

static bool finitPar(const char *s, const char *ext)
{
    size_t n = strlen(s), m = strlen(ext);
    return n > m && strcasecmp(s + n - m, ext) == 0;
}
// extensions du cœur : « gb|gbc|dmg »
static bool accepteParCoeur(const char *nom)
{
    const char *d = strrchr(nom, '.');
    if (!d || !g_sys.valid_extensions) return false;
    char liste[128]; snprintf(liste, sizeof liste, "%s", g_sys.valid_extensions);
    for (char *e = strtok(liste, "|"); e; e = strtok(NULL, "|"))
        if (strcasecmp(d + 1, e) == 0) return true;
    return false;
}

#if defined(CONSOLE_MD) || defined(CONSOLE_PCE)
// Sega CD / PC Engine CD dans le lecteur USB (22/12/2026) : cd-usb-vfs.c prête au cœur un faux « disque.cue ».
extern "C" int cdusb_ouvrir(void);
extern "C" int cdusb_vfs(struct retro_vfs_interface_info *info);
extern "C" void cdusb_log(const char *msg) { LOG(TAG "%s", msg); }
static bool g_lecteurUsb = false;
#endif

static bool chargerRom(const char *chemin)
{
#if defined(CONSOLE_MD) || defined(CONSOLE_PCE)
    if (finitPar(chemin, ".cdrom")) {
        snprintf(g_romName, sizeof g_romName, "Disque dans le lecteur");
        if (cdusb_ouvrir() != 0) { LOG(TAG "lecteur USB : pas de disque lisible"); return false; }
        g_lecteurUsb = true;
        return true;
    }
#endif
#if defined(CONSOLE_ARCADE) || defined(CONSOLE_PSX)
    // FinalBurn Neo et PCSX ReARMed lisent eux-mêmes le fichier (arcade : plusieurs puces par jeu ; PS1 : disque .chd de
    // plusieurs centaines de Mo, trop gros pour la mémoire) : on ne leur donne que le chemin.
    // FinalBurn Neo lit lui-même le .zip (plusieurs puces par jeu, BIOS, jeu parent) : on ne lui donne que le chemin.
#if defined(CONSOLE_PSX)
    if (finitPar(chemin, ".cdrom")) { snprintf(g_romName, sizeof g_romName, "Disque dans le lecteur"); return true; }
#endif
    FILE *fa = fopen(chemin, "rb");
    if (!fa) { LOG(TAG "fichier introuvable : %s", chemin); return false; }
    fclose(fa);
    const char *ba = strrchr(chemin, '/');
    snprintf(g_romName, sizeof g_romName, "%s", ba ? ba + 1 : chemin);
    LOG(TAG "jeu d'arcade : %s", g_romName);
    return true;
#endif
    if (finitPar(chemin, ".zip")) {
        mz_zip_archive zip; memset(&zip, 0, sizeof zip);
        if (!mz_zip_reader_init_file(&zip, chemin, 0)) { LOG(TAG "zip illisible : %s", chemin); return false; }
        int n = (int)mz_zip_reader_get_num_files(&zip);
        for (int i = 0; i < n; i++) {
            mz_zip_archive_file_stat st;
            if (!mz_zip_reader_file_stat(&zip, i, &st) || st.m_is_directory) continue;
            if (accepteParCoeur(st.m_filename)) {
                g_rom = (uint8_t *)mz_zip_reader_extract_to_heap(&zip, i, &g_romSize, 0);
                snprintf(g_romName, sizeof g_romName, "%s", st.m_filename);
                break;
            }
        }
        mz_zip_reader_end(&zip);
        if (!g_rom) { LOG(TAG "aucun jeu reconnu dans %s", chemin); return false; }
    } else {
        FILE *f = fopen(chemin, "rb");
        if (!f) { LOG(TAG "fichier introuvable : %s", chemin); return false; }
        fseek(f, 0, SEEK_END); g_romSize = ftell(f); fseek(f, 0, SEEK_SET);
        g_rom = (uint8_t *)malloc(g_romSize);
        fread(g_rom, 1, g_romSize, f);
        fclose(f);
        const char *b = strrchr(chemin, '/');
        snprintf(g_romName, sizeof g_romName, "%s", b ? b + 1 : chemin);
    }
    LOG(TAG "ROM chargee : %s (%u octets)", g_romName, (unsigned)g_romSize);
    return true;
}

// Certains cœurs (FCEUmm) ignorent le jeu en mémoire (need_fullpath) et relisent le fichier par son chemin :
// pour un .zip, on écrit le jeu extrait dans <dossier de données>/<console>/tmp/ et c'est ce chemin qu'on donne.
static char g_cheminCoeur[400];
static const char *cheminPourCoeur(const char *chemin)
{
#if defined(CONSOLE_MD) || defined(CONSOLE_PCE)
    if (g_lecteurUsb) { LOG(TAG "jeu lu sur le lecteur CD USB"); return "/lecteur-usb/disque.cue"; }
#endif
#if defined(CONSOLE_PSX)
    // « Disque dans le lecteur » : petit fichier .cdrom ; le cœur lit alors le vrai CD du lecteur USB (psx-cdrom-ps4.c)
    if (finitPar(chemin, ".cdrom")) { LOG(TAG "jeu lu sur le lecteur CD USB"); return "cdrom:"; }
#endif
#if defined(CONSOLE_ARCADE) || defined(CONSOLE_PSX)
    return chemin;
#endif
    if (!finitPar(chemin, ".zip") || !g_sys.need_fullpath) return chemin;
    mkdir(DOSSIER_CONSOLE, 0777);
    snprintf(g_cheminCoeur, sizeof g_cheminCoeur, "%s/tmp", DOSSIER_CONSOLE);
    mkdir(g_cheminCoeur, 0777);
    snprintf(g_cheminCoeur, sizeof g_cheminCoeur, "%s/tmp/%s", DOSSIER_CONSOLE, g_romName);
    FILE *f = fopen(g_cheminCoeur, "wb");
    if (!f) { LOG(TAG "impossible d'ecrire %s", g_cheminCoeur); return chemin; }
    fwrite(g_rom, 1, g_romSize, f);
    fclose(f);
    LOG(TAG "jeu extrait pour le coeur : %s", g_cheminCoeur);
    return g_cheminCoeur;
}

// ---------- Son : file circulaire remplie par le cœur, vidée par un fil dédié ----------
static const int AUDIO_BLOC = 256;                 // échantillons stéréo par envoi à la PS4
static int16_t   g_ring[48000 * 2];                // 0,5 s stéréo
static volatile int g_rd = 0, g_wr = 0;
static pthread_mutex_t g_audioMtx = PTHREAD_MUTEX_INITIALIZER;
static int g_audio = -1;
static volatile long g_trous = 0, g_jetes = 0;      // mesure du son : blocs de silence joués, échantillons jetés
#if defined(CONSOLE_PSX)
#endif
static double g_fpsCoeur = 60.0;                    // rythme du jeu (50 pour les jeux européens PAL)

// Le cœur donne son propre rythme (FCEUmm 48 kHz, Gambatte ~32 kHz…) : on le convertit en 48 kHz (interpolation).
static double  g_pas = 1.0, g_phase = 0.0;          // échantillons du cœur par échantillon PS4
static int16_t g_prec[2] = { 0, 0 };
static size_t audioBatch(const int16_t *data, size_t frames)
{
    pthread_mutex_lock(&g_audioMtx);
    const int cap = sizeof g_ring / sizeof g_ring[0];
    double pas = g_pas;
#if defined(CONSOLE_PSX)
    // Rythme du son ajusté (22/12/2026) : quand le cœur est un peu trop lent (Spyro : 17-20 ms par image), la file se
    // vide et la PS4 jouait des trous de silence de 5 ms (son « saturé »). On étire légèrement le son (10 % au plus)
    // d'après le remplissage moyen de la file, pour qu'elle reste autour de 40 ms.
    {
        // v02.04 : moyenne lente (environ 3 s, comptée en échantillons) : la hauteur du son ne doit pas onduler.
        static double s_moyen = -1;
        const double cible = AUDIO_BLOC * 2 * 12.0;                // ~64 ms dans la file
        double dispo = (double)((g_wr - g_rd + cap) % cap);
        double a = (double)frames / (44100.0 * 3.0); if (a > 1) a = 1;
        s_moyen = s_moyen < 0 ? dispo : s_moyen + a * (dispo - s_moyen);
        double ecart = (s_moyen - cible) / cible;
        if (ecart > 1) ecart = 1; if (ecart < -1) ecart = -1;
        pas = g_pas * (1.0 + 0.10 * ecart);
    }
#endif
    for (size_t k = 0; k < frames; k++) {
        const int16_t *cur = data + 2 * k;
        while (g_phase < 1.0) {
            int next = (g_wr + 2) % cap;
            if (next == g_rd || (g_wr + 1) % cap == g_rd) { g_jetes++; break; }     // plein : on jette
            for (int c = 0; c < 2; c++) g_ring[(g_wr + c) % cap] = (int16_t)(g_prec[c] + (cur[c] - g_prec[c]) * g_phase);
            g_wr = next;
            g_phase += pas;
        }
        if (g_phase >= 1.0) g_phase -= 1.0;
        g_prec[0] = cur[0]; g_prec[1] = cur[1];
    }
    pthread_mutex_unlock(&g_audioMtx);
    return frames;
}
static void audioSample(int16_t l, int16_t r) { int16_t s[2] = { l, r }; audioBatch(s, 1); }

static void *filAudio(void *)
{
    static int16_t bloc[AUDIO_BLOC * 2];
    const int cap = sizeof g_ring / sizeof g_ring[0];
    for (;;) {
        pthread_mutex_lock(&g_audioMtx);
        int dispo = (g_wr - g_rd + cap) % cap;
        if (dispo >= AUDIO_BLOC * 2) {
            for (int i = 0; i < AUDIO_BLOC * 2; i++) { bloc[i] = g_ring[g_rd]; g_rd = (g_rd + 1) % cap; }
        } else { memset(bloc, 0, sizeof bloc); g_trous++; }   // pas assez : silence (évite de bloquer)
        pthread_mutex_unlock(&g_audioMtx);
        sceAudioOutOutput(g_audio, bloc);           // bloque ~5,3 ms : donne le rythme
    }
    return NULL;
}

// ---------- Réglages de la console (E5) : gardés dans <dossier de données>/<console>/reglages.txt ----------
// Image : 0 = pixels parfaits (agrandie d'un nombre entier : NES x4, Game Boy x7…), 1 = format d'origine (toute la
// hauteur, proportions de la console), 2 = plein écran 16:9 (étirée). Filtre : 0 = net, 1 = adouci, 2 = lignes de télé.
// Boutons : 0 = normaux, 1 = inversés (Croix <-> Rond ; NES, Game Boy… : A et B échangés).
static int g_regImage = 0, g_regFiltre = 0, g_regBoutons = 0;
static float g_aspect = 0.0f;                        // proportions annoncées par le cœur (0 = celles de l'image)

static void chargerReglages()
{
    char c[300]; snprintf(c, sizeof c, "%s/reglages.txt", DOSSIER_CONSOLE);
    FILE *f = fopen(c, "r");
    if (!f) return;
    char l[64]; int v;
    while (fgets(l, sizeof l, f)) {
        if (sscanf(l, "image=%d", &v) == 1 && v >= 0 && v <= 2) g_regImage = v;
        if (sscanf(l, "filtre=%d", &v) == 1 && v >= 0 && v <= 2) g_regFiltre = v;
        if (sscanf(l, "boutons=%d", &v) == 1 && v >= 0 && v <= 1) g_regBoutons = v;
    }
    fclose(f);
    LOG(TAG "reglages : image %d, filtre %d, boutons %d", g_regImage, g_regFiltre, g_regBoutons);
}

static bool sauverReglages()
{
    mkdir(DOSSIER_CONSOLE, 0777);
    char c[300], tmp[310];
    snprintf(c, sizeof c, "%s/reglages.txt", DOSSIER_CONSOLE); snprintf(tmp, sizeof tmp, "%s.tmp", c);
    FILE *f = fopen(tmp, "w");
    if (!f) return false;
    bool ok = fprintf(f, "image=%d\nfiltre=%d\nboutons=%d\n", g_regImage, g_regFiltre, g_regBoutons) > 0;
    if (fclose(f) != 0) ok = false;
    if (ok) { remove(c); ok = rename(tmp, c) == 0; } else remove(tmp);
    LOG(TAG "reglages sauves (image %d, filtre %d, boutons %d) : %s", g_regImage, g_regFiltre, g_regBoutons, ok ? "ok" : "ECHEC");
    return ok;
}

// ---------- Image : l'image du cœur est d'abord convertie en couleurs 32 bits, puis agrandie selon le réglage ----------
static int g_fmt = RETRO_PIXEL_FORMAT_0RGB1555;
static unsigned g_rot = 0;                           // rotation demandée par le cœur (jeux d'arcade verticaux) : quarts de tour vers la gauche

static bool g_imageRecue = false;                    // le cœur a-t-il donné une nouvelle image pendant ce retro_run ?
static unsigned g_dernierW = 0, g_dernierH = 0;
static int g_dernierDW = 0, g_dernierDH = 0;
static uint32_t *g_img = NULL; static size_t g_imgTaille = 0;   // image du cœur en 32 bits, déjà tournée
static uint16_t g_xi[1920]; static uint8_t g_xf[1920];         // pour chaque colonne de l'écran : point source, et poids du voisin

static inline uint32_t couleur(const uint8_t *ligne, unsigned x)
{
    if (g_fmt == RETRO_PIXEL_FORMAT_XRGB8888) return ((const uint32_t *)ligne)[x] & 0xFFFFFF;
    uint16_t p = ((const uint16_t *)ligne)[x];
    if (g_fmt == RETRO_PIXEL_FORMAT_RGB565) return ((p >> 11 & 31) * 255 / 31) << 16 | ((p >> 5 & 63) * 255 / 63) << 8 | ((p & 31) * 255 / 31);
    return ((p >> 10 & 31) * 255 / 31) << 16 | ((p >> 5 & 31) * 255 / 31) << 8 | ((p & 31) * 255 / 31);   // 0RGB1555
}

static inline uint32_t melange(uint32_t a, uint32_t b, unsigned f)   // f sur 256 : part de b
{
    uint32_t rb = (((a & 0xFF00FF) * (256 - f) + (b & 0xFF00FF) * f) >> 8) & 0xFF00FF;
    uint32_t g  = (((a & 0x00FF00) * (256 - f) + (b & 0x00FF00) * f) >> 8) & 0x00FF00;
    return rb | g;
}

static void videoRefresh(const void *data, unsigned w0, unsigned h0, size_t pitch)
{
    if (!data || !w0 || !h0) return;                 // image identique à la précédente (voir la boucle principale)
    g_imageRecue = true;
    unsigned w = (g_rot & 1) ? h0 : w0, h = (g_rot & 1) ? w0 : h0;   // taille à l'écran, après rotation
    if (w > 1920) w = 1920;
    if (h > 1080) h = 1080;

    // taille à l'écran selon le réglage
    int dw, dh;
    if (g_regImage == 2) { dw = W; dh = H; }
    else if (g_regImage == 1) {
        float a = g_aspect > 0.1f ? g_aspect : (float)w / h;
        if ((a > 1.0f) != (w > h) && w != h) a = 1.0f / a;   // proportions données avant la rotation
        dh = H; dw = (int)(H * a + 0.5f);
        if (dw > W) { dw = W; dh = (int)(W / a + 0.5f); }
    } else {
        int e = (int)(W / w) < (int)(H / h) ? (int)(W / w) : (int)(H / h);
        if (e < 1) e = 1;
        dw = (int)w * e; dh = (int)h * e;
    }
    if (dw > W) dw = W;
    if (dh > H) dh = H;
    if (dw < 1) dw = 1;
    if (dh < 1) dh = 1;
    const int ox = (W - dw) / 2, oy = (H - dh) / 2;
    const bool doux = g_regFiltre == 1;
    static int s_cleX = -1;
    if (w != g_dernierW || h != g_dernierH || dw != g_dernierDW || dh != g_dernierDH) {   // les deux écrans sont effacés (pas de restes autour)
        static int nbLogs = 0;
        if (nbLogs++ < 20) LOG(TAG "taille d'image %ux%u -> %dx%d a l'ecran", w, h, dw, dh);
        g_dernierW = w; g_dernierH = h; g_dernierDW = dw; g_dernierDH = dh;
        for (int i = 0; i < 2; i++) memset(g_fb[i], 0, (size_t)W * H * 4);
        s_cleX = -1;
    }
    int cleX = (int)(w * 4096 + dw * 2 + (doux ? 1 : 0));
    if (cleX != s_cleX) {                            // colonnes : point source (et poids du voisin si adouci)
        s_cleX = cleX;
        for (int dx = 0; dx < dw; dx++) {
            if (!doux) { g_xi[dx] = (uint16_t)((int64_t)dx * w / dw); g_xf[dx] = 0; continue; }
            int64_t pos = ((int64_t)(2 * dx + 1) * w * 256) / (2 * dw) - 128;
            if (pos < 0) pos = 0;
            int xi = (int)(pos >> 8), xf = (int)(pos & 255);
            if (xi >= (int)w - 1) { xi = (int)w - 1; xf = 0; }
            g_xi[dx] = (uint16_t)xi; g_xf[dx] = (uint8_t)xf;
        }
    }

    // 1) l'image du cœur en 32 bits, déjà tournée
    if (g_imgTaille < (size_t)w * h) { free(g_img); g_img = (uint32_t *)malloc((size_t)w * h * 4); g_imgTaille = g_img ? (size_t)w * h : 0; }
    if (!g_img) return;
    for (unsigned y = 0; y < h; y++) {
        uint32_t *d = g_img + (size_t)y * w;
        if (!g_rot) { const uint8_t *src = (const uint8_t *)data + y * pitch; for (unsigned x = 0; x < w; x++) d[x] = couleur(src, x); continue; }
        for (unsigned x = 0; x < w; x++) {           // point de l'image du cœur qui tombe en (x, y) à l'écran
            unsigned sx, sy;
            if (g_rot == 1)      { sx = w0 - 1 - y; sy = x; }
            else if (g_rot == 2) { sx = w0 - 1 - x; sy = h0 - 1 - y; }
            else                 { sx = y; sy = h0 - 1 - x; }
            d[x] = couleur((const uint8_t *)data + sy * pitch, sx);
        }
    }

    // 2) agrandie ligne par ligne ; une ligne déjà calculée est réécrite telle quelle (mémoire vidéo lente à relire)
    uint32_t *fb = g_fb[g_cur];
    static uint32_t l0[1920], l1[1920], sortie[1920];
    int r0 = -1, r1 = -1, derniere = -1, derniereSombre = -1;
    const bool tele = g_regFiltre == 2 && dh >= 2 * (int)h;     // lignes de télé : il faut au moins 2 lignes d'écran par ligne du jeu
    auto ligneH = [&](int r, uint32_t *out) {        // une ligne du jeu agrandie en largeur
        const uint32_t *s = g_img + (size_t)r * w;
        if (!doux) { for (int dx = 0; dx < dw; dx++) out[dx] = s[g_xi[dx]]; return; }
        for (int dx = 0; dx < dw; dx++) {
            unsigned xi = g_xi[dx], f = g_xf[dx];
            out[dx] = f ? melange(s[xi], s[xi + 1], f) : s[xi];
        }
    };
    for (int dy = 0; dy < dh; dy++) {
        uint32_t *dst = fb + (size_t)(oy + dy) * W + ox;
        if (doux) {
            int64_t pos = ((int64_t)(2 * dy + 1) * h * 256) / (2 * dh) - 128;
            if (pos < 0) pos = 0;
            int y0 = (int)(pos >> 8), f = (int)(pos & 255);
            if (y0 >= (int)h - 1) { y0 = (int)h - 1; f = 0; }
            int y1 = f ? y0 + 1 : y0;
            if (r0 != y0) { if (r1 == y0) { memcpy(l0, l1, dw * 4); } else ligneH(y0, l0); r0 = y0; }
            if (f && r1 != y1) { ligneH(y1, l1); r1 = y1; }
            if (!f) for (int dx = 0; dx < dw; dx++) sortie[dx] = l0[dx] | 0x80000000u;
            else    for (int dx = 0; dx < dw; dx++) sortie[dx] = melange(l0[dx], l1[dx], (unsigned)f) | 0x80000000u;
            memcpy(dst, sortie, dw * 4);
            continue;
        }
        int sy = (int)((int64_t)dy * h / dh);
        bool sombre = tele && (int64_t)((int64_t)dy * h % dh) * 3 >= (int64_t)dh * 2;   // dernier tiers de chaque ligne du jeu
        if (sy != derniere) { ligneH(sy, l0); for (int dx = 0; dx < dw; dx++) l0[dx] |= 0x80000000u; derniere = sy; }
        if (sombre) {
            if (derniereSombre != sy) {
                for (int dx = 0; dx < dw; dx++) { uint32_t c = l0[dx]; sortie[dx] = 0x80000000u | ((c >> 1) & 0x7F7F7F) | ((c >> 3) & 0x1F1F1F); }
                derniereSombre = sy;
            }
            memcpy(dst, sortie, dw * 4);
        } else memcpy(dst, l0, dw * 4);
    }
}

// ---------- Manette : X = A (sauter), Carré = B (courir), OPTIONS = Start, R1/L1 = Select ----------
// Game Boy Advance et Super Nintendo : L1 = L, R1 = R, et Select passe sur L2/R2.
// Super Nintendo : les 4 boutons à leur place sur la manette (Croix = B, Rond = A, Carré = Y, Triangle = X).
// Sega (Genesis Plus GX, même disposition) : Carré = A, Croix = B, Rond = C ; Triangle / L1 / R1 = Y / X / Z ;
// Master System et Game Gear : Croix = 1, Rond = 2.
// Arcade (FinalBurn Neo, manette « classique ») : Carré / Triangle / L1 = 1re rangée (coups de poing de Street Fighter),
// PS1 (PCSX ReARMed) : chaque bouton à sa place ; Select = clic d'un stick (L3 ou R3).
// Croix / Rond / R1 = 2e rangée (coups de pied) ; Neo Geo A B C D = Croix, Rond, Carré, Triangle ; L2 ou R2 = pièce.
#if defined(CONSOLE_NDS)
#define BOUTONS_SELECT ORBIS_PAD_BUTTON_L2                          // DS : R2 = toucher l'écran, R3 = échanger les écrans
#elif defined(CONSOLE_PSX)
#define BOUTONS_SELECT (ORBIS_PAD_BUTTON_L3 | ORBIS_PAD_BUTTON_R3)   // L2 et R2 sont de vrais boutons sur la PS1
#elif defined(CONSOLE_GBA) || defined(CONSOLE_SNES) || defined(CONSOLE_MD) || defined(CONSOLE_ARCADE) || defined(CONSOLE_A2600) \
    || defined(CONSOLE_A7800) || defined(CONSOLE_LYNX) || defined(CONSOLE_CPC) \
    || defined(CONSOLE_32X) || defined(CONSOLE_A5200) || defined(CONSOLE_A800) || defined(VICE_COEUR) || defined(NOUVELLE_CONSOLE)
#define BOUTONS_SELECT (ORBIS_PAD_BUTTON_L2 | ORBIS_PAD_BUTTON_R2)
#else
#define BOUTONS_SELECT (ORBIS_PAD_BUTTON_R1 | ORBIS_PAD_BUTTON_L1)
#endif
static uint32_t g_boutons = 0;
static int16_t g_stickDX = 0, g_stickDY = 0;   // stick droit (DS : curseur de l'écran tactile)
// Réglage « boutons inversés » : Croix <-> Rond ; sur NES, Game Boy… (A = Croix ou Rond, B = Carré ou Triangle) A et B s'échangent.
static uint32_t inverserBoutons(uint32_t b)
{
    const uint32_t X = ORBIS_PAD_BUTTON_CROSS, O = ORBIS_PAD_BUTTON_CIRCLE, C = ORBIS_PAD_BUTTON_SQUARE, T = ORBIS_PAD_BUTTON_TRIANGLE;
#if defined(CONSOLE_SNES) || defined(CONSOLE_MD) || defined(CONSOLE_ARCADE) || defined(CONSOLE_PSX) || defined(CONSOLE_32X) || defined(VICE_COEUR) || defined(NOUVELLE_CONSOLE)
    uint32_t r = b & ~(X | O);
    if (b & X) r |= O;
    if (b & O) r |= X;
#else
    uint32_t r = b & ~(X | O | C | T);
    if (b & X) r |= C;
    if (b & C) r |= X;
    if (b & O) r |= T;
    if (b & T) r |= O;
#endif
    return r;
}
static void inputPoll() {}
static int16_t inputState(unsigned port, unsigned device, unsigned index, unsigned id)
{
#if defined(CONSOLE_NDS)
    if (port == 0 && device == RETRO_DEVICE_ANALOG && index == RETRO_DEVICE_INDEX_ANALOG_RIGHT)
        return id == RETRO_DEVICE_ID_ANALOG_X ? g_stickDX : g_stickDY;
#endif
    if (port != 0 || device != RETRO_DEVICE_JOYPAD) return 0;
    uint32_t b = g_boutons;
    switch (id) {
#if defined(CONSOLE_A2600)
        // Atari 2600 (Stella) : tir = Croix ou Carré (B), tir des paddles = Rond ou Triangle (Y) ;
        // Start = Reset, Select = L2/R2, L1/R1 = interrupteurs de difficulté gauche/droit (position A).
        case RETRO_DEVICE_ID_JOYPAD_B:      return (b & (ORBIS_PAD_BUTTON_CROSS | ORBIS_PAD_BUTTON_SQUARE)) != 0;
        case RETRO_DEVICE_ID_JOYPAD_Y:      return (b & (ORBIS_PAD_BUTTON_CIRCLE | ORBIS_PAD_BUTTON_TRIANGLE)) != 0;
        case RETRO_DEVICE_ID_JOYPAD_L:      return (b & ORBIS_PAD_BUTTON_L1) != 0;
        case RETRO_DEVICE_ID_JOYPAD_R:      return (b & ORBIS_PAD_BUTTON_R1) != 0;
#elif defined(CONSOLE_SNES) || defined(CONSOLE_MD) || defined(CONSOLE_ARCADE) || defined(CONSOLE_PSX) || defined(CONSOLE_32X) || defined(VICE_COEUR) || defined(NOUVELLE_CONSOLE)
        case RETRO_DEVICE_ID_JOYPAD_B:      return (b & ORBIS_PAD_BUTTON_CROSS) != 0;
        case RETRO_DEVICE_ID_JOYPAD_A:      return (b & ORBIS_PAD_BUTTON_CIRCLE) != 0;
        case RETRO_DEVICE_ID_JOYPAD_Y:      return (b & ORBIS_PAD_BUTTON_SQUARE) != 0;
        case RETRO_DEVICE_ID_JOYPAD_X:      return (b & ORBIS_PAD_BUTTON_TRIANGLE) != 0;
#else
        case RETRO_DEVICE_ID_JOYPAD_A:      return (b & (ORBIS_PAD_BUTTON_CROSS | ORBIS_PAD_BUTTON_CIRCLE)) != 0;
        case RETRO_DEVICE_ID_JOYPAD_B:      return (b & (ORBIS_PAD_BUTTON_SQUARE | ORBIS_PAD_BUTTON_TRIANGLE)) != 0;
#endif
        case RETRO_DEVICE_ID_JOYPAD_START:  return (b & ORBIS_PAD_BUTTON_OPTIONS) != 0;
        case RETRO_DEVICE_ID_JOYPAD_SELECT: return (b & BOUTONS_SELECT) != 0;
#if defined(CONSOLE_GBA) || defined(CONSOLE_SNES) || defined(CONSOLE_MD) || defined(CONSOLE_ARCADE) || defined(CONSOLE_PSX) \
    || defined(CONSOLE_A7800) || defined(CONSOLE_LYNX) || defined(CONSOLE_CPC) \
    || defined(CONSOLE_32X) || defined(CONSOLE_A5200) || defined(CONSOLE_A800) || defined(VICE_COEUR) || defined(NOUVELLE_CONSOLE)
        // Lynx : L1/R1 = Option 1/2 ; Atari 7800 : interrupteurs de difficulté
        case RETRO_DEVICE_ID_JOYPAD_L:      return (b & ORBIS_PAD_BUTTON_L1) != 0;
        case RETRO_DEVICE_ID_JOYPAD_R:      return (b & ORBIS_PAD_BUTTON_R1) != 0;
#endif
#if defined(CONSOLE_NDS)
        case RETRO_DEVICE_ID_JOYPAD_R2:     return (b & ORBIS_PAD_BUTTON_R2) != 0;   // toucher l'écran du bas
        case RETRO_DEVICE_ID_JOYPAD_R3:     return (b & ORBIS_PAD_BUTTON_R3) != 0;   // échanger les écrans
#endif
#if defined(CONSOLE_PSX)
        case RETRO_DEVICE_ID_JOYPAD_L2:     return (b & ORBIS_PAD_BUTTON_L2) != 0;
        case RETRO_DEVICE_ID_JOYPAD_R2:     return (b & ORBIS_PAD_BUTTON_R2) != 0;
#endif
        case RETRO_DEVICE_ID_JOYPAD_UP:     return (b & ORBIS_PAD_BUTTON_UP) != 0;
        case RETRO_DEVICE_ID_JOYPAD_DOWN:   return (b & ORBIS_PAD_BUTTON_DOWN) != 0;
        case RETRO_DEVICE_ID_JOYPAD_LEFT:   return (b & ORBIS_PAD_BUTTON_LEFT) != 0;
        case RETRO_DEVICE_ID_JOYPAD_RIGHT:  return (b & ORBIS_PAD_BUTTON_RIGHT) != 0;
    }
    return 0;
}

// ---------- Environnement libretro (ce que le cœur demande au frontend) ----------
static void logCoeur(enum retro_log_level, const char *fmt, ...)
{
    char buf[400]; va_list ap; va_start(ap, fmt); vsnprintf(buf, sizeof buf, fmt, ap); va_end(ap);
    size_t n = strlen(buf); if (n && buf[n - 1] == '\n') buf[n - 1] = 0;
    LOG(TAG "coeur %s", buf);
}

// Options des cœurs : valeur par défaut = 1re valeur de « Description; a|b|c » (convention libretro, SET_VARIABLES).
// Sans réponse, certains cœurs restent mal réglés (Caprice32 : profondeur d'image 0 -> plantage au lancement).
static char *g_optCle[256], *g_optVal[256]; static int g_optN = 0;
static void retenirOptions(const struct retro_variable *v)
{
    for (; v && v->key; v++) {
        const char *pv = v->value ? strchr(v->value, ';') : NULL;
        if (!pv) continue;
        pv++; while (*pv == ' ') pv++;
        const char *fin = strchr(pv, '|'); size_t n = fin ? (size_t)(fin - pv) : strlen(pv);
        int i = 0; while (i < g_optN && strcmp(g_optCle[i], v->key)) i++;
        if (i == g_optN) { if (g_optN >= 256) return; g_optCle[g_optN++] = strdup(v->key); } else free(g_optVal[i]);
        g_optVal[i] = strndup(pv, n);
    }
}
// Seulement pour les consoles ajoutées à partir du groupe 2 : celles déjà validées gardent leur comportement d'avant.
#if defined(CONSOLE_A2600) || defined(CONSOLE_A7800) || defined(CONSOLE_LYNX) || defined(CONSOLE_CPC) \
    || defined(CONSOLE_32X) || defined(CONSOLE_A5200) || defined(CONSOLE_A800) || defined(VICE_COEUR) || defined(NOUVELLE_CONSOLE)
#define OPTIONS_PAR_DEFAUT 1
#else
#define OPTIONS_PAR_DEFAUT 0
#endif
static const char *optionParDefaut(const char *cle)
{
    if (!OPTIONS_PAR_DEFAUT) return NULL;
#if defined(CONSOLE_A5200)
    if (!strcmp(cle, "atari800_system")) return "5200";             // même programme que l'Atari 800, réglé en console 5200
#endif
#if defined(CONSOLE_NDS)
    if (!strcmp(cle, "desmume_screens_layout")) return "left/right";        // les 2 écrans côte à côte (la télé est large)
    if (!strcmp(cle, "desmume_pointer_device_r")) return "emulated";       // stick droit = stylet, R2 = toucher
    if (!strcmp(cle, "desmume_pointer_type")) return "mouse";              // curseur visible
    if (!strcmp(cle, "desmume_num_cores")) return "3";                     // 3D dessinée sur 3 cœurs
    if (!strcmp(cle, "desmume_cpu_mode")) return "interpreter";            // pas de JIT sur PS4
#endif
#if defined(VICE_COEUR)
    if (!strcmp(cle, "vice_autostart")) return "warp";              // le jeu démarre tout seul, en accéléré
    if (!strcmp(cle, "vice_autoloadwarp")) return "mute";           // cassettes et disquettes chargées en accéléré (sans attendre 5 min)
#endif
    for (int i = 0; i < g_optN; i++) if (!strcmp(g_optCle[i], cle)) return g_optVal[i];
    return NULL;
}

// ---------- Changer de disque (pause qualité) : interface « disk control » des cœurs (PS1, Amiga, C64, Atari 800, DOS…) ----------
static struct retro_disk_control_callback g_disque;
static bool g_aDisque = false;

static bool environnement(unsigned cmd, void *data)
{
    const char *DOSSIER = DOSSIER_CONSOLE;
    switch (cmd) {
        case RETRO_ENVIRONMENT_SET_PIXEL_FORMAT: {
            int f = *(const enum retro_pixel_format *)data;
            if (f == RETRO_PIXEL_FORMAT_XRGB8888 || f == RETRO_PIXEL_FORMAT_RGB565) { g_fmt = f; LOG(TAG "format d'image %d", f); return true; }
            return false;
        }
        case RETRO_ENVIRONMENT_SET_ROTATION:
            g_rot = *(const unsigned *)data & 3; LOG(TAG "rotation %u", g_rot); return true;
#if defined(CONSOLE_PSX)
        case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:   // cartes mémoire PS1 : une carte par jeu, dans psx/cartes/
            mkdir(DOSSIER, 0777); mkdir(DOSSIER_DATA "/" CONSOLE_ID "/cartes", 0777);
            *(const char **)data = DOSSIER_DATA "/" CONSOLE_ID "/cartes"; return true;
        case RETRO_ENVIRONMENT_GET_VARIABLE: {       // seules options du cœur PS1 qu'on règle
            struct retro_variable *v = (struct retro_variable *)data;
            if (!v || !v->key) return false;
            if (!strcmp(v->key, "pcsx_rearmed_memcard1")) { v->value = "serial"; return true; }    // <code du disque>_1.mcd, écrite à chaque sauvegarde du jeu
            if (!strcmp(v->key, "pcsx_rearmed_memcard2")) { v->value = "disabled"; return true; }  // fente 2 vide, comme une vraie console
            if (!strcmp(v->key, "pcsx_rearmed_gpu_thread_rendering")) { v->value = "enabled"; return true; }  // dessin de l'image sur un autre cœur
            if (!strcmp(v->key, "pcsx_rearmed_psxclock")) { v->value = "50"; return true; }   // ~12 % de calcul en moins (défaut 57)
            if (!strcmp(v->key, "pcsx_rearmed_spu_thread")) { v->value = "enabled"; return true; }            // son sur un autre cœur
            if (!strcmp(v->key, "pcsx_rearmed_cd_readahead")) { v->value = "64"; return true; }   // 64 blocs lus en avance dans un fil à part (son sans craquement)
            v->value = optionParDefaut(v->key);
            return v->value != NULL;
        }
#else
        case RETRO_ENVIRONMENT_GET_VARIABLE: {
            struct retro_variable *v = (struct retro_variable *)data;
            if (!v || !v->key) return false;
            v->value = optionParDefaut(v->key);
            return v->value != NULL;
        }
#endif
        case RETRO_ENVIRONMENT_SET_VARIABLES:
            if (!OPTIONS_PAR_DEFAUT) return false;
            retenirOptions((const struct retro_variable *)data);
            LOG(TAG "%d options du coeur (valeurs par defaut)", g_optN);
            return true;
#if defined(PS1_DISQUE)
        case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:     // BIOS de l'appli « Disc2Play » : /data/disc2play/bios
            mkdir(DOSSIER_DATA "/bios", 0777);
            *(const char **)data = DOSSIER_DATA "/bios"; return true;
#else
        case RETRO_ENVIRONMENT_GET_SYSTEM_DIRECTORY:
#endif
#if !defined(CONSOLE_PSX)
        case RETRO_ENVIRONMENT_GET_SAVE_DIRECTORY:
#endif
            mkdir(DOSSIER, 0777);
            *(const char **)data = DOSSIER; return true;
        case RETRO_ENVIRONMENT_SET_GEOMETRY:            // nouvelles proportions (changement de mode du jeu)
            if (data) g_aspect = ((const struct retro_game_geometry *)data)->aspect_ratio;
            return true;
#if defined(CONSOLE_MD) || defined(CONSOLE_PCE)
        case RETRO_ENVIRONMENT_GET_VFS_INTERFACE:       // seulement pour le disque du lecteur USB ; sinon le cœur garde les siennes
            return g_lecteurUsb && cdusb_vfs((struct retro_vfs_interface_info *)data);
#endif
        case RETRO_ENVIRONMENT_GET_LOG_INTERFACE:
            ((struct retro_log_callback *)data)->log = logCoeur; return true;
        case RETRO_ENVIRONMENT_GET_CAN_DUPE:
            *(bool *)data = true; return true;
        case RETRO_ENVIRONMENT_SET_DISK_CONTROL_INTERFACE:       // les 7 premiers champs sont les mêmes dans les deux versions
        case 58:                                               // RETRO_ENVIRONMENT_SET_DISK_CONTROL_EXT_INTERFACE (absent des vieux libretro.h)
            if (!data) return false;
            memcpy(&g_disque, data, sizeof g_disque); g_aDisque = true;
            LOG(TAG "le coeur sait changer de disque"); return true;
        default:
            return false;                             // options : valeurs par défaut du cœur
    }
}

static void quitter(const char *pourquoi)
{
    LOG(TAG "retour a l'interface (%s)", pourquoi);
#if defined(PS1_DISQUE)
    passerLaMain("/app0/eboot.bin", "accueil");       // appli à part : on revient à l'écran « Mets ton disque »
#else
    passerLaMain("/app0/eboot.bin", "retour=" CONSOLE_ID);
#endif
    for (;;) sceKernelUsleep(1000000);
}

// ---------- Menu en jeu (E2) : le pavé tactile met en pause ----------
// Reprendre, sauvegarde rapide, charger la sauvegarde, recommencer, quitter. Une sauvegarde par jeu :
// <dossier de données>/<console>/etats/<fichier du jeu>.state (écrite dans un .tmp puis renommée).
static const char *g_romArg = NULL;                 // chemin du jeu donné par l'interface (rom=…)
static char g_cheminEtat[512];
static uint32_t *g_capture = NULL;                  // dernière image du jeu, assombrie, derrière le menu
static uint32_t g_masque = 0;                       // boutons ignorés jusqu'à ce qu'on les relâche
static char g_toast[96] = "";                       // petit message après une action (« Partie sauvegardée »)
static int  g_toastFin = 0;

#if defined(CONSOLE_PSX)
extern "C" char CdromId[10];                        // code du disque lu par le cœur (libpcsxcore/misc.c)
extern "C" int ps4LecteurEtat(char *titre, int n);  // psx-cdrom-ps4.c
#endif
static void preparerCheminEtat()
{
    const char *b = strrchr(g_romArg, '/');
#if defined(CONSOLE_PSX)
    if (finitPar(g_romArg, ".cdrom") && CdromId[0]) {   // disque du lecteur : nommée d'après le code du jeu (SCES01438…)
        snprintf(g_cheminEtat, sizeof g_cheminEtat, "%s/etats/%.9s.state", DOSSIER_CONSOLE, CdromId); return;
    }
#endif
    snprintf(g_cheminEtat, sizeof g_cheminEtat, "%s/etats/%s.state", DOSSIER_CONSOLE, b ? b + 1 : g_romArg);
}

static bool sauverEtat()
{
    size_t n = retro_serialize_size();
    if (!n) { LOG(TAG "sauvegarde : le coeur ne sait pas sauvegarder"); return false; }
    void *buf = malloc(n);
    if (!buf) return false;
    bool ok = retro_serialize(buf, n);
    if (ok) {
        char d[300];
        mkdir(DOSSIER_CONSOLE, 0777);
        snprintf(d, sizeof d, "%s/etats", DOSSIER_CONSOLE); mkdir(d, 0777);
        char tmp[530]; snprintf(tmp, sizeof tmp, "%s.tmp", g_cheminEtat);
        FILE *f = fopen(tmp, "wb");
        ok = f && fwrite(buf, 1, n, f) == n;
        if (f && fclose(f) != 0) ok = false;
        if (ok) { remove(g_cheminEtat); ok = rename(tmp, g_cheminEtat) == 0; }
        else remove(tmp);
    }
    free(buf);
    LOG(TAG "sauvegarde rapide %s (%u octets) : %s", g_cheminEtat, (unsigned)n, ok ? "ok" : "ECHEC");
    return ok;
}

static bool chargerEtat()
{
    FILE *f = fopen(g_cheminEtat, "rb");
    if (!f) return false;
    fseek(f, 0, SEEK_END); long n = ftell(f); fseek(f, 0, SEEK_SET);
    bool ok = false;
    void *buf = n > 0 ? malloc((size_t)n) : NULL;
    if (buf && fread(buf, 1, (size_t)n, f) == (size_t)n) ok = retro_unserialize(buf, (size_t)n);
    fclose(f); free(buf);
    LOG(TAG "chargement %s (%ld octets) : %s", g_cheminEtat, n, ok ? "ok" : "ECHEC");
    return ok;
}

static void annoncer(const char *texte, int frame) { snprintf(g_toast, sizeof g_toast, "%s", texte); g_toastFin = frame + 120; }

static uint32_t lireBoutons(OrbisPadData &pd)
{
    scePadReadState(g_pad, &pd);
    uint32_t b = pd.buttons;
    if (pd.leftStick.x < 64)  b |= ORBIS_PAD_BUTTON_LEFT;          // stick gauche = croix directionnelle
    if (pd.leftStick.x > 192) b |= ORBIS_PAD_BUTTON_RIGHT;
    if (pd.leftStick.y < 64)  b |= ORBIS_PAD_BUTTON_UP;
    if (pd.leftStick.y > 192) b |= ORBIS_PAD_BUTTON_DOWN;
    g_stickDX = (int16_t)((pd.rightStick.x - 128) * 256); g_stickDY = (int16_t)((pd.rightStick.y - 128) * 256);
    return b;
}

static void menuEnJeu(int &frame)
{
    static bool polices = false;
    if (!polices) polices = fontInit();
    if (!g_capture) g_capture = (uint32_t *)malloc((size_t)W * H * 4);
    if (g_capture) {                                  // l'image affichée en dernier, assombrie
        const uint32_t *src = g_fb[g_cur ^ 1];
        for (size_t i = 0; i < (size_t)W * H; i++)
            g_capture[i] = 0x80000000u | ((src[i] >> 2) & 0x3F3F3F) | ((src[i] >> 3) & 0x1F1F1F);
    }
    LOG(TAG "menu en jeu");
    enum { M_REPRENDRE, M_SAUVER, M_CHARGER, M_RECOMMENCER, M_DISQUE, M_IMAGE, M_FILTRE, M_BOUTONS, M_QUITTER, M_NB };
    static const char *libelles[M_NB] = { LG("Reprendre","Resume"), LG("Sauvegarde rapide","Quick save"), LG("Charger la sauvegarde","Load save"), LG("Recommencer","Restart"), "", "", "", "", LG("Quitter le jeu","Quit game") };
    unsigned nbDisques = (g_aDisque && g_disque.get_num_images) ? g_disque.get_num_images() : 0;
    bool disques = nbDisques > 1;                    // la ligne n'apparaît que pour un jeu à plusieurs disques/disquettes
    static const char *nomsImage[3]   = { LG("Pixels parfaits","Pixel perfect"), LG("Format d'origine","Original aspect"), LG("Plein écran 16:9","Full screen 16:9") };
    static const char *nomsFiltre[3]  = { LG("Net","Sharp"), LG("Adouci","Smooth"), LG("Lignes de télé","TV scanlines") };
#if defined(CONSOLE_SNES) || defined(CONSOLE_MD) || defined(CONSOLE_ARCADE) || defined(CONSOLE_PSX)
    static const char *nomsBoutons[2] = { LG("Normaux","Normal"), LG("Croix et Rond inversés","Cross and Circle swapped") };
#else
    static const char *nomsBoutons[2] = { "Normaux", "A et B inversés" };
#endif
    struct stat st;
    bool aEtat = stat(g_cheminEtat, &st) == 0;
    char quand[64]; snprintf(quand, sizeof quand, "%s", LG("Aucune sauvegarde pour ce jeu", "No save for this game"));
    if (aEtat) { struct tm t; time_t m = st.st_mtime; localtime_r(&m, &t);
        snprintf(quand, sizeof quand, LG("Sauvegarde du %02d/%02d à %02d:%02d", "Saved on %02d/%02d at %02d:%02d"), t.tm_mday, t.tm_mon + 1, t.tm_hour, t.tm_min); }
    int sel = M_REPRENDRE;
    uint32_t avant = 0xFFFFFFFFu;                     // tout doit être relâché avant d'agir
    const char *message = "";
    for (;;) {
        OrbisPadData pd;
        uint32_t b = lireBoutons(pd), nouv = b & ~avant;
        avant = b;
        if (nouv & ORBIS_PAD_BUTTON_UP)   { sel = (sel + M_NB - 1) % M_NB; if (sel == M_DISQUE && !disques) sel--; message = ""; }
        if (nouv & ORBIS_PAD_BUTTON_DOWN) { sel = (sel + 1) % M_NB; if (sel == M_DISQUE && !disques) sel++; message = ""; }
        if (nouv & (ORBIS_PAD_BUTTON_CIRCLE | ORBIS_PAD_BUTTON_TOUCH_PAD)) sel = M_REPRENDRE, nouv |= ORBIS_PAD_BUTTON_CROSS;
        int sens = (nouv & ORBIS_PAD_BUTTON_LEFT) ? -1 : (nouv & (ORBIS_PAD_BUTTON_RIGHT | ORBIS_PAD_BUTTON_CROSS)) ? 1 : 0;
        if (sens && (sel == M_IMAGE || sel == M_FILTRE || sel == M_BOUTONS)) {   // réglage : Croix ou Gauche / Droite le change
            if (sel == M_IMAGE)   g_regImage   = (g_regImage + 3 + sens) % 3;
            if (sel == M_FILTRE)  g_regFiltre  = (g_regFiltre + 3 + sens) % 3;
            if (sel == M_BOUTONS) g_regBoutons = (g_regBoutons + 2 + sens) % 2;
            message = sauverReglages() ? LG("Réglage gardé pour toute la console " CONSOLE_NOM, "Setting kept for all " CONSOLE_NOM " games") : LG("Le réglage n'a pas pu être gardé", "The setting could not be kept");
            g_dernierW = 0;                           // l'image sera recalculée (et les bords effacés) à la reprise
            nouv &= ~ORBIS_PAD_BUTTON_CROSS;
        }
        if (sens && sel == M_DISQUE && disques) {    // éjecter, mettre le disque suivant/précédent, refermer
            unsigned i = g_disque.get_image_index ? g_disque.get_image_index() : 0;
            i = (i + nbDisques + (unsigned)(sens + (int)nbDisques)) % nbDisques;
            bool ok = true;
            if (g_disque.set_eject_state) ok = g_disque.set_eject_state(true);
            if (ok && g_disque.set_image_index) ok = g_disque.set_image_index(i);
            if (g_disque.set_eject_state) g_disque.set_eject_state(false);
            LOG(TAG "disque %u / %u : %s", i + 1, nbDisques, ok ? "ok" : "ECHEC");
            static char m[64]; snprintf(m, sizeof m, ok ? LG("Disque %u inséré","Disc %u inserted") : LG("Le disque %u n'a pas pu être inséré","Disc %u could not be inserted"), i + 1);
            message = m;
            nouv &= ~ORBIS_PAD_BUTTON_CROSS;
        }
        if (nouv & ORBIS_PAD_BUTTON_CROSS) {
            if (sel == M_REPRENDRE) break;
            if (sel == M_SAUVER) { annoncer(sauverEtat() ? LG("Partie sauvegardée","Game saved") : LG("La sauvegarde n'a pas marché","Save failed"), frame); break; }
            if (sel == M_CHARGER) {
                if (!aEtat) message = LG("Pas encore de sauvegarde pour ce jeu", "No save for this game yet");
                else { annoncer(chargerEtat() ? LG("Sauvegarde chargée","Save loaded") : LG("Le chargement n'a pas marché","Load failed"), frame); break; }
            }
            if (sel == M_RECOMMENCER) { retro_reset(); annoncer(LG("Partie recommencée","Game restarted"), frame); break; }
            if (sel == M_QUITTER) { retro_unload_game(); retro_deinit(); quitter("menu en jeu"); }
        }
        // dessin : le jeu figé derrière, un panneau au milieu
        if (g_capture) memcpy(g_fb[g_cur], g_capture, (size_t)W * H * 4); else gradient(10, 10, 20, 10, 10, 20);
        fillRect(556, 106, 808, 908, rgb(58, 123, 255));
        fillRect(560, 110, 800, 900, rgb(18, 20, 30));
        if (polices) {
            drawTextCentered(g_faceBig, "Pause", 200, 255, 255, 255);
            for (int i = 0, ligne = 0; i < M_NB; i++) {
                if (i == M_DISQUE && !disques) continue;
                int y = 240 + (ligne++) * 66;
                bool grise = i == M_CHARGER && !aEtat;
                if (i == sel) fillRect(600, y, 720, 58, rgb(58, 123, 255));
                int c = grise ? 120 : 255;
                char t[96];
                if (i == M_DISQUE)       snprintf(t, sizeof t, LG("<  Disque : %u / %u  >","<  Disc: %u / %u  >"), (g_disque.get_image_index ? g_disque.get_image_index() : 0) + 1, nbDisques);
                else if (i == M_IMAGE)   snprintf(t, sizeof t, LG("<  Image : %s  >","<  Picture: %s  >"), nomsImage[g_regImage]);
                else if (i == M_FILTRE)  snprintf(t, sizeof t, LG("<  Filtre : %s  >","<  Filter: %s  >"), nomsFiltre[g_regFiltre]);
                else if (i == M_BOUTONS) snprintf(t, sizeof t, LG("<  Boutons : %s  >","<  Buttons: %s  >"), nomsBoutons[g_regBoutons]);
                else snprintf(t, sizeof t, "%s", libelles[i]);
                drawTextCentered(g_faceSmall, t, y + 41, c, c, c);
            }
            drawTextCentered(g_faceTiny, message[0] ? message : quand, 880, 200, 200, 210);
            drawTextCentered(g_faceTiny, LG("Croix : choisir     Gauche / Droite : changer un réglage", "Cross: select     Left / Right: change a setting"), 940, 230, 230, 230);
            drawTextCentered(g_faceTiny, LG("Rond ou pavé tactile : reprendre", "Circle or touchpad: resume"), 985, 230, 230, 230);
        }
        videoFlip(++frame);
    }
    // Sortie du menu : écran noir des deux côtés, sinon le cadre du menu reste autour de l'image du jeu (le cœur ne
    // redessine que la zone du jeu, et les images identiques ne sont plus réaffichées depuis la v02.07). 22/12/2026.
    for (int i = 0; i < 2; i++) memset(g_fb[i], 0, (size_t)W * H * 4);
    g_masque = 0xFFFFFFFFu;                           // la Croix (ou le pavé) du menu ne doit pas arriver au jeu
}

#if defined(PS1_DISQUE)
// ---------- Appli à part « Disc2Play » : écran d'accueil (22/12/2026) ----------
// On attend un disque PlayStation dans le lecteur CD USB, puis le jeu se lance tout seul. Au retour d'un jeu
// (argument « accueil »), le disque encore dedans n'est pas relancé tout seul : Croix pour le relancer.
#include <math.h>
#include <vector>
#include <string>
#include <algorithm>
// Disque précalculé (v01.02) : pour chaque point, sa couleur irisée et son angle ; à chaque image il ne reste qu'à
// lire l'éclat du reflet dans une petite table (avant : atan2 et pow sur 150 000 points, menu très lent).
static void dessinerDisque(int cx, int cy, int r, double angle)
{
    static int s_r = 0;
    static std::vector<uint8_t> s_ang;                 // angle du point, en 256es de tour ; 255 = centre ; 254 = vide
    static std::vector<uint8_t> s_coul;                // couleur irisée (R, G, B) du point
    if (s_r != r) {
        s_r = r; const int n = 2 * r + 1;
        s_ang.assign((size_t)n * n, 254); s_coul.assign((size_t)n * n * 3, 0);
        const int r2 = r * r, trou = (r * 15 / 100) * (r * 15 / 100), centre = (r * 32 / 100) * (r * 32 / 100);
        for (int y = -r; y <= r; y++) for (int x = -r; x <= r; x++) {
            int d = x * x + y * y; size_t k = (size_t)(y + r) * n + (x + r);
            if (d > r2 || d < trou) continue;
            if (d < centre) { s_ang[k] = 255; continue; }
            double a = atan2((double)y, (double)x);
            s_ang[k] = (uint8_t)((int)((a + M_PI) / (2 * M_PI) * 256.0) & 0xFF);
            if (s_ang[k] >= 254) s_ang[k] = 253;
            double t = (double)d / r2 * 6.0;
            s_coul[k * 3] = (uint8_t)(60 + 50 * sin(t)); s_coul[k * 3 + 1] = (uint8_t)(60 + 50 * sin(t + 2.1));
            s_coul[k * 3 + 2] = (uint8_t)(80 + 50 * sin(t + 4.2));
        }
    }
    int eclat[256];                                    // éclat du reflet (0..256) selon l'angle, pour cette image
    for (int i = 0; i < 256; i++) eclat[i] = (int)(pow(fabs(cos(i * 2 * M_PI / 256.0 - M_PI + angle)), 14.0) * 256.0);
    uint32_t *fb = g_fb[g_cur];
    const int n = 2 * r + 1;
    for (int y = -r; y <= r; y++) {
        if (cy + y < 0 || cy + y >= H) continue;
        uint32_t *ligne = fb + (size_t)(cy + y) * W + cx;
        const uint8_t *ang = &s_ang[(size_t)(y + r) * n], *coul = &s_coul[(size_t)(y + r) * n * 3];
        for (int x = -r; x <= r; x++) {
            uint8_t a = ang[x + r];
            if (a == 254) continue;
            if (a == 255) { ligne[x] = rgb(70, 74, 86); continue; }
            int e = eclat[a]; const uint8_t *c = coul + (x + r) * 3;
            ligne[x] = rgb(18 + (c[0] * e >> 8), 18 + (c[1] * e >> 8), 26 + (c[2] * e >> 8));
        }
    }
}

static bool biosPresent()
{
    DIR *d = opendir(DOSSIER_DATA "/bios");
    if (!d) return false;
    bool ok = false;
    for (struct dirent *e; (e = readdir(d)) != NULL;)
        if (strncasecmp(e->d_name, "scph", 4) == 0 || strncasecmp(e->d_name, "psxonpsp", 8) == 0) { ok = true; break; }
    closedir(d);
    return ok;
}

// Jeux en fichiers (22/12/2026) : DOSSIER_DATA/jeux (.chd, .cue, .pbp, .m3u, .iso…). Un .bin n'est montré que s'il n'a
// pas de .cue du même nom (le .cue le décrit déjà).
#include <vector>
#include <string>
#include <algorithm>
static std::vector<std::string> listerJeux()
{
    std::vector<std::string> v;
    mkdir(DOSSIER_DATA "/jeux", 0777);
    DIR *d = opendir(DOSSIER_DATA "/jeux");
    if (!d) return v;
    std::vector<std::string> tous;
    for (struct dirent *e; (e = readdir(d)) != NULL;) if (e->d_name[0] != '.') tous.push_back(e->d_name);
    closedir(d);
    static const char *exts[] = { ".chd", ".cue", ".pbp", ".m3u", ".iso", ".img", ".mdf", ".toc", ".cbn", ".exe", ".bin" };
    for (auto &n : tous) {
        bool ok = false;
        for (const char *x : exts) if (finitPar(n.c_str(), x)) ok = true;
        if (!ok) continue;
        if (finitPar(n.c_str(), ".bin")) {
            std::string cue = n.substr(0, n.size() - 4) + ".cue";
            bool aCue = false;
            for (auto &m : tous) if (strcasecmp(m.c_str(), cue.c_str()) == 0) aCue = true;
            if (aCue) continue;
        }
        v.push_back(n);
    }
    std::sort(v.begin(), v.end(), [](const std::string &a, const std::string &b) { return strcasecmp(a.c_str(), b.c_str()) < 0; });
    return v;
}

static void texteCentreEn(FT_Face f, const char *s, int cx, int y, int r, int g, int b)
{
    drawText(f, s, cx - textWidth(f, s) / 2, y, r, g, b);
}

// Le lecteur est regardé dans une tâche à part (v01.02) : lire le disque qui démarre bloque parfois une seconde,
// l'écran et la manette restent fluides.
static volatile int  g_lEtat = -2;
static char          g_lTitre[40] = "";
static volatile bool g_lStop = false;
static pthread_mutex_t g_lMtx = PTHREAD_MUTEX_INITIALIZER;
static void *filLecteur(void *)
{
    while (!g_lStop) {
        char t[40];
        int e = ps4LecteurEtat(t, sizeof t);
        pthread_mutex_lock(&g_lMtx);
        if (e != g_lEtat) LOG(TAG "accueil : lecteur %d (%s)", e, t);
        g_lEtat = e; snprintf(g_lTitre, sizeof g_lTitre, "%s", t);
        pthread_mutex_unlock(&g_lMtx);
        for (int i = 0; i < 7 && !g_lStop; i++) sceKernelUsleep(100000);
    }
    return NULL;
}

static void cadre(int x, int y, int w, int h, int ep, uint32_t c)
{
    fillRect(x, y, w, ep, c); fillRect(x, y + h - ep, w, ep, c); fillRect(x, y, ep, h, c); fillRect(x + w - ep, y, ep, h, c);
}

// Deux zones : à gauche le disque (flèche gauche), à droite les jeux en fichiers (flèche droite, puis haut / bas).
static const char *accueilDisque(bool auRetour)
{
    if (!fontInit()) LOG(TAG "accueil : police introuvable");
    const bool bios = biosPresent();
    std::vector<std::string> jeux = listerJeux();
    LOG(TAG "accueil : BIOS %s, %d jeu(x) en fichiers", bios ? "present" : "absent (BIOS integre du coeur)", (int)jeux.size());
    static char chemin[600];
    pthread_t fil; g_lStop = false; pthread_create(&fil, NULL, filLecteur, NULL);
    auto finir = [&]() { g_lStop = true; pthread_join(fil, NULL); };   // le lecteur est libre avant que le jeu l'ouvre
    int etat = -2, etatPrec = -2, compte = -1;
    // Lancement tout seul : quand on met le disque pendant que l'appli est ouverte, ou au démarrage s'il n'y a
    // aucun jeu en fichiers. Jamais au retour d'un jeu.
    bool attendreChangement = auRetour || !jeux.empty();
    char titre[40] = "";
    const int nb = (int)jeux.size(), VISIBLES = 9;
    int zone = nb > 0 ? 1 : 0, sel = 0, haut = 0, tenu = 0;   // zone 0 = disque, 1 = jeux en fichiers
    // Dernier jeu en fichier lancé (22/12/2026) : on revient dessus dans la liste.
    {
        char dernier[512] = "";
        FILE *f = fopen(DOSSIER_DATA "/dernier-jeu.txt", "r");
        if (f) { if (!fgets(dernier, sizeof dernier, f)) dernier[0] = 0; fclose(f); }
        dernier[strcspn(dernier, "\r\n")] = 0;
        for (int i = 0; dernier[0] && i < nb; i++) if (jeux[i] == dernier) { sel = i; break; }
        if (sel >= VISIBLES) haut = sel - VISIBLES / 2;
        if (haut > nb - VISIBLES) haut = nb - VISIBLES > 0 ? nb - VISIBLES : 0;
    }
    uint32_t avant = 0xFFFFFFFFu;            // boutons tenus au lancement : ignorés
    for (int frame = 1;; frame++) {
        pthread_mutex_lock(&g_lMtx); etat = g_lEtat; snprintf(titre, sizeof titre, "%s", g_lTitre); pthread_mutex_unlock(&g_lMtx);
        if (etat != etatPrec) {
            if (etat != 2) { attendreChangement = false; compte = -1; }
            else if (!attendreChangement) { compte = 60; zone = 0; }    // disque PS1 mis : 1 s puis on lance
            etatPrec = etat;
        }
        OrbisPadData pd;
        uint32_t b = lireBoutons(pd), nouv = b & ~avant;
        avant = b;
        if (nouv & ORBIS_PAD_BUTTON_LEFT) { zone = 0; }
        if ((nouv & ORBIS_PAD_BUTTON_RIGHT) && nb > 0) { zone = 1; compte = -1; }
        uint32_t fl = b & (ORBIS_PAD_BUTTON_UP | ORBIS_PAD_BUTTON_DOWN);
        tenu = fl ? tenu + 1 : 0;
        bool rep = tenu > 20 && tenu % 4 == 0;             // répétition quand on reste appuyé
        if (zone == 1 && nb > 0) {
            if ((nouv & ORBIS_PAD_BUTTON_DOWN) || (rep && (b & ORBIS_PAD_BUTTON_DOWN))) sel = (sel + 1) % nb;
            if ((nouv & ORBIS_PAD_BUTTON_UP) || (rep && (b & ORBIS_PAD_BUTTON_UP))) sel = (sel + nb - 1) % nb;
            if (sel < haut) haut = sel;
            if (sel >= haut + VISIBLES) haut = sel - VISIBLES + 1;
        }
        if (nouv & ORBIS_PAD_BUTTON_CROSS) {
            if (zone == 0 && etat >= 1) compte = 0;
            else if (zone == 1 && nb > 0) {
                snprintf(chemin, sizeof chemin, DOSSIER_DATA "/jeux/%s", jeux[sel].c_str());
                LOG(TAG "accueil : lancement du fichier %s", chemin);
                if (FILE *f = fopen(DOSSIER_DATA "/dernier-jeu.txt", "w")) { fprintf(f, "%s\n", jeux[sel].c_str()); fclose(f); }
                finir(); return chemin;
            }
        }
        if (compte == 0) { LOG(TAG "accueil : lancement du disque %s", titre); finir(); return DOSSIER_DATA "/lecteur.cdrom"; }
        if (compte > 0) compte--;

        // ---- dessin ----
        const uint32_t bleu = rgb(58, 123, 255), gris = rgb(60, 64, 84);
        gradient(12, 14, 34, 4, 4, 10);
        drawTextCentered(g_faceBig, "Disc2Play", 150, 255, 255, 255);
        // zone gauche : le disque
        const int cx = 500;
        cadre(150, 230, 700, 700, 4, zone == 0 ? bleu : gris);
        texteCentreEn(g_faceTiny, LG("Disque dans le lecteur","Disc in the drive"), cx, 290, zone == 0 ? 255 : 160, zone == 0 ? 255 : 160, zone == 0 ? 255 : 180);
        dessinerDisque(cx, 545, 200, etat == 2 ? frame * 0.05 : 0.6);
        const char *l1, *l2 = "";
        char ligne[96];
        switch (etat) {
            case -2: l1 = LG("Recherche du lecteur…","Looking for the drive…"); break;
            case -1: l1 = LG("Branche un lecteur CD USB","Plug in a USB CD drive"); break;
            case 0:  l1 = LG("Mets un disque PlayStation","Insert a PlayStation disc"); break;
            case 1:  l1 = LG("Ce n'est pas un jeu PlayStation","This is not a PlayStation game"); l2 = LG("Croix : l'ouvrir quand même (CD audio)","Cross: open it anyway (audio CD)"); break;
            default:
                snprintf(ligne, sizeof ligne, "%s", titre[0] ? titre : LG("Jeu PlayStation","PlayStation game")); l1 = ligne;
                l2 = compte > 0 ? LG("Lancement…","Starting…") : LG("Croix : jouer","Cross: play"); break;
        }
        texteCentreEn(g_faceSmall, l1, cx, 830, 255, 255, 255);
        if (l2[0] && (zone == 0 || compte > 0)) texteCentreEn(g_faceTiny, l2, cx, 885, 200, 210, 255);
        // zone droite : les jeux en fichiers
        const int x0 = 1000, lw = 780, y0 = 320, lh = 62;
        cadre(960, 230, 860, 700, 4, zone == 1 ? bleu : gris);
        drawText(g_faceTiny, LG("Jeux en fichiers","Game files"), x0, 290, zone == 1 ? 255 : 160, zone == 1 ? 255 : 160, zone == 1 ? 255 : 180);
        for (int k = 0; k < VISIBLES && haut + k < nb; k++) {
            int i = haut + k, y = y0 + k * lh;
            if (i == sel) fillRect(x0 - 20, y, lw, lh - 6, zone == 1 ? bleu : gris);
            std::string n = jeux[i];
            size_t p = n.rfind('.'); if (p != std::string::npos) n = n.substr(0, p);
            if (n.size() > 44) n = n.substr(0, 43) + "…";
            drawText(g_faceTiny, n.c_str(), x0, y + 42, 255, 255, 255);
        }
        if (nb == 0) {
            drawText(g_faceTiny, LG("Pas encore de jeux en fichiers.","No game files yet."), x0, y0 + 42, 170, 170, 190);
            drawText(g_faceTiny, LG("Copie tes sauvegardes de jeux","Copy your own game backups"), x0, y0 + lh + 42, 170, 170, 190);
            drawText(g_faceTiny, LG("(.chd, .cue/.bin, .pbp, .m3u) dans","(.chd, .cue/.bin, .pbp, .m3u) to"), x0, y0 + 2 * lh + 42, 170, 170, 190);
            drawText(g_faceTiny, LG("/data/disc2play/jeux (par FTP).","/data/disc2play/jeux (via FTP)."), x0, y0 + 3 * lh + 42, 170, 170, 190);
        } else if (nb > VISIBLES) {
            char t[40]; snprintf(t, sizeof t, "%d / %d", sel + 1, nb);
            drawText(g_faceTiny, t, x0 + lw - 160, y0 + VISIBLES * lh + 20, 150, 160, 200);
        }
        drawTextCentered(g_faceTiny, LG("Gauche : disque     Droite : jeux en fichiers     Croix : jouer     En jeu, pavé tactile : pause", "Left: disc     Right: game files     Cross: play     In game, touchpad: pause"),
                         995, 200, 200, 215);
        if (!bios) drawTextCentered(g_faceTiny, LG("Sans BIOS dans /data/disc2play/bios : BIOS intégré (certains jeux peuvent refuser)", "No BIOS in /data/disc2play/bios: built-in BIOS (some games may refuse)"),
                                    1045, 150, 150, 170);
        videoFlip(frame);
    }
}
#endif

int main(int argc, char **argv)
{
    netlogInit("a");
    LOG("=== Programme " CONSOLE_NOM " demarre ===");
    journaliserArgs(CONSOLE_ID, argc, argv);
    retro_get_system_info(&g_sys);
    LOG(TAG "coeur %s %s, extensions %s, fichier %s", g_sys.library_name, g_sys.library_version,
        g_sys.valid_extensions, g_sys.need_fullpath ? "oui" : "non");
    const char *rom = chercherArg(argc, argv, "rom=");

    if (!videoInit() || !padInit()) { LOG(TAG "echec ecran/manette"); quitter("echec init"); }
    sceSystemServiceHideSplashScreen();
#if defined(PS1_DISQUE)
    { int32_t langue = 2; if (sceSystemServiceParamGetInt(1 /* langue */, &langue) == 0) g_anglais = (langue != 2 /* français */);
      LOG(TAG "langue de la console %d -> %s", (int)langue, g_anglais ? "anglais" : "francais"); }
#endif
    for (int i = 0; i < 2; i++) { memset(g_fb[i], 0, (size_t)W * H * 4); }   // fond noir

#if defined(PS1_DISQUE)
    if (!rom) rom = accueilDisque(chercherArg(argc, argv, "accueil") != NULL);
#endif
    if (!rom || !chargerRom(rom)) quitter("ROM illisible");
    chargerReglages();

    // Son : 48 kHz stéréo, blocs de 256 échantillons
    sceAudioOutInit();
    g_audio = sceAudioOutOpen(ORBIS_USER_SERVICE_USER_ID_SYSTEM, ORBIS_AUDIO_OUT_PORT_TYPE_MAIN, 0, AUDIO_BLOC, 48000,
                              ORBIS_AUDIO_OUT_PARAM_FORMAT_S16_STEREO);
    LOG(TAG "sortie son : %x", g_audio);
    if (g_audio >= 0) { pthread_t t; pthread_create(&t, NULL, filAudio, NULL); }

    retro_set_environment(environnement);
    retro_set_video_refresh(videoRefresh);
    retro_set_audio_sample(audioSample);
    retro_set_audio_sample_batch(audioBatch);
    retro_set_input_poll(inputPoll);
    retro_set_input_state(inputState);
    retro_init();

    struct retro_game_info jeu = { cheminPourCoeur(rom), g_rom, g_romSize, NULL };
    if (!retro_load_game(&jeu)) {
        LOG(TAG "le coeur refuse le jeu");
        // message à l'écran 4 s au lieu d'un écran noir
        if (fontInit()) for (int i = 1; i <= 240; i++) {
            gradient(40, 10, 10, 10, 10, 10);
            drawTextCentered(g_faceSmall, "Ce jeu " CONSOLE_NOM " n'a pas pu demarrer", 480, 255, 255, 255);
            drawTextCentered(g_faceTiny, g_romName, 580, 220, 200, 200);
            videoFlip(i);
        }
        quitter("jeu refuse");
    }
    struct retro_system_av_info av; retro_get_system_av_info(&av);
    LOG(TAG "jeu lance : %ux%u, %.3f images/s, son %.0f Hz", av.geometry.base_width, av.geometry.base_height,
        av.timing.fps, av.timing.sample_rate);
    if (av.timing.sample_rate > 1000) g_pas = av.timing.sample_rate / 48000.0;
    if (av.timing.fps > 10) g_fpsCoeur = av.timing.fps;
    g_aspect = av.geometry.aspect_ratio;

    g_romArg = rom;
    preparerCheminEtat();
    for (int frame = 1;; frame++) {
        OrbisPadData pd;
        uint32_t b = lireBoutons(pd);
        g_masque &= b;                                // un bouton relâché redevient utilisable
        g_boutons = b & ~g_masque;
        if (g_regBoutons) g_boutons = inverserBoutons(g_boutons);
        if (g_boutons & ORBIS_PAD_BUTTON_TOUCH_PAD) { menuEnJeu(frame); continue; }

        // Jeux PAL (50 images/s) sur une télé à 60 images/s (22/12/2026) : on ne fait avancer le jeu qu'à son vrai
        // rythme (environ 5 tours sur 6) ; sinon il va 20 % trop vite et le son en trop est jeté (son haché, « distordu »).
        // Les tours sautés remontrent l'image déjà affichée. Jeux à 60 images/s : rien ne change.
        // Heure prévue de chaque image du jeu, tenue pour toutes les consoles (sert aussi aux images identiques, plus bas).
        static double s_prochain = 0;
        {
            double maintenant = (double)sceKernelGetProcessTime();
            if (s_prochain == 0 || maintenant - s_prochain > 200000.0) s_prochain = maintenant;   // départ, ou retour du menu
            if (g_fpsCoeur < 55.0 && maintenant < s_prochain - 4000.0) { g_cur ^= 1; videoFlip(frame); continue; }
            s_prochain += 1000000.0 / g_fpsCoeur;
        }
        uint64_t t0 = sceKernelGetProcessTime();
        g_imageRecue = false;
        retro_run();
        static uint64_t s_tempsCoeur = 0; static int s_identiques = 0;
        uint64_t duree = sceKernelGetProcessTime() - t0;
        s_tempsCoeur += duree;
        // Image identique (jeux à 30 images/s, PS1…) : l'écran à afficher contient encore l'image d'il y a 2 tours
        // (double tampon) ; on y recopie la dernière image montrée, sinon l'image « saute » en arrière.
        // On remontre alors l'écran déjà affiché (pas de recopie : la mémoire vidéo est très lente à relire).
        if (!g_imageRecue) s_identiques++;
        if (frame % 600 == 0) {
            LOG(TAG "600 images : coeur %.1f ms par image en moyenne (16,7 ms max pour 60 images/s), %d identiques, son : %ld trous, %ld jetes",
                s_tempsCoeur / 600.0 / 1000.0, s_identiques, (long)g_trous, (long)g_jetes);
            g_trous = 0; g_jetes = 0;
            s_tempsCoeur = 0; s_identiques = 0;
        }
        // Image identique (22/12/2026, Spyro US : une image sur deux) : rien à remontrer. Avant, on réaffichait l'écran
        // en attendant le rafraîchissement de la télé (jusqu'à 16 ms perdues) : 40 % de trous dans le son. Maintenant on
        // attend seulement l'heure de l'image suivante, si on est en avance.
        if (!g_imageRecue && !(frame < g_toastFin && g_toast[0])) {
            double maintenant = (double)sceKernelGetProcessTime();
            if (maintenant < s_prochain - 1000.0) sceKernelUsleep((unsigned)(s_prochain - 1000.0 - maintenant));
            if (frame % 600 == 0) LOG(TAG "image %d", frame);
            continue;
        }
        if (!g_imageRecue) g_cur ^= 1;               // on redessine dans l'écran déjà affiché...
        if (frame < g_toastFin && g_toast[0] && g_faceSmall) {   // message bref en haut de l'écran
            fillRect(0, 40, W, 70, rgb(18, 20, 30));
            drawTextCentered(g_faceSmall, g_toast, 92, 255, 255, 255);
        }
        // Cœur en retard (plus de 14 ms, ex. Spyro sur PS1 : 18 ms) : on n'attend pas le rafraîchissement de la télé,
        // sinon chaque image coûtait 33 ms (jeu à moitié vitesse, 20 à 60 % de trous dans le son). 22/12/2026.
        if (duree > 14000) { sceVideoOutSubmitFlip(g_video, g_cur, ORBIS_VIDEO_OUT_FLIP_VSYNC, frame); g_cur ^= 1; }
        else videoFlip(frame);                        // ...qui est remontré tel quel (videoFlip rebascule g_cur)
        if (frame % 600 == 0) LOG(TAG "image %d", frame);
    }
}
