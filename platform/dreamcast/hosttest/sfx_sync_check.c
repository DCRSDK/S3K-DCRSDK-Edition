#include <assert.h>
#include <stdint.h>
#include <stdio.h>
#include <stddef.h>
#include <dc/sound/aica_comm.h>
static unsigned size,head,tails[8],count,index;
static uint64_t clock_us;
uint64_t timer_us_gettime64(void){return clock_us;}
void thd_sleep(int ms){clock_us+=(unsigned)ms*1000;}
unsigned g2_read_32(uintptr_t address) {
    switch(address-0x10000u) {
        case offsetof(aica_queue_t,size):return size;
        case offsetof(aica_queue_t,head):return head;
        case offsetof(aica_queue_t,tail):return tails[index<count?index++:count-1];
    }
    assert(0);return 0;
}
int s3k_sfx_drain(void);
int main(void) {
    size=1024;head=100;tails[0]=900;tails[1]=960;tails[2]=64;tails[3]=128;count=4;index=0;
    assert(s3k_sfx_drain()&&index==4); /* Wrapped queue; tail passed captured head. */
    head=512;tails[0]=0;count=1;index=0;clock_us=0;
    assert(!s3k_sfx_drain()&&clock_us==250000); /* Preserve old bank on a stalled ARM. */
    head=tails[0]=512;index=0;assert(s3k_sfx_drain());
    size=0;assert(!s3k_sfx_drain());
    puts("SFX fence: queue wrap, passed target, timeout and empty/invalid queues OK");
}
