/* Minimal open-source GameCube apploader for the S3K-C boot disc. Contains no Nintendo code.
 *
 * The IPL (BIOS, or Dolphin's HLE of it) copies this image from disc offset 0x2460 to 0x81200000 and calls
 * apploader_entry(), which hands back three functions:
 *   init(report)          once, before loading;
 *   main(&dst,&len,&off)  repeatedly: return 1 with a read request (len bytes from disc offset off to dst),
 *                         the IPL performs the DMA read and calls main again; return 0 when done;
 *   close()               returns the entry point of the loaded program.
 * Here: read the DOL offset from the disc header (0x420), read the DOL header, then request every
 * non-empty text/data section. BSS is cleared by libogc's crt0, so it is not touched here. */
#include <stdint.h>

typedef void (*report_fn)(const char *fmt,...);
typedef void (*init_fn)(report_fn);
typedef int  (*main_fn)(void **dst,uint32_t *len,uint32_t *off);
typedef void *(*close_fn)(void);

/* All state is assigned in apploader_entry: the IPL does not clear BSS for us. */
static uint8_t boot_hdr[32] __attribute__((aligned(32)));
static uint8_t dol_hdr[256] __attribute__((aligned(32)));
static uint32_t dol_off;static int stage;static int section;

static inline uint32_t rd32(const uint8_t *p) {return (uint32_t)p[0]<<24|(uint32_t)p[1]<<16|(uint32_t)p[2]<<8|p[3];}

static void app_init(report_fn report) {(void)report;}

static int app_main(void **dst,uint32_t *len,uint32_t *off) {
    if (stage==0) {                                   /* disc header bytes 0x420..0x43f: DOL offset first */
        *dst=boot_hdr;*len=32;*off=0x420;stage=1;return 1;
    }
    if (stage==1) {
        dol_off=rd32(boot_hdr);
        *dst=dol_hdr;*len=256;*off=dol_off;stage=2;section=0;return 1;
    }
    /* stage 2: sections 0..6 text, 7..17 data. Offsets at 0x00, addresses at 0x48, sizes at 0x90. */
    while (section<18) {
        int i=section++;
        uint32_t o=rd32(dol_hdr+0x00+i*4),a=rd32(dol_hdr+0x48+i*4),s=rd32(dol_hdr+0x90+i*4);
        if (!s || !a) continue;
        *dst=(void*)a;*len=(s+31u)&~31u;*off=dol_off+o;   /* DVD DMA wants 32-byte lengths */
        return 1;
    }
    return 0;
}

static void *app_close(void) {
    /* The sections arrived by DMA: drop stale instruction-cache lines over every text section. */
    for (int i=0;i<7;i++) {
        uint32_t a=rd32(dol_hdr+0x48+i*4),s=rd32(dol_hdr+0x90+i*4);
        if (!s || !a) continue;
        for (uint32_t p=a&~31u;p<a+s;p+=32u) __asm__ volatile("dcbst 0,%0\n\tsync\n\ticbi 0,%0"::"r"(p):"memory");
    }
    __asm__ volatile("sync\n\tisync":::"memory");
    return (void*)rd32(dol_hdr+0xE0);
}

__attribute__((section(".text.entry")))
void apploader_entry(init_fn *init,main_fn *main_out,close_fn *close_out) {
    stage=0;section=0;dol_off=0;
    *init=app_init;*main_out=app_main;*close_out=app_close;
}
