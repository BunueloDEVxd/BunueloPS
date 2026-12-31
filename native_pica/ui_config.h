/* SPDX-License-Identifier: GPL-2.0-or-later */
#pragma once
#include <stdbool.h>
#include <stdio.h>
#include <string.h>
typedef struct { unsigned shoulder,frameskip,fps,english,mode,volume,mute,map[10]; } UiConfig;
static inline UiConfig ui_defaults(void){
    return (UiConfig){0,2,1,0,3,100,0,{0,1,2,3,4,5,6,7,8,9}};
}
static inline bool ui_valid(const UiConfig *c){
    if(c->shoulder>1||c->frameskip>3||c->fps>1||c->english>1||c->mode>3||c->volume>100||c->volume%10||c->mute>1)return false;
    unsigned seen=0;for(unsigned i=0;i<10;i++){if(c->map[i]>=10||(seen&(1u<<c->map[i])))return false;seen|=1u<<c->map[i];}return true;
}
static inline void ui_assign(UiConfig *c,unsigned row,unsigned src){
    if(row>=10||src>=10)return;
    for(unsigned i=0;i<10;i++)if(c->map[i]==src){c->map[i]=c->map[row];break;}
    c->map[row]=src;
}
static inline UiConfig ui_load(const char *path){
    UiConfig c=ui_defaults();FILE *f=fopen(path,"r");if(!f)return c;
    unsigned version=0,v[17];int n=fscanf(f,"version=%u\nshoulder=%u\nframeskip=%u\nfps=%u\nenglish=%u\naudio=%u\nvolume=%u\nmute=%u\nmap=%u,%u,%u,%u,%u,%u,%u,%u,%u,%u",&version,&v[0],&v[1],&v[2],&v[3],&v[4],&v[5],&v[6],&v[7],&v[8],&v[9],&v[10],&v[11],&v[12],&v[13],&v[14],&v[15],&v[16]);fclose(f);
    if(n!=18||(version!=1&&version!=2))return c;
    UiConfig d={v[0],v[1],v[2],v[3],v[4],v[5],v[6],{0}};
    if(version==1&&d.mode==2)d.mode=3; // migrate legacy Variable default to adaptive pitch
    memcpy(d.map,v+7,sizeof d.map);return ui_valid(&d)?d:c;
}
static inline bool ui_save(const char *path,const UiConfig *c){
    char tmp[1024],bak[1024];
    if(!ui_valid(c)||snprintf(tmp,sizeof tmp,"%s.tmp",path)>=(int)sizeof tmp||snprintf(bak,sizeof bak,"%s.bak",path)>=(int)sizeof bak)return false;
    FILE *f=fopen(tmp,"w");if(!f)return false;
    bool ok=fprintf(f,"version=2\nshoulder=%u\nframeskip=%u\nfps=%u\nenglish=%u\naudio=%u\nvolume=%u\nmute=%u\nmap=",c->shoulder,c->frameskip,c->fps,c->english,c->mode,c->volume,c->mute)>0;
    for(unsigned i=0;i<10;i++)if(fprintf(f,"%s%u",i?",":"",c->map[i])<0)ok=false;
    if(fputc('\n',f)==EOF||fflush(f))ok=false;
    if(fclose(f))ok=false;
    if(!ok){remove(tmp);return false;}
    FILE *old=fopen(path,"r");if(old){fclose(old);remove(bak);if(rename(path,bak)){remove(tmp);return false;}}
    if(rename(tmp,path)){rename(bak,path);remove(tmp);return false;}return true;
}
