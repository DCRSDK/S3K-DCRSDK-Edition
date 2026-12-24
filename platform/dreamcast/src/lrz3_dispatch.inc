/* R40 (zone $16 only: Lava Reef boss act / autoscroll / lava-floor bomb sequence).
   Shared object codes take the full 172-handler scan (R39). In this zone the boss's
   children spend their time in common routines whose owner is always the final
   handler, s3k_level_objects_call: about 30 such dispatches a frame, 5,000+ handler
   calls. These (code, callback at $34) pairs, profiled from the zone's own run, go to
   that handler first; if it ever declines, the normal full scan runs unchanged. */
static const uint32_t lrz3_direct_pairs[][2]={
    {0x083f68u,0x0852a0u},{0x085102u,0x000000u},{0x01f45eu,0x000000u},
    {0x068d88u,0x0852a0u},{0x068d88u,0x068ddeu},{0x08488au,0x083e70u},
    {0x083f4au,0x0852a0u},{0x083d84u,0x083e70u},{0x01f3f2u,0x000000u},
};
/* R55 (zone $00 only: Angel Island, both acts). The 17 November sync's audit counts every code that
   the LRZ3, MHZ and LBZ cutscene handlers' files mention as theirs (they call back into the dispatcher),
   so AIZ's common routines all take the full scan; in AIZ only s3k_level_objects_call ever claims them.
   Profiled on the host from AIZ1 and AIZ2 runs (codes with 100+ full scans, every one claimed by that
   handler); any callback. If it ever declines, the normal full scan runs unchanged. Sorted. */
static const uint32_t aiz_direct_codes[]={
    0x006e6eu,0x018164u,0x01d566u,0x01ec6cu,0x01faf2u,0x01fd08u,0x022442u,0x02248au,
    0x02251eu,0x02257eu,0x022ef4u,0x023050u,0x024090u,0x024d68u,0x02b26cu,0x02b380u,
    0x02b962u,0x02bf20u,0x02bf5au,0x02c1f0u,0x02c2a6u,0x02c2dcu,0x02c312u,0x02c348u,
    0x02c778u,0x02cfa8u,0x050390u,0x050458u,0x0504b4u,0x0505a4u,0x0505dcu,0x050632u,
    0x05068au,0x050700u,0x065c04u,0x067b66u,0x067d42u,0x0691c8u,0x06923eu,0x069622u,
    0x069738u,0x069908u,0x06998au,0x085102u,0x0868b6u,0x086d5eu,0x0872ccu,0x08741cu,
    0x08744cu,0x08778cu,0x08780au,0x08782cu,
};
static int aiz_direct(uint32_t code){
    unsigned lo=0,hi=(unsigned)(sizeof aiz_direct_codes/sizeof aiz_direct_codes[0]);
    while(lo<hi){unsigned mid=(lo+hi)/2u;if(aiz_direct_codes[mid]<code)lo=mid+1u;else hi=mid;}
    return lo<(unsigned)(sizeof aiz_direct_codes/sizeof aiz_direct_codes[0])&&aiz_direct_codes[lo]==code;
}
/* R57 (zone $01 only: Hydrocity, both acts): the same over-wide shared list as AIZ (R55). The water walls /
   geysers that launch the player out of the tunnels spawn dozens of debris pieces (loc_301DE and family) and
   the fans run every frame; each piece took the full scan. Profiled on the host from HCZ1/HCZ2 runs plus warps
   to the three HCZ1 water walls ($0A00,$580 / $19B0,$7F0 / $2F50,$6F0); every code listed was claimed by
   s3k_level_objects_call. Any callback; if it declines, the normal full scan runs. Sorted. */
static const uint32_t hcz_direct_codes[]={
    0x018164u,0x01d566u,0x01edb0u,0x01ef3eu,0x01f244u,0x021568u,0x022ef4u,0x023050u,
    0x024090u,0x0240e2u,0x02c62cu,0x02f938u,0x02fe34u,0x02feb2u,0x030106u,0x03011au,
    0x0301a8u,0x0301deu,0x03021cu,0x03023eu,0x03064eu,0x030834u,0x030850u,0x030b58u,
    0x030decu,0x030e8cu,0x0311c4u,0x0384b2u,0x0510dau,
};
static int code_in(const uint32_t *list,unsigned n,uint32_t code){
    unsigned lo=0,hi=n;
    while(lo<hi){unsigned mid=(lo+hi)/2u;if(list[mid]<code)lo=mid+1u;else hi=mid;}
    return lo<n&&list[lo]==code;
}
static int lrz3_direct(const S3kMemory *m,uint32_t code,uint32_t object){
    if(m->ram[0xfe10u]==0x00u)return aiz_direct(code&0xffffffu);   /* R55: Angel Island */
    if(m->ram[0xfe10u]==0x01u)return code_in(hcz_direct_codes,(unsigned)(sizeof hcz_direct_codes/sizeof hcz_direct_codes[0]),code&0xffffffu);   /* R57: Hydrocity */
    if(m->ram[0xfe10u]!=0x16u)return 0;                       /* Current_zone */
    uint32_t cb=s3k_be32(m->ram+((object+0x34u)&65535u))&0xffffffu;code&=0xffffffu;
    for(unsigned i=0;i<sizeof lrz3_direct_pairs/sizeof lrz3_direct_pairs[0];i++)
        if(lrz3_direct_pairs[i][0]==code&&lrz3_direct_pairs[i][1]==cb)return 1;
    return 0;
}
