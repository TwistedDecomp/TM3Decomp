"""Disc import and Git safeguards, using synthetic sectors and temporary files."""
import csv
import hashlib
from pathlib import Path
import shutil
import struct
import subprocess
import tempfile
import unittest
from unittest.mock import patch

import check_assets
import import_disc
import presentation_disc as disc


class DiscTests(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        self.cue = self.root / "My Disc.CUE"
        self.image = self.root / "Track 01.BIN"
        self.cue.write_text('FILE "Track 01.BIN" BINARY\n  TRACK 01 MODE2/2352\n  INDEX 01 00:00:00\n')

    def fixture(self, cooked):
        sectors = [bytearray(2048) for _ in range(346)]
        sectors[16][:7] = b"\x01CD001\x01"
        struct.pack_into("<I4xI", sectors[16], 158, 20, 2048)
        name = b"SCUS_942.49;1"
        sectors[20][0] = 33 + len(name)
        sectors[20][32] = len(name)
        sectors[20][33:33+len(name)] = name
        struct.pack_into("<I4xI", sectors[20], 2, 23, 655360)
        payload = b"test" * 600
        sectors[344][:] = payload[:2048]
        sectors[345][:352] = payload[2048:]
        with self.image.open("wb") as out:
            for sector in sectors:
                if not cooked:
                    out.write(bytes(15) + b"\x02" + bytes(8))
                out.write(sector)
                if not cooked:
                    out.write(bytes(280))
        manifest = self.root / "inputs.csv"
        with manifest.open("w", newline="") as f:
            writer = csv.writer(f)
            writer.writerow(("msf_bcd", "path", "bytes", "sha256"))
            writer.writerow(("000644", "MENU/TEST.TIM", len(payload), hashlib.sha256(payload).hexdigest()))
        return manifest, payload

    def test_raw_cue_and_cooked_sectors(self):
        exe = bytes(655360)
        with patch.object(import_disc, "EXE_SHA256", hashlib.sha256(exe).hexdigest()):
            for cooked in (False, True):
                manifest, payload = self.fixture(cooked)
                source = self.image if cooked else self.cue
                self.assertEqual(import_disc.inputs(source, manifest),
                                 {"SCUS_942.49": exe, "MENU/TEST.TIM": payload})
                with self.image.open("r+b") as f:
                    f.seek(-2048, 2)
                    f.write(b"!")
                with self.assertRaisesRegex(ValueError, "disc asset differs"):
                    import_disc.inputs(source, manifest)

    def test_reject_wrong_executable(self):
        manifest, _ = self.fixture(False)
        with self.assertRaisesRegex(ValueError, "not US Rev 1"):
            import_disc.inputs(self.cue, manifest)

    def test_discovery_prefers_one_cue_and_rejects_ambiguity(self):
        self.image.touch()
        self.assertEqual(import_disc.find_image("", self.root), self.cue)
        (self.root / "other.cue").touch()
        with self.assertRaisesRegex(ValueError, "specify DISC"):
            import_disc.find_image("", self.root)

    def test_reject_external_cue_paths_and_incomplete_disc(self):
        with self.assertRaisesRegex(ValueError, "36 audio"):
            disc.cue_files(self.cue, complete=True)
        self.cue.write_text('FILE "../other.bin" BINARY\n')
        with self.assertRaisesRegex(ValueError, "filename only"):
            disc.cue_files(self.cue)

    def test_conflicts_do_not_overwrite_or_partially_import(self):
        existing = self.root / "TITLE.TIM"
        existing.write_bytes(b"other")
        files = {"MENU/TEST.TIM": b"first", existing.name: b"second"}
        with self.assertRaisesRegex(ValueError, "already exists"):
            import_disc.install(self.root, files)
        self.assertFalse((self.root / "MENU").exists())
        self.assertEqual(existing.read_bytes(), b"other")
        existing.unlink()
        self.assertEqual(import_disc.install(self.root, files), 2)
        self.assertEqual(import_disc.install(self.root, files), 0)

    def test_no_writes_through_directory_symlinks(self):
        (self.root / "MENU").symlink_to(self.root)
        with self.assertRaisesRegex(ValueError, "cannot write"):
            import_disc.install(self.root, {"MENU/TEST.TIM": b"test"})
        self.assertFalse((self.root / "TEST.TIM").exists())

    def test_git_check_reads_index_even_after_file_changes(self):
        def git(*args):
            subprocess.run(["git", *args], cwd=self.root, check=True)
        git("init", "-q")
        shutil.copyfile(import_disc.ROOT / ".gitignore", self.root / ".gitignore")
        (self.root / "renamed.txt").write_bytes(b"\x00test")
        git("add", "-f", "renamed.txt", self.cue.name)
        (self.root / "renamed.txt").write_text("replacement")
        count, issues = check_assets.audit(self.root)
        self.assertEqual(count, 2)
        self.assertIn("renamed.txt: unexpected binary content", issues)
        self.assertIn("My Disc.CUE: tracked despite .gitignore", issues)


if __name__ == "__main__":
    unittest.main()
