#include <assert.h>
#include <stdlib.h>
#include <unistd.h>
#include "save_io.h"
int main(void){
    char dir[]="/tmp/bunuelo-save-test-XXXXXX";assert(mkdtemp(dir));
    char card[512],path[3][512],bak[1600],legacy[512];
    snprintf(card,sizeof card,"%s/game.srm",dir);
    snprintf(legacy,sizeof legacy,"%s/legacy.srm",dir);
    uint8_t a[131072]={ 'M','C' },b[131072];
    assert(save_write_atomic(legacy,NULL,0,a,sizeof a));assert(!save_asset_exists(card));
    assert(save_read_exact(legacy,b,sizeof b));assert(save_write_atomic(card,NULL,0,b,sizeof b));
    a[12000]=99;assert(save_write_atomic(card,NULL,0,a,sizeof a));assert(save_read_exact(card,b,sizeof b)&&b[12000]==99);
    assert(save_read_exact(legacy,b,sizeof b)&&b[12000]==0); // old data untouched
    CardPersist cp={7,false};
    assert(card_needs_write(&cp,7)); // new card or loaded backup
    card_persist_result(&cp,7,true);assert(!card_needs_write(&cp,7));
    assert(card_needs_write(&cp,8));card_persist_result(&cp,8,false);
    assert(card_needs_write(&cp,8));card_persist_result(&cp,8,true);
    assert(!card_needs_write(&cp,8));cp.primary=false; // state load
    assert(card_needs_write(&cp,8));
    unsigned char state[1024],out[1024];
    for(unsigned i=0;i<3;i++){assert(save_state_path(path[i],sizeof path[i],card,i+1));memset(state,i+1,sizeof state);assert(save_state_write(path[i],state,sizeof state));}
    for(unsigned i=0;i<3;i++){assert(save_state_read_backup(path[i],out,sizeof out));for(unsigned j=0;j<sizeof out;j++)assert(out[j]==i+1);}
    memset(state,4,sizeof state);assert(save_state_write(path[1],state,sizeof state));assert(save_state_read_backup(path[1],out,sizeof out)&&out[0]==4);
    FILE *f=fopen(path[1],"wb");assert(f);fputs("bad",f);fclose(f);
    assert(save_state_read_backup(path[1],out,sizeof out)&&out[0]==2);
    assert(save_state_read_backup(path[0],out,sizeof out)&&out[0]==1);
    assert(save_state_read_backup(path[2],out,sizeof out)&&out[0]==3);
    assert(!save_state_path(bak,sizeof bak,card,0));
    for(int i=0;i<3;i++){remove(path[i]);snprintf(bak,sizeof bak,"%s.bak",path[i]);remove(bak);}
    remove(card);snprintf(bak,sizeof bak,"%s.bak",card);remove(bak);remove(legacy);rmdir(dir);
    puts("Three independent state slots, overwrite/CRC fallback, legacy preserved, card persistence PASS");
}
