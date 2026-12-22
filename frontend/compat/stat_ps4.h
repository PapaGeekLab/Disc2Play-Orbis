/* Forcé en tête des fichiers du cœur PS1 (-include).
 * OpenOrbis déclare mode_t sur 4 octets alors que le noyau de la PS4 (FreeBSD) l'écrit sur 2 :
 * tous les champs de struct stat qui suivent sont décalés, et st_size donne en fait st_blocks
 * (un BIOS de 512 Ko est vu comme faisant « 1088 octets », donc refusé). On impose la bonne taille
 * avant que bits/alltypes.h ne déclare la mauvaise. */
#ifndef STAT_PS4_H
#define STAT_PS4_H
#ifndef __DEFINED_mode_t
typedef unsigned short mode_t;
#define __DEFINED_mode_t
#endif
#endif
