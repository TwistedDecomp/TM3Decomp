"""Only synthetic SDK contents and disposable Git indexes are used here."""
from contextlib import redirect_stderr, redirect_stdout
import hashlib
import io
from pathlib import Path
import shutil
import subprocess
import tarfile
import tempfile
import unittest
from unittest.mock import patch
import zipfile

import check_assets
import import_sdk


def entry(name, data):
    return f"{hashlib.sha256(data).hexdigest()}  {name}\n"


class SetupTests(unittest.TestCase):
    def setUp(self):
        tmp = tempfile.TemporaryDirectory()
        self.addCleanup(tmp.cleanup)
        self.root = Path(tmp.name)
        self.input = self.root / "sdk" / "Mixed versions"
        self.input.mkdir(parents=True)
        self.git("init", "-q")
        shutil.copy(import_sdk.ROOT / ".gitignore", self.root)
        docs = self.root / "docs"
        docs.mkdir()
        self.lib = Path("tools/psyq_lib/4.2/libapi.lib")
        self.exe = Path("tools/psyq_real/4.4/cc1psx.exe")
        self.duplicate = import_sdk.EXTRAS / "LIBAPI.LIB"
        self.extra = import_sdk.EXTRAS / "42PATCH/J421PD.ZIP"
        (docs / "rev1_build_inputs.sha256").write_text(
            entry(self.lib, b"library") + entry(self.exe, b"compiler") +
            entry("SCUS_942.49", b"game") + entry("tools/psyq_real/wibo", b"wrapper"))
        (docs / "extra_build_inputs.sha256").write_text(
            entry(self.duplicate, b"library") + entry(self.extra, b"optional"))
        (docs / "campaign_assets.csv").write_text("sha256\n")
        self.output = io.StringIO()

    def git(self, *args):
        return subprocess.check_output(["git", *args], cwd=self.root, text=True)

    def install(self, path=None):
        with redirect_stdout(self.output), redirect_stderr(self.output):
            return import_sdk.install(self.root, path or self.input)

    def test_incremental_import_and_ignored_paths(self):
        (self.input / "LIBAPI.LIB").write_bytes(b"wrong version")
        (self.input / "renamed").write_bytes(b"library")
        self.assertFalse(self.install())
        self.assertIn("Missing PsyQ 4.4", self.output.getvalue())
        self.assertEqual((self.root / self.lib).read_bytes(), b"library")
        self.assertEqual((self.root / self.duplicate).read_bytes(), b"library")
        stamp = (self.root / self.lib).stat().st_mtime_ns
        (self.input / "CC1PSX.EXE").write_bytes(b"compiler")
        self.assertTrue(self.install())  # Optional demo input is still missing.
        self.assertFalse((self.root / self.extra).exists())
        self.assertEqual((self.root / self.lib).stat().st_mtime_ns, stamp)
        self.git("add", ".")
        self.assertEqual(self.git("ls-files", "tools", "sdk"), "")

    def test_archives_are_read_without_extracting_paths(self):
        (self.input / "broken.zip").write_bytes(b"invalid")
        nested = io.BytesIO()
        with zipfile.ZipFile(nested, "w") as z:
            z.writestr("../../escaped", b"compiler")
            z.writestr("surprise.h", b"unlisted")
            z.writestr("other", b"game")
        with zipfile.ZipFile(self.input / "set.zip", "w") as z:
            z.writestr("renamed.zip", nested.getvalue())
            z.writestr("PATCH.ZIP", b"optional")
        with tarfile.open(self.input / "libs.tar.gz", "w:gz") as t:
            member = tarfile.TarInfo("wrong/place.lib")
            member.size = len(b"library")
            t.addfile(member, io.BytesIO(b"library"))
        self.assertTrue(self.install())
        self.assertIn("broken.zip", self.output.getvalue())
        self.assertEqual((self.root / self.extra).read_bytes(), b"optional")
        self.assertEqual((self.root / self.exe).read_bytes(), b"compiler")
        self.assertFalse((self.root / "SCUS_942.49").exists())
        self.assertFalse((self.root / "escaped").exists())
        self.assertFalse(list(self.root.rglob("surprise.h")))

    def test_conflict_and_symlink_abort_before_install(self):
        dest = self.root / self.exe
        dest.parent.mkdir(parents=True)
        dest.write_bytes(b"existing")
        (self.input / "new").write_bytes(b"library")
        with self.assertRaisesRegex(ValueError, "Wrong checksum"):
            self.install()
        self.assertEqual(dest.read_bytes(), b"existing")
        dest.unlink()
        dest.symlink_to(self.input / "new")
        with self.assertRaisesRegex(ValueError, "symlink"):
            self.install()
        self.assertFalse((self.root / self.lib).exists())

    def test_unignored_output_refused(self):
        (self.root / ".gitignore").unlink()
        with self.assertRaisesRegex(ValueError, "ignored by Git"):
            self.install()

    def test_force_added_or_renamed_optional_input_detected(self):
        (self.root / "copy.txt").write_bytes(b"optional")
        dest = self.root / self.lib
        dest.parent.mkdir(parents=True)
        dest.write_bytes(b"library")
        self.git("add", "-f", "copy.txt", str(self.lib))
        with self.assertRaisesRegex(ValueError, "tracked files"):
            self.install()
        with patch.object(check_assets, "ROOT", self.root):
            _, errors = check_assets.audit(self.root)
        self.assertIn("copy.txt: matches a local disc or toolchain input", errors)
        self.assertIn(f"{self.lib}: tracked despite .gitignore", errors)


if __name__ == "__main__":
    unittest.main()
