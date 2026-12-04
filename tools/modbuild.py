#!/usr/bin/env python3
"""KFIV native mod linker, frozen retail inputs; run from repository root."""
import argparse
import hashlib
import json
import os
import re
import shutil
import struct
import subprocess
from pathlib import Path
from elftools.elf.elffile import ELFFile
from elf_pack import repack_extended, Elf, check_mapping
from mod_compile_cache import CompileCache, toolchain_key, public_headers_isolated, headers_hash as scoped_headers_hash, headers_closed, PUBLIC, ALL

ROOT = Path(__file__).resolve().parents[1]
os.chdir(ROOT)
MOD = Path('build/mod')
BASE = MOD / 'baseline'
MANIFEST = BASE / 'manifest.json'
LD = 'tools/cc/binutils-2.10-ee/bin/ld'
SECS = ('.text', '.vutext', '.reginfo', '.data', '.vudata', '.rodata', '.lit4', '.sdata', '.sbss', '.bss', '.vubss')
MEM_END = 0x01E80000  # Key Config v2: provisional ceiling; leaves 512 KiB below _stack
EXPECTED = '87615665d1a4a88e57942126a03ab7ad03cd42c6'
CRT = 'src/sce/crt0.s'


def die(msg):
    raise SystemExit('modbuild: ' + msg)


def run(*args, env=None):
    subprocess.run([str(x) for x in args], check=True, env=env)


def digest(path):
    return hashlib.sha256(Path(path).read_bytes()).hexdigest()


def align(n, a):
    return (n + a - 1) // a * a


def obj(src):
    return 'build/' + src + '.o'


def frozen(src):
    return str(BASE / 'objects' / (src + '.o'))


def outobj(src):
    return str(MOD / 'objects' / (src + '.o'))


def retail_inventory():
    return {str(p): digest(p) for root in ('src/game', 'src/sce') for p in sorted(Path(root).rglob('*')) if p.is_file() and p.suffix in ('.c', '.s')}


def headers_hash():
    h = hashlib.sha256()
    for p in sorted([p for root in ('src/game', 'src/sce', 'src/mod', 'include') for p in Path(root).rglob('*') if p.is_file() and p.suffix in ('.h', '.inc')]):
        h.update(str(p).encode() + b'\0' + p.read_bytes() + b'\0')
    return h.hexdigest()


def read_elf(path):
    with open(path, 'rb') as f:
        e = ELFFile(f)
        sections = {s.name: (s['sh_addr'], s['sh_size'], max(1, s['sh_addralign']), s['sh_type']) for s in e.iter_sections() if s['sh_flags'] & 2}
        data = {s.name: s.data() for s in e.iter_sections() if s['sh_flags'] & 2 and s['sh_type'] != 'SHT_NOBITS' and s['sh_size']}
        sym = e.get_section_by_name('.symtab')
        if sym is None:
            die(f'{path} has no symbol table')
        symbols = {}
        abs_syms = {}
        local_data = []
        common = []
        for s in sym.iter_symbols():
            idx = s['st_shndx']
            if idx == 'SHN_COMMON' or idx == 'SHN_MIPS_SCOMMON' or idx == 0xff03:
                common.append((s.name, s['st_size'], s['st_value'], str(idx)))
            sec = e.get_section(idx).name if isinstance(idx, int) and idx < e.num_sections() else str(idx)
            if s['st_info']['bind'] == 'STB_LOCAL' and s.name and not s.name.startswith('.') and sec in ('.data', '.rodata', '.bss', '.sdata', '.sbss') and s['st_info']['type'] in ('STT_OBJECT', 'STT_NOTYPE'):
                local_data.append((s.name, sec, s['st_value'], s['st_size']))
            if s['st_info']['bind'] not in ('STB_GLOBAL', 'STB_WEAK') or not s.name or idx == 'SHN_UNDEF':
                continue
            symbols[s.name] = (s['st_value'], sec)
            if idx == 'SHN_ABS':
                abs_syms[s.name] = s['st_value']
        relocs = {s.name: s.data() for s in e.iter_sections() if s['sh_type'] in ('SHT_REL', 'SHT_RELA') and not s.name.endswith('.mdebug')}
        segments = [dict(v=s['p_vaddr'], p=s['p_paddr'], offset=s['p_offset'], filesz=s['p_filesz'], memsz=s['p_memsz'], flags=s['p_flags'], align=s['p_align']) for s in e.iter_segments() if s['p_type'] == 'PT_LOAD']
        return dict(sections=sections, data=data, symbols=symbols, abs=abs_syms, common=sorted(common), local_data=sorted(local_data), relocs=relocs, segments=segments, entry=e.header['e_entry'], machine=e.header['e_machine'], elfclass=e.elfclass, little=e.little_endian, flags=e.header['e_flags'])


def rom(path):
    with open(path, 'rb') as f:
        e = ELFFile(f)
        loads = [s for s in e.iter_segments() if s['p_type'] == 'PT_LOAD']
        if len(loads) != 1:
            die(f'{path}: expected one PT_LOAD for retail comparison')
        return loads[0].data()


def init():
    if MANIFEST.exists():
        die(f'baseline already exists: {BASE}; do not overwrite it')
    if Path('src/mod').exists() and any(Path('src/mod').rglob('*.c')):
        die('initialize before adding mod source files')
    needed = ['build/kfiv.elf', 'build/kfiv.map', 'build/kfiv.ld', 'build/link_order.us.txt', 'config/undefined_syms_auto.txt', 'config/undefined_funcs_auto.txt']
    for p in needed:
        if not Path(p).is_file():
            die(f'missing {p}; finish the matching build first')
    if hashlib.sha1(rom('build/kfiv.elf')).hexdigest() != EXPECTED:
        die('matching ELF does not reproduce the expected retail ROM')
    # The source snapshot must be the same revision used to create the retail objects.
    if Path('.git').exists():
        status = subprocess.check_output(['git', 'status', '--porcelain', '--', 'src', 'include', 'config/kfiv.us.ld.in', 'tools/compile_c.sh'], text=True)
        if status.strip():
            die('commit/restore the clean source tree before init; unexpected source changes:\n' + status)
    srcs = [s.strip() for s in Path(needed[3]).read_text().splitlines() if s.strip() and not s.lstrip().startswith('#')]
    if len(srcs) != len(set(srcs)) or CRT not in srcs:
        die('unexpected retail unit list')
    if BASE.exists():
        die('incomplete prior init; inspect and remove only build/mod/baseline before retrying')
    for s in srcs:
        if not Path(obj(s)).is_file() or not Path(s).is_file():
            die(f'missing unit or object: {s}')
    BASE.mkdir(parents=True)
    for p in needed:
        shutil.copy2(p, BASE / Path(p).name)
    hashes = {}
    for s in srcs:
        target = Path(frozen(s)); target.parent.mkdir(parents=True, exist_ok=True)
        shutil.copy2(obj(s), target)
        hashes[s] = digest(s)
    shutil.copy2('src/game/input/input.c', BASE / 'input.c')
    MANIFEST.write_text(json.dumps(dict(srcs=srcs, hashes=hashes, inventory=retail_inventory(), headers=headers_hash(), compiler=digest('tools/compile_c.sh')), indent=2) + '\n')
    print(f'FROZEN BASELINE OK: {len(srcs)} units, ROM SHA-1 {EXPECTED}')


def compile_new(src, dest):
    # Upstream compile_c.sh uses -G8 for the assembler even when GAME_CFLAGS
    # overrides GCC. New extension units need -G0 at both stages.
    gcc = ROOT / 'tools/cc/ee-gcc2.9-991111'
    assembler = ROOT / 'build/ee-as-2.9-fill'
    if not assembler.is_file():
        die('period game assembler missing; retain build/ee-as-2.9-fill from matching build')
    target = ROOT / dest
    target.parent.mkdir(parents=True, exist_ok=True)
    asm = target.with_suffix('.s')
    includes = [ROOT / 'include'] + sorted(p for p in (ROOT / 'src/sce').iterdir() if p.is_dir()) + [ROOT / 'src/game', ROOT / 'src/mod']
    env = ROOT / 'tools/period_env.sh'
    subprocess.run([str(env), str(gcc / 'ee-gcc'), '-B' + str(gcc / 'gcc-lib/ee/2.9-ee-991111-01') + '/', '-S', '-O2', '-mips3', '-EL', '-nostdinc', '-G', '0', *['-I' + str(p) for p in includes], '-o', str(asm), Path(src).name], cwd=Path(src).parent, check=True)
    run(env, assembler, '-EL', '-mcpu=5900', '-mabi=eabi', '-G', '0', '-o', target, asm)


def build_crt():
    s = Path(CRT).read_text()
    for part in ('%hi(_end)', '%lo(_end)'):
        if s.count(part) != 2:
            die(f'unexpected crt0 layout ({part})')
        s = s.replace(part, part.replace('_end', '_mod_clear_end'), 1)
    asm = MOD / 'crt0.extended.s'
    asm.write_text(s)
    target = str(MOD / 'crt0.extended.o')
    run('tools/period_env.sh', 'tools/cc/ee-gcc2.96/bin/as', '-EL', '-mcpu=5900', '-mabi=eabi', '-G', '0', '-o', target, asm)
    return target


def shape(e, ignore=()):
    return {s: (v[1], v[2], v[3]) for s, v in e['sections'].items() if v[1] and s not in ignore and s != '.reginfo'}


def text_range(old, unit):
    offsets = [(name, val) for name, (val, sec) in unit['symbols'].items() if sec == '.text' and name in old['symbols']]
    starts = {old['symbols'][name][0] - val for name, val in offsets}
    if len(starts) != 1:
        die('cannot prove original .text placement for moved object')
    start = starts.pop()
    return start, start + unit['sections']['.text'][1]


def make_linker(template, srcs, objects, old_units, moved, extra, old, extended):
    if not extended:
        # Use the exact generated matching script (not the mutable template).
        return re.sub(r'(?<![\w/])build/[^\s()]+\.o(?=\()', lambda m: objects.get(m[0][6:-2], m[0]), template)
    # Keep every retail data section and every unmoved .text slot in place.
    # A moved object leaves a sized alignment hole, not a runtime trampoline.
    def inputs(section):
        parts = []
        for s in srcs:
            if section == 'text' and s in moved:
                _, size, a, _ = old_units[s]['sections']['.text']
                parts.append(f'. = ALIGN({a}); . = . + 0x{size:x};')
            else:
                parts.append(f'{objects[s]}(.{section})')
        return '\n        '.join(parts)
    # The upstream linker script is short and has a fixed known form.
    text = template
    for sec in ('text', 'data', 'rodata', 'lit4'):
        pat = r'(\.' + sec + r'\s+0x[0-9a-fA-F]+\s*:\s*\{).*?(\})'
        text, count = re.subn(pat, lambda m: m[1] + '\n        ' + inputs(sec) + '\n    ' + m[2], text, flags=re.S)
        if count != 1:
            die('unexpected linker script for .' + sec)
    # Prevent wildcard capture of extra unit data/bss by the retail sections.
    for sec in ('vutext', 'vudata', 'sdata', 'sbss', 'scommon', 'bss', 'vubss', 'COMMON'):
        pat = '*(' + (sec if sec == 'COMMON' else '.' + sec) + ')'
        explicit = ' '.join(f'{objects[s]}({sec if sec == "COMMON" else "." + sec})' for s in srcs)
        if pat not in text:
            die('missing retail wildcard ' + pat)
        text = text.replace(pat, explicit)
    # Separate file-backed high segment; the first segment keeps retail BSS.
    text = text.replace('SECTIONS\n{', 'PHDRS { retail PT_LOAD FLAGS(7); extension PT_LOAD FLAGS(7); }\nSECTIONS\n{', 1)
    text, count = re.subn(r'(\.[a-z0-9]+\s+(?:0x[0-9a-fA-F]+|\.)(?:\s+\(NOLOAD\))?\s*:\s*\{[^}]*\})', r'\1 :retail', text)
    if count != 11:
        die(f'unexpected output section count ({count}) in retail linker script')
    end = old['symbols']['_end'][0]
    ext_start = align(end + 16, 4096)
    extra_objects = [objects[s] for s in extra]
    move_objects = [objects[s] for s in srcs if s in moved]
    bss = ' '.join(f'{o}(.bss) {o}(.sbss) {o}(.scommon) {o}(COMMON)' for o in extra_objects)
    t = ' '.join(f'{o}(.text)' for o in move_objects + extra_objects)
    d = ' '.join(f'{o}(.rodata) {o}(.data) {o}(.lit4) {o}(.sdata)' for o in extra_objects)
    ext = f'''_retail_end = .;
    .mod_bss 0x{ext_start:08x} (NOLOAD) : {{ {bss} }} :retail
    . = ALIGN(0x1000);
    _mod_clear_end = . - 16;
    .mod_text . : {{ {t} }} :extension
    . = ALIGN(16);
    .mod_data . : {{ {d} }} :extension
    . = ALIGN(16);
    _end = .;'''
    if text.count('_end = .;') != 1:
        die('unexpected _end definition')
    text = text.replace('_end = .;', ext)
    return text


# Exact, revision-specific exceptions from Key Config v2 address audit.
# Only unchanged retail words at these locations qualify; never ignore a
# global ABS symbol or a J/JAL instruction, nor any other data location.
AUDIT_DATA_EXCEPTIONS = {
    ('.data', 0x0042666C, 0x001E0064): 'trade_values_1[7]: two u16 prices',
    ('.data', 0x00426C5C, 0x001E0064): 'trade_values_2[7]: two u16 prices',
    ('.data', 0x0042724C, 0x001E0064): 'trade_values_3[7]: two u16 prices',
    ('.data', 0x00427478, 0x001E0032): 'trade_values_3[146]: two u16 prices',
    ('.data', 0x0042783C, 0x001E015E): 'trade_values_4[7]: two u16 prices',
    ('.data', 0x0042841C, 0x001E0064): 'trade_values_6[7]: two u16 prices',
    ('.data', 0x00428FF8, 0x001E0016): 'unaligned value; not an ordinary R5900 instruction pointer; exact data type unverified',
    ('.data', 0x00429090, 0x001E0016): 'unaligned value; not an ordinary R5900 instruction pointer; exact data type unverified',
    ('.data', 0x00429FC4, 0x001E0016): 'unaligned value; not an ordinary R5900 instruction pointer; exact data type unverified',
    ('.rodata', 0x00443A2C, 0x001DA9E3): 'libm e_rem_pio2.c: two_over_pi constant',
    ('.sdata', 0x00446B18, 0x00101010): 'backdrop_shade_color[0]: RGB 0x10,0x10,0x10; Menu_DrawBackdropPlain',
}


def audit(old, new, ranges):
    def moved(v):
        return any(a <= v < b for a, b in ranges)
    absolute = [(n, v) for n, v in new['abs'].items() if moved(v)]
    raw = []
    accepted = []
    for sec in ('.data', '.vudata', '.rodata', '.sdata'):
        if sec not in old['data'] or sec not in new['data']:
            continue
        a, b = old['data'][sec], new['data'][sec]
        base = old['sections'][sec][0]
        for (off, (v,)) in enumerate(struct.iter_unpack('<I', a[:len(a)//4*4])):
            i = off * 4
            if moved(v) and a[i:i+4] == b[i:i+4]:
                entry = f'{sec} {base+i:#010x}: {v:#010x}'
                reason = AUDIT_DATA_EXCEPTIONS.get((sec, base+i, v))
                if reason is None:
                    raw.append(entry)
                else:
                    accepted.append(f'{entry} -- {reason}')
    jumps = []
    t = new['data']['.text']; start = new['sections']['.text'][0]
    for i, (v,) in enumerate(struct.iter_unpack('<I', t[:len(t)//4*4])):
        pc = start + 4*i
        if v >> 26 in (2, 3) and moved(((pc+4) & 0xf0000000) | ((v & 0x03ffffff) << 2)):
            jumps.append(f'{pc:#010x}: {v:#010x}')
    report = ['ABS symbols into relocated old text:'] + [f'{n} = {v:#010x}' for n,v in absolute] + ['Potential raw data pointers into old text (may be numeric false positives):'] + raw + ['Potential remaining J/JAL in retail text to old slots:'] + jumps
    report += ['Reviewed exact retail data exceptions:'] + accepted
    (MOD / 'address-audit.txt').write_text('\n'.join(report) + '\n')
    if accepted:
        print(f'ADDRESS AUDIT: {len(accepted)} reviewed exact data exceptions; see build/mod/address-audit.txt')
    if absolute or jumps or raw:
        die('possible unresolved references (some may be numeric false positives); inspect build/mod/address-audit.txt')


def validate(old, new, moved_names, ranges, extended):
    for key in ('entry', 'machine', 'elfclass', 'little', 'flags'):
        if old[key] != new[key]:
            die('ELF header mismatch: ' + key)
    for sec in SECS:
        # Absent/zero-size sections may be omitted by old ld.
        a, b = old['sections'].get(sec), new['sections'].get(sec)
        if a is None and b is None:
            continue
        if a != b:
            die(f'retail section moved/resized: {sec}: {a} -> {b}')
    for n, (v, sec) in old['symbols'].items():
        if extended and n == '_end':
            continue
        if n in moved_names:
            item = new['symbols'].get(n)
            if item is None or item[1] != '.mod_text':
                die(f'moved text symbol not in extension: {n}: {item}')
        elif new['symbols'].get(n) != (v, sec):
            die(f'retail symbol moved/disappeared: {n}: {(v, sec)} -> {new["symbols"].get(n)}')
    seg = new['segments']
    if not extended:
        # Offsets can differ, but entry, mapped memory and file sizes must not.
        keys = ('v', 'p', 'filesz', 'memsz', 'flags')
        if len(seg) != len(old['segments']) or any(any(a[k] != b[k] for k in keys) for a,b in zip(old['segments'],seg)):
            die('retail PT_LOAD layout changed')
        return
    if len(seg) != 2:
        die(f'expected two PT_LOAD segments, got {len(seg)}')
    seg = sorted(seg, key=lambda s:s['v'])
    r, x = seg
    base = old['segments'][0]
    if r['v'] != base['v'] or r['filesz'] != base['filesz'] or r['memsz'] < base['memsz']:
        die('retail segment layout changed unexpectedly')
    clear = new['symbols']['_mod_clear_end'][0]
    end = new['symbols']['_end'][0]
    if r['v'] + r['memsz'] > x['v'] or not (base['v']+base['memsz'] <= clear < x['v'] < end <= MEM_END) or end % 16:
        die('unsafe extension/heap boundaries')
    if not (x['flags'] & 1) or x['p'] != x['v'] or r['p'] != base['p'] or x['filesz'] > x['memsz'] or x['v'] + x['memsz'] > end or x['filesz'] > MEM_END - base['v'] - base['memsz']:
        die('extension PT_LOAD out of bounds')
    for sec in ('.mod_text', '.mod_data'):
        if sec in new['sections'] and new['sections'][sec][1]:
            addr, size, _, typ = new['sections'][sec]
            if typ == 'SHT_NOBITS' or not (x['v'] <= addr and addr+size <= x['v']+x['filesz']):
                die('extension not file-backed: ' + sec)
    if '.mod_bss' in new['sections'] and new['sections']['.mod_bss'][1]:
        addr, size, _, typ = new['sections']['.mod_bss']
        if typ != 'SHT_NOBITS' or addr+size > clear+16:
            die('extension BSS not covered by startup clear')
    if set(new['sections']) - set(old['sections']) - {'.mod_bss', '.mod_text', '.mod_data'}:
        die('unexpected allocated output sections')
    audit(old, new, ranges)
    print(f'EXTENSION: {x["v"]:#010x}..{end:#010x}; clear end={clear:#010x}, heap starts={end:#010x}')


def build(extended):
    if not MANIFEST.exists():
        die('run ./build_mod.sh init on the clean matching build first')
    m = json.loads(MANIFEST.read_text()); srcs = m['srcs']
    # Invalidate previous output on every attempted new build.
    result = MOD/'kfiv.elf'; candidate = MOD/'kfiv.pending.elf'
    result.unlink(missing_ok=True); candidate.unlink(missing_ok=True)
    inventory = retail_inventory()
    if set(inventory) != set(m['inventory']):
        die('retail source file inventory changed; put new C units in src/mod/')
    for path, sha in inventory.items():
        if path not in m['hashes'] and sha != m['inventory'][path]:
            die('edited source not part of frozen link: ' + path)
    if digest('tools/compile_c.sh') != m['compiler']:
        die('upstream compile script changed; review before using frozen layout')
    old = read_elf(BASE/'kfiv.elf')
    if hashlib.sha1(rom(BASE/'kfiv.elf')).hexdigest() != EXPECTED:
        die('frozen baseline ELF is no longer retail-matching')
    slot_mode = os.environ.get("KF4_RETAIL_SLOTS", "1" if extended else "0")
    if slot_mode not in ("0", "1"):
        die("KF4_RETAIL_SLOTS must be 0 or 1")
    if slot_mode == "1" and not extended:
        die("KF4_RETAIL_SLOTS requires --extended")
    slot_units = {"src/game/ui/menu_screens.c", "src/game/core/game_loop.c",
                  "src/game/input/input.c", "src/game/player/player_update.c",
                  "src/game/player/magic_ladder.c", "src/game/core/game.c",
                  "src/game/player/attack.c", "src/game/item/gold.c",
                  "src/game/player/player_collision.c"}
    player_relocate = os.environ.get('KF4_PLAYER_RELOCATE', '0')
    if player_relocate not in ('0','1') or (player_relocate == '1' and (not extended or slot_mode != '1')):
        die('KF4_PLAYER_RELOCATE=1 requires extended build with retail slots enabled')
    cache_mode = os.environ.get('KF4_COMPILE_CACHE', '1')
    if cache_mode not in ('0','1'):
        die('KF4_COMPILE_CACHE must be 0 or 1')
    full_headers = headers_hash()
    env = dict(os.environ); env.pop('GAME_CFLAGS', None)
    public_headers = scoped_headers_hash(PUBLIC) if public_headers_isolated(env) else full_headers
    changed_headers = public_headers != m['headers']
    if public_headers != full_headers:
        print('HEADERS: private mod headers isolated from retail C inputs', flush=True)
    cache_enabled = cache_mode == '1' and headers_closed(env, ALL, cache=True)
    if cache_mode == '1' and not cache_enabled:
        print('COMPILE CACHE: disabled (unproved include closure or volatile macros)', flush=True)
    cache = CompileCache(toolchain_key(env) if cache_enabled else '', public_headers, full_headers, cache_enabled)
    extra = sorted(str(p) for p in Path('src/mod').rglob('*.c'))
    if extra and not extended:
        die('new src/mod/*.c modules require build --extended')
    objects = {}; old_units = {}; moved = set(); moved_names = set(); ranges=[]
    MOD.mkdir(exist_ok=True)
    (MOD/'address-audit.txt').unlink(missing_ok=True)
    for s in srcs:
        if not Path(s).is_file():
            die('missing frozen source ' + s)
        source_changed = digest(s) != m['hashes'][s]
        changed = source_changed or (changed_headers and s.endswith('.c'))
        objects[s] = frozen(s)
        if not changed:
            continue
        if not s.endswith('.c') or (source_changed and not s.startswith('src/game/')):
            die('initial mod mode supports modifications to existing game C units only: ' + s)
        dest = outobj(s)
        cache.compile(s, dest, 'retail', lambda: run('tools/compile_c.sh', s, dest, env=env))
        objects[s] = dest
        u, v = read_elf(frozen(s)), read_elf(dest)
        old_units[s] = u
        if not s.startswith('src/game/'):
            if any(u[k] != v[k] for k in ('data', 'symbols', 'common', 'local_data', 'relocs')) or shape(u) != shape(v):
                die('header edit changed an SDK object: ' + s + '; review separately')
            objects[s] = frozen(s)
            continue
        if u['local_data'] != v['local_data']:
            die('retail named static data layout changed in ' + s)
        if shape(u, ('.text',)) != shape(v, ('.text',)) or u['common'] != v['common']:
            die('retail data/BSS/constant-pool shape changed in ' + s + '; put additional state/constants in src/mod or review layout')
        for n,(a,sec) in u['symbols'].items():
            if sec != '.text' and v['symbols'].get(n) != (a,sec):
                die('retail non-text symbol changed in ' + s + ': ' + n)
        skip_player_pin = player_relocate == '1' and s == 'src/game/player/player_update.c'
        if skip_player_pin:
            print('RETAIL SLOTS: explicit player_update relocation; all normal link/address checks remain active', flush=True)
        if slot_mode == "1" and s in slot_units and not skip_player_pin:
            from retail_slots import pin, SlotOverflow
            fixed = str(Path(dest).with_name(Path(dest).stem + '.fixed.o'))
            Path(fixed).unlink(missing_ok=True)
            Path(fixed).with_suffix('.s').unlink(missing_ok=True)
            try:
                pin(frozen(s), dest, Path(dest).with_suffix('.s'), fixed,
                    'build/ee-as-2.9-fill', 'tools/period_env.sh')
                v = read_elf(fixed)
                if shape(u) != shape(v) or any(v['symbols'].get(n) != p for n,p in u['symbols'].items()):
                    die('fixed-slot retail section/global layout differs: ' + s)
            except SlotOverflow as exc:
                print('RETAIL SLOTS OVERFLOW: ' + s + ': ' + str(exc) + '; relocating whole unit', flush=True)
                # Only size overflow may select the existing relocation path.
                # All verifier/assembler failures abort the build.
                v = read_elf(dest)
            except (ValueError, OSError, KeyError, struct.error, subprocess.CalledProcessError) as exc:
                try:
                    from collect_slot_probe import collect
                    collect(s, reason=str(exc))
                except Exception as probe_exc:
                    print('SLOT PROBE collection failed:', probe_exc, flush=True)
                cache.report()
                die('fixed-slot verification failed: ' + s + ': ' + str(exc) + '; send the slot-probe.zip; no ELF published')
            else:
                objects[s] = fixed
                continue
        if extended and u['sections'].get('.text', (0,0))[1]:
            if u['data'].get('.text') != v['data'].get('.text') or shape(u) != shape(v) or any(v['symbols'].get(n) != p for n,p in u['symbols'].items() if p[1]=='.text'):
                moved.add(s); ranges.append(text_range(old,u)); moved_names.update(n for n,p in u['symbols'].items() if p[1]=='.text' and n in old['symbols'])
        elif shape(u) != shape(v):
            die('retail text shape changed in ' + s + '; try --extended')
    if extended:
        for s in extra:
            objects[s]=outobj(s)
            cache.compile(s, objects[s], 'mod', lambda: compile_new(s,objects[s]))
            u=read_elf(objects[s]); supported={'.text','.data','.rodata','.bss','.sdata','.sbss','.scommon','.lit4'}
            if set(shape(u))-supported:
                die(f'unsupported allocated sections in {s}: {set(shape(u))-supported}')
            if any(u['sections'].get(sec,(0,0))[1] for sec in ('.lit4','.sdata','.sbss','.scommon')):
                die(f'{s} emitted GP-dependent small sections despite -G0; inspect its assembly')
        if not moved and not extra:
            die('--extended requires changed text or a src/mod C unit; use ordinary build for no-op test')
        objects[CRT] = build_crt()
    cache.report()
    script=make_linker((BASE/'kfiv.ld').read_text(),srcs,objects,old_units,moved,extra,old,extended)
    ldscript=MOD/'kfiv.ld'; ldscript.write_text(script)
    args=[objects[s] for s in srcs+extra]
    run(LD,'-T',ldscript,'-Map',MOD/'kfiv.map','-o',candidate,*args,BASE/'undefined_syms_auto.txt',BASE/'undefined_funcs_auto.txt')
    if extended:
        # Period ld's PHDRS layout is unreliable for this MIPS ELF. Use the
        # linked section payloads (already relocated) to construct LOADs.
        raw = MOD/'kfiv.linked.elf'
        candidate.replace(raw)
        linked = read_elf(raw)
        try:
            repack_extended(BASE/'kfiv.elf', raw, candidate,
                            linked['symbols']['_mod_clear_end'][0],
                            linked['symbols']['_end'][0], MEM_END)
        except (ValueError, KeyError, struct.error) as exc:
            candidate.unlink(missing_ok=True)
            die(str(exc))
    new=read_elf(candidate)
    validate(old,new,moved_names,ranges,extended)
    if extended:
        try:
            check_mapping(Elf(candidate))
        except (ValueError, struct.error) as exc:
            die(str(exc))
        raw.unlink()  # no 30 MiB intermediate after a successful build
    if not extended:
        h=hashlib.sha1(rom(candidate)).hexdigest()
        print('ROM SHA-1:',h,'(retail match)' if h==EXPECTED else '(non-matching; expected for edits)')
        if all(digest(s)==m['hashes'][s] for s in srcs) and not changed_headers and h!=EXPECTED:
            die('no-op mod build failed retail equivalence')
    candidate.replace(result)
    print('MOD BUILD OK:',result)
    print('ELF SHA-256:',digest(result))


def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('action',choices=('init','build'))
    p.add_argument('--extended',action='store_true',help='experimental high-memory native extension linker')
    a=p.parse_args()
    if a.action=='init':
        if a.extended: p.error('--extended applies to build only')
        init()
    else:
        build(a.extended)

if __name__=='__main__':
    main()
