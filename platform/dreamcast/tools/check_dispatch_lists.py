"""TONGARA-EXTRAS: are src/objects_dispatch_lists.inc's lists the ones for these sources? Prints "ok" or "stale".
With --stamp, writes the sources' sum into it (tools/make_dispatch_lists.sh, once the lists are made)."""
import hashlib,pathlib,sys
root=pathlib.Path(__file__).resolve().parent.parent
lists=root/'src/objects_dispatch_lists.inc'
# sources with no object handlers in them: the sound, the menus' own screens, the pictures
others={'ym2612_exact.c','audio_mix.c','psg.c','dcrsdk_fm_mix.c','host_audio.c','dcrsdk_music_assets.c','dcrsdk_soundtrack.c',
        'dcrsdk_credits_screen.c','dcrsdk_art_dare.inc','dcrsdk_art_team.inc','edition_menu.c','dcrsdk_options.c','dcrsdk_options_menu.c'}
h=hashlib.sha256()
for p in sorted(list((root/'src').glob('*.c'))+list((root/'src').glob('*.inc'))+list((root/'include').glob('*.h')),key=lambda p:(p.parent.name,p.name)):
    if p!=lists and p.name not in others: h.update(p.name.encode()+b'\0'+p.read_bytes().replace(b'\r\n',b'\n'))
stamp='/* sources: '+h.hexdigest()+' */'
if not lists.exists(): print('stale');sys.exit()
text=lists.read_text()
first,_,rest=text.partition('\n')
if '--stamp' in sys.argv:
    lists.write_text(stamp+'\n'+(rest if first.startswith('/* sources:') else text),newline='\n')
print('ok' if '--stamp' in sys.argv or first==stamp else 'stale')
