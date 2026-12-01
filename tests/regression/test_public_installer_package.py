#!/usr/bin/env python3
"""Verify standalone script generation and the exact three-member archive."""
import hashlib
import importlib.util
import json
from pathlib import Path
import shutil
import subprocess
import sys
import tempfile
import unittest
from unittest.mock import patch
import zipfile

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
import package_public_release as packager


class Tests(unittest.TestCase):
    def test_standalone(self):
        with tempfile.TemporaryDirectory() as tmp:
            script = Path(tmp) / 'KF4E-Install.py'
            script.write_text(packager.installer_source(), encoding='utf-8')
            self.assertEqual(list(Path(tmp).iterdir()), [script])
            result = subprocess.run([sys.executable, '-I', '-S', str(script), '--help'], capture_output=True, text=True, check=True)
            self.assertIn('source_iso [output_iso]', result.stdout)
            self.assertIn('--dvd', result.stdout)
            # Load embedded modules without relying on sibling scripts.
            spec = importlib.util.spec_from_file_location('standalone_installer', script)
            mod = importlib.util.module_from_spec(spec); spec.loader.exec_module(mod)
            names = list(packager.MODULES)
            before = {name: sys.modules.get(name) for name in names}
            try:
                mod._load_modules()
                self.assertEqual(mod.DEFAULT_PATCH, script.parent / 'KF4E.xdelta')
                self.assertEqual(mod.load_manifest(None), json.loads((ROOT / 'config/release/elf.json').read_text()))
                self.assertEqual(mod.digest(script)[0], script.stat().st_size)
                self.assertTrue(all(Path(sys.modules[n].__file__).parent == script.parent / 'tools' for n in names))
            finally:
                for name, old in before.items():
                    if old is None:
                        sys.modules.pop(name, None)
                    else:
                        sys.modules[name] = old

    def test_package(self):
        # Synthetic ELF fixture and mock XDelta executable; actual decoder
        # roundtrip is mandatory when running the real packaging command.
        with tempfile.TemporaryDirectory() as tmp:
            root = Path(tmp)
            for name in ('tools', 'config/release', 'release'):
                (root / name).mkdir(parents=True, exist_ok=True)
            for name in (*packager.MODULES, 'build_release_iso'):
                shutil.copyfile(ROOT / 'tools' / (name + '.py'), root / 'tools' / (name + '.py'))
            shutil.copyfile(ROOT / 'LICENSE', root / 'LICENSE')
            shutil.copyfile(ROOT / 'release/README.TXT', root / 'release/README.TXT')
            retail = root / 'retail'; retail.write_bytes(b'original')
            delta = root / 'patch'; delta.write_bytes(b'mock delta')
            target = b'enhanced'
            manifest = dict(format='KFIV-release-elf-v1', serial='SLUS-20318', retail_size=8, retail_sha256=hashlib.sha256(b'original').hexdigest(), target_size=len(target), target_sha256=hashlib.sha256(target).hexdigest())
            (root/'config/release/elf.json').write_text(json.dumps(manifest))
            output = root / 'KF4Enhanced.zip'
            with patch.object(packager, 'ROOT', root), patch.object(packager.shutil, 'which', return_value='xdelta3'), patch.object(packager.subprocess, 'run', side_effect=lambda args, **kw: Path(args[-1]).write_bytes(target)):
                packager.package(delta, retail, output, 'xdelta3')
                with zipfile.ZipFile(output) as z:
                    self.assertEqual(z.namelist(), ['KF4E-Install.py', 'KF4E.xdelta', 'README.TXT'])
                    self.assertEqual(z.read('KF4E.xdelta'), delta.read_bytes())
                    self.assertIsNone(z.testzip())
                    compile(z.read('KF4E-Install.py'), 'KF4E-Install.py', 'exec')
                with self.assertRaises(FileExistsError):
                    packager.package(delta, retail, output, 'xdelta3')
                retail.write_bytes(b'modified')
                with self.assertRaises(ValueError):
                    packager.package(delta, retail, root/'invalid.zip', 'xdelta3')
                self.assertFalse((root/'invalid.zip').exists())
            retail.write_bytes(b'original')
            with patch.object(packager, 'ROOT', root), patch.object(packager.shutil, 'which', return_value='xdelta3'), patch.object(packager.subprocess, 'run', side_effect=lambda args, **kw: Path(args[-1]).write_bytes(b'bad')):
                with self.assertRaises(ValueError):
                    packager.package(delta, retail, root/'invalid.zip', 'xdelta3')
                self.assertFalse((root/'invalid.zip').exists())


if __name__ == '__main__':
    unittest.main(verbosity=2)
