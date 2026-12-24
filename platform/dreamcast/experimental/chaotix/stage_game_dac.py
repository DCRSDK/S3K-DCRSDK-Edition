"""Game stalls preserve DAC source samples; FM follows the inserted silence."""
from pathlib import Path
p=Path(__file__).parent
s=(p/'sonic_dac_stream.c').read_text()
s=s.replace('static atomic_uint underruns,overruns,skipped;','static atomic_uint underruns,overruns,skipped,inserted;')
s=s.replace('underruns=overruns=skipped=0;','underruns=overruns=skipped=inserted=0;')
old='if(count<frames) {memset(transfer+count,0,(frames-count)*4);underruns++;}'
assert s.count(old)==1
s=s.replace(old,'if(count<frames) {memset(transfer+count,0,(frames-count)*4);underruns++;atomic_fetch_add(&inserted,frames-count);}')
assert s.count('read_at,r+frames,')==1
s=s.replace('read_at,r+frames,','read_at,r+count,')
s=s.replace('void sonic_dac_stream_report(void) {','void sonic_dac_stream_report(void) {\n    s3k_audition_log("Game DAC: inserted silence=%u frames; source retained\\n",atomic_load(&inserted));')
s+='\nuint32_t s3k_game_dac_delay_ticks(void){\n const uint64_t rate=22050u*((SONIC_DAC_RATE*1024u)/22050u);\n return (uint32_t)((uint64_t)atomic_load(&inserted)*4410u*1024u/rate);\n}\n'
(p/'build/game_dac_stream.c').write_text(s)
