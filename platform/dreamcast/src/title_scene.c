#include "s3k.h"
#include "dcrsdk_extras.h"
#include "s3k_rom_symbols.h"
#include <string.h>
typedef struct { S3kMemory *memory;uint32_t address;S3kPlaySfx sound;void *user; } SceneDraw;
static S3kResult draw(void *user,S3kObject *o) {
    SceneDraw *d=user;memcpy(d->memory->ram+(d->address&65535u),o->bytes,sizeof o->bytes);
    return s3k_draw_sprite(d->memory,d->address);
}
static S3kResult sound(void *user,uint8_t value) {
    SceneDraw *d=user;return d->sound(d->user,value);
}
static S3kResult title_call(void *user,S3kMemory *m,uint32_t code,uint32_t *address,uint16_t *counter) {
    SceneDraw *host=user;SceneDraw d={m,*address,host->sound,host->user};S3kObject o;
    (void)counter;memcpy(o.bytes,m->ram+(*address&65535u),sizeof o.bytes);S3kResult e;
    switch (code) {
    case S3K_ROM_TITLE_BANNER_INIT: e=s3k_title_banner_init(m,&o,draw,&d);break;
    case S3K_ROM_TITLE_BANNER_MAIN: e=s3k_title_banner_main(m,&o,draw,&d);break;
    case S3K_ROM_TITLE_BANNER_DISPLAY: e=s3k_title_banner_display(m,&o,draw,&d);break;
    case S3K_ROM_TITLE_SELECTION_INIT: e=s3k_title_selection_init(m,&o,draw,sound,&d);break;
    case S3K_ROM_TITLE_SELECTION_MAIN: e=s3k_title_selection_step(m,&o,draw,sound,&d);break;
    case S3K_ROM_TITLE_FINGER_INIT: e=s3k_title_detail_init(m,&o,0,draw,&d);break;
    case S3K_ROM_TITLE_FINGER_DISPLAY: e=s3k_title_detail_step(m,&o,0,draw,&d);break;
    case S3K_ROM_TITLE_WINK_INIT: e=s3k_title_detail_init(m,&o,1,draw,&d);break;
    case S3K_ROM_TITLE_WINK_DISPLAY: e=s3k_title_detail_step(m,&o,1,draw,&d);break;
    case S3K_ROM_TITLE_PLANE_INIT: e=s3k_title_detail_init(m,&o,2,draw,&d);break;
    case S3K_ROM_TITLE_PLANE_MAIN: e=s3k_title_detail_step(m,&o,2,draw,&d);break;
    case S3K_ROM_TITLE_TM_INIT: e=s3k_title_label_init(m,&o,0,draw,&d);break;
    case S3K_ROM_TITLE_TM_DISPLAY: e=s3k_title_label_step(m,&o,0,draw,&d);break;
    case S3K_ROM_TITLE_AND_INIT: e=s3k_title_label_init(m,&o,1,draw,&d);break;
    case S3K_ROM_TITLE_AND_DISPLAY: e=s3k_title_label_step(m,&o,1,draw,&d);break;
    case S3K_ROM_TITLE_COPYRIGHT_INIT: e=s3k_title_label_init(m,&o,2,draw,&d);break;
    case S3K_ROM_TITLE_COPYRIGHT_DISPLAY: e=s3k_title_label_step(m,&o,2,draw,&d);break;
    default: return S3K_UNMAPPED;
    }
    memcpy(m->ram+(*address&65535u),o.bytes,sizeof o.bytes);return e;
}
/* Scene setup remains an adapter; iteration uses Process_Sprites and resolves
 * original code addresses into the native C title routines. */
S3kResult s3k_preview_title_tick(S3kMemory *m,S3kTitleScene *scene,S3kPlaySfx play,void *user) {
    if (!m || !scene || !play) return S3K_BAD_ARGUMENT;
    uint32_t addresses[8]={S3K_RAM_PLAYER_1,S3K_RAM_PLAYER_2,S3K_RAM_DYNAMIC_OBJECTS,
        S3K_RAM_DYNAMIC_OBJECTS+0x4a,S3K_RAM_DYNAMIC_OBJECTS+0x94,S3K_RAM_DYNAMIC_OBJECTS+0xde,
        S3K_RAM_DYNAMIC_OBJECTS+0x128,S3K_RAM_RESERVED_3};
    if (!scene->initialized) {
        memset(m->ram+(S3K_RAM_SPRITE_INPUT&65535u),0,1024);
        memset(m->ram+(S3K_RAM_OBJECTS&65535u),0,S3K_RAM_OBJECTS_END-S3K_RAM_OBJECTS);
        uint32_t codes[7]={S3K_ROM_TITLE_BANNER_INIT,S3K_ROM_TITLE_SELECTION_INIT,S3K_ROM_TITLE_COPYRIGHT_INIT,
            S3K_ROM_TITLE_FINGER_INIT,S3K_ROM_TITLE_WINK_INIT,S3K_ROM_TITLE_PLANE_INIT,S3K_ROM_TITLE_AND_INIT};
        if (DCRSDK_TITLE_SCREEN(m)==DCRSDK_TITLE_SONIC3) codes[6]=0;                 /* TONGARA-EXTRAS: TITLE SCREEN: Sonic 3 has no & KNUCKLES */
        for (unsigned i=0;i<7;i++) s3k_put32(m->ram+(addresses[i]&65535u),codes[i]);
        S3kResult e=s3k_init_sprite_table(m);if (e!=S3K_OK) return e;scene->initialized=1;
    }
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Process_Sprites */
    SceneDraw host={m,0,play,user};S3kResult e=s3k_process_sprites(m,title_call,&host);if (e!=S3K_OK) return e;
    cpu_time(20);                                                                   /* TONGARA-EXTRAS: 68000 time: jsr Render_Sprites */
    e=s3k_render_sprite_queue(m);if (e!=S3K_OK) return e;
    for (unsigned i=0;i<8;i++) memcpy(scene->objects[i].bytes,m->ram+(addresses[i]&65535u),sizeof scene->objects[i].bytes);
    return S3K_OK;
}
