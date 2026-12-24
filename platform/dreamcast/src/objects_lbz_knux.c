/* LBZ final boss entry for the Knuckles path and the Boss1 -> Boss2 descent:
 * Obj_LBZFinalBossKnux, sub_7302E, PLC_LBZFinalBoss_Extra (ROM data), loc_73046, loc_7304C, loc_73054/70/88,
 * and the never-referenced block at $73200 (loc_73212). Everything else in sonic3k.asm 152567-153213 is an
 * interior label of routines in objects_lbz_final_parts.c / objects_lbz_final_attacks.c /
 * objects_lbz_final_boss.c (verified against the address scan). */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_lbz_knux.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
enum{RENDER=4,YPOS=20,SAVED_MUS=38,STATUS=42,COLLFLAGS=40,CALLBACK=52,FLAGS38=56,PARENT=70};
typedef struct{S3kZ80Bus bus;void*user;}Host;
/* loc_7304C: the $34 callback run by loc_85CA4 */
static S3kResult callback(void*user,S3kMemory*m,uint32_t code,uint32_t*object,uint16_t*counter){
    (void)user;(void)counter;if(code!=LBZK_loc_7304C)return S3K_UNMAPPED;
    cpu_time(20,16);                                                                /* TONGARA-EXTRAS: 68000 time: loc_7304C: move.l, rts */
    s3k_put32(RAM(m,*object),LBZK_Obj_LBZFinalBoss1);return S3K_OK;}
#if S3K_TONGARA_EXTRAS
/* TONGARA-EXTRAS: BIG ARMS ROUTE: Sonic 3's loc_4FAEE (s3.asm 97079), what Robotnik's beaten
 * ship does there when Sonic plays. S3&K's loc_73054 takes him up off the screen and starts the
 * Big Arm above it at once; Sonic 3 takes him down one line a frame to Camera_Y_pos+$140, below
 * the screen, and starts the Big Arm there, at Camera_X_pos+$100 (loc_4FB0A). The Big Arm then
 * rises back up the screen as his ship (Obj_LBZFinalBoss2's loc_50D28, objects_lbz_final2.c). */
static S3kResult s3_loc_4FAEE(S3kMemory*m,uint32_t object){
    uint8_t*o=RAM(m,object);
    uint16_t d0=(uint16_t)(s3k_be16(o+YPOS)+1u);
    uint16_t d1=(uint16_t)(s3k_be16(RAM(m,S3K_RAM_CAMERA_Y))+0x140u);
    cpu_time(12,4,12,8,4,d0>=d1?10:8);                                              /* TONGARA-EXTRAS: 68000 time: loc_4FAEE: move.w, addq.w, move.w, addi.w, cmp.w, bcc.s */
    if(d0<d1)cpu_time(12,12);                                                       /* TONGARA-EXTRAS: 68000 time: move.w, jmp Draw_Sprite */
    if(d0<d1){s3k_put16(o+YPOS,d0);return s3k_draw_sprite(m,object);}
    cpu_time(20,12,8,12,12,20,20,20);                                               /* TONGARA-EXTRAS: 68000 time: loc_4FB0A: bset, move.w, addi.w, move.w, move.w, bclr, bclr, jsr AllocateObject */
    o[FLAGS38]|=0x20u;s3k_put16(o+16,(uint16_t)(s3k_be16(RAM(m,S3K_RAM_CAMERA_X))+0x100u));s3k_put16(o+YPOS,d1);
    o[RENDER]&=(uint8_t)~1u;o[10]&=(uint8_t)~0x80u;                                       /* render_flags bit 0, art_tile bit 15 */
    uint32_t a1;uint16_t n;int found;TRY(s3k_allocate_object(m,&a1,&n,&found));
    cpu_time(found?8:10);                                                           /* TONGARA-EXTRAS: 68000 time: bne.s */
    if(found)cpu_time(20,20,20);                                                    /* TONGARA-EXTRAS: 68000 time: move.l, move.w, move.w */
    if(found){uint8_t*b=RAM(m,a1);s3k_put32(b,LBZK_Obj_LBZFinalBoss2);s3k_put16(b+16,s3k_be16(o+16));s3k_put16(b+YPOS,s3k_be16(o+YPOS));}
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: loc_4FB46: jmp Go_Delete_Sprite_2 */
    return s3k_go_delete_sprite2(m,object);}
#endif
S3kResult s3k_lbz_knux_call(S3kMemory*m,uint32_t code,uint32_t object,S3kZ80Bus bus,void*user,int*handled){
    if(!m || !handled)return S3K_BAD_ARGUMENT;
    *handled=code==LBZK_Obj_LBZFinalBossKnux || code==LBZK_Knux_continuation || code==LBZK_loc_73046 || code==LBZK_loc_7304C || code==LBZK_loc_73054;
    if(!*handled)return S3K_OK;
    uint8_t*o=RAM(m,object);Host host={bus,user};
    if(code==LBZK_loc_7304C)return callback(&host,m,code,&object,NULL);
    if(code==LBZK_loc_73046)cpu_time(12);                                           /* TONGARA-EXTRAS: 68000 time: loc_73046: jmp loc_85CA4 */
    if(code==LBZK_loc_73046)return s3k_boss_arena_run(m,object,bus,user,callback,&host);   /* jmp loc_85CA4 */
#if S3K_TONGARA_EXTRAS
    if(code==LBZK_loc_73054 && s3k_lbz_sonic_big_arm_s3(m))return s3_loc_4FAEE(m,object);   /* TONGARA-EXTRAS: BIG ARMS ROUTE, SONIC 3: Sonic 3's own way down */
#endif
    if(code==LBZK_loc_73054){                                                              /* loc_73054 */
        uint16_t d0=(uint16_t)(s3k_be16(o+YPOS)-1u);
        uint16_t d1=(uint16_t)(s3k_be16(RAM(m,S3K_RAM_CAMERA_Y))-0x50u);
        cpu_time(12,4,12,8,4,d0<d1?10:8);                                           /* TONGARA-EXTRAS: 68000 time: loc_73054: move.w, subq.w, move.w, subi.w, cmp.w, blo.s */
        if(!(d0<d1))cpu_time(12,12);                                                /* TONGARA-EXTRAS: 68000 time: move.w, jmp Draw_Sprite */
        if(!(d0<d1)){s3k_put16(o+YPOS,d0);return s3k_draw_sprite(m,object);}
        cpu_time(12,20,20);                                                         /* TONGARA-EXTRAS: 68000 time: loc_73070: move.w, bset, jsr AllocateObject */
        s3k_put16(o+YPOS,d1);o[FLAGS38]|=0x20u;                                            /* loc_73070 */
        uint32_t a1;uint16_t n;int found;TRY(s3k_allocate_object(m,&a1,&n,&found));
        cpu_time(found?8:10);                                                       /* TONGARA-EXTRAS: 68000 time: bne.s */
        if(found)cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: move.l */
        cpu_time(12);                                                               /* TONGARA-EXTRAS: 68000 time: loc_73088: jmp Go_Delete_Sprite_2 */
        if(found)s3k_put32(RAM(m,a1),LBZK_Obj_LBZFinalBoss2);                              /* bne.s skipped */
        return s3k_go_delete_sprite2(m,object);}                                           /* loc_73088 */
    if(code==LBZK_Obj_LBZFinalBossKnux)cpu_time(8,20);                              /* TONGARA-EXTRAS: 68000 time: lea, jsr Check_CameraInRange */
    if(code==LBZK_Obj_LBZFinalBossKnux){int alive;TRY(s3k_boss_check_camera_in_range(m,object,LBZK_word_72FEA,LBZK_Knux_continuation,&alive));if(!alive)return S3K_OK;}
    cpu_time(16,20);                                                                /* TONGARA-EXTRAS: 68000 time: move.b, jsr sub_85D6A */
    o[SAVED_MUS]=LBZK_mus_EndBoss;
    TRY(s3k_boss_arena_start(m,object,LBZK_sub_85D6A_table,bus,user));                      /* sub_85D6A */
    cpu_time(20,24,16,16,4,20);                                                     /* TONGARA-EXTRAS: 68000 time: move.l, move.l, clr.b, clr.b, moveq, jsr Load_PLC */
    s3k_put32(o,LBZK_loc_73046);s3k_put32(o+CALLBACK,LBZK_loc_7304C);
    *RAM(m,LBZK_RAM_unkFAA2)=0;*RAM(m,LBZK_RAM_unkFAA3)=0;
    TRY(s3k_load_plc(m,0x71,0));
    cpu_time(8,12);                                                                 /* TONGARA-EXTRAS: 68000 time: sub_7302E: lea, jmp Load_PLC_Raw */
    return s3k_load_plc_raw(m,LBZK_PLC_LBZFinalBoss_Extra);                                 /* sub_7302E */
}
/* unused code after loc_731F4's tail (never referenced): restore loc_731F4 once the boss is no longer
 * flagged, then Child_Draw_Sprite_FlickerMove with d0=4 (loc_73212). */
S3kResult s3k_lbz_knux_unused_73200(S3kMemory*m,uint32_t object){
    if(!m)return S3K_BAD_ARGUMENT;
    uint8_t*o=RAM(m,object),*a1=RAM(m,(uint32_t)s3k_signed16(s3k_be16(o+68)));
    if(!(a1[STATUS]&64u))s3k_put32(o,LBZK_loc_731F4);
    uint8_t*p=RAM(m,(uint32_t)s3k_signed16(s3k_be16(o+PARENT)));
    if(p[STATUS]&128u){o[STATUS]|=128u;s3k_put32(o,LBZK_Obj_FlickerMove);o[COLLFLAGS]=0;TRY(s3k_set_indexed_velocity(m,object,4));}
    return s3k_draw_sprite(m,object);
}
