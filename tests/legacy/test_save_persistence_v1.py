#!/usr/bin/env python3
"""Exercise the installed C code with real analog/FOV implementation and host input globals."""
import sys as _sys
from pathlib import Path as _Path
_sys.path.insert(0, str(_Path(__file__).resolve().parents[2] / "tools"))
import argparse, ctypes as C, os, pathlib, re, struct, subprocess, tempfile, zlib, sys
ROOT=pathlib.Path(__file__).resolve().parents[2]
KIT=ROOT/'tests/fixtures/save_persistence_v1'
sys.path.insert(0,str(KIT))
import save_probe as probe
OFFSET=0x14304
FIELDS=('forward_button','back_button','turn_right_button','turn_left_button','step_right_button','step_left_button','look_down_button','look_up_button','attack_button','magic_button','action_button','menu_button','shortcut_button','pause_button')
ACTION=(8,9,5,10,12,11)
DEFAULT=(200,200,15,15,135,0,200,200)
RANGES=((50,500,25),(50,500,25),(0,30,1),(0,30,1),(50,300,5),(0,1,1),(50,400,25),(50,400,25))
ALLOWED={1,2,4,0x100,0x200,0x400,0x800,0x1000,0x2000,0x4000,0x8000}

def crc_record(p):
    return zlib.crc32(p[:8]+b'\0'*4+p[12:])

def describe(image):
    stock, _=probe.inspect(image)
    p=image[OFFSET:OFFSET+64]
    print('VANILLA CONTROLS:', 'stock' if stock==probe.STOCK else 'custom/other')
    if p==bytes(64): print('ENHANCED: absent'); return
    magic,version,length,crc=struct.unpack_from('<4sHHI',p)
    buttons=struct.unpack_from('<6H',p,12); analog=struct.unpack_from('<8H',p,24)
    valid=(magic==b'KF4E' and version==1 and length==64 and crc==crc_record(p) and
        set(buttons)<=ALLOWED and len(set(buttons))==6 and
        all(v in range(lo,hi+1,step) for v,(lo,hi,step) in zip(analog,RANGES)) and 60<=p[40]<=90 and not any(p[41:]))
    print('ENHANCED:', 'v1 valid' if valid else 'invalid/unsupported (defaults on load)')
    if valid:
        print('BUTTONS:', ', '.join(n+'='+probe.PAD[v] for n,v in zip(('Attack','Magic','Run','Interact','Item use','Inventory'),buttons)))
        print('ANALOG:', analog, '(X,Y,LS DZ,RS DZ,curve,invert,accel,decel)')
        print('FOV:',p[40])

def tests(raw):
    with tempfile.TemporaryDirectory() as d:
        d=pathlib.Path(d); cc=os.environ.get('CC','cc')
        # Use actual Input_SetDefaultControls body; no substitute defaults in C.
        body=re.search(r'void Input_SetDefaultControls\(void\) \{.*?\n\}',(ROOT/'src/game/input/input.c').read_text(),re.S).group()
        (d/'input.c').write_text('#include "common.h"\n#include "input/pad.h"\n'+'u16 '+','.join(FIELDS)+';\n'+body+'\n')
        inc=['-I'+str(ROOT/'src/game'),'-I'+str(ROOT/'include')]+['-I'+str(p) for p in (ROOT/'src/sce').iterdir() if p.is_dir()]
        base=[cc,'-std=gnu89','-O2','-fPIC']
        for src,name,flags in [(ROOT/'src/mod/save_settings.c','save',inc),(d/'input.c','input',inc),(ROOT/'src/mod/analog.c','analog',['-DKF4_ANALOG_HOST_TEST']), (ROOT/'tests/host/fov_font_fix/test_fov.c','fov',['-Dmain=kf4_unused_fov_test_main','-I'+str(ROOT/'src/mod')])]:
            subprocess.run(base+flags+['-c',str(src),'-o',str(d/(name+'.o'))],check=True)
        lib=d/'test.so'; subprocess.run([cc,'-shared','-o',str(lib)]+[str(d/(n+'.o')) for n in ('save','input','analog','fov')]+['-lm'],check=True)
        c=C.CDLL(str(lib)); fields=[C.c_ushort.in_dll(c,n) for n in FIELDS]
        arr=C.c_ubyte*probe.SIZE
        for n in ('KF4Save_ReadSettings','KF4Save_WriteSettings'):
            f=getattr(c,n); f.argtypes=[C.POINTER(C.c_ubyte)]; f.restype=None
        def profile(): return tuple(f.value for f in fields),tuple(c.KF4Analog_GetSetting(i) for i in range(8)),c.KF4Fov_Get()
        def set_profile(b,a,f):
            for j,v in zip(ACTION,b): fields[j].value=v
            for i,v in enumerate(a): c.KF4Analog_SetSetting(i,v)
            c.KF4Fov_Set(f)
        c.Input_SetDefaultControls(); default=profile(); assert default==(probe.MOD,DEFAULT,64)
        original=bytearray(raw)
        # The real fixture may have non-stock controls. They are ignored on import.
        c.KF4Save_ReadSettings(arr.from_buffer_copy(original)); assert profile()==default
        buttons=(2,4,1,0x100,0x200,0x400); analog=(500,50,30,0,300,1,400,50)
        set_profile(buttons,analog,90); expected=profile()
        out=arr.from_buffer_copy(original); c.KF4Save_WriteSettings(out); image=bytes(out)
        assert profile()==expected, 'save changed live settings'
        assert struct.unpack_from('<14H',image,0x20)==probe.STOCK
        p=image[OFFSET:OFFSET+64]; assert p[:8]==b'KF4E\x01\x00\x40\x00' and struct.unpack_from('<I',p,8)[0]==crc_record(p)
        assert struct.unpack_from('<6H8HB',p,12)==buttons+analog+(90,) and not any(p[41:])
        assert image[:0x20]==original[:0x20] and image[0x3c:OFFSET]==original[0x3c:OFFSET] and image[OFFSET+64:]==original[OFFSET+64:]
        # Emulate the original writer's first-block checksum after writing controls.
        checked=bytearray(image); checked[probe.STATE]=sum(checked[:128])&255
        assert probe.inspect(checked)[0]==probe.STOCK
        c.KF4Save_ReadSettings(arr.from_buffer_copy(checked)); assert profile()==expected
        c.KF4Save_ReadSettings(arr.from_buffer_copy(original)); assert profile()==default
        # Each single-bit corruption, including header/CRC/reserved, must reset all settings.
        for bit in range(512):
            bad=bytearray(checked); bad[OFFSET+bit//8]^=1<<(bit%8)
            set_profile(buttons,analog,90); c.KF4Save_ReadSettings(arr.from_buffer_copy(bad)); assert profile()==default,bit
        # CRC-valid malformed payloads (not merely checksum failures).
        for at,value in [(4,2),(6,63),(12,0),(12,3),(12,8),(12,16),(12,4),(24,51),(26,501),(28,31),(30,31),(32,136),(34,2),(36,401),(38,49),(40,59),(40,91),(41,1)]:
            bad=bytearray(checked); q=bytearray(p)
            if at<40: struct.pack_into('<H',q,at,value)
            else: q[at]=value
            struct.pack_into('<I',q,8,crc_record(q)); bad[OFFSET:OFFSET+64]=q
            set_profile(buttons,analog,90); c.KF4Save_ReadSettings(arr.from_buffer_copy(bad)); assert profile()==default,(at,value)
        for at in (0,4):
            bad=bytearray(checked); bad[at]^=1
            set_profile(buttons,analog,90); c.KF4Save_ReadSettings(arr.from_buffer_copy(bad)); assert profile()==default
        # All legal values in each setting, full FOV range; repeated save/load switches.
        count=0
        for row,(lo,hi,step) in enumerate(RANGES):
            for v in range(lo,hi+1,step):
                a=list(DEFAULT); a[row]=v; set_profile(buttons,a,60+count%31); expected=profile()
                c.KF4Save_WriteSettings(out); c.Input_SetDefaultControls(); c.KF4Save_ReadSettings(out); assert profile()==expected; count+=1
        for f in range(60,91):
            set_profile(buttons,analog,f); expected=profile(); c.KF4Save_WriteSettings(out); c.KF4Save_ReadSettings(out); assert profile()==expected
        # Invalid runtime controls do not modify RAM or write a partial record.
        set_profile((2,2,1,0x100,0x200,0x400),analog,90); expected=profile(); c.KF4Save_WriteSettings(out)
        assert profile()==expected and bytes(out)[OFFSET:OFFSET+64]==bytes(64)
        print('PASS: stock control fields, exact LE layout, independent CRC32, unchanged live settings and unrelated save bytes')
        print('PASS: 512 single-bit corruptions, 18 CRC-valid malformed records, 2 invalid headers, old/Vanilla fallback')
        print('PASS: %d analog setting values and 31 FOV values; repeated save/load and invalid live profile'%count)
        describe(checked)

def main():
    ap=argparse.ArgumentParser(description=__doc__); ap.add_argument('--save',type=pathlib.Path,help='optional extracted old/Vanilla Gxx input, read only'); ap.add_argument('--inspect',type=pathlib.Path,help='inspect extracted Gxx without building host test'); a=ap.parse_args()
    if a.inspect:
        raw,kind=probe.decode(a.inspect.read_bytes()); print(kind); describe(raw); return
    if a.save:
        raw,kind=probe.decode(a.save.read_bytes()); probe.inspect(raw); assert not any(raw[OFFSET:OFFSET+64]),'--save requires pre-extension input'; print('REAL SAVE:',kind)
    else:
        raw=bytearray(probe.SIZE); struct.pack_into('<II',raw,0,probe.SIZE,probe.STATE); struct.pack_into('<14H',raw,0x20,*probe.STOCK)
        for i in range(0x3c,probe.STATE): raw[i]=(i*37+19)&255
        for i in range(probe.STATE//128): raw[probe.STATE+i]=sum(raw[i*128:i*128+128])&255
    tests(raw)
if __name__=='__main__': main()
