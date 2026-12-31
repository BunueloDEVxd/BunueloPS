#include <assert.h>
#include <stdio.h>
#include "ui_config.h"
#include "cover_lookup.h"
int main(void){
    UiConfig c=ui_defaults();assert(ui_valid(&c));
    ui_assign(&c,0,1);assert(c.map[0]==1&&c.map[1]==0&&ui_valid(&c));
    c.frameskip=3;c.volume=40;c.english=1;c.mute=1;
    assert(ui_save("/tmp/bunuelo-ui-test.ini",&c));
    UiConfig d=ui_load("/tmp/bunuelo-ui-test.ini");assert(!memcmp(&c,&d,sizeof c));
    FILE *f=fopen("/tmp/bunuelo-ui-test.ini","w");fputs("bad",f);fclose(f);d=ui_load("/tmp/bunuelo-ui-test.ini");assert(d.volume==100&&d.frameskip==2);
    remove("/tmp/bunuelo-ui-test.ini");remove("/tmp/bunuelo-ui-test.ini.bak");
    assert(cover_match("Castlevania (USA).cue","Castlevania (USA).png",true));
    assert(cover_match("Castlevania (USA).cue","Castlevania (USA).cue.jpeg",true));
    assert(cover_match("Castlevania (USA).cue","castlevania.JPG",false));
    assert(!cover_match("Dino Crisis.cue","Castlevania.png",false));
    assert(!cover_match("Castlevania II.cue","Castlevania.png",false));
    puts("config roundtrip, invalid config, remapping and cover identities PASS");
}
