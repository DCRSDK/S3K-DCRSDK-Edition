#include "s3k.h"
#include "s3k_rom_symbols.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */
#include <string.h>
#define RAM(m,s) ((m)->ram+((s)&65535u))

S3kResult s3k_title_flip_buffer(S3kVdp *v) {
    if (!v || !v->memory) return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;uint8_t *delay=RAM(m,S3K_RAM_TITLE_DELAY);
#if S3K_TONGARA_EXTRAS
    if (*delay) { cpu_time(12,10,16,16);(*delay)--;return S3K_OK; }          /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s, subq.b, rts */
#else
    if (*delay) { (*delay)--;return S3K_OK; }
#endif
    *delay=3;
    unsigned frame=s3k_be16(RAM(m,S3K_RAM_TITLE_FRAME));
    cpu_time(12,8,16,16,frame>=12?10:8);                                      /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s, move.b, cmpi.w, bhs.s */
    if (frame<12) cpu_time(16);                                               /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(8,8,4);                                                          /* TONGARA-EXTRAS: 68000 time: lea, lea, moveq */
    for (unsigned i=1;i<(frame>=12?32u:16u);i++) cpu_time(20,10);             /* TONGARA-EXTRAS: 68000 time: the palette copy */
    cpu_time(20,14);                                                          /* TONGARA-EXTRAS: 68000 time: its last pass */
    memcpy(RAM(m,S3K_RAM_NORMAL_PALETTE),RAM(m,S3K_RAM_TARGET_PALETTE),frame>=12?128:64);
#if S3K_TONGARA_EXTRAS && DCRSDK_TITLE_BACK
    dcrsdk_title_back_whiten(0);                                              /* TONGARA-EXTRAS: the B label: the flash to white is over */
#endif
    uint16_t b=0x8407,a=0x8230;
    if (frame<12) {
        uint8_t *buffer=RAM(m,S3K_RAM_TITLE_BUFFER);*buffer^=255;
        cpu_time(20,12,*buffer?8:10);                                         /* TONGARA-EXTRAS: 68000 time: eori.b, tst.b, beq.s */
        if (*buffer) b=0x8406;
        else a=0x8238;
    }
    cpu_time(20,20,16);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, move.w, rts */
    S3kResult e=s3k_vdp_control_write(v,b);
    return e==S3K_OK?s3k_vdp_control_write(v,a):e;
}
S3kResult s3k_title_load_frame(S3kVdp *v,uint16_t frame) {
    if (!v || !v->memory || frame>12) return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;const uint8_t *entry,*source;
    S3kResult e=s3k_rom_slice(&m->rom,S3K_ROM_TITLE_FRAMES+frame*12,12,&entry);
    if (e!=S3K_OK) return e;
    cpu_time(4,4,4,4,4,4,12,12,8,12,8,frame==7?10:8);                               /* TONGARA-EXTRAS: 68000 time: TitleSonic_LoadFrame: move.w, add.w, add.w, move.w, add.w, add.w, lea, lea, move.w, move.l, cmpi.w, beq.s */
    if (frame!=7) cpu_time(frame<7?10:8);                                           /* TONGARA-EXTRAS: 68000 time: bcs.s */
    uint32_t art=s3k_be32(entry)&0xffffffu,palette=s3k_be32(entry+4),map=s3k_be32(entry+8);
    size_t used,bytes;uint16_t words=0x2c60;
    if (frame>7) {
        e=s3k_rom_slice(&m->rom,art,m->rom.size-art,&source);if (e!=S3K_OK) return e;
        cpu_time(16,4,12,18);                                                       /* TONGARA-EXTRAS: 68000 time: andi.l, movea.l, lea, bsr.w Kos_Decomp */
        e=s3k_kosinski(source,m->rom.size-art,m->ram,0x8000,&used,&bytes);
        if (e!=S3K_OK) return e;
        cpu_time(4,8);                                                              /* TONGARA-EXTRAS: 68000 time: move.w, lsr.w */
        words=(uint16_t)((uint16_t)bytes>>1);
    }
    int buffer=*RAM(m,S3K_RAM_TITLE_BUFFER)!=0;
    if (frame>=7) {
        cpu_time(12,8,12,buffer?8:10);                                              /* TONGARA-EXTRAS: 68000 time: move.l, move.w, tst.b, beq.s */
        if (buffer) cpu_time(8);                                                    /* TONGARA-EXTRAS: 68000 time: move.w */
        cpu_time(16,20);                                                            /* TONGARA-EXTRAS: 68000 time: andi.l, jsr Add_To_DMA_Queue */
        int queued;e=s3k_dma_queue_add(m,0xff0000,buffer?0x6000:0,words,&queued);
        if (e!=S3K_OK) return e;
    }
    cpu_time(12,8,4);                                                               /* TONGARA-EXTRAS: 68000 time: movea.l, lea, moveq */
    for (unsigned i=0;i<16u;i++) cpu_time(20,i<15u?10:14);                          /* TONGARA-EXTRAS: 68000 time: move.l, dbf */
    cpu_time(12,buffer?10:8,8,12,8);                                                /* TONGARA-EXTRAS: 68000 time: tst.b, bne.s, lea, movea.l, move.w */
    if (buffer) cpu_time(8,frame>=7?10:8);                                          /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (buffer && frame<7) cpu_time(8);                                             /* TONGARA-EXTRAS: 68000 time: move.w */
    cpu_time(18);                                                                   /* TONGARA-EXTRAS: 68000 time: bsr.w Eni_Decomp */
    e=s3k_rom_slice(&m->rom,palette,64,&source);if (e!=S3K_OK) return e;
    memcpy(RAM(m,S3K_RAM_TARGET_PALETTE),source,64);
    e=s3k_rom_slice(&m->rom,map,m->rom.size-map,&source);if (e!=S3K_OK) return e;
    e=s3k_enigma(source,m->rom.size-map,buffer && frame>=7?0x300:0,
                  m->ram+0x8000,0x4000,&used,&bytes);
    if (e!=S3K_OK) return e;
    cpu_time(8,frame>=7?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: cmpi.w, bhs.s */
    if (frame<7) cpu_time(12,*RAM(m,S3K_RAM_GRAPHICS_FLAGS)&128u?10:8);             /* TONGARA-EXTRAS: 68000 time: tst.b, bmi.s */
    if (frame<7 && !(*RAM(m,S3K_RAM_GRAPHICS_FLAGS)&128u)) cpu_time(4,16);          /* TONGARA-EXTRAS: 68000 time: moveq, move.l */
    if (frame<7 && !(*RAM(m,S3K_RAM_GRAPHICS_FLAGS)&128u)) memset(m->ram+0x83ac,0,4);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move #$2700,sr */
    cpu_mask(1);                                                                    /* TONGARA-EXTRAS: interrupts masked (the V-int waits, taken at the next Wait_VSync) */
    cpu_time(8,12,4,4,20);                                                          /* TONGARA-EXTRAS: 68000 time: lea, move.l, moveq, moveq, jsr Plane_Map_To_VRAM */
    /* Original masks interrupts during the map upload. Host scheduling must
     * treat this synchronous call as atomic with respect to vblank events. */
    e=s3k_plane_map_to_vram(v,m->ram+0x8000,bytes,buffer?0x60000003:0x40000003,39,27,&used);
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: move #$2300,sr */
    cpu_mask(0);                                                                    /* TONGARA-EXTRAS: interrupts unmasked */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return e;
}
S3kResult s3k_title_iterate(S3kVdp *v) {
    if (!v || !v->memory) return S3K_BAD_ARGUMENT;
    S3kMemory *m=v->memory;
    cpu_time(16,*RAM(m,S3K_RAM_TITLE_DELAY)!=1?10:8);                               /* TONGARA-EXTRAS: 68000 time: Iterate_TitleSonicFrame: cmpi.b, bne.s */
    if (*RAM(m,S3K_RAM_TITLE_DELAY)!=1) cpu_time(16);                               /* TONGARA-EXTRAS: 68000 time: rts */
    if (*RAM(m,S3K_RAM_TITLE_DELAY)!=1) return S3K_OK;
    uint16_t frame=s3k_be16(RAM(m,S3K_RAM_TITLE_FRAME));
    if (frame>=12) return S3K_BAD_ARGUMENT;
    const uint8_t *p;S3kResult e=s3k_rom_slice(&m->rom,S3K_ROM_SONIC_FRAME_INDEX+frame,1,&p);
    if (e!=S3K_OK) return e;
    cpu_time(12,14,4,*p&128u?10:8);                                                 /* TONGARA-EXTRAS: 68000 time: move.w, move.b, ext.w, bmi.s */
    if (*p&128u) cpu_time(16,16,16);                                                /* TONGARA-EXTRAS: 68000 time: move.w, move.b, rts */
    else cpu_time(18);                                                              /* TONGARA-EXTRAS: 68000 time: bsr.w TitleSonic_LoadFrame */
    if (*p&128u) {
        s3k_put16(RAM(m,S3K_RAM_TITLE_FRAME),12);*RAM(m,S3K_RAM_TITLE_DELAY)=3;
        return S3K_OK;
    }
    e=s3k_title_load_frame(v,*p);
    cpu_time(16,16);                                                                /* TONGARA-EXTRAS: 68000 time: addq.w, rts */
    if (e==S3K_OK) s3k_put16(RAM(m,S3K_RAM_TITLE_FRAME),(uint16_t)(frame+1));
    return e;
}
