/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once
#include <ctype.h>
#include <string.h>
#include <strings.h>
static inline void cover_key(char *out,size_t cap,const char *name,size_t n){
    size_t j=0;
    for(size_t i=0;i<n&&j+1<cap;i++){
        unsigned char ch=name[i];
        if(ch=='('||ch=='['){char close=ch=='('?')':']';size_t k=i+1;while(k<n&&name[k]!=close)k++;if(k<n){i=k;continue;}}
        if(isalnum(ch))out[j++]=(char)tolower(ch);
    }out[j]=0;
}
static inline bool cover_match(const char *game,const char *art,bool exact){
    const char *g=strrchr(game,'.'),*a=strrchr(art,'.');if(!a)return false;
    size_t gn=g?(size_t)(g-game):strlen(game),an=(size_t)(a-art);
    if((an==gn&&!strncasecmp(game,art,an))||(an==strlen(game)&&!strncasecmp(game,art,an)))return true;
    if(exact)return false;
    char x[256],y[256];cover_key(x,sizeof x,game,gn);cover_key(y,sizeof y,art,an);
    return *x&&!strcmp(x,y);
}
