/* Wait for already queued STOP packets, without stopping the music firmware.
 * The installed KOS ARM publishes tail only after processing each packet. */
#include <kos.h>
#include <dc/spu.h>
#include <dc/g2bus.h>
#include <dc/sound/aica_comm.h>
#include <stddef.h>
int s3k_sfx_drain(void) {
    /* KOS kernel/arch/dreamcast/sound/arm/aica_cmd_iface.h */
    uintptr_t q=SPU_RAM_UNCACHED_BASE+0x10000u;
    unsigned size=g2_read_32(q+offsetof(aica_queue_t,size));
    if(!size)return 0;
    unsigned tail=g2_read_32(q+offsetof(aica_queue_t,tail));
    unsigned head=g2_read_32(q+offsetof(aica_queue_t,head));
    if(tail>=size||head>=size)return 0;
    unsigned remaining=(head+size-tail)%size;
    uint64_t until=timer_us_gettime64()+250000;
    while(remaining) {
        unsigned next=g2_read_32(q+offsetof(aica_queue_t,tail));
        if(next>=size)return 0;
        unsigned consumed=(next+size-tail)%size;
        if(consumed>=remaining)return 1;
        remaining-=consumed;tail=next;
        if(timer_us_gettime64()>=until)return 0;
        thd_sleep(1);
    }
    return 1;
}
