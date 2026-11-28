#!/usr/bin/env python3
"""Read-only King's Field IV USA save image inspector. No card image support."""
import argparse
import pathlib
import struct
import sys

SIZE = 0x15400
STATE = 0x14080
TABLE_END = STATE + STATE // 128
RAW_SIZE = 0x15460
NAMES = ('Forward', 'Back', 'Turn right', 'Turn left', 'Step right', 'Step left',
         'Look down', 'Look up', 'Attack', 'Magic', 'Interact', 'Inventory', 'Item use', 'Pause')
PAD = dict(zip((1 << i for i in range(16)),
               ('Select', 'L3', 'R3', 'Start', 'Up', 'Right', 'Down', 'Left',
                'L2', 'R2', 'L1', 'R1', 'Triangle', 'Circle', 'Cross', 'Square')))
STOCK = (0x10,0x40,0x20,0x80,0x800,0x400,0x100,0x200,0x8000,0x1000,0x4000,0x2000,1,8)
MOD = (0x10,0x40,0x20,0x80,0x8000,0x400,0x100,0x1000,0x800,0x200,0x4000,0x2000,0x8000,8)

def require(condition, message):
    if not condition:
        raise ValueError(message)

def decode(data):
    if len(data) == SIZE:
        return data, 'decoded save image; outer checks unavailable'
    require(len(data) == RAW_SIZE, 'unexpected file size: %d; extract BASLUS-20318Gxx, not the entire memory card, PSU or MAX container' % len(data))
    require(struct.unpack_from('<I', data)[0] == SIZE, 'outer payload length mismatch')
    pos = 4
    output = bytearray()
    blocks = 0
    while len(output) < SIZE:
        n = min(SIZE - len(output), 0x3fb if not output else 0x3ff)
        chunk = data[pos:pos+n]
        require(len(chunk) == n and pos+n < len(data), 'truncated checked block')
        require((sum(~x for x in chunk) & 255) == data[pos+n], 'outer checksum failed at block %d' % blocks)
        output.extend(chunk)
        pos += n+1
        blocks += 1
    require(pos < len(data) and data[pos] == 1, 'missing end marker')
    require((pos+1+31)&~31 == len(data), 'outer alignment mismatch')
    return bytes(output), 'checked MC file; %d outer checksums and end marker OK' % blocks

def inspect(image):
    magic, state = struct.unpack_from('<II', image)
    require(magic == SIZE, 'inner magic mismatch: 0x%x' % magic)
    require(state == STATE, 'unexpected inner state size: 0x%x; this probe only knows USA layout' % state)
    for i in range(state//128):
        require((sum(image[i*128:(i+1)*128])&255) == image[state+i], 'inner checksum failed at block %d' % i)
    return struct.unpack_from('<14H',image,0x20), image[TABLE_END:]

def report(path):
    data, kind = decode(path.read_bytes())
    bindings, tail = inspect(data)
    print('FILE:', path)
    print('FORMAT:',kind)
    print('INNER: %d checksums OK; state=0x%x; payload=0x%x' % (STATE//128,STATE,SIZE))
    print('OPTIONS:',data[0x10:0x20].hex(' '))
    print('BINDINGS:')
    for name, mask, default in zip(NAMES,bindings,STOCK):
        print('  %-12s 0x%04x %-10s %s' % (name,mask,PAD.get(mask,'invalid/multi'),'' if mask==default else '(non-stock)'))
    print('PROFILE:', 'Vanilla defaults' if bindings==STOCK else 'Enhanced defaults' if bindings==MOD else 'custom/other')
    for mask in sorted(set(bindings)):
        if bindings.count(mask)>1:
            print('DUPLICATE:',PAD.get(mask,hex(mask)),', '.join(name for name,m in zip(NAMES,bindings) if m==mask))
    nonzero = [TABLE_END+i for i,b in enumerate(tail) if b]
    print('TAIL: 0x%x..0x%x; %d bytes; %d nonzero' % (TABLE_END,SIZE-1,len(tail),len(nonzero)))
    if nonzero:
        print('FIRST NONZERO OFFSETS:', ' '.join(hex(i) for i in nonzero[:16]))
    else:
        print('TAIL: all zero')
    print('NOTE: format checks do not prove in-game compatibility.')

def self_test():
    image=bytearray(SIZE)
    struct.pack_into('<II',image,0,SIZE,STATE)
    struct.pack_into('<14H',image,0x20,*STOCK)
    for i in range(STATE//128): image[STATE+i]=sum(image[i*128:(i+1)*128])&255
    raw=bytearray(struct.pack('<I',SIZE))
    offset=0
    while offset<SIZE:
        chunk=image[offset:offset+(0x3fb if offset==0 else 0x3ff)]
        raw.extend(chunk); raw.append(sum(~b for b in chunk)&255); offset+=len(chunk)
    raw.append(1); marker=len(raw)-1
    raw.extend(bytes((-len(raw))%32))
    assert len(raw)==RAW_SIZE
    assert decode(bytes(raw))[0]==image
    assert decode(bytes(image))[0]==image
    bindings,tail=inspect(image)
    assert bindings==STOCK and len(tail)==4351 and not any(tail)
    for off in (4, 1024, marker):
        bad=bytearray(raw);bad[off]^=1
        try: decode(bytes(bad))
        except ValueError: pass
        else: raise AssertionError('corrupt outer accepted')
    bad=bytearray(image);bad[0x20]^=1
    try: inspect(bad)
    except ValueError: pass
    else: raise AssertionError('corrupt inner accepted')
    print('PASS: synthetic checked file, decoded image, inner/outer checks, end marker, tail and bindings')

def main():
    p=argparse.ArgumentParser(description=__doc__)
    p.add_argument('files',nargs='*',type=pathlib.Path)
    p.add_argument('--self-test',action='store_true')
    args=p.parse_args()
    if not args.files and not args.self_test: p.error('specify extracted save file(s) or --self-test')
    try:
        if args.self_test: self_test()
        for path in args.files: report(path)
    except (ValueError,OSError) as exc:
        print('ERROR:',exc,file=sys.stderr);return 1
    return 0

if __name__=='__main__': sys.exit(main())
