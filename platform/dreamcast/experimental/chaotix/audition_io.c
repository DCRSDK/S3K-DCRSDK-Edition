#include <kos.h>
#include <malloc.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <stdint.h>
#include "audition_io.h"
#include "runtime.h"
extern dbgio_handler_t dbgio_fb;
static uint64_t began,previous;
extern const unsigned char sonic_bank_data[];
extern const unsigned sonic_bank_bytes;
void s3k_audition_console(void) {
    const char *serial=dbgio_dev_get();
    dbgio_dev_select("fb");
    if(serial && strcmp(serial,"fb")) dbgio_dev_select(serial);
    else dbgio_dev_select("scif");
    began=previous=timer_us_gettime64();
}
void s3k_audition_log(const char *format,...) {
    char text[512];va_list args;va_start(args,format);
    vsnprintf(text,sizeof text,format,args);va_end(args);
    /* Keep SDK/transport printf on serial, so redream.log remains useful.
     * The framebuffer handler was initialized once above; do not reselect it
     * for each line, which would reset its cursor and global debug device. */
    dbgio_printf("%s",text);
    dbgio_fb.write_buffer((const uint8_t *)text,(int)strlen(text),0);
}
void s3k_audition_stage(const char *stage) {
    uint64_t now=timer_us_gettime64();
    s3k_audition_log("AICA boot: %s +%lu ms (%lu total)\n",stage,
        (unsigned long)((now-previous)/1000),(unsigned long)((now-began)/1000));
    previous=now;
}
bool s3k_audition_read(const char *path,void *destination,size_t bytes) {
    file_t fd=fs_open(path,O_RDONLY);
    if(fd==FILEHND_INVALID) {s3k_audition_log("Open failed: %s\n",path);return false;}
    ssize_t size=fs_total(fd);
    if(size<0 || (size_t)size!=bytes || ((uintptr_t)destination&31)) {
        s3k_audition_log("Invalid size/alignment: %s (%ld, expected %lu)\n",path,
            (long)size,(unsigned long)bytes);fs_close(fd);return false;
    }
    size_t done=0;unsigned reads=0;uint64_t start=timer_us_gettime64();
    while(done<bytes) {
        size_t count=bytes-done;if(count>128*1024) count=128*1024;
        ssize_t got=fs_read(fd,(uint8_t *)destination+done,count);reads++;
        if(got<=0 || (size_t)got>count) break;
        done+=(size_t)got;
        /* Normal ISO reads return the whole request. An unexpected short
         * read would make the next destination unaligned; fail explicitly. */
        if(done<bytes && (done&31)) break;
    }
    fs_close(fd);
    s3k_audition_log("AICA read: %s %lu/%lu bytes, %u reads, %lu ms\n",path,
        (unsigned long)done,(unsigned long)bytes,reads,
        (unsigned long)((timer_us_gettime64()-start)/1000));
    return done==bytes;
}
FILE *s3k_audition_bank_open(void) {
    s3k_audition_log("AICA bank: %u embedded bytes; no disc lookup\n",sonic_bank_bytes);
    FILE *file=fmemopen((void *)sonic_bank_data,sonic_bank_bytes,"rb");
    if(!file)s3k_audition_log("ERROR: embedded bank memory stream failed\n");
    else s3k_audition_stage("embedded bank memory stream ready");
    return file;
}
void s3k_audition_bank_close(FILE *file) {
    fclose(file);
    s3k_audition_stage("bank memory stream released");
}
