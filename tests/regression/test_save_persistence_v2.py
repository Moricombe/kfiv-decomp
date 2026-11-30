#!/usr/bin/env python3
"""Test actual v2 C serializer, v1 migration and read-only MC inspection."""
import sys as _sys
from pathlib import Path as _Path
_sys.path.insert(0, str(_Path(__file__).resolve().parents[2] / "tools"))
import argparse
import ctypes as C
import itertools
import os
from pathlib import Path
import re
import struct
import subprocess
import sys
import tempfile
import zlib

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT/'tests/fixtures/save_persistence_v1'))
import save_probe as probe
OFFSET = 0x14304
FIELDS = ('forward_button','back_button','turn_right_button','turn_left_button',
          'step_right_button','step_left_button','look_down_button','look_up_button',
          'attack_button','magic_button','action_button','menu_button','shortcut_button','pause_button')
ACTION = (8,9,5,10,12,11)
DEFAULT = (200,200,15,15,135,0,200,200)
RANGES = ((50,500,25),(50,500,25),(0,30,1),(0,30,1),(50,300,5),(0,1,1),(50,400,25),(50,400,25))
ALLOWED = (1,2,4,0x100,0x200,0x400,0x800,0x1000,0x2000,0x4000,0x8000)


def crc(p):
    return zlib.crc32(p[:8]+b'\0'*4+p[12:])


def record(version, buttons, analog, fov, run=0):
    p=bytearray(64)
    struct.pack_into('<4sHHI6H8HB', p, 0, b'KF4E',version,64,0,*buttons,*analog,fov)
    if version==2: struct.pack_into('<H',p,42,run)
    struct.pack_into('<I',p,8,crc(p))
    return bytes(p)


def decode_record(p):
    magic,version,size,checksum=struct.unpack_from('<4sHHI',p)
    buttons=struct.unpack_from('<6H',p,12)
    analog=struct.unpack_from('<8H',p,24)
    run=struct.unpack_from('<H',p,42)[0]
    if not (magic==b'KF4E' and version in (1,2) and size==64 and checksum==crc(p)
            and set(buttons)<=set(ALLOWED) and len(set(buttons))==6
            and all(v in range(lo,hi+1,step) for v,(lo,hi,step) in zip(analog,RANGES))
            and 60<=p[40]<=90): return None
    if version==1:
        if any(p[41:]): return None
    elif p[41] or any(p[44:]) or run not in ALLOWED or run in buttons:
        return None
    return version,buttons,analog,p[40],run


def describe(image):
    stock,_=probe.inspect(image)
    p=image[OFFSET:OFFSET+64]
    print('VANILLA CONTROLS:', 'stock' if stock==probe.STOCK else 'custom/other')
    result=decode_record(p)
    if not result:
        print('ENHANCED:', 'absent' if not any(p) else 'invalid/unsupported (defaults on load)'); return
    version,buttons,analog,fov,run=result
    print('ENHANCED: v%d valid'%version)
    print('BUTTONS:', ', '.join(n+'='+probe.PAD[v] for n,v in zip(('Attack','Magic','Dash (legacy Run slot)','Interact','Item use','Inventory'),buttons)))
    print('RUN MODE:',probe.PAD[run] if version==2 else 'assigned on migration')
    print('ANALOG:',analog,'(X,Y,LS DZ,RS DZ,curve,invert,accel,decel)')
    print('FOV:',fov)


def mc_encode(image):
    out=bytearray(struct.pack('<I',len(image)))
    pos=0
    while pos<len(image):
        chunk=image[pos:pos+(0x3fb if pos==0 else 0x3ff)]
        out.extend(chunk); out.append(sum(~b for b in chunk)&255); pos+=len(chunk)
    out.append(1); out.extend(bytes((-len(out))%32))
    assert len(out)==probe.RAW_SIZE
    return bytes(out)


def tests(raw):
    with tempfile.TemporaryDirectory() as tmp:
        d=Path(tmp); cc=os.environ.get('CC','cc')
        body=re.search(r'void Input_SetDefaultControls\(void\) \{.*?\n\}',(ROOT/'src/game/input/input.c').read_text(),re.S).group()
        (d/'input.c').write_text('#include "common.h"\n#include "input/pad.h"\n'+'u16 '+','.join(FIELDS)+';\n'+body+'\n')
        # Rebuild the actual historical v1 reader from the shipped creation patch.
        old=(ROOT/'tests/fixtures/save_persistence_v1/save.patch').read_text().split('+++ b/src/mod/save_settings.c\n',1)[1]
        (d/'save_v1.c').write_text('\n'.join(line[1:] for line in old.splitlines() if line.startswith('+'))+'\n')
        inc=['-I'+str(ROOT/'src/game'),'-I'+str(ROOT/'include')]+['-I'+str(p) for p in (ROOT/'src/sce').iterdir() if p.is_dir()]
        base=[cc,'-std=gnu89','-O2','-fPIC']
        for src,name,flags in [(ROOT/'src/mod/save_settings.c','save',inc),(d/'save_v1.c','save_v1',inc),(d/'input.c','input',inc),(ROOT/'src/mod/analog.c','analog',['-DKF4_ANALOG_HOST_TEST']), (ROOT/'tests/host/fov_font_fix/test_fov.c','fov',['-Dmain=kf4_unused_fov_test_main','-I'+str(ROOT/'src/mod')])]:
            subprocess.run(base+flags+['-c',str(src),'-o',str(d/(name+'.o'))],check=True)
        arr=C.c_ubyte*probe.SIZE
        def library(name):
            lib=d/(name+'.so')
            subprocess.run([cc,'-shared','-o',str(lib)]+[str(d/(n+'.o')) for n in (name,'input','analog','fov')]+['-lm'],check=True)
            c=C.CDLL(str(lib))
            for n in ('KF4Save_ReadSettings','KF4Save_WriteSettings'):
                f=getattr(c,n); f.argtypes=[C.POINTER(C.c_ubyte)]; f.restype=None
            return c
        c=library('save'); legacy=library('save_v1')
        fields=[C.c_ushort.in_dll(c,n) for n in FIELDS]; run=C.c_ushort.in_dll(c,'kf4_run_button')
        def profile():
            return tuple(f.value for f in fields),tuple(c.KF4Analog_GetSetting(i) for i in range(8)),c.KF4Fov_Get(),run.value
        def set_profile(b,a,f,r):
            for j,v in zip(ACTION,b): fields[j].value=v
            for i,v in enumerate(a): c.KF4Analog_SetSetting(i,v)
            c.KF4Fov_Set(f); run.value=r
        def expected(b,a,f,r):
            fields=list(probe.MOD)
            for j,v in zip(ACTION,b): fields[j]=v
            return tuple(fields),tuple(a),f,r
        default=(probe.MOD,DEFAULT,64,2)
        original=bytearray(raw)
        def read(image): c.KF4Save_ReadSettings(arr.from_buffer_copy(image))
        def with_record(p):
            image=bytearray(original); image[OFFSET:OFFSET+64]=p; return image
        # Vanilla/older saves reset all settings, even after playing a custom profile.
        buttons=(2,4,1,0x100,0x200,0x400); analog=(500,50,30,0,300,1,400,50); r=0x1000
        set_profile(buttons,analog,90,r); read(original); assert profile()==default
        set_profile(buttons,analog,90,r); exp=expected(buttons,analog,90,r)
        out=arr.from_buffer_copy(original); c.KF4Save_WriteSettings(out); image=bytes(out)
        p=image[OFFSET:OFFSET+64]
        assert profile()==exp and p==record(2,buttons,analog,90,r)
        assert struct.unpack_from('<14H',image,0x20)==probe.STOCK
        assert image[:0x20]==original[:0x20] and image[0x3c:OFFSET]==original[0x3c:OFFSET] and image[OFFSET+64:]==original[OFFSET+64:]
        checked=bytearray(image); checked[probe.STATE]=sum(checked[:128])&255
        assert probe.inspect(checked)[0]==probe.STOCK
        assert probe.decode(mc_encode(checked))[0]==checked
        read(checked); assert profile()==exp
        read(original); assert profile()==default
        # Real v1 code refuses an unknown v2 record without disturbing gameplay data.
        legacy.KF4Save_ReadSettings(arr.from_buffer_copy(checked))
        assert tuple(C.c_ushort.in_dll(legacy,n).value for n in FIELDS)==probe.MOD
        assert tuple(legacy.KF4Analog_GetSetting(i) for i in range(8))==DEFAULT and legacy.KF4Fov_Get()==64
        print('PASS: exact v2 layout, stock controls, unchanged unrelated bytes, 641 inner/86 outer checks, actual v1 reader defaults')
        # All six-button sets and each possible free seventh button, rotated to
        # verify field order. Use the old writer for one authentic v1 record too.
        for j,v in zip(ACTION,buttons): C.c_ushort.in_dll(legacy,FIELDS[j]).value=v
        for i,v in enumerate(analog): legacy.KF4Analog_SetSetting(i,v)
        legacy.KF4Fov_Set(90); old_out=arr.from_buffer_copy(original); legacy.KF4Save_WriteSettings(old_out)
        assert bytes(old_out)[OFFSET:OFFSET+64]==record(1,buttons,analog,90)
        read(old_out); assert profile()==expected(buttons,analog,90,0x800)
        count1=count2=0
        for combo in itertools.combinations(ALLOWED,6):
            for shift in range(6):
                b=combo[shift:]+combo[:shift]
                free=next(v for v in (2,4)+ALLOWED if v not in b)
                read(with_record(record(1,b,analog,90))); assert profile()==expected(b,analog,90,free); count1+=1
            for r in ALLOWED:
                if r in combo: continue
                set_profile(combo,analog,90,r); exp=expected(combo,analog,90,r)
                c.KF4Save_WriteSettings(out); assert bytes(out)[OFFSET:OFFSET+64]==record(2,combo,analog,90,r)
                read(original); read(out); assert profile()==exp; count2+=1
        print('PASS: %d v1 migrations, %d v2 binding roundtrips; all 462 six-button sets and all free seventh buttons'%(count1,count2))
        # Corruptions of both formats, independently recomputed CRC for malformed values.
        for version in (1,2):
            good=record(version,buttons,analog,90,0x1000)
            for bit in range(512):
                bad=bytearray(good); bad[bit//8]^=1<<(bit%8)
                read(with_record(bad)); assert profile()==default,(version,bit)
            malformed=[(4,3),(6,63),(12,0),(12,3),(12,8),(12,16),(12,4),(24,51),(26,501),(28,31),(30,31),(32,136),(34,2),(36,401),(38,49),(40,59),(40,91),(41,1),(44,1),(63,1)]
            malformed += [(42,v) for v in ((0,3,8,16,2,0x400) if version==2 else (2,0x1000))]
            for at,value in malformed:
                bad=bytearray(good)
                if at<40 or at==42: struct.pack_into('<H',bad,at,value)
                else: bad[at]=value
                struct.pack_into('<I',bad,8,crc(bad)); read(with_record(bad)); assert profile()==default,(version,at,value)
        for at in (0,4):
            bad=bytearray(checked); bad[at]^=1; read(bad); assert profile()==default
        count=0
        for row,(lo,hi,step) in enumerate(RANGES):
            for v in range(lo,hi+1,step):
                a=list(DEFAULT); a[row]=v; set_profile(buttons,a,60+count%31,0x1000); exp=profile()
                c.KF4Save_WriteSettings(out); read(original); read(out); assert profile()==exp; count+=1
        for f in range(60,91):
            set_profile(buttons,analog,f,0x1000); exp=profile(); c.KF4Save_WriteSettings(out); read(out); assert profile()==exp
        for r in (0,3,8,16,2,0x400):
            set_profile(buttons,analog,90,r); exp=profile(); c.KF4Save_WriteSettings(out)
            assert profile()==exp and not any(bytes(out)[OFFSET:OFFSET+64])
        print('PASS: 1024 bit corruptions, CRC-valid invalid records, bad headers, %d analog values and 31 FOV values, invalid live Run masks'%count)
        describe(checked)


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--save',type=Path,help='optional old/Vanilla extracted Gxx, read only')
    ap.add_argument('--inspect',type=Path,help='inspect v1/v2 extracted Gxx, read only')
    a=ap.parse_args()
    if a.inspect:
        raw,kind=probe.decode(a.inspect.read_bytes()); print(kind); describe(raw); return
    if a.save:
        raw,kind=probe.decode(a.save.read_bytes()); probe.inspect(raw); assert not any(raw[OFFSET:OFFSET+64]); print('REAL SAVE:',kind)
    else:
        raw=bytearray(probe.SIZE); struct.pack_into('<II',raw,0,probe.SIZE,probe.STATE); struct.pack_into('<14H',raw,0x20,*probe.STOCK)
        for i in range(0x3c,probe.STATE): raw[i]=(i*37+19)&255
        for i in range(probe.STATE//128): raw[probe.STATE+i]=sum(raw[i*128:i*128+128])&255
    tests(raw)
if __name__=='__main__': main()
