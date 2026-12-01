#!/usr/bin/env python3
"""Test actual v3 C serializer, v1/v2 migration and read-only MC inspection."""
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


def record(version, buttons, analog, fov, run=0, quick=bytes(20)):
    p=bytearray(64)
    struct.pack_into('<4sHHI6H8HB', p, 0, b'KF4E',version,64,0,*buttons,*analog,fov)
    if version>=2: struct.pack_into('<H',p,42,run)
    if version==3: p[44:64]=quick
    struct.pack_into('<I',p,8,crc(p))
    return bytes(p)


def valid_quick(q):
    start=6
    for k,limit in enumerate((8,3,3)):
        n,sel=q[k],q[3+k]
        if n>limit or (sel>=n if n else sel!=0): return False
        ids=q[start:start+n]
        allowed=(lambda x: 0<x<150 and not 145<=x<=147,
                 lambda x: 150<=x<220,lambda x: 1<=x<=30)[k]
        if not all(map(allowed,ids)) or len(set(ids))!=n or any(q[start+n:start+limit]): return False
        start+=limit
    return True


def decode_record(p):
    magic,version,size,checksum=struct.unpack_from('<4sHHI',p)
    buttons=struct.unpack_from('<6H',p,12)
    analog=struct.unpack_from('<8H',p,24)
    run=struct.unpack_from('<H',p,42)[0]
    if not (magic==b'KF4E' and version in (1,2,3) and size==64 and checksum==crc(p)
            and set(buttons)<=set(ALLOWED) and len(set(buttons))==6
            and all(v in range(lo,hi+1,step) for v,(lo,hi,step) in zip(analog,RANGES))
            and 60<=p[40]<=90): return None
    if version==1:
        if any(p[41:]): return None
    elif p[41] or (version==2 and any(p[44:])) or run not in ALLOWED or run in buttons:
        return None
    if version==3 and not valid_quick(p[44:]): return None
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
    print('RUN MODE:',probe.PAD[run] if version>=2 else 'assigned on migration')
    print('ANALOG:',analog,'(X,Y,LS DZ,RS DZ,curve,invert,accel,decel)')
    print('FOV:',fov)
    if version==3:
        q=p[44:]; start=6
        for k,(name,limit) in enumerate(zip(('ITEMS','WEAPONS','MAGIC FAMILIES'),(8,3,3))):
            print(name+':',list(q[start:start+q[k]]),'active:',q[3+k] if q[k] else 'none')
            start+=limit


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
        inc=['-I'+str(ROOT/'src/game'),'-I'+str(ROOT/'include')]+['-idirafter'+str(p) for p in (ROOT/'src/sce').iterdir() if p.is_dir()]
        menu=(ROOT/'src/game/ui/menu_draw.c').read_text()
        names=('MenuPad_StepHorizontal','MenuPad_StepVertical','MenuPad_StepHorizontalFrom','MenuPad_StepVerticalFrom','MenuPad_Update')
        def menu_body(name):
            start=re.search(r'(?m)^(?:static int|s16) '+name+r'\([^;\n]*\) \{',menu).start()
            return menu[start:menu.index('\n}',start)+2]
        variables=re.findall(r'(?m)^static s(?:8|32) (?:stick_)?(?:horizontal|vertical)_(?:repeating|idle_frames|held_frames) = 0;[^\n]*',menu)
        assert len(variables)==12
        (d/'menu.c').write_text('#include "input/pad.h"\n#include "ui/menu_draw.h"\n'+'\n'.join(variables+[menu_body(n) for n in names])+'\n')
        (d/'state.c').write_text('''#include "common.h"
#include "player/player.h"
#include "item/item.h"
#include "save/save_state.h"
void test_set_native(int w,int m) { player_state.weapon=w; player_state.equipped_magic=m; }
void test_own(int id,int n) { item_counts.bytes[id]=n; item_level_defs[id].state=1; }
void test_spell(int family,int level) { spell_levels[(family-1)/5][(family-1)%5]=level; }
''')
        base=[cc,'-std=gnu89','-O2','-fPIC']
        for src,name,flags in [(ROOT/'src/mod/save_settings.c','save',inc),(d/'save_v1.c','save_v1',inc),(ROOT/'tests/fixtures/save_persistence_v2/save_settings.c','save_v2',inc),(ROOT/'src/mod/quick_items.c','quick',inc),(ROOT/'tests/host/quick_items_v1/test_quick.c','runtime',inc+['-Dmain=kf4_unused_quick_main']),(d/'menu.c','menu',inc),(d/'state.c','state',inc),(d/'input.c','input',inc),(ROOT/'src/mod/analog.c','analog',['-DKF4_ANALOG_HOST_TEST']), (ROOT/'tests/host/fov_font_fix/test_fov.c','fov',['-Dmain=kf4_unused_fov_test_main','-I'+str(ROOT/'src/mod')])]:
            subprocess.run(base+flags+['-c',str(src),'-o',str(d/(name+'.o'))],check=True)
        arr=C.c_ubyte*probe.SIZE
        def library(name):
            lib=d/(name+'.so')
            subprocess.run([cc,'-shared','-o',str(lib)]+[str(d/(n+'.o')) for n in ((name,'input','analog','fov','quick','runtime','menu','state') if name=='save' else (name,'input','analog','fov'))]+['-lm'],check=True)
            c=C.CDLL(str(lib))
            for n in ('KF4Save_ReadSettings','KF4Save_WriteSettings'):
                f=getattr(c,n); f.argtypes=[C.POINTER(C.c_ubyte)]; f.restype=None
            return c
        c=library('save'); legacy=library('save_v1'); old_v2=library('save_v2')
        qarr=C.c_ubyte*20
        for n in ('KF4QuickSave_Read','KF4QuickSave_Write','KF4QuickSave_Valid'):
            getattr(c,n).argtypes=[C.POINTER(C.c_ubyte)]
            getattr(c,n).restype=C.c_int if n.endswith('Valid') else None
        def quick_snapshot():
            q=qarr(); c.KF4QuickSave_Write(q); return bytes(q)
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
        assert profile()==exp and p==record(3,buttons,analog,90,r)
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
        print('PASS: exact v3 layout, stock controls, unchanged unrelated bytes, 641 inner/86 outer checks, actual v1 reader defaults')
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
                c.KF4Save_WriteSettings(out); assert bytes(out)[OFFSET:OFFSET+64]==record(3,combo,analog,90,r)
                read(original); read(out); assert profile()==exp
                read(with_record(record(2,combo,analog,90,r))); assert profile()==exp
                count2+=1
        print('PASS: %d v1 migrations, %d v2 migrations + v3 binding roundtrips; all 462 six-button sets and all free seventh buttons'%(count1,count2))
        # Corruptions of both formats, independently recomputed CRC for malformed values.
        for version in (1,2,3):
            good=record(version,buttons,analog,90,0x1000)
            for bit in range(512):
                bad=bytearray(good); bad[bit//8]^=1<<(bit%8)
                read(with_record(bad)); assert profile()==default,(version,bit)
            malformed=[(4,4),(6,63),(12,0),(12,3),(12,8),(12,16),(12,4),(24,51),(26,501),(28,31),(30,31),(32,136),(34,2),(36,401),(38,49),(40,59),(40,91),(41,1),(44,1),(63,1)]
            malformed += [(42,v) for v in ((0,3,8,16,2,0x400) if version>=2 else (2,0x1000))]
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
        print('PASS: 1536 bit corruptions, CRC-valid invalid records, bad headers, %d analog values and 31 FOV values, invalid live Run masks'%count)
        # Actual v2 writer/reader compatibility and session isolation.
        for j,v in zip(ACTION,buttons): C.c_ushort.in_dll(old_v2,FIELDS[j]).value=v
        for i,v in enumerate(analog): old_v2.KF4Analog_SetSetting(i,v)
        old_v2.KF4Fov_Set(90); C.c_ushort.in_dll(old_v2,'kf4_run_button').value=0x1000
        old2=arr.from_buffer_copy(original); old_v2.KF4Save_WriteSettings(old2)
        assert bytes(old2)[OFFSET:OFFSET+64]==record(2,buttons,analog,90,0x1000)
        full=bytes((8,3,3,7,1,2,1,2,3,4,5,6,7,8,150,160,162,1,2,3))
        c.test_set_native(10,7)
        c.KF4QuickSave_Read(qarr.from_buffer_copy(full)); assert quick_snapshot()==full
        read(old2); assert profile()==expected(buttons,analog,90,0x1000) and quick_snapshot()==bytes(20)
        print('PASS: actual v2 writer migration preserves profile and clears previous assignments')
        # Read happens before inventory, weapon and magic restoration. The raw
        # stored IDs must survive even if the previous session had none of them.
        c.test_set_native(0,0)
        v3=with_record(record(3,buttons,analog,90,0x1000,full))
        read(v3); c.test_set_native(10,7); assert quick_snapshot()==full
        assert c.KF4Quick_GetCount()==8 and c.KF4Quick_GetSelected()==7
        assert c.KF4QuickUI_Id(2,7)==8 and c.KF4QuickUI_Id(0,1)==160 and c.KF4QuickUI_Id(1,2)==3
        assert not c.KF4QuickUI_Available(2,8) # exhausted still assigned
        c.KF4Save_WriteSettings(out); assert bytes(out)[OFFSET:OFFSET+64]==v3[OFFSET:OFFSET+64]
        # Exercise the outer card codec on an actual nonempty v3 record, too.
        checked3=bytearray(out)
        checked3[probe.STATE]=sum(checked3[:128])&255
        assert probe.inspect(checked3)[0]==probe.STOCK
        assert probe.decode(mc_encode(checked3))[0]==checked3
        assert checked3[0x3c:probe.STATE]==original[0x3c:probe.STATE]
        assert checked3[OFFSET+64:]==original[OFFSET+64:]
        # Verify the native equip snapshot is reconciled, without modifying the live ring.
        c.test_set_native(12,4); snap=quick_snapshot()
        assert snap[4:6]==bytes((2,1)) and snap[14:20]==full[14:20]
        c.test_set_native(10,7); assert quick_snapshot()==full
        c.test_set_native(15,13); snap=quick_snapshot()
        assert snap[15]==165 and snap[19]==5
        c.test_set_native(10,7); assert quick_snapshot()==full
        # Save a ring actually created by the public assignment/reorder API,
        # not just an imported byte array. Depletion must not erase the slot.
        read(old2); c.test_set_native(10,1)
        for id in (*range(1,9),160,162,165): c.test_own(id,3)
        for f in (1,2,3): c.test_spell(f,1)
        for i in range(8): assert c.KF4QuickUI_Assign(2,i,i+1)
        assert c.KF4QuickUI_Assign(0,1,162) and c.KF4QuickUI_Assign(0,2,165)
        assert c.KF4QuickUI_Assign(1,1,2) and c.KF4QuickUI_Assign(1,2,3)
        assert c.KF4QuickUI_Move(2,0,7) and c.KF4QuickUI_Move(0,0,1) and c.KF4QuickUI_Move(1,0,2)
        c.test_own(1,0)
        assigned=bytes((8,3,3,7,1,2,2,3,4,5,6,7,8,1,162,160,165,2,3,1))
        c.KF4Save_WriteSettings(out)
        assert bytes(out)[OFFSET:OFFSET+64]==record(3,buttons,analog,90,0x1000,assigned)
        read(original); assert quick_snapshot()==bytes(20)
        c.test_set_native(0,0); read(out); c.test_set_native(10,1)
        assert quick_snapshot()==assigned and c.KF4QuickUI_Id(2,7)==1 and not c.KF4QuickUI_Available(2,1)
        c.test_spell(1,3); assert c.KF4QuickUI_NameId(1,1)==3
        c.test_own(1,1); assert c.KF4QuickUI_Available(2,1)
        print('PASS: actual assignment/reorder/save/load, depleted/reacquired items, magic family level resolution, 641 inner/86 outer checks for populated v3')
        # All count/active combinations across three rings, including empty.
        cases=0
        for ni in range(9):
            for nw in range(4):
                for nm in range(4):
                    for si in range(max(ni,1)):
                        for sw in range(max(nw,1)):
                            for sm in range(max(nm,1)):
                                q=bytes((ni,nw,nm,si,sw,sm))+bytes(range(1,ni+1))+bytes(8-ni)+bytes(range(150,150+nw))+bytes(3-nw)+bytes(range(1,nm+1))+bytes(3-nm)
                                assert valid_quick(q) and c.KF4QuickSave_Valid(qarr.from_buffer_copy(q))
                                read(with_record(record(3,buttons,analog,90,0x1000,q)))
                                c.test_set_native(sw,sm*3+1 if nm else 0)
                                assert quick_snapshot()==q
                                cases+=1
        # CRC-valid structurally malformed v3 records, with all-or-nothing fallback.
        for at,val in ((0,9),(1,4),(2,4),(3,8),(4,3),(5,3),(6,0),(6,145),(6,150),(7,1),(14,149),(14,220),(15,150),(17,0),(17,31),(18,1)):
            bad=bytearray(full); bad[at]=val
            assert not valid_quick(bad) and not c.KF4QuickSave_Valid(qarr.from_buffer_copy(bad))
            read(v3); read(with_record(record(3,buttons,analog,90,0x1000,bad)))
            assert quick_snapshot()==bytes(20) and profile()==default
        for bit in range(512):
            bad=bytearray(v3); bad[OFFSET+bit//8]^=1<<(bit%8)
            read(v3); read(bad); assert profile()==default and quick_snapshot()==bytes(20)
        for at,val in ((3,1),(4,1),(5,1),(6,1),(14,150),(17,1)):
            bad=bytearray(20); bad[at]=val
            assert not valid_quick(bad) and not c.KF4QuickSave_Valid(qarr.from_buffer_copy(bad))
            read(with_record(record(3,buttons,analog,90,0x1000,bad)))
            assert quick_snapshot()==bytes(20) and profile()==default
        read(v3); read(original); assert quick_snapshot()==bytes(20)
        # Older binaries reject v3 cleanly. They cannot restore its settings.
        old_v2.KF4Save_ReadSettings(arr.from_buffer_copy(v3))
        assert tuple(C.c_ushort.in_dll(old_v2,n).value for n in FIELDS)==probe.MOD
        assert old_v2.KF4Fov_Get()==64
        print('PASS: full 14-slot roundtrip, exhausted item, native equipment reconciliation, %d count/selection combinations, malformed/bit-flipped v3 and cross-save reset'%cases)
        describe(v3)


def main():
    ap=argparse.ArgumentParser(description=__doc__)
    ap.add_argument('--save',type=Path,help='optional old/Vanilla extracted Gxx, read only')
    ap.add_argument('--inspect',type=Path,help='inspect v1/v2/v3 extracted Gxx, read only')
    a=ap.parse_args()
    if a.inspect:
        raw,kind=probe.decode(a.inspect.read_bytes()); probe.inspect(raw); print(kind); describe(raw); return
    if a.save:
        raw,kind=probe.decode(a.save.read_bytes()); probe.inspect(raw); assert not any(raw[OFFSET:OFFSET+64]); print('REAL SAVE:',kind)
    else:
        raw=bytearray(probe.SIZE); struct.pack_into('<II',raw,0,probe.SIZE,probe.STATE); struct.pack_into('<14H',raw,0x20,*probe.STOCK)
        for i in range(0x3c,probe.STATE): raw[i]=(i*37+19)&255
        for i in range(probe.STATE//128): raw[probe.STATE+i]=sum(raw[i*128:i*128+128])&255
    tests(raw)
if __name__=='__main__': main()
