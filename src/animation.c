#include "s3k.h"
#include "dcrsdk_extras.h"
/* Animate_RawGetFaster: decrement sequence delay, then count zero-delay loops. */
S3kResult s3k_animate_raw_get_faster(S3kMemory *m,uint32_t *object,uint16_t *counter,S3kObjectRoutineCall call,void *user,int *changed) {
    if (!m || !object || !counter || !changed || (*object&0xffffffu)<0xff0000u || (*object&65535u)>65536u-74u) return S3K_BAD_ARGUMENT;
    uint8_t *b=m->ram+(*object&65535u);uint32_t table=s3k_be32(b+0x30);S3kResult result;
    cpu_time(16,20,(b[0x38]&32u)?10:8);                                             /* TONGARA-EXTRAS: 68000 time: Animate_RawGetFaster: movea.l, bset, bne.s */
    if (!(b[0x38]&32u)) cpu_time(16,16);                                            /* TONGARA-EXTRAS: 68000 time: move.b, clr.b */
    if (!(b[0x38]&32u)) {
        b[0x38]|=32u;result=s3k_read8(m,table,b+0x2e);if (result!=S3K_OK) return result;b[0x2f]=0;
    }
    b[0x24]=(uint8_t)(b[0x24]-1u);*changed=0;
    cpu_time(16,(b[0x24]&128u)?8:10);                                               /* TONGARA-EXTRAS: 68000 time: loc_84714: subq.b, bpl.s */
    if (!(b[0x24]&128u)) cpu_time(4,16);                                            /* TONGARA-EXTRAS: 68000 time: moveq, rts */
    if (!(b[0x24]&128u)) return S3K_OK;
    uint8_t delay=b[0x2e],index=(uint8_t)(b[0x23]+1u),frame;
    result=s3k_read8(m,table+2u+index,&frame);if (result!=S3K_OK) return result;
    cpu_time(12,4,12,4,14,(frame&128u)?8:10);                                       /* TONGARA-EXTRAS: 68000 time: move.b, moveq, move.b, addq.b, move.b, bpl.s */
    if (frame&128u) {
        cpu_time(4,12,4,delay?8:10);                                                /* TONGARA-EXTRAS: 68000 time: moveq, move.b, tst.b, beq.s */
        index=0;result=s3k_read8(m,table+2u,&frame);if (result!=S3K_OK) return result;
        if (!delay) {
            b[0x23]=index;b[0x22]=frame;b[0x24]=delay;b[0x2f]=(uint8_t)(b[0x2f]+1u);uint8_t loops;
            result=s3k_read8(m,table+1u,&loops);if (result!=S3K_OK) return result;
            cpu_time(12,12,12,12,4,12,12,b[0x2f]>=loops?8:10);                      /* TONGARA-EXTRAS: 68000 time: loc_84750: move.b to cmp.b, blo.s */
            if (b[0x2f]>=loops) {
                cpu_time(20,16,16,16);                                              /* TONGARA-EXTRAS: 68000 time: bclr, clr.b, movea.l, jsr (a2) */
                b[0x38]&=223u;b[0x2f]=0;uint32_t target=s3k_be32(b+0x34);
                if (!call) return S3K_UNMAPPED;
                result=call(user,m,target,object,counter);if (result!=S3K_OK) return result;
            }
            cpu_time(4,16);                                                         /* TONGARA-EXTRAS: 68000 time: loc_8477C: moveq, rts */
            *changed=-1;return S3K_OK;
        }
        cpu_time(4,12);                                                             /* TONGARA-EXTRAS: 68000 time: subq.b, move.b */
        delay=(uint8_t)(delay-1u);b[0x2e]=delay;
    }
    cpu_time(12,12,12,4,16);                                                        /* TONGARA-EXTRAS: 68000 time: loc_8473C: move.b, move.b, move.b, moveq, rts */
    b[0x23]=index;b[0x22]=frame;b[0x24]=delay;*changed=1;return S3K_OK;
}
static S3kResult read(const S3kRom *rom,uint32_t address,uint8_t *value) {
    const uint8_t *p;S3kResult e=s3k_rom_slice(rom,address,1,&p);
    if (e==S3K_OK) *value=*p;
    return e;
}
static S3kResult animate_sprite(const S3kRom *rom,S3kObject *o,uint32_t table,int irregular,uint16_t *temporary) {
    if (!rom || !o) return S3K_BAD_ARGUMENT;
    uint8_t *b=o->bytes;
    cpu_time(4,12,12,b[0x20]!=b[0x21]?8:10);                                        /* TONGARA-EXTRAS: 68000 time: moveq, move.b, cmp.b, beq.s */
    if (b[0x20]!=b[0x21]) cpu_time(12,16,16);                                       /* TONGARA-EXTRAS: 68000 time: move.b, clr.b, clr.b */
    if (b[0x20]!=b[0x21]) { b[0x21]=b[0x20];b[0x23]=b[0x24]=0; }
    unsigned timer=b[0x24];b[0x24]=(uint8_t)(timer-1);
    cpu_time(16,timer?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: subq.b, bcc.s */
    if (timer) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: rts */
    if (timer) return S3K_OK;
    const uint8_t *p;S3kResult e=s3k_rom_slice(rom,table+2u*b[0x20],2,&p);
    if (e!=S3K_OK) return e;
    uint32_t base=table+(uint32_t)s3k_signed16(s3k_be16(p));
    unsigned index=irregular?2u*b[0x23]:b[0x23];uint8_t value,back;
    if (temporary) *temporary=(uint16_t)index;
    if (!irregular) { e=read(rom,base,&b[0x24]);if (e!=S3K_OK) return e; }
    if (irregular) cpu_time(4,18,4,12,4,14);                                        /* TONGARA-EXTRAS: 68000 time: add.w, adda.w, moveq, move.b, add.w, move.b */
    else cpu_time(4,18,16,4,12,14);                                                 /* TONGARA-EXTRAS: 68000 time: add.w, adda.w, move.b, moveq, move.b, move.b */
    e=read(rom,base+index+(irregular?0:1),&value);if (e!=S3K_OK) return e;
    cpu_time(value&128u?10:8);                                                      /* TONGARA-EXTRAS: 68000 time: bmi.s */
    if (value&128u) {
        if (value==0xffu) cpu_time(4,8);                                            /* TONGARA-EXTRAS: 68000 time: addq.b, bne.s */
        if (value==0xffu && irregular) cpu_time(4,12,8,10);                         /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.b, bra.s */
        if (value==0xffu && !irregular) cpu_time(16,12,10);                         /* TONGARA-EXTRAS: 68000 time: move.b, move.b, bra.s */
        if (value<0xffu) cpu_time(4,10);                                            /* TONGARA-EXTRAS: 68000 time: addq.b, bne.s */
        if (value==0xfeu) cpu_time(4,8,14,16);                                      /* TONGARA-EXTRAS: 68000 time: addq.b, bne.s, move.b, sub.b */
        if (value==0xfeu && irregular) cpu_time(4);                                 /* TONGARA-EXTRAS: 68000 time: add.w */
        if (value==0xfeu) cpu_time(4,14,10);                                        /* TONGARA-EXTRAS: 68000 time: sub.b, move.b, bra.s */
        if (value<0xfeu) cpu_time(4,10);                                            /* TONGARA-EXTRAS: 68000 time: addq.b, bne.s */
        if (value==0xfdu) cpu_time(4,8,22,16);                                      /* TONGARA-EXTRAS: 68000 time: addq.b, bne.s, move.b, rts */
        if (value<0xfdu) cpu_time(4,10);                                            /* TONGARA-EXTRAS: 68000 time: addq.b, bne.s */
        if (value==0xfcu) cpu_time(4,8,16,16,16,16);                                /* TONGARA-EXTRAS: 68000 time: addq.b, bne.s, addq.b, clr.b, addq.b, rts */
        if (value<0xfcu) cpu_time(4,10);                                            /* TONGARA-EXTRAS: 68000 time: addq.b, bne.s */
        if (value==0xfbu && !irregular) cpu_time(4,8,16,16);                        /* TONGARA-EXTRAS: 68000 time: addq.b, bne.s, move.w, rts */
        if (value<0xfbu && !irregular) cpu_time(4,10);                              /* TONGARA-EXTRAS: 68000 time: addq.b, bne.s */
        if (value<0xfcu && (irregular || value<0xfbu)) cpu_time(16);                /* TONGARA-EXTRAS: 68000 time: rts */
        switch (value) {
        case 0xff:
            b[0x23]=0;index=0;
            e=read(rom,base+(irregular?0:1),&value);break;
        case 0xfe:
            e=read(rom,base+index+(irregular?1:2),&back);if (e!=S3K_OK) return e;
            b[0x23]=(uint8_t)(b[0x23]-back);
            index=(index&0xff00u)|((index-(irregular?2u:1u)*back)&255u);
            if (temporary) *temporary=(uint16_t)index;
            e=read(rom,base+index+(irregular?0:1),&value);break;
        case 0xfd: return read(rom,base+index+(irregular?1:2),b+0x20);
        case 0xfc: b[5]=(uint8_t)(b[5]+2);b[0x24]=0;b[0x23]++;return S3K_OK;
        case 0xfb: if (!irregular) s3k_put16(b+0x10,0x7f00);return S3K_OK;
        default: return S3K_OK;
        }
        if (e!=S3K_OK) return e;
    }
    if (irregular) cpu_time(22);                                                    /* TONGARA-EXTRAS: 68000 time: move.b */
    cpu_time(12,12,8,20,16,16,16);                                                  /* TONGARA-EXTRAS: 68000 time: move.b, move.b, andi.b, andi.b, or.b, addq.b, rts */
    if (irregular) { e=read(rom,base+index+1,b+0x24);if (e!=S3K_OK) return e; }
    b[0x22]=value;b[4]=(uint8_t)((b[4]&252u)|(b[0x2a]&3u));b[0x23]++;
    if (temporary) *temporary=(uint16_t)((index&0xff00u)|(b[0x2a]&3u));
    return S3K_OK;
}
S3kResult s3k_animate_sprite(const S3kRom *rom,S3kObject *o,uint32_t table,int irregular) {
    return animate_sprite(rom,o,table,irregular,NULL);
}
S3kResult s3k_animate_sprite_result(const S3kRom *rom,S3kObject *o,uint32_t table,uint16_t *temporary) {
    if (!temporary) return S3K_BAD_ARGUMENT;
    return animate_sprite(rom,o,table,0,temporary);
}
