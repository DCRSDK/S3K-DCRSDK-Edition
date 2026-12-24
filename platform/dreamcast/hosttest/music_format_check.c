#include <assert.h>
#include <stdio.h>
#include <string.h>
#include "../music_format.h"
static void put(uint8_t *p,unsigned x) {for(unsigned i=0;i<4;i++)p[i]=(uint8_t)(x>>(i*8));}
int main(void) {
    uint8_t h[40]={0};memcpy(h,"S3P2",4);put(h+4,32000);put(h+8,10);put(h+12,3);put(h+16,10);put(h+20,1);put(h+32,2);put(h+36,16);
    S3kMusicInfo m;assert(s3k_music_header(h,40,2088,&m));
    assert(s3k_music_header(h,40,2088+4095,&m));
    assert(!s3k_music_header(h,40,2088+4096,&m));
    for(uint64_t i=0;i<100000;i++) assert(s3k_music_position(&m,i)==(i<10?i:3+(i-3)%7));
    S3kMusicInfo fast={32000,8,2,8,1};assert(s3k_music_map(&m,&fast,0)==0);assert(s3k_music_map(&m,&fast,3)==2);assert(s3k_music_map(&m,&fast,9)==7);
    put(h+12,10);assert(!s3k_music_header(h,40,2088,&m));put(h+12,3);put(h+20,0);assert(s3k_music_header(h,40,2088,&m));
    assert(s3k_music_position(&m,100)==10);assert(!s3k_music_header(h,40,2087,&m));assert(!s3k_music_header(h,39,2088,&m));
    uint8_t ad[52]={0};memcpy(ad,h,40);memcpy(ad,"S3A4",4);put(ad+36,4);put(ad+40,2048);put(ad+44,4096);put(ad+48,8);
    assert(s3k_music_header(ad,52,4104,&m)&&m.codec==4);
    assert(!s3k_music_header(ad,51,4104,&m));
    put(ad+48,7);assert(!s3k_music_header(ad,52,4104,&m));
    /* TONGARA-EXTRAS: a song in parts: places in order on 2048-byte steps, inside the file */
    uint8_t parts[72]={0};assert(s3k_music_parts(parts)==1&&s3k_music_part_size(parts,0,5000)==5000&&!s3k_music_part_size(parts,1,5000));
    put(parts+52,3);put(parts+56,4096);put(parts+60,8192);
    assert(s3k_music_parts(parts)==3&&s3k_music_part_at(parts,2)==8192);
    assert(s3k_music_part_size(parts,0,9000)==4096&&s3k_music_part_size(parts,1,9000)==4096&&s3k_music_part_size(parts,2,9000)==808);
    assert(!s3k_music_part_size(parts,2,8192)&&!s3k_music_part_size(parts,3,9000));
    put(parts+56,4100);assert(!s3k_music_part_size(parts,1,9000));
    put(parts+56,8192);put(parts+60,4096);assert(!s3k_music_part_size(parts,1,9000));
    put(parts+52,5);assert(!s3k_music_part_size(parts,0,9000));
    /* TONGARA-EXTRAS: a part of one channel (half the bytes, a level for each speaker), and a part
       that repeats one pass (its count, the rest's place, each pass's gain) */
    uint8_t one[2048]={0};memcpy(one,h,40);put(one+20,1);put(one+32,1);put(one+80,11633);put(one+84,65536);
    assert(s3k_music_header(one,2048,2068,&m)&&m.channels==1);
    assert(!s3k_music_header(one,87,2068,&m));
    put(one+84,65537);assert(!s3k_music_header(one,2048,2068,&m));put(one+84,65536);
    put(one+32,3);assert(!s3k_music_header(one,2048,2068,&m));put(one+32,1);
    memcpy(one,"S3A4",4);put(one+36,4);put(one+40,1024);put(one+44,3072);put(one+48,8);
    assert(s3k_music_header(one,2048,3080,&m));
    put(one+40,2048);assert(!s3k_music_header(one,2048,3080,&m));
    S3kMusicRepeat r;assert(s3k_music_repeat(one,9000,&r)&&!r.passes);
    put(one+76,4096);assert(!s3k_music_repeat(one,9000,&r));
    put(one+72,5);assert(s3k_music_repeat(one,9000,&r)&&r.passes==5&&r.tail==4096);
    put(one+76,4100);assert(!s3k_music_repeat(one,9000,&r));put(one+76,9216);assert(!s3k_music_repeat(one,9000,&r));put(one+76,4096);
    put(one+256+16,262145);assert(!s3k_music_repeat(one,9000,&r));put(one+256+16,1000);
    put(one+72,257);assert(!s3k_music_repeat(one,9000,&r));
    S3kMusicInfo a={32000,100,10,100,1,4,1},b={32000,50,20,50,1,4,1},u;
    assert(s3k_music_unrolled(&a,&b,5,&u)&&u.total==10+5*90+50&&u.loop_start==10+5*90+20&&u.loop_end==u.total);
    b.loop=0;assert(!s3k_music_unrolled(&a,&b,5,&u));
#if S3K_MUSIC_CLOCK
    /* TONGARA-EXTRAS: a song's clock: loaded in frame 4 with one tick, a tempo that makes every
       other update wait, frames 10 and 11 without their V-int; 10 samples a frame */
    uint8_t c[2048]={0};S3kMusicClock k;S3kMusicTempo t;S3kMusicInfo im={600,1000,0,1000,1,16,2};
    put(c+88,3);put(c+92,100);put(c+96,4);put(c+100,1);put(c+104,1);put(c+108,50);
    c[112]=0x80;c[114]=0x80;put(c+116,2);c[512]=10;c[514]=11;
    s3k_music_clock(c,2048,&k);assert(k.frames==100&&k.lost_count==2);
    s3k_music_tempo_start(&k,&t);
    static const unsigned want[8]={0,1,0,1,0,0,0,1};   /* frames 5 to 12 */
    for(unsigned f=0;f<8;f++) assert(s3k_music_frame(&k,&t)==want[f]);
    assert(s3k_music_tick_sample(&im,&k,1)==50&&s3k_music_tick_sample(&im,&k,2)==70&&s3k_music_tick_sample(&im,&k,4)==130);
    assert(s3k_music_tick_at(&im,&k,49)==0&&s3k_music_tick_at(&im,&k,69)==1&&s3k_music_tick_at(&im,&k,70)==2&&s3k_music_tick_at(&im,&k,129)==3);
    assert(s3k_music_tick_sample(&im,&k,500)==UINT32_MAX&&s3k_music_tick_at(&im,&k,1000)==UINT32_MAX);
    put(c+120,1);put(c+768,2u<<8);s3k_music_clock(c,2048,&k);s3k_music_tempo_start(&k,&t);   /* the data sets tempo 0 in the second update */
    static const unsigned set[8]={0,1,1,1,1,0,0,1};
    for(unsigned f=0;f<8;f++) assert(s3k_music_frame(&k,&t)==set[f]);
    put(c+768,0);s3k_music_clock(c,2048,&k);assert(!k.frames);                        /* no update 0 */
    put(c+768,2u<<8);put(c+772,2u<<8|1u);put(c+120,2);s3k_music_clock(c,2048,&k);assert(!k.frames);   /* out of order */
    put(c+120,33);s3k_music_clock(c,2048,&k);assert(!k.frames);
    put(c+120,0);
    c[113]=3;c[115]=0;s3k_music_clock(c,2048,&k);s3k_music_tempo_start(&k,&t);   /* the speed-up: a second update when its timeout runs out */
    assert(s3k_music_frame(&k,&t)==1&&t.counter==0x80&&t.timeout==1);   /* the second update waits, the music's own moves on */
    assert(s3k_music_frame(&k,&t)==1&&t.timeout==2);                  /* the music loop's end runs the second */
    c[514]=9;s3k_music_clock(c,2048,&k);assert(!k.frames);              /* lost frames out of order */
    c[514]=11;c[512]=4;s3k_music_clock(c,2048,&k);assert(!k.frames);    /* lost at or before the load */
    c[512]=10;put(c+116,129);s3k_music_clock(c,2048,&k);assert(!k.frames);
    put(c+116,2);s3k_music_clock(c,515,&k);assert(!k.frames);
    put(c+88,2);s3k_music_clock(c,2048,&k);assert(!k.frames);
#endif
    printf("music format: intro once, 100000 loop positions, one-shot end, tempo mapping and invalid metadata, part places, one-channel parts and repeated passes"
#if S3K_MUSIC_CLOCK
        ", a clock's ticks"   /* TONGARA-EXTRAS */
#endif
        " OK\n");return 0;
}
