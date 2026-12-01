#!/usr/bin/env python3
"""Host checks for XML staging and streaming verification (no game data)."""
import io
from pathlib import Path
import sys
import tempfile
import unittest
import xml.etree.ElementTree as ET

ROOT = Path(__file__).resolve().parents[2]
sys.path.insert(0, str(ROOT / 'tools'))
import kf4_iso_build as build


class TestBuild(unittest.TestCase):
    def test_layout(self):
        tree, names = build.layout(ROOT / 'config/iso/compact.xml')
        self.assertEqual(len(names), 17)
        self.assertIn('data/kf4.dat', names)
        self.assertIn('SLUS_203.18', names)
        self.assertEqual(tree.getroot().get('image_name'), 'rebuilt.iso')
        self.assertEqual(tree.find('layer/directory_tree').get('source'), 'original')

    def test_reject(self):
        with tempfile.TemporaryDirectory() as tmp:
            path = Path(tmp) / 'bad.xml'
            for attrib in ({'name': '../evil'}, {'name': 'evil', 'source': '/tmp/evil'}, {'name': 'SYSTEM.CNF'}):
                tree = ET.parse(ROOT / 'config/iso/compact.xml')
                ET.SubElement(tree.find('layer/directory_tree'), 'file', attrib)
                tree.write(path)
                with self.assertRaises(ValueError):
                    build.layout(path)

    def test_digest(self):
        import hashlib
        sink = build.DigestWriter()
        self.assertEqual(sink.write(b'abc'), 3)
        sink.write(b'def')
        self.assertEqual(sink.result(), (6, hashlib.sha256(b'abcdef').hexdigest()))


if __name__ == '__main__':
    unittest.main()
