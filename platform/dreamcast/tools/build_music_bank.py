"""Build ROM-derived music assets; unresolved loops fail visibly rather than looping intros."""
import concurrent.futures, json, pathlib, struct, subprocess, sys
root=pathlib.Path(__file__).resolve().parent.parent
rom=pathlib.Path(sys.argv[1]).resolve() if len(sys.argv)>1 else root/"disc/Sonic3K.md"
out=root/"disc/music";out.mkdir(parents=True,exist_ok=True)
ids=list(range(1,0x33))+[0xdc,0xff]
speed_ids=set(range(1,0x18))|set(range(0x20,0x25))|{0x2c}
jobs=[(i,t,"") for i in ids for t in ([0,8] if i in speed_ids else [0])]
# Fast-tempo copies also on the disc (and played by music_control.c) for these songs
jobs+=[(i,8,"") for i in (0x18,0x19,0x1a,0x1b,0x1c,0x1d,0x1f,0x25,0x26)]
# TONGARA-EXTRAS: the special stage ($1C) speeds its music up in steps every 30 seconds (45 in Blue Sphere
# mode): tempo $20, $18, $10, then $08 at top speed (loc_905C). Its other three, so music_control.c follows each.
SPECIAL_STAGE_TEMPOS=True   # TONGARA-EXTRAS: (False: as before; prepare_music.py has the same switch)
if SPECIAL_STAGE_TEMPOS: jobs+=[(0x1c,t,"") for t in (0x20,0x18,0x10)]   # TONGARA-EXTRAS
# DCRSDK Edition SOUNDTRACK: every other version src/dcrsdk_soundtrack.c can choose, read from its own table so
# the two cannot drift. Sonic 3's versions -> <id>-s3-<tempo>.s3p; song $26's songs from outside the ROM ->
# 26-1103/-0517/-0525-00.s3p (music_control.c's names). Header ids are unique per file for prepare_music.py.
import re
src=(root/"src/dcrsdk_soundtrack.c").read_text()
seen=set()
# TONGARA-EXTRAS: no loop hints: build_music.c reads every song's loops from its own SMPS data, Sonic 3's
# Data Select ($2F) too. Was: LOOP_HINTS={0x2f:" loop=57:3641"}, given for the old whole-driver hash.
LOOP_HINTS={}
# A row's proto place (the S3 1103 songs, banks $83-$8A) -> <id>-1103-<tempo>.s3p, header id $40|id.
ROW=r"\{ 0x([0-9a-f]+)u, DCRSDK_FEATURE_\w+, \{ 0x([0-9a-f]+)u, 0x([0-9a-f]+)u \}, \{ 0x([0-9a-f]+)u, 0x([0-9a-f]+)u \}(?:, \{ (?:0x)?([0-9a-f]+)u, (?:0x)?([0-9a-f]+)u \}, \w+)? \}"
proto_seen=set()
for song,own_bank,own_pointer,bank,pointer,pbank,ppointer in re.findall(ROW,src):
    i=int(song,16)
    if pbank and int(pbank,16) and i not in proto_seen:
        proto_seen.add(i)
        for t in ([0,8] if i in speed_ids or i==0x1f else [0]):
            jobs.append((i,t,f"place={pbank}:{ppointer}:{0x40|i:x}","1103"))
    if i in seen or (bank,pointer)==(own_bank,own_pointer):continue   # no Sonic 3 version: the game's own
    seen.add(i)
    for t in ([0,8] if i in speed_ids else [0]):
        jobs.append((i,t,f"place={bank}:{pointer}:{0x80|i:x}"+LOOP_HINTS.get(i,""),"s3"))
# SUPER THEME's S3 1103: the 1103 prototype's unused song $2E through the invincibility song ($2C)
_b,_p=re.search(r"super_1103 = \{ 0x([0-9a-f]+)u, 0x([0-9a-f]+)u \}",src).groups()
jobs+=[(0x2c,t,f"place={_b}:{_p}:6c","1103") for t in (0,8)]
# Sonic 3's All Clear ($32), chosen on the BIG ARMS page (outside the songs[] table)
_b,_p=re.search(r"all_clear_sonic_3 = \{ 0x([0-9a-f]+)u, 0x([0-9a-f]+)u \}",src).groups()
jobs.append((0x32,0,f"place={_b}:{_p}:b2","s3"))
for name,tag,hid in (("prototype_ending","1103",0xd0),("credits_0517","0517",0xd1),("credits_0525","0525",0xd2),("endless_select","credits",0xd3)):   # TONGARA-EXTRAS: the CREDITS screen's last
    bank,pointer=re.search(name+r" = \{ 0x([0-9a-f]+)u, 0x([0-9a-f]+)u \}",src).groups()
    jobs.append((0x26,0,f"place={bank}:{pointer}:{hid:x}",tag))
jobs=[j if len(j)==4 else j+("",) for j in jobs]
# TONGARA-EXTRAS: no fast copy of a song the game never speeds up. Every new song resets the tempo (zPlayMusic's
# zStopAllSound; only the 1-up keeps it), so a song is only fast if the tempo is raised while it plays: the
# competition zones ($20-$24) never raise it, and Knuckles' theme ($1F), the title ($25) and the credits ($26)
# play where no speed shoes can start. A missing fast copy plays at normal speed (music_control.c).
NEVER_SPED_UP=True   # TONGARA-EXTRAS: (False: their fast copies made, as before)
if NEVER_SPED_UP: jobs=[j for j in jobs if not (j[1]==8 and j[0] in (0x1f,0x20,0x21,0x22,0x23,0x24,0x25,0x26))]   # TONGARA-EXTRAS
def build(job):
    i,t,variant,tag=job;path=out/(f"{i:02x}-{tag}-{t:02x}.s3p" if tag else f"{i:02x}-{t:02x}.s3p")
    extra=variant.split()+[str(root/"disc")] if variant else []
    p=subprocess.run([str(root/"build_music.exe"),str(rom),str(path),f"{i:x}",f"{t:x}"]+extra,capture_output=True,text=True)
    result={"id":i,"tempo":t,"variant":tag,"ok":p.returncode==0,"message":(p.stdout+p.stderr).strip()}
    if p.returncode==0:
        h=struct.unpack("<9I",path.read_bytes()[4:40]);result.update(rate=h[0],samples=h[1],loop_start=h[2],loop_end=h[3],loop=bool(h[4]))
    print(result["message"],flush=True);return result
if __name__=='__main__':   # (make_music.py takes the list of jobs from here)
    with concurrent.futures.ThreadPoolExecutor(max_workers=4) as pool: results=list(pool.map(build,jobs))
    (root/"music_manifest.json").write_text(json.dumps(results,indent=2)+"\n")
    print(f"{sum(x['ok'] for x in results)}/{len(results)} assets built; see music_manifest.json")
