"""Conservative stage sound reachability from original object layouts and code.

This is a static upper bound, not a claim that every branch executes in one run.
Keep provenance so bank membership can be reviewed against the original game.
"""
import collections
import json
import pathlib
import re

ROOT = pathlib.Path(__file__).resolve().parent.parent
ASM = ROOT.parents[2] / 'skdisasm'
STAGES = 'AIZ HCZ MGZ CNZ FBZ ICZ LBZ MHZ SOZ LRZ SSZ DEZ DDZ Ending ALZ BPZ DPZ CGZ EMZ Gumball Pachinko Slots LRZ3 DEZ3 SpecialStage'.split()

def audit():
    sounds = {name: int(value, 16) for name, value in re.findall(
        r'^(sfx_\w+)\s+ds\.b\s+1\s*;\s*\$([\da-fA-F]+)',
        (ASM / 'sonic3k.constants.asm').read_text(), re.M)}
    blocks = collections.defaultdict(list)
    nexts = collections.defaultdict(set)
    current = None
    last = ''
    ended = False
    for line_no, raw in enumerate((ASM / 'sonic3k.asm').read_text().splitlines(), 1):
        if '; End of function' in raw:
            ended = True
        line = raw.split(';')[0].strip()
        match = re.match(r'^(\w+):\s*(.*)', line)
        if match:
            label, line = match.groups()
            blocks[label]
            if current and not ended and not re.match(r'^(?:rts|rte|bra(?:\.[sw])?|jmp|dc\.|dcb\.|ds\.|binclude|include|even|align|incbin|vintptr|gmptr|\w+\s+(?:equ|=))', last, re.I):
                nexts[current].add(label)
            current, ended, last = label, False, ''
        if current and line:
            blocks[current].append((line_no, line))
            last = line
    labels = set(blocks) | set(nexts)
    # Generic dispatchers must be entered through the stage-specific roots below.
    blocked = {'LevelSetupArray', 'LevelEventArray', 'Sprite_Listing3', 'Sprite_ListingK',
               'GameModeArray', 'GameModeIndex', 'Level', 'ScreenEvents', 'Load_Sprites_Index'}
    blocked.update(label for label in labels if label.startswith(('GameMode_', 'VInt_ID_')))
    edges = {label: set(nexts[label]) for label in labels}
    uses = collections.defaultdict(list)
    for label, lines in blocks.items():
        for line_no, line in lines:
            tokens = set(re.findall(r'\b\w+\b', line))
            edges[label].update((tokens & labels) - blocked - {label})
            for token in tokens & sounds.keys():
                uses[label].append((sounds[token], token, line_no))
    pointers = []
    for index in (1, 2):
        text = (ASM / f'Levels/Misc/Object pointers - SK Set {index}.asm').read_text()
        pointers.append(re.findall(r'\bdc\.l\s+(\w+)', text))
    common = {'Obj_Sonic', 'Obj_Tails', 'Obj_Knuckles', 'Obj_Ring', 'Obj_Monitor',
              'Obj_EndSign', 'Obj_LevelResults', 'Obj_GameOver', 'SaveScreen'}
    # Cross-check the translated implementation: local enums and ROM-prefixed
    # names are deliberately included (the old prefix scan missed both).
    headers = '\n'.join(p.read_text() for p in (ROOT / '../../include').resolve().glob('*.h'))
    def c_uses(stage):
        prefix = 'special_stage' if stage == 'SpecialStage' else stage.lower()
        paths = [p for p in (ROOT / 'src').glob('*.c')
                 if re.search(r'(?:^|_)' + re.escape(prefix) + r'(?:[12]?_|[12]?\.|[12]?$)', p.name)]
        found = {}
        for path in paths:
            text = path.read_text()
            symbols = dict(sounds)
            for name, value in re.findall(r'\b(\w+)\s*(?:=|\s+)\s*(0x[\da-fA-F]+)[uUlL]*\b', headers + '\n' + text):
                if re.search(r'sfx|sound', name, re.I):
                    symbols[name] = int(value, 16)
            for no, line in enumerate(text.splitlines(), 1):
                for token in re.findall(r'\b\w+\b', line.split('//')[0]):
                    value = symbols.get(token, 0)
                    if 0x33 <= value < 0xe0:
                        found.setdefault(value, dict(name=token, c_file=path.name, line=no))
                for value in re.findall(r'\b(?:s3k_play_(?:sfx|music)|play_sfx|sfx)\s*\([^;]*?\b(0x[\da-fA-F]+)', line):
                    value = int(value, 16)
                    if 0x33 <= value < 0xe0:
                        found.setdefault(value, dict(name=f'SFX_{value:02X}', c_file=path.name, line=no))
        return found
    stages = []
    for zone, stage in enumerate(STAGES):
        aliases = [stage]
        if stage == 'LRZ3': aliases += ['HPZ']
        if stage == 'DEZ3': aliases += ['HPZS']
        roots = set(common)
        if stage == 'SpecialStage':
            roots.add('SpecialStage')
        roots.update(label for label in labels if any(re.match(
            re.escape(alias) + r'(?:[123])?_(?:ScreenInit|BackgroundInit|ScreenEvent|BackgroundEvent|Resize)$', label) for alias in aliases))
        if zone in range(14, 19):
            roots.update(('Comp_ScreenInit', 'Comp_ScreenEvent', 'Obj_Sonic2P', 'Obj_Tails2P'))
        layout_stage = stage.upper() if stage == 'Ending' else stage
        layout_files = sorted((ASM / 'Levels' / layout_stage / 'Object Pos').glob('*.bin'))
        if stage in ('LRZ3', 'DEZ3'):
            layout_files = sorted((ASM / 'Levels' / stage[:3] / 'Object Pos').glob('3*.bin'))
            layout_files += sorted((ASM / 'Levels/HPZ/Object Pos').glob('*.bin'))
        elif stage in ('LRZ', 'DEZ'):
            layout_files = [p for p in layout_files if not p.stem.startswith('3')]
        table = pointers[0 if zone < 7 or 14 <= zone < 22 else 1]
        object_ids = set()
        for path in layout_files:
            data = path.read_bytes()
            for offset in range(0, len(data) - 5, 6):
                if data[offset:offset+2] == b'\xff\xff':
                    break
                ident = data[offset+4]
                object_ids.add(ident)
                if ident < len(table):
                    roots.add(table[ident])
        queue = collections.deque(sorted(roots & labels))
        parent = {label: None for label in queue}
        found = {}
        while queue:
            label = queue.popleft()
            for ident, token, line_no in uses[label]:
                if ident not in found:
                    chain, node = [], label
                    while node is not None:
                        chain.append(node)
                        node = parent[node]
                    found[ident] = dict(name=token, line=line_no, path=list(reversed(chain)))
            for target in sorted(edges.get(label, set()) - blocked):
                if target not in parent:
                    parent[target] = label
                    queue.append(target)
        for alias in aliases:
            for ident, evidence in c_uses(alias).items():
                found.setdefault(ident, evidence)
        stages.append(dict(zone=zone, stage=stage, roots=sorted(roots),
                           layouts=[str(p.relative_to(ASM)) for p in layout_files],
                           object_ids=sorted(object_ids), visited=len(parent),
                           sounds={f'{k:02x}': v for k, v in sorted(found.items())}))
    result = dict(method='Conservative ASM reference graph plus placed objects; both acts and all characters. Indirect dispatch and untranslated C differences require review.', stages=stages)
    (ROOT / 'stage_sfx_usage.json').write_text(json.dumps(result, indent=2) + '\n')
    for stage in stages:
        print(stage['zone'], stage['stage'], len(stage['sounds']), stage['visited'])
    return result

if __name__ == '__main__':
    audit()
