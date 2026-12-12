"""Unit tests for strict mixed-source inline-assembly screening."""
from pathlib import Path
import unittest

import audit_mixed_source as mixed


class MixedSourceRendererScreen(unittest.TestCase):
    def test_vector_transfer_registers_are_checked_in_source_and_output(self):
        for stem in ('gte_dot_vec16', 'gte_dot_vec16_q12', 'gte_vec_length_sq'):
            row = mixed.APPROVED[stem]
            expanded = '\n'.join(row['statements'])
            mixed.screen_source(expanded, row['statements'])
            with self.assertRaises(ValueError):
                mixed.screen_source(expanded.replace('"$9"', '"$10"'), row['statements'])
            obj_asm = Path('build/src', stem + '.s')
            if not obj_asm.exists():
                self.skipTest('requires the Rev 1 geometry build')
            asm = obj_asm.read_text()
            mixed.screen_output(asm, row['emitted'], row['registers'])
            with self.assertRaises(ValueError):
                mixed.screen_output(asm.replace('$8,', '$10,'), row['emitted'], row['registers'])

    def test_q12_dot_return_slot_has_one_trapping_add_after_the_jump(self):
        for stem in ('dot_vec32_by16', 'dot_vec32_by32'):
            row = mixed.APPROVED[stem]
            path = Path('build/src', stem + '.s')
            if not path.exists():
                self.skipTest('requires the linked dot-product assembly')
            assembly = path.read_text()
            args = (row['emitted'], row['registers'], row['return_slot_function'])
            self.assertEqual(mixed.screen_output(assembly, *args)[-2:], ['add $2,$2,$8', '.set reorder'])
            for bad in (assembly.replace('add $2,$2,$8', 'addu $2,$2,$8'),
                        assembly.replace('add $2,$2,$8', 'nop\nadd $2,$2,$8'),
                        assembly.replace('\tj\t$31', '\tj\t$31\n\tnop'),
                        assembly + '\nnop\n'):
                with self.subTest(stem=stem), self.assertRaises(ValueError):
                    mixed.screen_output(bad, *args)

    def test_vector_length_conditional_skips_only_the_implicit_return(self):
        for stem in ('vec32_length', 'vec32_length_q12'):
            row = mixed.APPROVED[stem]
            path = Path('build/src', stem + '.s')
            if not path.exists():
                self.skipTest('requires the linked vector lengths')
            assembly = path.read_text()
            name = row['function']
            mixed.screen_output(assembly, row['emitted'], row['registers'], guarded_tail=name)
            for old, new in (('.if 0', '.if 1'), ('.if 0', '.if 0\n\tnop'),
                             ('.endif', '.else\n\tnop\n\t.endif'),
                             ('.endif', '.endif\n\tnop'),
                             (mixed.TAILS[name][0], 'j $31'),
                             (mixed.TAILS[name][1], 'nop'),
                             ('#APP', '.if 0\n\t.endif\n #APP')):
                with self.subTest(stem=stem, change=new), self.assertRaises(ValueError):
                    mixed.check_tail(assembly.replace(old, new, 1), name)

    def _sample_bg_source(self):
        return '\n'.join(mixed.GTE_INLINE_C_BG_QUADS)

    def _sample_bg_assembly(self):
        lines = []
        for pat in mixed.GTE_INLINE_C_BG_EMITTED:
            line = pat.replace(r'\$', '$').replace(r'\(', '(').replace(r'\)', ')')
            line = line.replace(r'(\d+)', '5' if 'lwc2 $' in line and '4(' not in line and '0(' not in line else '4')
            lines.append('\t' + line)
        # Build a clean valid assembly with distinct base registers per loop.
        loop_ft = [
            'lwc2 $0, 0($5)', 'lwc2 $1, 4($5)', 'lwc2 $2, 8($5)',
            'lwc2 $3, 12($5)', 'lwc2 $4, 16($5)', 'lwc2 $5, 20($5)',
            'cop2 0x0280030',
            'swc2 $12, 8($4)', 'swc2 $13, 16($4)', 'swc2 $14, 24($4)',
            'nop', 'nop', 'cop2 0x158002d',
            'mfc2 $12, $19', 'nop', 'sra $12, $12, 2', 'sw $12, 0($2)',
            'nop', 'nop', 'cop2 0x1400006',
            'swc2 $24, 0($2)',
            'lwc2 $0, 0($2)', 'lwc2 $1, 4($2)',
            'cop2 0x0280030',
            'nop', 'nop', 'cop2 0x1400006',
            'swc2 $24, 0($2)', 'swc2 $12, 0($2)',
        ]
        loop_f = list(loop_ft)
        loop_f[8] = 'swc2 $13, 12($4)'
        loop_f[9] = 'swc2 $14, 16($4)'
        return loop_ft + loop_ft + loop_f

    def _wrap_app(self, insns):
        return '#APP\n.include "include/labels.inc"\n#NO_APP\n#APP\n' + '\n'.join('\t' + i for i in insns) + '\n#NO_APP\n'

    def test_background_quads_source_rejects_extra_missing_reordered_or_changed_cop2(self):
        stmts = list(mixed.GTE_INLINE_C_BG_QUADS)
        mixed.screen_source('\n'.join(stmts), stmts)

        # Extra COP2 instruction
        with self.assertRaisesRegex(ValueError, 'unapproved assembly'):
            mixed.screen_source('\n'.join(stmts + ['__asm__ volatile("cop2 0x0180001");']), stmts)

        # Missing COP2 instruction
        with self.assertRaisesRegex(ValueError, 'missing or out of order'):
            mixed.screen_source('\n'.join(stmts[:-1]), stmts)

        # Reordered COP2 instructions
        reordered = list(stmts)
        reordered[0], reordered[1] = reordered[1], reordered[0]
        with self.assertRaisesRegex(ValueError, 'missing or out of order'):
            mixed.screen_source('\n'.join(reordered), stmts)

        # Operand-changed COP2 instruction
        changed = list(stmts)
        changed[1] = '__asm__ volatile("cop2 0x0180001");'
        with self.assertRaisesRegex(ValueError, 'missing or out of order'):
            mixed.screen_source('\n'.join(changed), stmts)

    def test_background_quads_output_rejects_extra_missing_reordered_or_changed_cop2(self):
        insns = self._sample_bg_assembly()
        emitted = mixed.GTE_INLINE_C_BG_EMITTED
        check_regs = mixed.validates_background_quads_registers
        mixed.screen_output(self._wrap_app(insns), emitted, check_regs)

        # Extra COP2 instruction
        with self.assertRaisesRegex(ValueError, 'unexpected number'):
            mixed.screen_output(self._wrap_app(insns + ['cop2 0x0180001']), emitted, check_regs)

        # Missing COP2 instruction
        with self.assertRaisesRegex(ValueError, 'unexpected number'):
            mixed.screen_output(self._wrap_app(insns[:-1]), emitted, check_regs)

        # Reordered COP2 instructions
        reordered = list(insns)
        reordered[6], reordered[7] = reordered[7], reordered[6]
        with self.assertRaisesRegex(ValueError, 'unapproved inline instruction'):
            mixed.screen_output(self._wrap_app(reordered), emitted, check_regs)

        # Operand-changed COP2 instruction (different register/offset)
        changed_op = list(insns)
        changed_op[6] = 'cop2 0x0180001'
        with self.assertRaisesRegex(ValueError, 'unapproved inline instruction'):
            mixed.screen_output(self._wrap_app(changed_op), emitted, check_regs)

        # Base-register mismatch within a single lwc2 group
        bad_reg = list(insns)
        bad_reg[1] = 'lwc2 $1, 4($6)'
        with self.assertRaisesRegex(ValueError, 'do not share one base register'):
            mixed.screen_output(self._wrap_app(bad_reg), emitted, check_regs)

    def test_collision_grid_source_and_output_screening(self):
        stmts = list(mixed.COLLISION_GRID_STATEMENTS)
        mixed.screen_source('\n'.join(stmts), stmts)

        with self.assertRaisesRegex(ValueError, 'unapproved assembly'):
            mixed.screen_source('\n'.join(stmts + ['__asm__ volatile("mflo %0" : "=r"(x));']), stmts)

        reordered = list(stmts)
        reordered[0], reordered[1] = reordered[1], reordered[0]
        with self.assertRaisesRegex(ValueError, 'missing or out of order'):
            mixed.screen_source('\n'.join(reordered), stmts)

        insns = [
            'mult $2, $2',
            'mtc2 $4, $9',
            'mtc2 $5, $10',
            'mtc2 $6, $11',
            'cop2 0x0a00428',
            'mfc2 $2, $25',
            'mfc2 $5, $26',
            'mfc2 $6, $27',
            'mflo $3',
        ]
        mixed.screen_output(
            self._wrap_app(insns),
            mixed.COLLISION_GRID_EMITTED,
            mixed.validates_collision_grid_registers,
        )

        bad_mult = list(insns)
        bad_mult[0] = 'mult $2, $3'
        with self.assertRaisesRegex(ValueError, 'mult operands'):
            mixed.screen_output(
                self._wrap_app(bad_mult),
                mixed.COLLISION_GRID_EMITTED,
                mixed.validates_collision_grid_registers,
            )

        bad_out = list(insns)
        bad_out[8] = 'mflo $2'
        with self.assertRaisesRegex(ValueError, 'distinct registers'):
            mixed.screen_output(
                self._wrap_app(bad_out),
                mixed.COLLISION_GRID_EMITTED,
                mixed.validates_collision_grid_registers,
            )


if __name__ == '__main__':
    unittest.main()
