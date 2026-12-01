#!/usr/bin/env python3
"""Generate the self-contained three-file KF4Enhanced.zip distribution."""
import argparse
import hashlib
import json
from pathlib import Path
import shutil
import subprocess
import tempfile
import zipfile

ROOT = Path(__file__).resolve().parents[1]
# In dependency order. Keep the existing tested modules isolated in memory.
MODULES = ('inspect_native_menu', 'kf4_tmx', 'make_controls_title',
           'kf4_dat_pack', 'kf4_quickhud_pack', 'kf4_hud_atlas',
           'kf4_release_resources', 'kf4_release_xml', 'kf4_iso_build')


def installer_source():
    tools = ROOT / 'tools'
    manifest = json.loads((ROOT / 'config/release/elf.json').read_text(encoding='utf-8'))
    entry = (tools / 'build_release_iso.py').read_text(encoding='utf-8')
    # Fail on drift instead of silently generating a partially adapted script.
    def replace(old, new):
        nonlocal entry
        if entry.count(old) != 1:
            raise ValueError('builder source changed; review packaging adapter: ' + old)
        entry = entry.replace(old, new)
    replace('from kf4_iso_build import digest, verify\nfrom kf4_release_resources import build as build_resources\nfrom kf4_release_xml import process, read_project\n', 'import sys\nimport types\n')
    replace("ROOT = Path(__file__).resolve().parents[1]\nDEFAULT_MANIFEST = ROOT / 'config/release/elf.json'\nDEFAULT_PATCH = ROOT / 'release/KFIV_Enhanced.xdelta'", "ROOT = Path(__file__).resolve().parent\nDEFAULT_PATCH = ROOT / 'KF4E.xdelta'\nMANIFEST = " + repr(manifest))
    replace("    path = shutil.which(str(name))", "    path = shutil.which(str(name))\n    if path is None and Path(name).name == str(name):\n        for suffix in ('', '.exe') if os.name == 'nt' else ('',):\n            local = ROOT / (str(name) + suffix)\n            if local.is_file() and os.access(local, os.X_OK):\n                path = str(local)\n                break")
    replace("    m = json.loads(path.read_text(encoding='utf-8'))", "    m = dict(MANIFEST)")
    replace("    p.add_argument('output_iso', type=Path)", "    p.add_argument('output_iso', type=Path, nargs='?', help='default: <source stem>_Enhanced_OPL/DVD.iso')")
    replace("    g = p.add_mutually_exclusive_group(required=True)", "    g = p.add_mutually_exclusive_group()\n    p.set_defaults(mode='opl')")
    replace("    p.add_argument('--manifest', type=Path, default=DEFAULT_MANIFEST)\n", '')
    replace("    a = p.parse_args()\n    try:", "    a = p.parse_args()\n    if a.output_iso is None:\n        a.output_iso = a.source_iso.with_name(a.source_iso.stem + '_Enhanced_' + a.mode.upper() + '.iso')\n    try:")
    replace("        import pycdlib\n        require", "        try:\n            import pycdlib\n            import PIL\n        except ImportError as e:\n            raise ValueError('Install Python dependencies: python -m pip install Pillow==12.3.0 pycdlib==1.22.0') from e\n        _load_modules()\n        require")
    replace("manifest = load_manifest(a.manifest)", "manifest = load_manifest(None)")
    replace("if __name__ == '__main__':\n    main()", '')
    sources = {name: (tools / (name + '.py')).read_text(encoding='utf-8') for name in MODULES}
    for name, source in sources.items():
        compile(source, name + '.py', 'exec')
    # Static, auditable bundled source; no downloads, extracted helper files or external imports of our modules.
    bundle = '\n\n_BUNDLED_MODULES = {\n'
    for name, source in sources.items():
        bundle += '    ' + repr(name) + ': (\n'
        bundle += ''.join('        ' + repr(line) + '\n' for line in source.splitlines(keepends=True))
        bundle += '    ),\n'
    bundle += '}\n'
    loader = '''

def _load_modules():
    global digest, verify, build_resources, process, read_project
    for name, source in _BUNDLED_MODULES.items():
        module = types.ModuleType(name)
        module.__file__ = str(ROOT / 'tools' / (name + '.py'))
        sys.modules[name] = module
        exec(compile(source, module.__file__, 'exec'), module.__dict__)
    from kf4_iso_build import digest, verify
    from kf4_release_resources import build as build_resources
    from kf4_release_xml import process, read_project


if __name__ == '__main__':
    main()
'''
    license_text = (ROOT / 'LICENSE').read_text(encoding='utf-8')
    notice = '\n'.join('# ' + line for line in license_text.splitlines())
    entry = entry.replace('#!/usr/bin/env python3\n', '#!/usr/bin/env python3\n# Generated from the project release tools. Do not edit directly.\n' + notice + '\n', 1)
    result = entry + bundle + loader
    compile(result, 'KF4E-Install.py', 'exec')
    return result


def digest(path):
    return path.stat().st_size, hashlib.sha256(path.read_bytes()).hexdigest()


def package(patch, retail, output, xdelta):
    manifest = json.loads((ROOT / 'config/release/elf.json').read_text(encoding='utf-8'))
    if digest(retail) != (manifest['retail_size'], manifest['retail_sha256']):
        raise ValueError('wrong retail ELF')
    exe = shutil.which(str(xdelta))
    if not exe:
        raise ValueError('xdelta3 not found')
    import os
    env = os.environ.copy(); env.pop('XDELTA', None)
    with tempfile.TemporaryDirectory() as tmp:
        target = Path(tmp) / 'target.elf'
        subprocess.run([exe, '-d', '-s', str(retail.resolve()), str(patch.resolve()), str(target)], check=True, env=env)
        if digest(target) != (manifest['target_size'], manifest['target_sha256']):
            raise ValueError('XDelta does not reproduce the verified compact ELF')
    source = installer_source()
    readme = (ROOT / 'release/README.TXT').read_text(encoding='utf-8')
    # Exclusive creation; remove incomplete packages on failure.
    created = False
    try:
        with output.open('xb') as f:
            created = True
            with zipfile.ZipFile(f, 'w', compression=zipfile.ZIP_DEFLATED, compresslevel=9) as z:
                z.writestr('KF4E-Install.py', source)
                z.write(patch, 'KF4E.xdelta')
                z.writestr('README.TXT', readme)
        with zipfile.ZipFile(output) as z:
            if z.testzip() is not None:
                raise ValueError('release ZIP readback failed')
    except BaseException:
        if created:
            output.unlink()
        raise
    print('RELEASE PACKAGE OK:', output)


def main():
    p = argparse.ArgumentParser(description=__doc__)
    p.add_argument('--patch', type=Path, required=True)
    p.add_argument('--retail', type=Path, required=True)
    p.add_argument('--output', type=Path, required=True)
    p.add_argument('--xdelta3', default='xdelta3')
    a = p.parse_args()
    try:
        package(a.patch, a.retail, a.output, a.xdelta3)
    except (OSError, ValueError, subprocess.CalledProcessError) as e:
        p.exit(1, f'PACKAGE FAILED: {e}\n')


if __name__ == '__main__':
    main()
