#!/usr/bin/env python3
"""Install/revert Analog Settings v1 over the tested Key Config v3 sources."""
import argparse
import hashlib
import os
from pathlib import Path
ROOT = Path(__file__).resolve().parents[1]
PAYLOAD = ROOT / 'tools/analog_settings_v1'
HASHES = {
    'analog': ('b667c8f4bd95924b8fe2b07cc4e46011d3132f68c75a946395dcf7707b11b154',
               '82cfc1bfa84431c942a6fb4010808b65372b557520f1c54a67345e0b8aa5107d'),
    'keyconfig': ('94e387ecfc3dbe9441eeefa695cd4bfec2fc47c6ba93de5dd44c04574096e86b',
                  '5152bfe287a4e14bd5aa609324f9a5146f1a3435b1ba524be643394c461d9a7c'),
}
def sha(data):
    return hashlib.sha256(data).hexdigest()
def main():
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument('action', choices=('apply','clear','status'))
    action = parser.parse_args().action
    changes = []
    states = []
    for name, (old_hash,new_hash) in HASHES.items():
        path = ROOT / 'src/mod' / (name + '.c')
        old = (PAYLOAD / (name + '_before.c')).read_bytes()
        new = (PAYLOAD / (name + '.c')).read_bytes()
        if (sha(old),sha(new)) != (old_hash,new_hash):
            raise SystemExit('Payload integrity error: '+name)
        if not path.is_file():
            raise SystemExit('Missing stable source: '+str(path))
        data = path.read_bytes()
        if data == old: states.append('keyconfig-v3')
        elif data == new: states.append('analog-settings-v1')
        else: raise SystemExit('Unexpected source: '+str(path)+'; no files changed')
        if action!='status':
            target = new if action=='apply' else old
            if target!=data: changes.append((path,target))
    if len(set(states))!=1:
        raise SystemExit('Mixed source state; inspect Git diff before proceeding')
    for path,data in changes:
        tmp=path.with_name(path.name+'.analog-settings.tmp')
        tmp.write_bytes(data)
        os.chmod(tmp,path.stat().st_mode & 0o777)
        os.replace(tmp,path)
    print('ANALOG SETTINGS V1:',action,'OK;',len(changes),'files changed;',
          states[0] if action=='status' else 'analog-settings-v1' if action=='apply' else 'keyconfig-v3')
if __name__=='__main__': main()
