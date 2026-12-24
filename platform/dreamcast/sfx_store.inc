/* R35 SFX store: AICA resident pool + RAM-backed stage region.
   disc/sfx/store.s3s (tools/build_sfx_store.py) holds every ADPCM stem once.
   - Resident stems (in every zone bank, B1/73/5D, CC/D3/DA/D0 loops) are uploaded
     at start-up and never unloaded; their main-RAM copy is discarded.
   - All other stems stay in main RAM. A zone change copies that bank's stems
     into the AICA stage region (priority order); anything else requested later is
     copied on first use, evicting the least recently used idle stem.
   Stem bytes, rates and entry rows are those of the .s3f banks, unchanged. */
#define STORE_BANKS 26u
#define STORE_FRAME_CAP 98304u          /* bytes copied on demand per frame before deferring */
#define STORE_AICA_BUDGET 1800000u      /* same total as the .s3f bank budget */
#define STORE_AIZ_RESERVE 172032u       /* R33 aizloops.s3l, loaded beside the AIZ bank */
typedef struct {unsigned off,bytes,rate,ls,le,bits,looped,ref;} StoreStem;
static int store_mode;
static uint8_t *store_tables,*store_ram;
static StoreStem *store_stems;
static sfxhnd_t *store_h;
static uint64_t *store_busy;
static uint32_t *store_lru;
static unsigned store_n,store_nres,store_res_bytes,store_bank_at[STORE_BANKS];
static unsigned store_cont_at,store_region_used,store_region_budget,store_region_base,store_frame_loaded,store_clock;
static int store_bank=-1;
static uint16_t entry_stem[256*7];
static unsigned store_rd16(const uint8_t *p){return p[0]|(unsigned)p[1]<<8;}
static unsigned store_cost(unsigned s){return (store_stems[s].bytes+31u)&~31u;}
static void store_mark(unsigned s,uint64_t until){if(s<store_n&&until>store_busy[s])store_busy[s]=until;}
static uint16_t store_chan_stem[7]={0xffffu,0xffffu,0xffffu,0xffffu,0xffffu,0xffffu,0xffffu};
/* SFX track channel stopped or reused: its stem is idle once the ARM has had time to act. */
static void store_channel_stopped(unsigned track){
    if(track>=7||!store_mode)return;
    unsigned s=store_chan_stem[track];store_chan_stem[track]=0xffffu;
    if(s>=store_n)return;
    for(unsigned k=0;k<7;k++)if(store_chan_stem[k]==s)return;
    uint64_t soon=timer_us_gettime64()+20000u;
    if(store_busy[s]>soon&&store_busy[s]!=~(uint64_t)0)store_busy[s]=soon;
}
static void store_mark_play(unsigned s){
    if(s>=store_n)return;
    StoreStem *e=store_stems+s;
    store_mark(s,timer_us_gettime64()+(uint64_t)e->bytes*2u*1000000u/e->rate+100000u);
}
static void store_release(unsigned s){
    if(s<store_n)store_busy[s]=timer_us_gettime64()+100000u;   /* loop stopped: allow a short key-off release */
}
static void store_unload(unsigned s){
    snd_sfx_unload(store_h[s]);store_h[s]=0;store_region_used-=store_cost(s);
}
static int store_evict(void){
    uint64_t now=timer_us_gettime64();unsigned best=~0u;
    for(unsigned s=store_nres;s<store_n;s++)
        if(store_h[s]&&store_busy[s]<=now&&(best==~0u||store_lru[s]<store_lru[best]))best=s;
    if(best==~0u)return 0;
    store_unload(best);return 1;
}
/* Handle for a stem, copying it from main RAM when needed. 0 = not available now
   (live synthesis covers this request; a later request retries). */
static sfxhnd_t store_acquire(unsigned s,int preload){
    if(s>=store_n)return 0;
    /* Pin for the rest of this frame: a later stem of the same effect must not evict it. */
    uint64_t pin=timer_us_gettime64()+1u;
    if(store_h[s]){store_lru[s]=++store_clock;store_mark(s,pin);return store_h[s];}
    if(s<store_nres||!store_ram)return 0;
    unsigned cost=store_cost(s);
    if(!preload&&store_frame_loaded&&store_frame_loaded+cost>STORE_FRAME_CAP)return 0;
    if(cost>store_region_budget)return 0;
    while(store_region_used+cost>store_region_budget)if(preload||!store_evict())return 0;
    StoreStem *e=store_stems+s;
    for(;;){
        sfxhnd_t h=snd_sfx_load_raw_buf((char *)store_ram+(e->off-store_res_bytes),e->bytes,e->rate,(uint16_t)e->bits,1);
        if(h&&h!=SFXHND_INVALID){
            store_h[s]=h;store_lru[s]=++store_clock;store_region_used+=cost;store_mark(s,pin);
            if(!preload)store_frame_loaded+=cost;
            return h;
        }
        /* AICA heap fragmented: free another idle stem and retry. */
        if(preload||!store_evict())return 0;
    }
}
static void store_free(void){
    for(unsigned k=0;k<7;k++)store_chan_stem[k]=0xffffu;
    if(store_h)for(unsigned s=0;s<store_n;s++)if(store_h[s])snd_sfx_unload(store_h[s]);
    free(store_tables);free(store_ram);free(store_stems);free(store_h);free(store_busy);free(store_lru);
    store_tables=store_ram=NULL;store_stems=NULL;store_h=NULL;store_busy=NULL;store_lru=NULL;
    store_n=store_nres=0;store_region_used=0;store_bank=-1;store_mode=0;
}
static int store_open(void){
    char path[48];snprintf(path,sizeof path,"%s/sfx/store.s3s",s3k_asset_root);
    FILE *f=fopen(path,"rb");if(!f)return 0;
    setvbuf(f,NULL,_IONBF,0);
    uint8_t h[64] __attribute__((aligned(32)));
    if(fread(h,1,sizeof h,f)!=sizeof h||memcmp(h,"SFXS1\0\0\0",8)){fclose(f);return 0;}
    unsigned n=s3k_music_rd32(h+8),nres=s3k_music_rd32(h+12),resb=s3k_music_rd32(h+16),poolb=s3k_music_rd32(h+20);
    unsigned banks=s3k_music_rd32(h+24),st=s3k_music_rd32(h+28),bk=s3k_music_rd32(h+32),ct=s3k_music_rd32(h+36),po=s3k_music_rd32(h+40);
    if(banks!=STORE_BANKS||!n||n>=0xffffu||nres>n||resb>poolb||st!=64||bk!=st+28u*n||ct<=bk||po<ct+37u*7u*4u+8u*STORE_BANKS||po%32u||
       resb>STORE_AICA_BUDGET){fclose(f);return 0;}
    store_tables=memalign(32,po);store_stems=calloc(n,sizeof *store_stems);
    store_h=calloc(n,sizeof *store_h);store_busy=calloc(n,sizeof *store_busy);store_lru=calloc(n,sizeof *store_lru);
    if(!store_tables||!store_stems||!store_h||!store_busy||!store_lru){fclose(f);store_free();return 0;}
    memcpy(store_tables,h,sizeof h);
    if(fread(store_tables+64,1,po-64,f)!=po-64){fclose(f);store_free();return 0;}
    store_n=n;store_nres=nres;store_res_bytes=resb;
    for(unsigned s=0;s<n;s++){
        const uint8_t *p=store_tables+st+28u*s;StoreStem *e=store_stems+s;
        e->off=s3k_music_rd32(p);e->bytes=s3k_music_rd32(p+4);e->rate=s3k_music_rd32(p+8);
        e->ls=s3k_music_rd32(p+12);e->le=s3k_music_rd32(p+16);e->bits=p[24];e->looped=p[25];e->ref=p[26];
#if S3K_SFX_PCM16_TEST   /* TONGARA-EXTRAS: a test only: 16-bit recordings too, up to 64 KB */
        if((e->bits!=4&&e->bits!=16)||e->rate<8000||e->rate>32000||!e->bytes||e->bytes>65536u||e->off%32u||e->off>poolb||e->bytes>poolb-e->off||
#else
        if(e->bits!=4||e->rate<8000||e->rate>32000||!e->bytes||e->bytes>32768u||e->off%32u||e->off>poolb||e->bytes>poolb-e->off||
#endif
           (s<nres)!=(e->off<resb)||(e->looped&&(e->ls%4u||e->le%4u||e->ls>=e->le||e->le>e->bytes*2u))){fclose(f);store_free();return 0;}
    }
    unsigned at=bk;
    for(unsigned b=0;b<STORE_BANKS;b++){
        if(at+16u+1792u*8u>ct){fclose(f);store_free();return 0;}
        store_bank_at[b]=at;unsigned nload=s3k_music_rd32(store_tables+at+12);
        const uint8_t *rows=store_tables+at+16;
        for(unsigned i=0;i<1792;i++){
            unsigned s=store_rd16(rows+8u*i),fl=rows[8u*i+4];
            if((fl&&(fl!=1||s>=n||rows[8u*i+5]!=(1u<<(i%7))))||(!fl&&s!=0xffffu)){fclose(f);store_free();return 0;}
        }
        at+=16u+1792u*8u;
        for(unsigned i=0;i<nload;i++){unsigned s=store_rd16(store_tables+at+2u*i);if(s<nres||s>=n){fclose(f);store_free();return 0;}}
        at=(at+2u*nload+3u)&~3u;
    }
    if(at!=ct){fclose(f);store_free();return 0;}
    store_cont_at=ct;
    for(unsigned i=0;i<37u*7u;i++){
        unsigned s=store_rd16(store_tables+ct+4u*i);
        if(s!=0xffffu&&(s>=n||!store_stems[s].looped)){fclose(f);store_free();return 0;}
    }
    /* Resident stems: read, upload, discard the main-RAM copy. */
    uint8_t *tmp=memalign(32,resb?resb:32u);
    if(!tmp||fseek(f,(long)po,SEEK_SET)||fread(tmp,1,resb,f)!=resb){free(tmp);fclose(f);store_free();return 0;}
    unsigned loaded=0;
    for(unsigned s=0;s<nres;s++){
        StoreStem *e=store_stems+s;
        store_h[s]=snd_sfx_load_raw_buf((char *)tmp+e->off,e->bytes,e->rate,(uint16_t)e->bits,1);
        if(store_h[s]==SFXHND_INVALID)store_h[s]=0;else loaded++;
    }
    free(tmp);
    store_ram=memalign(32,(poolb-resb+31u)&~31u);
    if(!store_ram||fread(store_ram,1,poolb-resb,f)!=poolb-resb){fclose(f);store_free();return 0;}
    fclose(f);
    store_region_base=store_region_budget=STORE_AICA_BUDGET-resb;store_mode=1;
    dbgio_printf("S3K-C SFX store: %u resident stems (%u AICA bytes, %u loaded), %u stems / %u bytes in main RAM, %u-byte stage region\n",
        nres,resb,loaded,n-nres,poolb-resb,store_region_budget);
    return 1;
}
/* Make bank b current. Caller has fenced playback (or nothing is playing). */
static void store_select(unsigned b,int aiz_loops){
    for(unsigned s=store_nres;s<store_n;s++)if(store_h[s])store_unload(s);
    store_bank=(int)b;
    const uint8_t *bt=store_tables+store_bank_at[b],*rows=bt+16;
    for(unsigned i=0;i<1792;i++){
        Entry *e=&entries[i];unsigned s=store_rd16(rows+8u*i);
        entry_stem[i]=(uint16_t)s;
        e->frames=store_rd16(rows+8u*i+2);e->flags=rows[8u*i+4];e->mask=rows[8u*i+5];e->pan=rows[8u*i+6];
        e->offset=0;e->bits=4;
        e->rate=s!=0xffffu?store_stems[s].rate:32000u;e->bytes=s!=0xffffu?store_stems[s].bytes:0u;
    }
    /* Effects this bank never expected: borrow the rows (same stems) from the
       first bank that has them, so a request copies them in from main RAM
       instead of falling back to live synthesis. */
    for(unsigned id=17;id<256;id++){
        int have=0;for(unsigned k=0;k<7;k++)if(entries[id*7+k].flags)have=1;
        if(have)continue;
        for(unsigned d=1;d<=STORE_BANKS;d++){
            unsigned donor=d%STORE_BANKS;if(donor==b)continue;
            const uint8_t *dr=store_tables+store_bank_at[donor]+16;int found=0;
            for(unsigned k=0;k<7;k++)if(dr[8u*(id*7+k)+4])found=1;
            if(!found)continue;
            for(unsigned k=0;k<7;k++){
                unsigned i=id*7+k,s=store_rd16(dr+8u*i);Entry *e=&entries[i];
                entry_stem[i]=(uint16_t)s;e->frames=store_rd16(dr+8u*i+2);e->flags=dr[8u*i+4];e->mask=dr[8u*i+5];e->pan=dr[8u*i+6];
                e->rate=s!=0xffffu?store_stems[s].rate:32000u;e->bytes=s!=0xffffu?store_stems[s].bytes:0u;
            }
            break;
        }
    }
    spin_variants=s3k_music_rd32(bt);spin_duration=s3k_music_rd32(bt+4);spin_rise=s3k_music_rd32(bt+8);
    spin_left=spin_delay=0;reset_spin=1;memset(warned,0,sizeof warned);
    unsigned nload=s3k_music_rd32(bt+12),reserve=aiz_loops?STORE_AIZ_RESERVE:0u,loaded=0,bytes=0;
    store_region_budget=store_region_base>reserve?store_region_base-reserve:0u;
    const uint8_t *order=rows+1792u*8u;
    for(unsigned i=0;i<nload;i++){
        unsigned s=store_rd16(order+2u*i);
        if(store_region_used+store_cost(s)>store_region_budget)continue;  /* left for on-demand copy */
        if(store_acquire(s,1)){loaded++;bytes+=store_cost(s);}
    }
    dbgio_printf("S3K-C SFX store: bank %u, %u of %u stage stems preloaded (%u bytes), rest on demand\n",b,loaded,nload,bytes);
}
static sfxhnd_t entry_handle(unsigned i){
    if(!store_mode)return handles[i];
    return entry_stem[i]==0xffffu?0:store_acquire(entry_stem[i],0);
}
static void entry_played(unsigned i){
    if(!store_mode||entry_stem[i]==0xffffu)return;
    unsigned track=i%7u;
    if(store_chan_stem[track]!=entry_stem[i])store_channel_stopped(track);
    store_chan_stem[track]=entry_stem[i];store_mark_play(entry_stem[i]);
}
/* Continuous loop stem for id/track from the store (FM tracks 0/1 only). */
static unsigned store_cont_stem(unsigned id,unsigned t){
    if(!store_mode||id<0xbc||id>=0xbc+37u||t>6)return 0xffffu;
    return store_rd16(store_tables+store_cont_at+4u*((id-0xbcu)*7u+t));
}
static unsigned store_cont_ref(unsigned id,unsigned t){return store_tables[store_cont_at+4u*((id-0xbcu)*7u+t)+2];}
