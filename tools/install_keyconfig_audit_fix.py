#!/usr/bin/env python3
from pathlib import Path
import hashlib, os
p=Path(__file__).resolve().parent / 'modbuild.py'
replacement=p.parent / 'keyconfig_audit_fix' / 'modbuild.py'
old_sha='063d90ecaae0842ad11db0806e2140d286aacd6cd4863aed326673748bb15b26'
new_sha='90a2583836bdff8b051fef9e0e287823cb4e5ae06e9ad43df4d0ff6d0917da0f'
def sha(b): return hashlib.sha256(b).hexdigest()
data=p.read_bytes()
if sha(data)==new_sha:
    print('KEYCONFIG AUDIT FIX: already applied')
    raise SystemExit(0)
if sha(data)!=old_sha:
    raise SystemExit('Unexpected tools/modbuild.py version; no files changed')
new=replacement.read_bytes()
if sha(new)!=new_sha:
    raise SystemExit('Replacement integrity error; no files changed')
compile(new,str(p),'exec')
tmp=p.with_name(p.name+'.audit-fix.tmp')
tmp.write_bytes(new)
os.chmod(tmp,p.stat().st_mode & 0o777)
os.replace(tmp,p)
print('KEYCONFIG AUDIT FIX: applied; game sources and baseline unchanged')
