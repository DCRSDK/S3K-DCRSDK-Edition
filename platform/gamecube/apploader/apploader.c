/* Minimal open-source GameCube apploader for the S3K-C boot disc. Contains no Nintendo code.
 *
 * The IPL (BIOS, or Dolphin's HLE of it) copies this image from disc offset 0x2460 to 0x81200000 and calls
 * apploader_entry(), which hands back three functions:
 *   init(report)          once, before loading;
 *   main(&dst,&len,&off)  repeatedly: return 1 with a read request (len bytes from disc offset off to dst),
 *                         the IPL performs the DMA read and calls main again; return 0 when done;
 *   close()               returns the entry point of the loaded program.
 * Here: read the DOL offset from the disc header (0x420), read the DOL header, request every non-empty text/data
 * section, then bi2.bin, as the retail apploader does. BSS is cleared by libogc's crt0, so it is not touched here.
 *
 * bi2.bin (disc offset 0x440, 0x2000 bytes) goes to 0x817FDF80, and its address to 0x800000F4. The real IPL reads
 * the disc's region from there (bi2 + 0x18) as soon as main returns 0, and refuses the disc without it; Dolphin's
 * "Skip Main Menu" boot does no region check, which is why only IPL boots hung. (BS2's DVDLoader, ogamespec/gc-ipl;
 * the address is the retail apploader's, WiiBrew "Memory map".) */
#include <stdint.h>

#define BI2_ADDRESS 0x817FDF80u
#define BI2_POINTER ((volatile uint32_t *)0x800000F4u)
/* The file table (FST) too: after the apploader the IPL finds /opening.bnr with DVDConvertPathToEntrynum, which
 * searches the copy of the FST in memory at 0x80000038 (its maximum size at 0x8000003C), not the disc; without it
 * the banner is "missing" and the IPL waits for the lid. The retail apploader puts the FST at the top of memory,
 * here just below bi2. The FST offset, size and maximum size are the disc header's 0x424/0x428/0x42C. */
#define FST_POINTER ((volatile uint32_t *)0x80000038u)
#define FST_MAX     ((volatile uint32_t *)0x8000003Cu)
static uint32_t fst_address;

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

/* Write back and drop every data-cache line of a range. */
static void flush_range(uint32_t a,uint32_t n) {
    for (uint32_t p=a&~31u;p<a+n;p+=32u) __asm__ volatile("dcbf 0,%0"::"r"(p):"memory");
    __asm__ volatile("sync":::"memory");
}
static int next_read(void **dst,uint32_t *len,uint32_t *off) {
    if (stage==0) {                                   /* disc header bytes 0x420..0x43f: DOL offset first */
        *dst=boot_hdr;*len=32;*off=0x420;stage=1;return 1;
    }
    if (stage==1) {
        dol_off=rd32(boot_hdr);
        *dst=dol_hdr;*len=256;*off=dol_off;stage=2;section=0;return 1;
    }
    /* stage 2: sections 0..6 text, 7..17 data. Offsets at 0x00, addresses at 0x48, sizes at 0x90. */
    while (stage==2 && section<18) {
        int i=section++;
        uint32_t o=rd32(dol_hdr+0x00+i*4),a=rd32(dol_hdr+0x48+i*4),s=rd32(dol_hdr+0x90+i*4);
        if (!s || !a) continue;
        *dst=(void*)a;*len=(s+31u)&~31u;*off=dol_off+o;   /* DVD DMA wants 32-byte lengths */
        return 1;
    }
    if (stage==2) {                                     /* stage 3: bi2.bin, for the IPL's region check */
        stage=3;
        *dst=(void*)BI2_ADDRESS;*len=0x2000;*off=0x440;
        return 1;
    }
    if (stage==3) {                                     /* stage 4: the FST, for the IPL's banner lookup */
        uint32_t fst_off=rd32(boot_hdr+4),fst_size=rd32(boot_hdr+8),fst_max=rd32(boot_hdr+12);
        stage=4;
        if (fst_max<fst_size) fst_max=fst_size;
        fst_address=(BI2_ADDRESS-((fst_max+31u)&~31u))&~31u;
        if (fst_size) {*dst=(void*)fst_address;*len=(fst_size+31u)&~31u;*off=fst_off;return 1;}
    }
    /* What the IPL and the OS read once this returns 0 (as the retail apploader leaves them). */
    *BI2_POINTER=BI2_ADDRESS;
    *FST_POINTER=fst_address;
    *FST_MAX=rd32(boot_hdr+12)<rd32(boot_hdr+8)?rd32(boot_hdr+8):rd32(boot_hdr+12);
    flush_range(0x80000020u,0x20u);flush_range(0x800000E0u,0x20u);   /* the program starts by discarding the cache */
    /* Not 0x80000034 (arena high): libogc takes a non-zero value there as the top of its heap, and with Dolphin's
     * "Skip Main Menu" boot (where nothing rewrites it after the apploader) that crashed the program at start-up. */
    return 0;
}
/* Disc reads go straight to memory, behind the data cache. Any modified line still cached over the target would be
 * written back later, on top of what was read: the boot code keeps its three function pointers at 0x80003100, where
 * the program starts, so without this its first instructions were overwritten and the screen stayed black (seen in
 * Dolphin with Enable Write-Back Cache; a console has the same cache). So flush the target before each read. */
static int app_main(void **dst,uint32_t *len,uint32_t *off) {
    int more=next_read(dst,len,off);
    if (more) flush_range((uint32_t)*dst,*len);
    return more;
}

static void *app_close(void) {
    /* The sections arrived by DMA: drop stale instruction-cache lines over every text section. No dcbst here: the
     * data cache holds nothing newer than memory for them, only possibly something older. */
    for (int i=0;i<7;i++) {
        uint32_t a=rd32(dol_hdr+0x48+i*4),s=rd32(dol_hdr+0x90+i*4);
        if (!s || !a) continue;
        for (uint32_t p=a&~31u;p<a+s;p+=32u) __asm__ volatile("icbi 0,%0"::"r"(p):"memory");
    }
    __asm__ volatile("sync\n\tisync":::"memory");
    return (void*)rd32(dol_hdr+0xE0);
}

__attribute__((section(".text.entry")))
void apploader_entry(init_fn *init,main_fn *main_out,close_fn *close_out) {
    stage=0;section=0;dol_off=0;fst_address=0;
    *init=app_init;*main_out=app_main;*close_out=app_close;
}
