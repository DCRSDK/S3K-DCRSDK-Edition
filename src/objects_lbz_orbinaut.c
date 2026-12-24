/* Original player-motion-gated Orbinaut and four orbiting spikes. */
#include "s3k_lbz.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#define RAM(m,a) ((m)->ram+((a)&65535u))
#define TRY(e) do{S3kResult r_=(e);if(r_!=S3K_OK)return r_;}while(0)
static int moving(S3kMemory *m){
    uint8_t *p=RAM(m,S3K_RAM_PLAYER_1);
    int air=(p[42]&2u)!=0,xv=s3k_be16(p+24)!=0,yv=s3k_be16(p+26)!=0;                /* TONGARA-EXTRAS: 68000 time: for the costs */
    cpu_time(8,16,air?10:8);                                                        /* TONGARA-EXTRAS: 68000 time: sub_8C6D4: lea, btst, bne.s */
    if(!air) cpu_time(12,xv?10:8);                                                  /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if(!air && !xv) cpu_time(12,yv?10:8);                                           /* TONGARA-EXTRAS: 68000 time: tst.w, bne.s */
    if(air || (!xv && !yv)) cpu_time(4);                                            /* TONGARA-EXTRAS: 68000 time: loc_8C6EC: moveq */
    cpu_time(16);                                                                   /* TONGARA-EXTRAS: 68000 time: rts */
    return !(p[42]&2u) && (s3k_be16(p+24) || s3k_be16(p+26));
}
static S3kResult child_draw(S3kMemory *m,uint32_t object){
    uint8_t *o=RAM(m,object),*p=RAM(m,(uint32_t)s3k_signed16(s3k_be16(o+70)));
    cpu_time(12,16,(p[42]&128)?10:12);                                              /* TONGARA-EXTRAS: 68000 time: Child_DrawTouch_Sprite: movea.w, btst, bne.w */
    if(p[42]&128)return s3k_go_delete_sprite(m,object);
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Add_SpriteToCollisionResponseList */
    TRY(s3k_add_sprite_to_collision_list(m,object));
    cpu_time(12);                                                                   /* TONGARA-EXTRAS: 68000 time: jmp Draw_Sprite */
    return s3k_draw_sprite(m,object);
}
S3kResult s3k_lbz_orbinaut_call(S3kMemory *m,uint32_t code,uint32_t object,S3kZ80Bus bus,void *user,int *handled){
    (void)bus;(void)user;if(!m || !handled)return S3K_BAD_ARGUMENT;*handled=1;
    if(code==0x8c632) cpu_time(20);                                                 /* TONGARA-EXTRAS: 68000 time: Obj_Orbinaut: jsr Obj_WaitOffscreen */
    if(code==0x8c632)return s3k_obj_wait_offscreen(m,object,0x8c638);
    uint8_t *o=RAM(m,object);
    if(code==0x8c638){
        if(!o[5] || o[5]==2) cpu_time(4,12,14,22);                                  /* TONGARA-EXTRAS: 68000 time: moveq, move.b, move.w, jsr Orbinaut_Index */
        if(!o[5]){
            cpu_time(8,20);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes */
            uint32_t table=0x8c6f2;TRY(s3k_set_up_obj_attributes(m,object,&table,1));
            cpu_time(8,12);                                                         /* TONGARA-EXTRAS: 68000 time: lea, jmp CreateChild1_Normal */
            table=0x8c704;unsigned made;TRY(s3k_create_child1_normal(m,object,&table,&made));}
        else if(o[5]==2){uint16_t dx=(uint16_t)(s3k_be16(o+16)-s3k_be16(RAM(m,S3K_RAM_PLAYER_1+16u)));
            uint16_t dy=(uint16_t)(s3k_be16(o+20)-s3k_be16(RAM(m,S3K_RAM_PLAYER_1+20u))); /* TONGARA-EXTRAS: 68000 time: for the costs */
            cpu_time(8,18,4,4,12,12,(dx&0x8000u)?8:10);                             /* TONGARA-EXTRAS: 68000 time: lea, jsr Find_OtherObject: moveq, moveq, move.w, sub.w, bpl.s */
            if(dx&0x8000u) cpu_time(4,4);                                           /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
            cpu_time(4,12,12,(dy&0x8000u)?8:10);                                    /* TONGARA-EXTRAS: 68000 time: loc_84BAE: moveq, move.w, sub.w, bpl.s */
            if(dy&0x8000u) cpu_time(4,4);                                           /* TONGARA-EXTRAS: 68000 time: neg.w, addq.w */
            cpu_time(16,20,8,4,(dx&0x8000u)?8:10);                                  /* TONGARA-EXTRAS: 68000 time: rts, bclr, move.w, tst.w, beq.s */
            if(dx&0x8000u) cpu_time(20,4);                                          /* TONGARA-EXTRAS: 68000 time: bset, neg.w */
            cpu_time(12,18);                                                        /* TONGARA-EXTRAS: 68000 time: loc_8C680: move.w, bsr.w sub_8C6D4 */
            uint16_t speed=0xff80;o[4]&=254;if(dx&0x8000u){o[4]|=1;speed=0x80;}s3k_put16(o+24,speed);int go=moving(m);
            cpu_time(go?12:10);                                                     /* TONGARA-EXTRAS: 68000 time: beq.w */
            if(go) cpu_time(12);                                                    /* TONGARA-EXTRAS: 68000 time: jmp MoveSprite2 */
            else cpu_time(16);                                                      /* TONGARA-EXTRAS: 68000 time: locret_8C6F0: rts */
            if(go)s3k_move_sprite2((S3kObject *)(void *)o);}
        else return S3K_UNMAPPED;
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Sprite_CheckDeleteTouch */
        return s3k_sprite_check_delete(m,object,0,1,0);
    }
    if(code==0x8c692){
        cpu_time(8,20);                                                             /* TONGARA-EXTRAS: 68000 time: lea, jsr SetUp_ObjAttributes3 */
        uint32_t table=0x8c6fe;TRY(s3k_set_up_obj_attributes(m,object,&table,3));
        cpu_time(20,12,16,12,10);                                                   /* TONGARA-EXTRAS: 68000 time: move.l, move.b, lsl.b, move.b, jmp Child_DrawTouch_Sprite */
        s3k_put32(o,0x8c6b0);o[60]=(uint8_t)(o[44]<<5);return child_draw(m,object);}
    if(code==0x8c6b0){
        uint8_t *p=RAM(m,(uint32_t)s3k_signed16(s3k_be16(o+70)));
        cpu_time(12,18);                                                            /* TONGARA-EXTRAS: 68000 time: loc_8C6B0: movea.w, bsr.w sub_8C6D4 */
        int go=moving(m);
        cpu_time(go?8:10);                                                          /* TONGARA-EXTRAS: 68000 time: beq.s */
        if(go) cpu_time(4,16,(p[4]&1)?8:10);                                        /* TONGARA-EXTRAS: 68000 time: moveq, btst, beq.s */
        if(go && (p[4]&1)) cpu_time(4);                                             /* TONGARA-EXTRAS: 68000 time: moveq */
        if(go) cpu_time(16);                                                        /* TONGARA-EXTRAS: 68000 time: loc_8C6C6: add.b */
        cpu_time(4,18);                                                             /* TONGARA-EXTRAS: 68000 time: loc_8C6CA: moveq, jsr MoveSprite_CircularSimple */
        if(go)o[60]=(uint8_t)(o[60]+((p[4]&1)?-8:8));
        TRY(s3k_move_sprite_circular_simple(m,object,4));
        cpu_time(10);                                                               /* TONGARA-EXTRAS: 68000 time: jmp Child_DrawTouch_Sprite */
        return child_draw(m,object);}
    *handled=0;return S3K_OK;
}
