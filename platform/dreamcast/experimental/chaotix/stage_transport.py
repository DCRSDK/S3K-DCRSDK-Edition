"""Create a checked I/O-only adaptation; the supplied Perf86 kit stays intact."""
from pathlib import Path
source=Path('chaotix-aica-fm-kit-perf86/reference/dc/sample_aica.c').read_text()
def once(old,new):
    global source
    if source.count(old)!=1: raise RuntimeError(f'Unexpected transport source: {old!r}')
    source=source.replace(old,new,1)
once('COMMAND_LEAD_TICKS = 176,','COMMAND_LEAD_TICKS = SONIC_DAC_LEAD_TICKS,')
once('command.time / 5','sonic_dac_timeline_ticks(command.time)')
start=source.index('void chaotix_dc_sample_aica_commit(uint64_t time)')
end=source.index('\n}\n',start)+3
old=source[start:end]
assert 'clock_slew_ticks' in old and 'clock_rebase_ticks' in old
source=source[:start]+'''void chaotix_dc_sample_aica_commit(uint64_t time)
{
    if (!clock_started) chaotix_dc_sample_aica_start_clock();
    mutex_lock(&pending_lock);
    assert(time >= committed_time);
    /* DAC keeps playing through a producer stall. FM must keep its matching
       origin too; independently rebasing it changes the combined beat phase. */
    committed_time = time;
    mutex_unlock(&pending_lock);
}
'''+source[end:]
once('FILE *file = fopen(chaotix_dc_bank_path(), "rb");','FILE *file = s3k_audition_bank_open();')
if source.count('fclose(file);')!=2: raise RuntimeError('Unexpected bank close count')
source=source.replace('fclose(file);','s3k_audition_bank_close(file);')
once('    bool ok = true;\n    uint8_t chunk[4096]',
     '    s3k_audition_stage("bank metadata validated");\n    bool ok = true;\n    uint8_t chunk[4096]')
once('        for (unsigned index = 0; ok && index < bank.wave_count; index++) {',
     '        for (unsigned index = 0; ok && index < bank.wave_count; index++) {\n'
     '            if (!(index & 1023)) s3k_audition_stage("validating bank loops");')
once('    resident_wave = calloc(bank.wave_count, sizeof(*resident_wave));',
     '    s3k_audition_stage("AICA sample allocation");\n'
     '    resident_wave = calloc(bank.wave_count, sizeof(*resident_wave));')
once('    for (; ok && allocated_channels < SAMPLE_SLOTS; allocated_channels++) {',
     '    s3k_audition_stage("PSG upload complete; allocating channels");\n'
     '    /* Sonic streams its DAC separately; reserve the four unused 32X slots. */\n'
     '    for (; ok && allocated_channels < NATIVE_PCM_FIRST; allocated_channels++) {')
once('    chaotix_dc_sample_voices_begin(&bank);',
     '    s3k_audition_stage("channels allocated; initializing voices");\n'
     '    chaotix_dc_sample_voices_begin(&bank);')
target=Path('build/sonic_sample_aica.c');target.parent.mkdir(exist_ok=True)
target.write_text('/* Generated I/O adaptation; see original kit PROVENANCE.md. */\n'
                  '#include "audition_io.h"\n#include "sonic_dac.h"\n'+source)
