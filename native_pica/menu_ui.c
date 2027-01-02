/* SPDX-License-Identifier: GPL-2.0-or-later */
#include <3ds.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <strings.h>
#include <dirent.h>
#include "cover_lookup.h"
#include "cover_pbp.h"
#include "menu_ui.h"
#include "menu_font.h"
#define BG 0x0000
#define PANEL 0x0901
#define EDGE 0x2cea
#define TEXT 0x7ff3
#define BRIGHT 0xbff9
#define VERSION 0x4e4f
extern const uint16_t selector_bg[];
typedef struct { unsigned w; uint16_t *pixels; } Surface;
#define COVER_CACHE_SIZE 24
#define ART_INDEX_LIMIT 2048
typedef struct { int index; uint16_t *pixels; unsigned age; } Cover;
static Cover cache[COVER_CACHE_SIZE];
static unsigned cache_age;
typedef struct { char *name; unsigned dir; } ArtEntry;
static ArtEntry art_index[ART_INDEX_LIMIT];
static unsigned art_count,art_scans;
static bool art_index_ready,art_index_complete;
static uint16_t *rotated_bg;
static const char *art_dirs[]={"sdmc:/3ds/BunueloPS/covers","sdmc:/3ds/BunueloPS/cover","sdmc:/3ds/OldPSX/covers","sdmc:/3ds/OldPSX/cover","sdmc:/cover","sdmc:/covers"};

static inline uint16_t shade(uint16_t c,unsigned a){
    return (((c>>11)*a/256)<<11)|((((c>>5)&63)*a/256)<<5)|((c&31)*a/256);
}
static void pixel_raw(Surface s,int x,int y,uint16_t c){
    if(x<0||y<0||x>=(int)s.w||y>=240||!s.pixels)return;
    unsigned p=menu_fb_index(x,y);
    s.pixels[p]=c;
}
static inline void pixel(Surface s,int x,int y,uint16_t c){
    pixel_raw(s,x,y,y%3==2?shade(c,192):c);
}
static void rect(Surface s,int x,int y,int w,int h,uint16_t c){
    if(!s.pixels||w<=0||h<=0)return;
    int x0=x<0?0:x,y0=y<0?0:y,x1=x+w,y1=y+h;
    if(x1>(int)s.w)x1=s.w;
    if(y1>240)y1=240;
    uint16_t dim=shade(c,192);
    for(int xx=x0;xx<x1;xx++)for(int yy=y0;yy<y1;yy++)
        s.pixels[menu_fb_index(xx,yy)]=yy%3==2?dim:c;
}
static void border(Surface s,int x,int y,int w,int h,int thickness,uint16_t c){
    rect(s,x,y,w,thickness,c);rect(s,x,y+h-thickness,w,thickness,c);
    rect(s,x,y+thickness,thickness,h-2*thickness,c);
    rect(s,x+w-thickness,y+thickness,thickness,h-2*thickness,c);
}
static void panel(Surface s,int x,int y,int w,int h,bool selected){
    for(int i=selected?6:3;i>0;i--)border(s,x-i,y-i,w+2*i,h+2*i,1,shade(EDGE,selected?64+(6-i)*24:44+(3-i)*21));
    rect(s,x,y,w,h,PANEL);border(s,x,y,w,h,2,selected?BRIGHT:EDGE);
}
static unsigned utf8(const char **p){
    const unsigned char *s=(const unsigned char*)*p;
    unsigned c=*s++;
    if(c>=0xc2&&c<=0xdf&&(*s&0xc0)==0x80){c=((c&31)<<6)|(*s++&63);}
    else if(c>=0xe0&&c<=0xef&&s[0]&&(s[0]&0xc0)==0x80&&s[1]&&(s[1]&0xc0)==0x80){c=((c&15)<<12)|((s[0]&63)<<6)|(s[1]&63);s+=2;}
    else if(c>=128)c='?';
    *p=(const char*)s;return c;
}
static unsigned glyph(unsigned c,const MenuFont *f){
    for(unsigned i=0;i<f->count;i++)if(font_codes[i]==c)return i;
    return '?' - 32;
}
static unsigned measure(const char *p,const MenuFont *f){
    unsigned n=0;while(*p){utf8(&p);n++;}return n*f->width;
}
static void char_at(Surface s,int x,int y,unsigned c,const MenuFont *f,uint16_t color,bool vertical){
    const uint16_t *r=f->rows+glyph(c,f)*f->height;
    for(unsigned yy=0;yy<f->height;yy++)for(unsigned xx=0;xx<f->width;xx++)
        if(r[yy]&(1u<<xx)){
            if(vertical)pixel(s,x+yy,y-(int)xx,color);
            else pixel(s,x+xx,y+yy,color);
        }
}
static void label(Surface s,int x,int y,const char *p,const MenuFont *f,uint16_t c,bool centered){
    if(centered)x-=(int)measure(p,f)/2;
    while(*p){char_at(s,x,y,utf8(&p),f,c,false);x+=f->width;}
}
static void vertical(Surface s,int x,int y,const char *p,const MenuFont *f,uint16_t c){
    while(*p){char_at(s,x,y,utf8(&p),f,c,true);y-=f->width;}
}
static void fit_name(char *dest,size_t capacity,const char *name,unsigned maxchars){
    const char *ext=strrchr(name,'.'),*end=ext?ext:name+strlen(name),*p=name;
    unsigned n=0;char *d=dest;
    while(p<end&&*p&&n<maxchars){
        const char *old=p;utf8(&p);
        if(p>end||(size_t)(d-dest)+(p-old)+4>=capacity)break;
        if(p<end&&n+1==maxchars){memcpy(d,"…",3);d+=3;break;}
        if((unsigned char)*old<32||*old==127)*d++='?';
        else {memcpy(d,old,p-old);d+=p-old;}
        n++;
    }*d=0;
}
void menu_release_covers(void){
    for(unsigned i=0;i<COVER_CACHE_SIZE;i++){free(cache[i].pixels);cache[i]=(Cover){0,NULL,0};}
    for(unsigned i=0;i<art_count;i++)free(art_index[i].name);
    art_count=cache_age=art_scans=0;art_index_ready=art_index_complete=false;
    free(rotated_bg);rotated_bg=NULL;
}
/* The visible five and directory index survive a game. Drop all other
 * decoded images and the rebuildable background to cap retained heap. */
void menu_prepare_game(unsigned count,unsigned selected){
    int slots[5];menu_slots(count,selected,slots);
    for(unsigned i=0;i<COVER_CACHE_SIZE;i++){
        bool keep=false;
        for(unsigned j=0;j<5;j++)if(slots[j]>=0&&cache[i].age&&cache[i].index==slots[j])keep=true;
        if(!keep){free(cache[i].pixels);cache[i]=(Cover){0,NULL,0};}
    }
    free(rotated_bg);rotated_bg=NULL;
}
unsigned menu_cover_directory_scans(void){return art_scans;}
static bool english;
void menu_set_language(bool value){english=value;}
static const char *tr(const char *es,const char *en){return english?en:es;}
static uint16_t *load_art(const char *path){
    const char *ext=strrchr(path,'.');if(!ext)return NULL;
    if(!strcasecmp(ext,".png"))return cover_load_png(path);
    if(!strcasecmp(ext,".jpg")||!strcasecmp(ext,".jpeg"))return cover_load_jpeg(path);
    if(strcasecmp(ext,".bin"))return NULL;
    FILE *f=fopen(path,"rb");if(!f)return NULL;
    uint16_t *p=NULL;
    if(!fseek(f,0,SEEK_END)&&ftell(f)==32768&&!fseek(f,0,SEEK_SET)){
        p=malloc(32768);if(p&&fread(p,1,32768,f)!=32768){free(p);p=NULL;}
    }
    fclose(f);return p;
}
static uint16_t *find_art_slow(const char *name){
    const char **dirs=art_dirs;
    char path[1024],match[1024];
    for(unsigned exact=1;;exact--){
        unsigned matches=0;
        for(unsigned d=0;d<sizeof art_dirs/sizeof art_dirs[0];d++){
            art_scans++;DIR *dir=opendir(dirs[d]);if(!dir)continue;
            struct dirent *e;
            while((e=readdir(dir))){
                const char *ext=strrchr(e->d_name,'.');
                if(!ext||(strcasecmp(ext,".png")&&strcasecmp(ext,".bin")&&strcasecmp(ext,".jpg")&&strcasecmp(ext,".jpeg")))continue;
                if(!cover_match(name,e->d_name,exact))continue;
                int n=snprintf(path,sizeof path,"%s/%s",dirs[d],e->d_name);
                if(n<0||n>=(int)sizeof path)continue;
                if(exact){uint16_t *p=load_art(path);if(p){closedir(dir);return p;}}
                else {matches++;memcpy(match,path,n+1);}
            }closedir(dir);
        }
        if(!exact)return matches==1?load_art(match):NULL;
    }
}
static bool art_supported(const char *name){
    const char *e=strrchr(name,'.');
    return e&&(!strcasecmp(e,".png")||!strcasecmp(e,".jpg")||!strcasecmp(e,".jpeg")||!strcasecmp(e,".bin"));
}
static void build_art_index(void){
    if(art_index_ready)return;
    art_index_ready=art_index_complete=true;
    for(unsigned d=0;d<sizeof art_dirs/sizeof art_dirs[0];d++){
        art_scans++;
        DIR *dir=opendir(art_dirs[d]);if(!dir)continue;
        struct dirent *e;
        while((e=readdir(dir))){
            if(!art_supported(e->d_name))continue;
            if(art_count==ART_INDEX_LIMIT){art_index_complete=false;break;}
            char *name=strdup(e->d_name);
            if(!name){art_index_complete=false;break;}
            art_index[art_count++]=(ArtEntry){name,d};
        }
        closedir(dir);if(!art_index_complete)break;
    }
}
static uint16_t *find_art(const char *name){
    build_art_index();
    /* Preserve original matching semantics if the bounded index is incomplete. */
    if(!art_index_complete)return find_art_slow(name);
    char path[1024],match[1024];unsigned matches=0;
    for(unsigned exact=1;;exact--){
        for(unsigned i=0;i<art_count;i++){
            if(!cover_match(name,art_index[i].name,exact))continue;
            int n=snprintf(path,sizeof path,"%s/%s",art_dirs[art_index[i].dir],art_index[i].name);
            if(n<0||n>=(int)sizeof path)continue;
            if(exact){uint16_t *p=load_art(path);if(p)return p;}
            else {matches++;memcpy(match,path,n+1);}
        }
        if(!exact)return matches==1?load_art(match):NULL;
    }
}
static bool pinned(int index,const int *slots,unsigned nslots){
    for(unsigned j=0;j<nslots;j++)if(index==slots[j])return true;
    return false;
}
static void load_visible(const Game *games,const int *slots,unsigned nslots){
    // LRU keeps nearby and recently viewed art, including negative lookups.
    for(unsigned j=0;j<nslots;j++){
        if(slots[j]<0)continue;
        int victim=-1;bool found=false;
        for(unsigned i=0;i<COVER_CACHE_SIZE;i++){
            if(cache[i].age&&cache[i].index==slots[j]){cache[i].age=++cache_age;found=true;break;}
            if(!cache[i].age){victim=i;continue;}
            if(pinned(cache[i].index,slots,nslots))continue;
            if(victim<0||(cache[victim].age&&cache[i].age<cache[victim].age))victim=i;
        }
        if(found||victim<0)continue;
        Cover *c=&cache[victim];free(c->pixels);
        *c=(Cover){slots[j],NULL,++cache_age};
        const char *name=games[c->index].name,*ext=strrchr(name,'.');
        c->pixels=find_art(name);
        if(!c->pixels&&ext&&!strcasecmp(ext,".pbp")){
            char path[1024];
            int r=snprintf(path,sizeof path,"sdmc:/3ds/%s/games/%s",games[c->index].old?"OldPSX":"BunueloPS",name);
            if(r>=0&&r<(int)sizeof path)c->pixels=cover_load_pbp(path);
        }
    }
}
static const uint16_t *cover_at(int index){
    for(unsigned i=0;i<COVER_CACHE_SIZE;i++)if(cache[i].age&&cache[i].index==index)return cache[i].pixels;
    return NULL;
}
static void cover(Surface s,int x,int y,int size,int idx,bool chosen){
    if(idx<0)return;
    const uint16_t *p=cover_at(idx);
    panel(s,x,y,size,size,chosen);
    if(p){
        unsigned scale[128];
        for(int i=2;i<size-2;i++)scale[i]=(i-2)*128/(size-4);
        for(int xx=2;xx<size-2;xx++){
            if(x+xx<0||x+xx>=400)continue;
            for(int yy=2;yy<size-2;yy++){
                uint16_t color=p[scale[yy]*128+scale[xx]];
                pixel(s,x+xx,y+yy,color);
            }
        }
    } else {
        label(s,x+size/2,y+size/2-7,tr("CARÁTULA","COVER"),&f10,TEXT,true);
    }
    for(int yy=0;yy<12;yy++)for(int xx=0;xx<size;xx++){
        int dx=x+xx,dy=y+size+3+yy;
        if(dx<0||dx>=400||dy>=240)continue;
        uint16_t base=selector_bg[dy*400+dx];
        unsigned a=(12-yy)*8;
        uint16_t reflected=shade(EDGE,a),back=shade(base,256-a);
        uint16_t blend=(((back>>11)+(reflected>>11))<<11)|
            (((((back>>5)&63)+((reflected>>5)&63)))<<5)|((back&31)+(reflected&31));
        pixel_raw(s,dx,dy,blend);
    }
}
/* Positions are center, left, right, outer left/right. */
typedef struct { int x,y,size; } CardRect;
static const CardRect positions[5]={{136,38,128},{48,62,80},{272,62,80},{-40,62,80},{360,62,80}};
/* Both eye images are rendered only when the physical slider is raised.
 * Quantized disparity avoids redrawing an idle menu on tiny ADC fluctuations. */
static unsigned stereo_level;
bool menu_update_stereo(void){
    float v=osGet3DSliderState();
    unsigned next=!(v>0.0f)?0:v>=1.0f?8:(unsigned)(v*8.0f+0.5f);
    if(next==stereo_level)return false;
    stereo_level=next;gfxSet3D(next!=0);return true;
}
void menu_disable_stereo(void){stereo_level=0;gfxSet3D(false);}
bool menu_stereo_active(void){return stereo_level!=0;}
static int eye_offset(unsigned eye,int size){
    /* Foreground cards converge toward the viewer; title and background stay flat.
     * Size tracks depth continuously during carousel animation. */
    int shift=(int)stereo_level*(size-56)/72;
    return eye==0?shift:-shift;
}
static Surface top_surface(unsigned eye){
    return (Surface){400,(uint16_t*)gfxGetFramebuffer(GFX_TOP,eye?GFX_RIGHT:GFX_LEFT,NULL,NULL)};
}
static void background(Surface s){
    if(!s.pixels)return;
    if(!rotated_bg){
        rotated_bg=malloc(400*240*sizeof(uint16_t));
        if(rotated_bg)for(int x=0;x<400;x++)for(int y=0;y<240;y++)
            rotated_bg[menu_fb_index(x,y)]=selector_bg[y*400+x];
    }
    if(rotated_bg)memcpy(s.pixels,rotated_bg,400*240*sizeof(uint16_t));
    else for(int x=0;x<400;x++)for(int y=0;y<240;y++)
        s.pixels[menu_fb_index(x,y)]=selector_bg[y*400+x];
}
static void top_labels(Surface s,const Game *games,unsigned count,unsigned selected){
    if(count){
        char name[256],counter[40];fit_name(name,sizeof name,games[selected].name,400/f15.width-2);
        label(s,200,182,name,&f15,TEXT,true);
        snprintf(counter,sizeof counter,tr("%u de %u","%u of %u"),selected+1,count);
        label(s,200,201,counter,&f12,TEXT,true);
    }else{
        label(s,200,85,tr("No se encontraron juegos","No games found"),&f15,TEXT,true);
        label(s,200,110,"/3ds/BunueloPS/games/",&f12,TEXT,true);
    }
    rect(s,0,0,400,26,PANEL);rect(s,0,24,400,2,EDGE);
    label(s,200,3,"BuñueloPS",&f14,TEXT,true);
}
void menu_draw_top(const Game *games,unsigned count,unsigned selected){
    int slots[5];
    if(count){menu_slots(count,selected,slots);load_visible(games,slots,5);}
    for(unsigned eye=0;eye<(stereo_level?2u:1u);eye++){
        Surface s=top_surface(eye);if(!s.pixels)continue;
        background(s);
        if(count)for(int i=4;i>=0;i--){
            CardRect r=positions[i];cover(s,r.x+eye_offset(eye,r.size),r.y,r.size,slots[i],i==0);
        }
        top_labels(s,games,count,selected);
    }
}
static int slot_of(const int slots[5],int idx){
    for(int i=0;i<5;i++)if(slots[i]==idx)return i;
    return -1;
}
void menu_animate(const Game *games,unsigned count,unsigned previous,unsigned selected,int direction){
    if(!count||previous==selected)return;
    int old[5],next[5],all[10];menu_slots(count,previous,old);menu_slots(count,selected,next);
    for(unsigned i=0;i<5;i++){all[i]=old[i];all[i+5]=next[i];}
    load_visible(games,all,10); // no SD reads within animation
    /* Nine display steps ~150ms at 60Hz, CPU only in the selector. */
    for(unsigned frame=1;frame<=9;frame++){
        unsigned t=frame*256/9;
        if(!aptMainLoop())return; /* HOME/close must also work during animation. */
        menu_update_stereo();
        for(unsigned eye=0;eye<(stereo_level?2u:1u);eye++){
        Surface s=top_surface(eye);if(!s.pixels)continue;
        background(s);
        // Draw sides first, selected card last so overlaps look natural.
        int center=t<128?(int)previous:(int)selected;
        for(unsigned pass=0;pass<2;pass++)for(unsigned j=0;j<10;j++){
            int idx=all[j];if(idx<0)continue;
            bool duplicate=false;for(unsigned k=0;k<j;k++)if(all[k]==idx)duplicate=true;
            if(duplicate||((idx==center)!=(pass==1)))continue;
            int from=slot_of(old,idx),to=slot_of(next,idx);
            CardRect a=from>=0?positions[from]:(CardRect){direction>0?440:-120,62,80};
            CardRect b=to>=0?positions[to]:(CardRect){direction>0?-120:440,62,80};
            // A wraparound outer card exits/reenters rather than crossing center.
            if(from>=0&&to>=0&&abs(a.x-b.x)>300){
                if(t<128){b=(CardRect){direction>0?-120:440,62,80};}
                else {a=(CardRect){direction>0?440:-120,62,80};}
                unsigned local=t<128?t*2:(t-128)*2;
                int size=menu_lerp(a.size,b.size,local);
                cover(s,menu_lerp(a.x,b.x,local)+eye_offset(eye,size),menu_lerp(a.y,b.y,local),size,idx,idx==center);
            }else {
                int size=menu_lerp(a.size,b.size,t);
                cover(s,menu_lerp(a.x,b.x,t)+eye_offset(eye,size),menu_lerp(a.y,b.y,t),size,idx,idx==center);
            }
        }
        top_labels(s,games,count,t<128?previous:selected);
        }
        gfxFlushBuffers();gfxScreenSwapBuffers(GFX_TOP,menu_stereo_active());gspWaitForVBlank();
    }
    load_visible(games,next,5); // retain recent art for reverse navigation
}
void menu_draw_bottom(bool settings,const char *frameskip,const char *audio,bool bios){
    Surface s={320,(uint16_t*)gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL)};
    if(!s.pixels)return;
    memset(s.pixels,0,320*240*2);
    if(!settings){
        panel(s,70,82,180,60,false);
        label(s,160,99,"Ajustes",&f20,TEXT,true);
        label(s,160,211,"START para cerrar",&f14,TEXT,true);
        vertical(s,301,231,"BuñueloPS v" BUNUELO_VERSION,&f10,VERSION);
    }else{
        rect(s,0,0,320,30,PANEL);rect(s,0,28,320,2,EDGE);
        panel(s,3,3,34,24,false);label(s,20,5,"<",&f15,TEXT,true);
        label(s,160,5,"Ajustes",&f15,TEXT,true);
        panel(s,6,70,308,30,false);label(s,14,76,"Frameskip",&f13,TEXT,false);
        label(s,306-(int)measure(frameskip,&f13),76,frameskip,&f13,BRIGHT,false);
        panel(s,6,172,308,30,false);label(s,14,178,"Modo de audio",&f13,TEXT,false);
        label(s,306-(int)measure(audio,&f13),178,audio,&f13,BRIGHT,false);
        label(s,160,210,bios?"BIOS detectada":"BIOS: HLE",&f12,TEXT,true);
    }
}

static Surface bottom_surface(void){return (Surface){320,(uint16_t*)gfxGetFramebuffer(GFX_BOTTOM,GFX_LEFT,NULL,NULL)};}
static void button(Surface s,int x,int y,int w,int h,const char *text,const MenuFont *f,bool active){
    panel(s,x,y,w,h,active);label(s,x+w/2,y+(h-f->height)/2,text,f,active?BRIGHT:TEXT,true);
}
static void row_item(Surface s,int x,int y,int w,int h,const char *name,const char *value){
    panel(s,x,y,w,h,false);label(s,x+8,y+(h-f12.height)/2,name,&f12,TEXT,false);
    label(s,x+w-8-measure(value,&f12),y+(h-f12.height)/2,value,&f12,BRIGHT,false);
}
static void heading(Surface s,const char *name){
    rect(s,0,0,320,30,PANEL);rect(s,0,28,320,2,EDGE);
    button(s,3,3,34,24,"<",&f15,false);label(s,160,5,name,&f15,TEXT,true);
}
void menu_draw_transition(bool closing){
    Surface s=bottom_surface();if(!s.pixels)return;
    memset(s.pixels,0,320*240*2);
    panel(s,35,85,250,70,false);
    label(s,160,111,closing?tr("Volviendo al selector...","Returning to menu..."):tr("Iniciando juego...","Starting game..."),&f14,TEXT,true);
}
void menu_draw_page(int page,const UiConfig *c,int mapping,bool in_game){
    menu_set_language(c->english);
    Surface s=bottom_surface();if(!s.pixels)return;memset(s.pixels,0,320*240*2);
    const char *yes=tr("Sí","Yes"),*no="No";char value[24];
    static const char *fs[]={"0","1","AUTO","2"};
    if(page==UI_HOME){
        button(s,70,82,180,60,tr("Ajustes","Settings"),&f20,false);
        label(s,160,211,tr("START para cerrar","START to exit"),&f14,TEXT,true);
        vertical(s,301,231,"BuñueloPS v" BUNUELO_VERSION,&f10,VERSION);
    }else if(page==UI_SETTINGS){
        heading(s,tr("Ajustes","Settings"));
        row_item(s,6,36,308,30,tr("Botones táctiles","Touch buttons"),c->shoulder?"L1 / R1":"L2 / R2");
        row_item(s,6,70,308,30,in_game?tr("Frameskip (próx.)","Frameskip (next)"):"Frameskip",fs[c->frameskip]);
        row_item(s,6,104,308,30,tr("FPS visuales","Visual FPS"),c->fps?yes:no);
        row_item(s,6,138,308,30,tr("Idioma","Language"),c->english?"English":"Español");
        row_item(s,6,172,308,30,tr("Opciones de audio","Audio options"),">");
        row_item(s,6,206,308,30,tr("Asignar botones","Map buttons"),">");
    }else if(page==UI_AUDIO){
        heading(s,"Audio");
        row_item(s,6,46,308,36,tr("Modo","Mode"),c->mode==0?tr("Tono","Pitch"):c->mode==1?tr("Fijo","Fixed"):c->mode==2?"Variable":"AUTO");
        label(s,14,102,tr("Volumen","Volume"),&f13,TEXT,false);
        button(s,122,92,44,36,"-",&f20,false);snprintf(value,sizeof value,"%u%%",c->volume);
        button(s,170,92,96,36,value,&f15,false);button(s,270,92,44,36,"+",&f20,false);
        row_item(s,6,138,308,36,tr("Silenciar","Mute"),c->mute?yes:no);
    }else if(page==UI_MAP){
        heading(s,tr("Asignar botones","Map buttons"));
        const char *names[]={tr("Cruz","Cross"),tr("Círculo","Circle"),tr("Cuadrado","Square"),tr("Triáng.","Triangle"),"START","L1","R1","L2","R2","SELECT"};
        const char *sources[]={"B","A","Y","X","START","L","R",tr("Tác.I","Touch L"),tr("Tác.D","Touch R"),"SELECT"};
        for(int i=0;i<10;i++)row_item(s,i<5?6:162,36+33*(i%5),152,29,names[i],mapping==i?tr("Pulsa…","Press…"):sources[c->map[i]]);
        button(s,80,206,160,30,tr("Restablecer","Reset"),&f13,false);
    }
}
void menu_draw_fps(bool visible,double fps){
    Surface s=bottom_surface();if(!s.pixels)return;rect(s,247,215,68,20,BG);
    if(visible){char value[20];snprintf(value,sizeof value,"FPS %.0f",fps);border(s,247,215,68,20,1,EDGE);label(s,281,218,value,&f12,TEXT,true);}
}
void menu_draw_dev_selector(unsigned count,unsigned scans,bool stereo){
    Surface s=bottom_surface();if(!s.pixels)return;
    char text[64];rect(s,5,5,290,65,PANEL);border(s,5,5,290,65,1,EDGE);
    label(s,13,11,"DEV ON  |  PICA / JIT",&f12,BRIGHT,false);
    snprintf(text,sizeof text,"Games: %u   Cover scans: %u   3D: %s",count,scans,stereo?"ON":"OFF");
    label(s,13,30,text,&f10,TEXT,false);
    label(s,13,49,"L + R + SELECT: OFF",&f10,TEXT,false);
}
void menu_draw_dev_game(const char *line1,const char *line2,const char *line3){
    Surface s=bottom_surface();if(!s.pixels)return;
    rect(s,0,210,320,30,PANEL);
    label(s,4,210,line1,&f10,BRIGHT,false);
    label(s,4,225,line3&&*line3?line3:line2,&f10,TEXT,false);
}
/* Compact controls keep a two-pixel glow inside the spacing budget. */
static void game_button(Surface s,unsigned id,const char *text,const MenuFont *font,bool active){
    UiRect r=menu_game_rect(id);int x=r.x,y=r.y,w=r.w,h=r.h;
    for(int i=2;i>0;i--)border(s,x-i,y-i,w+2*i,h+2*i,1,shade(EDGE,active?144:76));
    rect(s,x,y,w,h,PANEL);border(s,x,y,w,h,2,active?BRIGHT:EDGE);
    if(measure(text,font)>r.w-8)font=&f10;
    label(s,x+w/2,y+(h-font->height)/2,text,font,active?BRIGHT:TEXT,true);
}
void menu_draw_exit(const UiConfig *c){
    menu_set_language(c->english);
    Surface s=bottom_surface();if(!s.pixels)return;memset(s.pixels,0,320*240*2);
    panel(s,16,32,288,176,true);
    label(s,160,48,tr("¿Salir del juego?","Exit the game?"),&f15,BRIGHT,true);
    label(s,160,83,tr("Volverás al selector.","Return to game selector."),&f12,TEXT,true);
    label(s,160,104,tr("Se guardará la tarjeta de memoria.","Memory card will be saved."),&f12,TEXT,true);
    game_button(s,GAME_ACCEPT,tr("Aceptar","Accept"),&f15,false);
    game_button(s,GAME_CANCEL,tr("Cancelar","Cancel"),&f15,false);
}
void menu_draw_game(const UiConfig *c,unsigned slot,bool paused,bool swapped,int confirm,const char *status,double fps){
    menu_set_language(c->english);
    Surface s=bottom_surface();if(!s.pixels)return;memset(s.pixels,0,320*240*2);
    char n[3];snprintf(n,sizeof n,"%u",slot);
    game_button(s,GAME_PREV,"<",&f20,false);
    game_button(s,GAME_SLOT,n,&f20,true);
    game_button(s,GAME_NEXT,">",&f20,false);
    game_button(s,GAME_SAVE,tr("Guardar","Save"),&f13,false);
    game_button(s,GAME_LOAD,confirm==1?tr("¿Seguro?","Sure?"):tr("Cargar","Load"),&f13,confirm==1);
    game_button(s,GAME_PAUSE,paused?tr("Seguir","Resume"):tr("Pausa","Pause"),&f13,paused);
    game_button(s,GAME_SETTINGS,tr("Ajustes","Settings"),&f13,false);
    game_button(s,GAME_EXIT,"X",&f20,false);
    for(int x=5;x<315;x+=9)rect(s,x,89,5,2,EDGE);
    const char *names[]={"X","O","[]","^","START","L1","R1","L2","R2","SELECT"};
    unsigned l=7,r=8;
    for(unsigned i=0;i<10;i++){if(c->map[i]==7)l=i;if(c->map[i]==8)r=i;}
    if(swapped){if(l==5)l=7;else if(l==7)l=5;if(l==6)l=8;else if(l==8)l=6;if(r==5)r=7;else if(r==7)r=5;if(r==6)r=8;else if(r==8)r=6;}
    panel(s,5,100,137,107,false);panel(s,178,100,137,107,false);
    for(unsigned side=0;side<2;side++){
        const char *p=names[side?r:l];int x=(side?246:73)-(int)measure(p,&f15),y=153-f15.height;
        while(*p){const uint16_t *bits=f15.rows+glyph(utf8(&p),&f15)*f15.height;
            for(unsigned yy=0;yy<f15.height;yy++)for(unsigned xx=0;xx<f15.width;xx++)if(bits[yy]&(1u<<xx))rect(s,x+xx*2,y+yy*2,2,2,TEXT);
            x+=f15.width*2;
        }
    }
    panel(s,146,133,28,40,swapped);
    if(swapped)rect(s,148,135,24,36,TEXT);
    uint16_t arrow=swapped?PANEL:TEXT;
    rect(s,151,148,18,2,arrow);rect(s,151,157,18,2,arrow);
    for(int i=0;i<6;i++){pixel(s,169-i,149-i,arrow);pixel(s,169-i,149+i,arrow);pixel(s,151+i,158-i,arrow);pixel(s,151+i,158+i,arrow);}
    if(status&&*status)label(s,5,218,status,&f10,TEXT,false);
    menu_draw_fps(c->fps,fps);
}
