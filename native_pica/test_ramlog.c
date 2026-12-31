#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../source/core.h"
int main(void){
    char mem[4096],text[8192];
    core_log=tmpfile();assert(core_log);
    core_note("boot\n");
    core_log_defer(true);
    core_log_capture_begin(mem,sizeof mem);
    long boot=ftell(core_log);assert(boot==5);
    for(unsigned i=0;i<1000;i++)core_note("line %04u\n",i);
    assert(core_log_flush()==0);
    assert(ftell(core_log)==boot); // no SD/FILE writes even on overflow
    core_log_defer(false);
    core_note("done\n");
    rewind(core_log);
    size_t n=fread(text,1,sizeof text-1,core_log);text[n]=0;
    assert(strncmp(text,"boot\n",5)==0);
    assert(strstr(text,"rotations; older gameplay lines omitted"));
    assert(strstr(text,"line 0999\ndone\n"));
    assert(!strstr(text,"line 0000"));
    fclose(core_log);core_log=NULL;
    puts("RAM log: no in-game file writes, bounded rotation, newest lines and exit PASS");
}
