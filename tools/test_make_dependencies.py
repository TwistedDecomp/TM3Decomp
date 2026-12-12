"""Exercise the project's incremental object rules in a disposable build tree."""
from pathlib import Path
import shutil
import subprocess
import tempfile
import unittest


ROOT = Path(__file__).resolve().parents[1]


@unittest.skipUnless((ROOT / "tools/old-gcc/cpp").is_file()
                     and (ROOT / "tools/old-gcc/cc1.original").is_file()
                     and shutil.which("mipsel-linux-gnu-as"), "requires the PSX toolchain")
class MakeDependencies(unittest.TestCase):
    def setUp(self):
        temp = tempfile.TemporaryDirectory()
        self.addCleanup(temp.cleanup)
        self.root = Path(temp.name)
        for name in ("Makefile", "tools", "docs"):
            (self.root / name).symlink_to(ROOT / name)
        for name in ("src", "asm", "include", "config"):
            (self.root / name).mkdir()
        for name in ("labels.inc", "macro.inc", "gte_macros.inc", "mips1_move.inc"):
            shutil.copy(ROOT / "include" / name, self.root / "include" / name)
        self.stock_units = self.root / "config/psyq44_game_units.txt"
        self.stock_units.touch()
        (self.root / "symbol_addrs.txt").touch()

    def run_make(self, *args, status=0, force_gas=True):
        overrides = ["USE_GAS_LIB=1"] if force_gas else []
        result = subprocess.run(["make", "BUILD_DIR=out", *overrides, "CFLAGS=-O2", *args],
                                cwd=self.root, capture_output=True, text=True)
        self.assertEqual(result.returncode, status, result.stdout + result.stderr)
        return result.stdout

    def test_stock_compiler_group_change(self):
        (self.root / "src/reader.c").write_text("int reader(void) { return 17; }\n")
        target = "out/src/reader.o"
        self.run_make(target)
        self.run_make("-q", target)
        self.stock_units.write_text("reader\n")
        self.run_make("-q", target, status=1)
        commands = self.run_make("-n", target)
        self.assertIn("tools/cc1psx44 -quiet -O2 -G 8 ", commands)
        self.assertIn("python3 tools/psyq_text_object.py", commands)

        # Simulate an up-to-date stock object and check the reverse transition.
        (self.root / target).touch()
        self.run_make("-q", target)
        self.stock_units.write_text("")
        self.run_make("-q", target, status=1)
        self.assertIn("tools/old-gcc/cc1.original -quiet -O2 ", self.run_make("-n", target))

    def test_assembler_selection_and_dependencies(self):
        # Each object depends on the frontend used by its own Make recipe.
        for stem, driver, threshold in (
                ('reader', 'maspsx-upstream', '-G8'),
                ('entity_storage', 'maspsx-upstream', '-G0'),
                ('func_80057750', 'maspsx-upstream', '-G2')):
            with self.subTest(stem=stem):
                (self.root / f'src/{stem}.c').write_text('int value(void) { return 1; }\n')
                target = f'out/src/{stem}.o'
                # This fixture ordinarily forces GAS. Use the project's own
                # assembler selection here and only inspect the resulting plan.
                cmd = ['make', '-n', 'BUILD_DIR=out', target]
                plan = subprocess.check_output(cmd, cwd=self.root, text=True)
                recipe = next(l for l in plan.splitlines() if '/maspsx.py ' in l)
                self.assertIn(f'tools/{driver}/maspsx.py ', recipe)
                self.assertIn(threshold, recipe.split())
                self.assertNotIn('--syms-file=', recipe)
                for objfile in ('out/all_syms.txt', target[:-2] + '.d', target):
                    path = self.root / objfile
                    path.parent.mkdir(exist_ok=True, parents=True)
                    path.touch()
                self.run_make('-q', '-W', 'out/all_syms.txt', target, force_gas=False)
                for name in ('maspsx-sdata', 'maspsx-upstream'):
                    self.run_make('-q', '-W', f'tools/{name}/maspsx/__init__.py',
                                  target, status=int(name == driver), force_gas=False)

    def test_only_selected_tool_changes_invalidate_an_object(self):
        self.stock_units.write_text("reader\n")
        (self.root / "out/src").mkdir(parents=True)
        (self.root / "out/all_syms.txt").touch()
        vendor = {"psyq_real/4.3/ASPSX.EXE", "psyq_text_object.py", "aspsx_oracle.py"}
        inputs = {
            "reader": vendor | {"cc1psx44", "psyq_real/4.4/cc1psx.exe"},
            "draw_otag": vendor | {"psyq_cc1", "psyq_real/4.6/CC1PSX.EXE"},
            "comb_control": {"psyq_cc1", "psyq_real/4.1/cc1psx.exe", "aspsx_oracle.py", "gas-2.8.1/as"},
            "dispatch_8005722c": {"psyq_cc1", "psyq_real/4.3/cc1psx.exe", "aspsx_oracle.py"},
            "other": {"old-gcc/cc1.original", "maspsx-upstream/maspsx.py"},
        }
        tools = sorted({"old-gcc/cpp"}.union(*inputs.values()))
        for stem, selected in inputs.items():
            (self.root / f"src/{stem}.c").touch()
            target = f"out/src/{stem}.o"
            (self.root / f"out/src/{stem}.d").touch()
            (self.root / target).touch()
            self.run_make("-q", target, force_gas=False)
            for tool in tools:
                with self.subTest(stem=stem, tool=tool):
                    used = tool == "old-gcc/cpp" or tool in selected
                    self.run_make("-q", "-W", f"tools/{tool}", target,
                                  status=int(used), force_gas=False)

    def test_direct_gnu_as_preserves_procedure_descriptors(self):
        stem = 'cd_getsector'
        (self.root / f'src/{stem}.c').write_text('int value(void) { return 1; }\n')
        target = f'out/src/{stem}.o'
        plan = subprocess.check_output(['make', '-n', 'BUILD_DIR=out', target],
                                       cwd=self.root, text=True)
        recipe = next(line for line in plan.splitlines() if 'mipsel-linux-gnu-as ' in line)
        self.assertIn('cat include/mips1_move.inc ', recipe)
        self.assertIn('-mpdr -G0 ', recipe)
        self.assertNotIn('maspsx.py', recipe)

    def test_c_header_changes_and_missing_dependency_file(self):
        header = self.root / "include/value.h"
        header.write_text("#define VALUE 17\n")
        wrapper = self.root / "include/wrapper.h"
        wrapper.write_text('#include "value.h"\n')
        (self.root / "src/reader.c").write_text(
            '#include "wrapper.h"\nint readValue(void) { return VALUE; }\n')
        (self.root / "src/other.c").write_text("int other(void) { return 0; }\n")
        reader, other = "out/src/reader.o", "out/src/other.o"
        self.run_make("-j2", reader, other)
        self.run_make("-q", reader, other)
        self.run_make("-q", "-W", "include/wrapper.h", reader, status=1)
        self.run_make("-q", "-W", "include/value.h", reader, status=1)
        self.run_make("-q", "-W", "include/value.h", other)

        original = (self.root / reader).read_bytes()
        header.rename(self.root / "include/renamed.h")
        wrapper.write_text('#include "renamed.h"\n')
        (self.root / "include/renamed.h").write_text("#define VALUE 23\n")
        self.run_make(reader)
        self.assertNotEqual((self.root / reader).read_bytes(), original)
        self.run_make("-q", reader)
        (self.root / "out/src/reader.d").unlink()
        self.run_make("-q", reader, status=1)
        self.run_make(reader)
        self.run_make("-q", "-W", "include/renamed.h", reader, status=1)

    def test_nested_assembly_include(self):
        (self.root / "asm/sample.s").write_text('.include "macro.inc"\n.text\nnop\n')
        target = "out/asm/sample.o"
        self.run_make(target)
        self.run_make("-q", target)
        self.run_make("-q", "-W", "include/gte_macros.inc", target, status=1)
