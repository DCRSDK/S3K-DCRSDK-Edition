"""Validate audited stage membership and write the reviewable bank inventory."""
import json
import pathlib

root = pathlib.Path(__file__).resolve().parent.parent
usage = json.loads((root / 'stage_sfx_usage.json').read_text())
manifest = json.loads((root / 'sfx_manifest.json').read_text())
banks = {b['name']: b for b in manifest['banks']}
lines = ['# Stage-dependent ADPCM effects', '',
         'Requirements conservatively include both acts, all characters, placed objects, child objects, bosses, stage events and menu sounds. Shared object branches may include effects that a particular playthrough never triggers. This is static coverage, not an exhaustive runtime proof.', '',
         'Each sound has source provenance in `stage_sfx_usage.json`. Finite effects that the current recorder cannot capture remain live; they are listed below rather than silently removed for space.', '',
         '| Stage | Bank | ADPCM effects | AICA sample bytes | Required effects still live |',
         '|---|---|---:|---:|---|']
for stage in usage['stages']:
    bank = banks[f'zone{stage["zone"]:02x}']
    effects = {e['id']: e for e in bank['effects']}
    required = set(bank['priority_ids'])
    assert {int(i, 16) for i in stage['sounds']} <= required
    assert bank['pool_bytes'] <= manifest['budget']
    for ident, effect in effects.items():
        if ident >= 0x33 and effect['hardware']:
            assert ident in required, (stage['stage'], ident, 'unrelated filler')
        if ident in required:
            assert effect['reason'] not in ('resident memory budget', 'not used by this stage')
    live = [f'{i:02X} {stage["sounds"].get(f"{i:02x}", {}).get("name", "")}'
            for i in sorted(required) if i >= 0x33 and not effects[i]['hardware']]
    lines.append(f'| {stage["stage"]} | {bank["name"]} | {sum(e["hardware"] for e in effects.values() if e["id"] >= 0x33)} | {bank["pool_bytes"]:,} | {", ".join(live) or "None"} |')
    lines += []
special = banks['zone18']
for ident in (0x65, 0x66, 0x6a):
    assert next(e for e in special['effects'] if e['id'] == ident)['hardware']
for zone, ident in ((0, 0x59), (0, 0x83), (0, 0x7e), (1, 0x7e), (7, 0x89)):
    assert next(e for e in banks[f'zone{zone:02x}']['effects'] if e['id'] == ident)['hardware']
assert '89' not in usage['stages'][0]['sounds']
lines += ['', '## Per-stage inventory', '']
for stage in usage['stages']:
    bank = banks[f'zone{stage["zone"]:02x}']
    effects = {e['id']: e for e in bank['effects']}
    lines += [f'### {stage["stage"]}', '',
              ', '.join(f'{ident.upper()} {e["name"]}' + (' (live)' if not effects[int(ident,16)]['hardware'] else '') for ident, e in stage['sounds'].items()), '']
(root / 'STAGE_SFX_BANKS.md').write_text('\n'.join(lines) + '\n')
print('Stage banks: provenance coverage, no filler, no budget evictions, stage essentials and Blue Sphere selection OK')
