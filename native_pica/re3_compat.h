/* SPDX-License-Identifier: GPL-2.0-or-later */
#ifndef BUNUELO_RE3_COMPAT_H
#define BUNUELO_RE3_COMPAT_H
#include <stdbool.h>
#include <ctype.h>
#include <string.h>
/* Normalize common filename variants; do not match RE1/RE2. */
static inline bool re3_compat_name(const char *name){
    char compact[256]; unsigned n=0;
    for(;*name && n+1<sizeof compact;name++){
        unsigned char c=(unsigned char)*name;
        if(isalnum(c))compact[n++]=(char)tolower(c);
    }
    compact[n]=0;
    return strstr(compact,"residentevil3")||strstr(compact,"biohazard3")||
           strstr(compact,"re3nemesis")||!strncmp(compact,"re3cue",6)||
           !strncmp(compact,"re3chd",6)||!strncmp(compact,"re3pbp",6)||
           !strncmp(compact,"re3iso",6);
}
#endif
