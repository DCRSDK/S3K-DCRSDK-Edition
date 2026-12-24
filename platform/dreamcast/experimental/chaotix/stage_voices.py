"""Apply Sonic's common output gain without editing the supplied kit."""
from pathlib import Path
source=Path('chaotix-aica-fm-kit-perf86/reference/dc/sample_voices.c').read_text()
old='floorf(gain * 255 + .5f)'
assert source.count(old)==1,'Unexpected kit gain expression'
source=source.replace(old,'floorf(gain * (3.0f / 8) * s3k_audition_fm_gain * 255 + .5f)')
target=Path('build/sonic_sample_voices.c');target.parent.mkdir(exist_ok=True)
target.write_text('/* Sonic FM/PSG mix gain; original kit remains intact. */\n'
                  'extern float s3k_audition_fm_gain;\n'+source)
