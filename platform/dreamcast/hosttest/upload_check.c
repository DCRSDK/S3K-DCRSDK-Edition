#include "../pvr_upload.h"
#include <assert.h>
#include <stdio.h>
#include <string.h>
static uint8_t source[262144],actual[262144],expected[262144];
static unsigned calls;
static void copy(void *unused,size_t offset,size_t bytes) {
    (void)unused;assert(!(offset%32)&&!(bytes%32)&&offset+bytes<=sizeof actual);
    memcpy(actual+offset,source+offset,bytes);calls++;
}
int main(void) {
    uint16_t list[8192];uint32_t random=17;
    for(unsigned i=0;i<sizeof source;i++)source[i]=(uint8_t)(i*13u+(i>>8));
    for(unsigned test=0;test<2000;test++) {
        memset(actual,0x55,sizeof actual);memset(expected,0x55,sizeof expected);calls=0;
        unsigned n=test%8193;
        for(unsigned i=0;i<n;i++) {
            random=random*1664525u+1013904223u;list[i]=(uint16_t)((random>>8)%8192);
            memcpy(expected+(size_t)list[i]*32,source+(size_t)list[i]*32,32);
        }
        s3k_pvr_transfer_chunks(NULL,copy,list,n,0,sizeof actual);
        assert(!memcmp(actual,expected,sizeof actual));assert(calls<=n);
    }
    for(unsigned i=0;i<8192;i++)list[i]=(uint16_t)(8191-i);
    calls=0;s3k_pvr_transfer_chunks(NULL,copy,list,8192,0,sizeof actual);
    assert(calls==1&&!memcmp(actual,source,sizeof actual));
    puts("PVR upload: 2000 dirty-list cases match; reversed full texture collapses 8192 transfers to one");
}
