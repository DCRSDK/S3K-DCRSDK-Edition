/* Distinct direct-parent Robotnik head used by the Launch Base set piece. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
/* Obj_RobotnikHead3 ($67C38) and Obj_RobotnikHead4 ($67CD2) share the same routine table. */
S3kResult s3k_robotnik_head3_call(S3kMemory*m,uint32_t code,uint32_t object,int*handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==0x67c38u || code==0x67cd2u;if(!*handled)return S3K_OK;
    int head4=code==0x67cd2u;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Refresh_ChildPositionAdjusted */
    TRY(s3k_refresh_child_position_adjusted(m,object));uint8_t*o=RAM(m,object);uint32_t parent=(uint32_t)s3k_signed16(s3k_be16(o+70));uint8_t*p=RAM(m,parent);uint16_t count=0;
    if(head4){                                                                      /* TONGARA-EXTRAS: 68000 time */
        cpu_time(20,12,20,16,(p[10]&128u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: jsr Child_GetPriority: movea.w, bclr, btst, beq.s */
        if(p[10]&128u) cpu_time(20);                                                /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(20,16);                                                            /* TONGARA-EXTRAS: 68000 time: loc_85A72: move.w, rts */
    }                                                                               /* TONGARA-EXTRAS: 68000 time */
    if(o[5]<=4u && !(o[5]&1u)) cpu_time(4,12,14,22);                                /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr */
    if(head4){                                                  /* Child_GetPriority */
        o[10]&=(uint8_t)~128u;if(p[10]&128u)o[10]|=128u;
        o[8]=p[8];o[9]=p[9];
    }
    switch(o[5]){
    case 0:{
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: Obj_RobotnikHead3Init: lea, jsr SetUp_ObjAttributes */
        uint32_t attributes=0x6812eu;TRY(s3k_set_up_obj_attributes(m,object,&attributes,1));
        cpu_time(24,16,RAM(m,S3K_RAM_PLAYER_1)[56]==2?8:10);                        /* TONGARA-EXTRAS: 68000 time: move.l, cmpi.b, bne.s */
        if(RAM(m,S3K_RAM_PLAYER_1)[56]==2) cpu_time(18,24,24,12,8,12);              /* TONGARA-EXTRAS: 68000 time: bsr.w sub_67B14: move.l, move.l, lea, move.w, jmp Queue_Kos_Module */
        s3k_put32(o+48,0x681cc);if(RAM(m,S3K_RAM_PLAYER_1)[56]==2){s3k_put32(o+12,0x681d4);s3k_put32(o+48,0x681d0);TRY(s3k_queue_kos_module(m,0x15fddc,0xa5c0));}
        cpu_time(12,16,(p[10]&128u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: loc_67C76: movea.w, btst, beq.s */
        if(p[10]&128u) cpu_time(20);                                                /* TONGARA-EXTRAS: 68000 time: bset */
        cpu_time(16);                                                               /* TONGARA-EXTRAS: 68000 time: rts */
        if(p[10]&128u)o[10]|=128u;
        break;}
    case 2:
        cpu_time(20);                                                               /* TONGARA-EXTRAS: 68000 time: Obj_RobotnikHead3Main: jsr Animate_Raw */
        TRY(s3k_animate_raw(m,&object,&count,NULL,NULL));
        cpu_time(12,16,(p[42]&128u)?10:8);                                          /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s */
        if(p[42]&128u){                                                             /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,16,16);                                                     /* TONGARA-EXTRAS: 68000 time: loc_67CAC: move.b, move.b, rts */
        }else{                                                                      /* TONGARA-EXTRAS: 68000 time */
            cpu_time(16,(p[42]&64u)?8:10);                                          /* TONGARA-EXTRAS: 68000 time: btst, beq.s */
            if(p[42]&64u) cpu_time(16);                                             /* TONGARA-EXTRAS: 68000 time: move.b */
            cpu_time(16);                                                           /* TONGARA-EXTRAS: 68000 time: rts */
        }                                                                           /* TONGARA-EXTRAS: 68000 time */
        if(p[42]&128u){o[5]=4;o[34]=3;}else if(p[42]&64u)o[34]=2;break;
    case 4:
        cpu_time(12,16,(p[42]&128u)?10:12);                                         /* TONGARA-EXTRAS: 68000 time: Obj_RobotnikHead3End: movea.w, btst, bne.w */
        if(p[42]&128u) cpu_time(16);                                                /* TONGARA-EXTRAS: 68000 time: Obj_RobotnikHeadEnd: rts */
        else cpu_time(8,12);                                                        /* TONGARA-EXTRAS: 68000 time: lea, jmp Animate_RawNoSST */
        if(!(p[42]&128u)){TRY(s3k_animate_raw_no_sst(m,&object,0x681cc,&count,NULL,NULL));}break;
    default:return S3K_UNMAPPED;
    }
    if(head4) cpu_time(12,16,(p[56]&32u)?10:8,12);                                  /* TONGARA-EXTRAS: 68000 time: movea.w, btst, bne.s, jmp Delete_Current_Sprite or Draw_Sprite */
    else cpu_time(12);                                                              /* TONGARA-EXTRAS: 68000 time: jmp Child_Draw_Sprite2 */
    if(head4){                                                  /* btst #5,$38(parent): Delete_Current_Sprite else Draw_Sprite */
        if(p[56]&32u)return s3k_delete_sprite(m,object);
        return s3k_draw_sprite(m,object);
    }
    return s3k_child_draw_sprite2(m,object);
}
