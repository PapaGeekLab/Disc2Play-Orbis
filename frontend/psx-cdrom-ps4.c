// Lecteur CD USB de la PS4 pour PCSX ReARMed (fonctions rcdrom_* de cdrom-async.c).
// Lecture seule : le sommaire vient de /dev/cd1 (ioctl FreeBSD), les blocs bruts de 2352 octets
// viennent de la porte « pass » du lecteur (commande SCSI READ CD), comme validé par Test CD USB v1.06.
// Disposition de « union ccb » : FreeBSD 9.0 amd64 (cam_ccb.h, release/9.0.0), vérifiée sur la console.
#include <stdio.h>
#include <stdint.h>
#include <string.h>
#include <fcntl.h>
#include <unistd.h>
#include <errno.h>
#include <sys/ioctl.h>
#include "psxcommon.h"
#include "plugins.h"
#include "cdrom.h"
#include "cdrom-async.h"

#define CCB_RETRY   64
#define CCB_FUNC    80
#define CCB_STATUS  84
#define CCB_FLAGS   108
#define CCB_TIMEOUT 144
#define CCB_DATA    176
#define CCB_DXFER   184
#define CCB_SENSELEN 440     // sense de 252 octets
#define CCB_CDBLEN  441
#define CCB_SCSIST  444
#define CCB_CDB     456
#define XPT_GDEVLIST 0x03
#define XPT_SCSI_IO  0x901

#define DIOCGMEDIASIZE    0x40086481u
#define CDIOREADTOCHEADER 0x40046304u
#define CDIOREADTOCENTRYS 0xC0106305u

struct toc_header { uint16_t len; uint8_t start, end; };
struct toc_entry { uint8_t reserved; uint8_t ctl_addr; uint8_t track; uint8_t reserved2; uint8_t addr[4]; };
struct read_toc { uint8_t fmt; uint8_t start; uint16_t len; uint32_t pad; struct toc_entry *data; };

static uint32_t g_paquetDebut, g_paquetN;
#define PAQUET 15
#define BLOC_SP (2352 + 96)
static uint8_t g_paquet[PAQUET * BLOC_SP];
static int g_avecSousPiste = 1;
struct lecteur;
static int lireBlocs(struct lecteur *l, uint32_t lba, uint32_t n, void *b, int sousPiste);
struct lecteur {
    int cd, pass;
    unsigned ccbsz, camver;
    int ntracks;
    uint32_t debut[100];     // LBA de début de chaque piste
    uint8_t audio[100];
    uint32_t total;
};
static struct lecteur g_lect;
static uint8_t g_ccb[2048];
static uint8_t g_sandbox[128];

static int64_t goldhen(uint64_t cmd, void *data) {
    int64_t r;
    __asm__ volatile("syscall" : "=a"(r) : "a"((uint64_t)500), "D"(cmd), "S"(data)
                     : "rcx", "r11", "rdx", "r8", "r9", "r10", "memory", "cc");
    return r;
}

static unsigned long camcmd(unsigned ver, unsigned nr, unsigned sz) {
    return 0xC0000000ul | ((unsigned long)sz << 16) | (ver << 8) | nr;
}

static int scsi_in(struct lecteur *l, const uint8_t *cdb, int cdblen, void *buf, uint32_t len) {
    memset(g_ccb, 0, sizeof(g_ccb));
    *(uint32_t *)(g_ccb + CCB_RETRY) = 1;
    *(uint32_t *)(g_ccb + CCB_FUNC) = XPT_SCSI_IO;
    *(uint32_t *)(g_ccb + CCB_FLAGS) = (len ? 0x40 : 0xC0) | 0x400;   // lecture (ou sans données), pas de gel de file
    *(uint32_t *)(g_ccb + CCB_TIMEOUT) = 10000;
    *(uint64_t *)(g_ccb + CCB_DATA) = (uint64_t)(uintptr_t)buf;
    *(uint32_t *)(g_ccb + CCB_DXFER) = len;
    g_ccb[CCB_SENSELEN] = 252;
    g_ccb[CCB_CDBLEN] = (uint8_t)cdblen;
    memcpy(g_ccb + CCB_CDB, cdb, cdblen);
    if (ioctl(l->pass, camcmd(l->camver, 2, l->ccbsz), g_ccb) != 0) return -1;
    if ((*(uint32_t *)(g_ccb + CCB_STATUS) & 0x3F) != 1) return -1;
    return 0;
}

static int lire_sommaire(struct lecteur *l) {
    struct toc_header th = {0};
    if (ioctl(l->cd, CDIOREADTOCHEADER, &th) != 0 || th.end < th.start) return -1;
    static struct toc_entry e[100];
    struct read_toc rt = {1, th.start, (uint16_t)sizeof(e), 0, e};
    if (ioctl(l->cd, CDIOREADTOCENTRYS, &rt) != 0) return -1;
    int n = th.end - th.start + 1;
    if (n > 99) n = 99;
    for (int i = 0; i <= n; i++) {
        uint32_t lba = ((uint32_t)e[i].addr[0] << 24) | (e[i].addr[1] << 16) | (e[i].addr[2] << 8) | e[i].addr[3];
        if (i < n) { l->debut[i] = lba; l->audio[i] = (e[i].ctl_addr & 0x04) == 0; }
        else l->total = lba;   // piste 0xAA : fin du disque
    }
    l->ntracks = n;
    return 0;
}

static void *ouvrirLecteur(const char *name, u32 *total_lba, u32 *have_sub) {
    struct lecteur *l = &g_lect;
    memset(l, 0, sizeof(*l));
    l->cd = l->pass = -1;
    g_paquetN = 0;

    l->cd = open("/dev/cd1", O_RDONLY);
    if (l->cd < 0) { SysPrintf("lecteur USB : /dev/cd1 introuvable (%d)\n", errno); return NULL; }

    char pname[17] = {0}; unsigned unit = 0;
    for (unsigned sz = 1192; sz <= 1192 + 512 && !l->ccbsz; sz += 8) {   // 1192 mesuré ; on tolère une variante
        memset(g_ccb, 0, sizeof(g_ccb));
        *(uint32_t *)(g_ccb + CCB_FUNC) = XPT_GDEVLIST;
        if (ioctl(l->cd, camcmd(0x16, 3, sz), g_ccb) == 0) {
            l->ccbsz = sz; l->camver = 0x16;
            memcpy(pname, g_ccb + 160, 16); unit = *(uint32_t *)(g_ccb + 176);
        }
    }
    if (!l->ccbsz || !pname[0]) { SysPrintf("lecteur USB : porte pass introuvable\n"); rcdrom_close(l); return NULL; }
    char dev[48];
    snprintf(dev, sizeof(dev), "/dev/%s%u", pname, unit);
    l->pass = open(dev, O_RDWR);
    if (l->pass < 0) { SysPrintf("lecteur USB : %s refuse (%d)\n", dev, errno); rcdrom_close(l); return NULL; }

    // Tiroir déverrouillé (22/12/2026) : à l'ouverture, le système bloque l'éjection ; on l'autorise pour pouvoir
    // changer de disque (jeux sur plusieurs CD). Deux façons : demande au pilote, puis commande SCSI « autoriser le retrait ».
    {
        int r1 = ioctl(l->cd, 0x20006319u /* CDIOCALLOW */);
        uint8_t c[6] = {0x1E, 0, 0, 0, 0, 0}, rien[4];
        int r2 = scsi_in(l, c, 6, rien, 0);
        SysPrintf("lecteur USB : tiroir deverrouille (pilote %d, scsi %d)\n", r1, r2);
    }
    if (lire_sommaire(l) != 0) {
        // disque pas encore pret : la taille seule suffit pour une piste de donnees
        int64_t msz = 0;
        if (ioctl(l->cd, DIOCGMEDIASIZE, &msz) != 0 || msz <= 0) { SysPrintf("lecteur USB : pas de disque\n"); rcdrom_close(l); return NULL; }
        l->ntracks = 1; l->debut[0] = 0; l->audio[0] = 0; l->total = (uint32_t)(msz / 2048);
    }
    {
        static uint8_t essai[BLOC_SP];
        g_avecSousPiste = lireBlocs(l, 16, 1, essai, 1) == 0;
        g_paquetN = 0;
    }
    SysPrintf("lecteur USB : %s, %d piste(s), %u blocs, sous-piste %s\n", dev, l->ntracks, l->total,
              g_avecSousPiste ? "lue (LibCrypt)" : "non lue");
    *total_lba = l->total;
    *have_sub = g_avecSousPiste;
    return l;
}

// On sort de la bulle de sécurité seulement le temps d'ouvrir /dev/cd1 et /dev/pass2, puis on y revient :
// hors de la bulle, /app0 (police du menu, retour à l'appli) devient introuvable (v01.99 : menu vide, sortie impossible).
// Les fichiers déjà ouverts restent utilisables une fois revenu dans la bulle.
void *rcdrom_open(const char *name, u32 *total_lba, u32 *have_sub) {
    memset(g_sandbox, 0, sizeof(g_sandbox));
    int64_t r = goldhen(2, g_sandbox);
    void *h = ouvrirLecteur(name, total_lba, have_sub);
    if (r == 0) goldhen(3, g_sandbox);
    SysPrintf("lecteur USB : bulle de securite levee (%lld) puis remise\n", (long long)r);
    return h;
}

void rcdrom_close(void *stream) {
    struct lecteur *l = stream;
    if (!l) return;
    if (l->pass >= 0) close(l->pass);
    if (l->cd >= 0) close(l->cd);
    l->pass = l->cd = -1;
}

int rcdrom_getTN(void *stream, u8 *tn) {
    struct lecteur *l = stream;
    tn[0] = 1;
    tn[1] = (u8)l->ntracks;
    return 0;
}

int rcdrom_getTD(void *stream, u32 total_lba, u8 track, u8 *rt) {
    struct lecteur *l = stream;
    rt[0] = 0, rt[1] = 2, rt[2] = 0;
    if (track == 0)
        lba2msf(total_lba + 150, &rt[0], &rt[1], &rt[2]);
    else if (track <= l->ntracks)
        lba2msf(l->debut[track - 1] + 150, &rt[0], &rt[1], &rt[2]);
    return 0;
}

int rcdrom_getStatus(void *stream, struct CdrStat *stat) {
    struct lecteur *l = stream;
    stat->Type = l->audio[0] ? 2 : 1;
    return 0;
}

// Le lecteur accepte jusqu'à 16 blocs de 2352 octets par commande (25 refusés : trop gros).
// Chaque bloc est lu avec ses 96 octets de sous-piste (informations cachées : protection LibCrypt des jeux européens) :
// 2448 octets par bloc, donc 15 blocs par commande (36 720 octets, sous la taille de 16 blocs déjà acceptée).

static int lireBlocs(struct lecteur *l, uint32_t lba, uint32_t n, void *b, int sousPiste) {
    uint8_t c[12] = {0xBE, 0, lba >> 24, lba >> 16, lba >> 8, lba, 0, 0, (uint8_t)n, 0xF8, sousPiste ? 0x01 : 0x00, 0};
    for (int essai = 0; essai < 3; essai++)
        if (scsi_in(l, c, 12, b, n * (sousPiste ? BLOC_SP : 2352)) == 0) return 0;
    return -1;
}

// Remplit le paquet à partir de lba ; renvoie 0 si le bloc lba y est.
static int chargerPaquet(struct lecteur *l, uint32_t lba) {
    if (lba - g_paquetDebut < g_paquetN) return 0;
    uint32_t n = PAQUET;
    if (l->total && lba + n > l->total) n = lba < l->total ? l->total - lba : 1;
    if (lireBlocs(l, lba, n, g_paquet, g_avecSousPiste) == 0) { g_paquetDebut = lba; g_paquetN = n; return 0; }
    g_paquetN = 0;
    return -1;
}

int rcdrom_readSector(void *stream, unsigned int lba, void *b) {
    struct lecteur *l = stream;
    if (chargerPaquet(l, lba) == 0) { memcpy(b, g_paquet + (lba - g_paquetDebut) * (g_avecSousPiste ? BLOC_SP : 2352), 2352); return 0; }
    return lireBlocs(l, lba, 1, b, 0);   // paquet refusé (fin de disque, rayure) : un bloc seul, sans sous-piste
}

// Sous-piste au format attendu par le cœur (comme les fichiers .sub) : les 96 octets bruts, puis la piste Q
// (12 octets, bit 6 de chaque octet brut) recopiée à l'octet 12 — même calcul que DecodeRawSubData (cdriso.c).
int rcdrom_readSub(void *stream, unsigned int lba, void *b) {
    struct lecteur *l = stream;
    if (!g_avecSousPiste || chargerPaquet(l, lba) != 0) return -1;
    uint8_t *brut = g_paquet + (lba - g_paquetDebut) * BLOC_SP + 2352, q[12] = {0};
    for (int i = 0; i < 96; i++) if (brut[i] & 0x40) q[i >> 3] |= (uint8_t)(1 << (7 - (i & 7)));
    memcpy(b, brut, 96);
    memcpy((uint8_t *)b + 12, q, 12);
    return 0;
}

int rcdrom_isMediaInserted(void *stream) {
    struct lecteur *l = stream;
    int64_t msz = 0;
    return ioctl(l->cd, DIOCGMEDIASIZE, &msz) == 0 && msz > 0;
}

// Fil de lecture anticipée (v02.00) : le cœur lit le disque en avance dans un fil à part,
// pour que l'émulateur n'attende jamais le lecteur (sinon le son craque). Fils PS4 = pthread.
#include <stdlib.h>
#include <pthread.h>
#include "pcsxr-threads.h"
int pcsxr_sthread_core_count = 7;                     // la PS4 laisse 7 cœurs aux applis
struct sthread { pthread_t t; void (*f)(void *); };
struct slock { pthread_mutex_t m; };
struct scond { pthread_cond_t c; };
static void *demarrerFil(void *a) { struct sthread *h = a; h->f(NULL); return NULL; }
struct sthread *pcsxr_sthread_create(void (*thread_func)(void *), enum pcsxr_thread_type type) {
    struct sthread *h = calloc(1, sizeof(*h));
    if (!h) return NULL;
    h->f = thread_func;
    if (pthread_create(&h->t, NULL, demarrerFil, h) != 0) { free(h); return NULL; }
    return h;
}
void sthread_join(struct sthread *h) { if (h) { pthread_join(h->t, NULL); free(h); } }
struct slock *slock_new(void) { struct slock *l = calloc(1, sizeof(*l)); if (l) pthread_mutex_init(&l->m, NULL); return l; }
void slock_free(struct slock *l) { if (l) { pthread_mutex_destroy(&l->m); free(l); } }
void slock_lock(struct slock *l) { pthread_mutex_lock(&l->m); }
void slock_unlock(struct slock *l) { pthread_mutex_unlock(&l->m); }
struct scond *scond_new(void) { struct scond *c = calloc(1, sizeof(*c)); if (c) pthread_cond_init(&c->c, NULL); return c; }
void scond_free(struct scond *c) { if (c) { pthread_cond_destroy(&c->c); free(c); } }
void scond_wait(struct scond *c, struct slock *l) { pthread_cond_wait(&c->c, &l->m); }
void scond_signal(struct scond *c) { pthread_cond_signal(&c->c); }

// Écran d'accueil de l'appli « Disque PS1 » (22/12/2026) : regarde, sans rien garder ouvert, s'il y a un lecteur et
// un disque. Renvoie -1 = pas de lecteur, 0 = lecteur vide, 1 = disque (pas PS1), 2 = disque PS1 (« PLAYSTATION »
// dans le bloc 16). « titre » reçoit le nom du volume (ex. « SPYRO »), sans les espaces de fin.
int ps4LecteurEtat(char *titre, int n) {
    if (titre && n > 0) titre[0] = 0;
    memset(g_sandbox, 0, sizeof(g_sandbox));
    int64_t r = goldhen(2, g_sandbox);
    int etat = -1;
    int fd = open("/dev/cd1", O_RDONLY);
    if (fd >= 0) {
        int64_t msz = 0;
        etat = 0;
        if (ioctl(fd, DIOCGMEDIASIZE, &msz) == 0 && msz > 0) {
            static uint8_t b[2048];
            etat = 1;
            if (pread(fd, b, 2048, 16 * 2048) == 2048 && b[0] == 1 && memcmp(b + 1, "CD001", 5) == 0) {
                if (memcmp(b + 8, "PLAYSTATION", 11) == 0) etat = 2;
                if (titre && n > 1) {
                    int m = n - 1 < 32 ? n - 1 : 32;
                    memcpy(titre, b + 40, m); titre[m] = 0;
                    for (int i = m - 1; i >= 0 && (titre[i] == ' ' || titre[i] == 0); i--) titre[i] = 0;
                }
            }
        }
        close(fd);
    }
    if (r == 0) goldhen(3, g_sandbox);
    return etat;
}
