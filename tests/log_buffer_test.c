/* SPDX-License-Identifier: GPL-2.0-or-later */
#define _POSIX_C_SOURCE 200809L
#include "core.h"
#include <assert.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
static off_t size_on_disk(FILE *f) {
    struct stat info;
    assert(fstat(fileno(f), &info)==0);
    return info.st_size;
}
int main(void) {
    char buffer[16384], line[32];
    core_log=tmpfile();
    assert(core_log&&setvbuf(core_log,buffer,_IOFBF,sizeof buffer)==0);
    core_note("boot\n");
    assert(size_on_disk(core_log)==5);
    core_log_defer(true);
    core_note("one\n");
    core_note("two\n");
    assert(size_on_disk(core_log)==5);
    assert(core_log_flush()==0);
    assert(size_on_disk(core_log)==13);
    core_note("end\n");
    assert(size_on_disk(core_log)==13);
    core_log_defer(false);
    assert(size_on_disk(core_log)==17);
    rewind(core_log);
    assert(fread(line,1,17,core_log)==17);
    assert(memcmp(line,"boot\none\ntwo\nend\n",17)==0);
    fclose(core_log);core_log=NULL;
    // Approximate multiple minutes of reports without any gameplay flush.
    static char big_buffer[256*1024];
    char report[2048];
    memset(report,'R',sizeof report-1);
    report[sizeof report-1]=0;
    core_log=tmpfile();
    assert(core_log&&setvbuf(core_log,big_buffer,_IOFBF,sizeof big_buffer)==0);
    core_note("boot\n");
    core_log_defer(true);
    for(int i=0;i<80;i++){
        core_note("%s\n",report);
        assert(size_on_disk(core_log)==5);
    }
    core_log_defer(false);
    assert(size_on_disk(core_log)==5+80*(off_t)sizeof report);
    fclose(core_log);core_log=NULL;
    puts("Large RAM log: 160 KiB retained until exit flush");
    puts("Log batching: boot flush, deferred writes, report flush and final flush OK");
    return 0;
}
