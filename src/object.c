#include "s3k.h"
#include "dcrsdk_extras.h"                                                    /* TONGARA-EXTRAS */

static void move(S3kObject *o, int gravity, uint8_t reverse) {
    uint16_t vx=s3k_be16(o->bytes+S3K_X_VEL), vy=s3k_be16(o->bytes+S3K_Y_VEL);
    uint32_t x=s3k_be32(o->bytes+S3K_X_POS), y=s3k_be32(o->bytes+S3K_Y_POS);
    cpu_time(12,4,24,24,12);                                                        /* TONGARA-EXTRAS: 68000 time: move.w, ext.l, lsl.l, add.l, move.w */
    if (gravity) cpu_time(20);                                                      /* TONGARA-EXTRAS: 68000 time: addi.w */
    if (reverse) cpu_time(4);                                                       /* TONGARA-EXTRAS: 68000 time: neg.w */
    cpu_time(4,24,24,16);                                                           /* TONGARA-EXTRAS: 68000 time: ext.l, lsl.l, add.l, rts */
#if S3K_TONGARA_EXTRAS                                                              /* TONGARA-EXTRAS: Game Genie codes */
    if (gravity) s3k_put16(o->bytes+S3K_Y_VEL,(uint16_t)(vy+(reverse?0x38u:dcrsdk_gravity())));   /* TONGARA-EXTRAS: Game Genie codes */
#else                                                                               /* TONGARA-EXTRAS */
    if (gravity) s3k_put16(o->bytes+S3K_Y_VEL,(uint16_t)(vy+0x38u));
#endif                                                                              /* TONGARA-EXTRAS */
    /* neg.w precedes ext.l: -32768 remains -32768 when reversed. */
    if (reverse) vy=(uint16_t)(0u-vy);
    x+=(uint32_t)(s3k_signed16(vx)*256);
    y+=(uint32_t)(s3k_signed16(vy)*256);
    s3k_put32(o->bytes+S3K_X_POS,x); s3k_put32(o->bytes+S3K_Y_POS,y);
}
void s3k_move_sprite(S3kObject *o) { move(o,1,0); }
void s3k_move_sprite2(S3kObject *o) { move(o,0,0); }
/* MoveSprite_CustomGravity (d1 = gravity): the object moves by its old speeds, and the
 * gravity is added to its y speed in between. MoveSprite_LightGravity is moveq #$20,d1
 * then this. */
void s3k_move_sprite_custom_gravity(S3kObject *o, uint16_t gravity) {
    uint16_t vx=s3k_be16(o->bytes+S3K_X_VEL), vy=s3k_be16(o->bytes+S3K_Y_VEL);
    cpu_time(12,4,24,24,12,16,4,24,24,16);                                          /* TONGARA-EXTRAS: 68000 time: move.w, ext.l, lsl.l, add.l, move.w, add.w, ext.l, lsl.l, add.l, rts */
    s3k_put32(o->bytes+S3K_X_POS,s3k_be32(o->bytes+S3K_X_POS)+(uint32_t)(s3k_signed16(vx)*256));
    s3k_put16(o->bytes+S3K_Y_VEL,(uint16_t)(vy+gravity));
    s3k_put32(o->bytes+S3K_Y_POS,s3k_be32(o->bytes+S3K_Y_POS)+(uint32_t)(s3k_signed16(vy)*256));
}
void s3k_move_sprite_test_gravity(S3kObject *o, uint8_t reverse) {
    cpu_time(12,reverse?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    move(o,1,reverse); }
void s3k_move_sprite_test_gravity2(S3kObject *o, uint8_t reverse) {
    cpu_time(12,reverse?8:10);                                                      /* TONGARA-EXTRAS: 68000 time: tst.b, beq.s */
    move(o,0,reverse); }
