#!/usr/bin/env python3
"""Host checks; real EE compiler/linker intentionally not simulated."""
import sys as _sys
from pathlib import Path as _Path
_sys.path.insert(0, str(_Path(__file__).resolve().parents[2] / "tools"))
import os
from pathlib import Path
import tempfile
from mod_compile_cache import (ALL, PUBLIC, CompileCache, headers_hash, headers_closed,
                               public_headers_isolated, toolchain_key)


def write(p, data):
    p = Path(p); p.parent.mkdir(parents=True, exist_ok=True); p.write_text(data)


def main():
    cwd = Path.cwd()
    with tempfile.TemporaryDirectory() as d:
        os.chdir(d)
        try:
            write('include/public.h', 'extern int x;\n')
            write('src/game/a.c', '#include "public.h"\nint a(void){return x;}\n')
            write('src/game/b.c', '#include "public.h"\nint b(void){return x+1;}\n')
            write('src/sce/sdk/sdk.h', 'extern int y;\n')
            frozen = headers_hash()
            write('src/mod/private.h', '#include "public.h"\n#define Q 1\n')
            write('src/mod/m.c', '#include "private.h"\nint m(void){return Q;}\n')
            assert public_headers_isolated({}) and headers_closed({},ALL,cache=True)
            assert headers_hash(PUBLIC) == frozen != headers_hash()
            pub = headers_hash(PUBLIC); full = headers_hash()
            write('src/mod/private.h', '#include "public.h"\n#define Q 2\n')
            assert headers_hash(PUBLIC) == pub and headers_hash() != full
            write('src/game/b.c', '# /* x\n y */ include "../mod/private.h"\n')
            assert not public_headers_isolated({}) and headers_closed({},ALL,cache=True)
            write('src/game/b.c', '#define HDR "public.h"\n#include HDR\n')
            assert not public_headers_isolated({}) and not headers_closed({},ALL,cache=True)
            write('src/game/b.c', '#inc\\\nlude "../mod/private.h"\n')
            assert not public_headers_isolated({})
            write('src/game/b.c', '#include "public.h"\nint b(void){return x+1;}\n')
            assert public_headers_isolated({}) and not public_headers_isolated({'CPATH':'/elsewhere'})
            write('src/mod/m.c', 'const char *stamp = __TIME__;\n')
            assert not headers_closed({},ALL,cache=True)
            write('src/mod/m.c', '#include "private.h"\nint m(void){return Q;}\n')
            print('PASS: original manifest hash, private isolation, direct/continued/commented/macro includes, env and volatile macro vetoes')
            a='src/game/a.c'; b='src/game/b.c'; m='src/mod/m.c'
            ao='build/mod/objects/a.c.o'; bo='build/mod/objects/b.c.o'; mo='build/mod/objects/m.c.o'
            def cache(tool='compiler', enabled=True): return CompileCache(tool,headers_hash(PUBLIC),headers_hash(),enabled)
            calls=[]
            def run(c,src,out,kind='retail',fail=False):
                def action():
                    calls.append(src); write(out,'OBJ:'+Path(src).read_text())
                    if fail: raise RuntimeError('mock compiler failure')
                    write(Path(out).with_suffix('.s'),'ASM:'+Path(src).read_text())
                c.compile(src,out,kind,action)
            c=cache(); run(c,a,ao); run(c,m,mo,'mod'); assert c.misses==2
            try: run(c,b,bo,fail=True)
            except RuntimeError: pass
            else: raise AssertionError('expected failure')
            assert not Path(bo).with_suffix('.compile-cache.json').exists()
            c=cache(); run(c,a,ao); run(c,m,mo,'mod'); run(c,b,bo)
            assert (c.hits,c.misses)==(2,1)
            c=cache(); run(c,a,ao); run(c,b,bo); run(c,m,mo,'mod'); assert (c.hits,c.misses)==(3,0)
            write('src/mod/private.h','#include "public.h"\n#define Q 3\n')
            c=cache(); run(c,a,ao); run(c,m,mo,'mod'); assert (c.hits,c.misses)==(1,1)
            write(a,'#include "public.h"\nint a(void){return x+2;}\n')
            c=cache(); run(c,a,ao); run(c,b,bo); assert (c.hits,c.misses)==(1,1)
            write(ao,'bad obj'); c=cache(); run(c,a,ao); assert c.misses==1
            write(Path(ao).with_suffix('.s'),'bad asm'); c=cache(); run(c,a,ao); assert c.misses==1
            write(Path(ao).with_suffix('.compile-cache.json'),'{broken'); c=cache(); run(c,a,ao); assert c.misses==1
            write('include/public.h','extern int x,y;\n'); c=cache(); run(c,a,ao); run(c,b,bo); run(c,m,mo,'mod'); assert c.misses==3
            c=cache('new compiler'); run(c,a,ao); assert c.misses==1
            c=cache('new compiler',False); run(c,a,ao); assert c.misses==1 and not Path(ao).with_suffix('.compile-cache.json').exists()
            assert toolchain_key({'KF4_PLAYER_RELOCATE':'1'})==toolchain_key({})
            assert toolchain_key({'PATH':'new'})!=toolchain_key({})
            print('PASS: raw object/assembly cache, failure retry, source/public/private/tool changes, corruption, force recompile, mode isolation')
        finally:
            os.chdir(cwd)

if __name__=='__main__': main()
