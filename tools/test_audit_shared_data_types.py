"""Controls for two declarations that ordinary size checks cannot distinguish."""

import unittest

from audit_shared_data_types import CLANG_ARGS, cindex, compatible, external_object, record_layout


class SharedDataTypeTests(unittest.TestCase):
    def test_file_scope_registers_do_not_supply_data_storage(self):
        source = 'register int x __asm__("$8"); extern int y; int z;'
        unit = cindex.Index.create().parse('registers.c', args=CLANG_ARGS,
                                           unsaved_files=[('registers.c', source)])
        self.assertFalse(list(unit.diagnostics))
        self.assertEqual([node.spelling for node in unit.cursor.get_children()
                          if external_object(node)], ['y', 'z'])

    def test_only_outer_array_bound_can_be_unspecified(self):
        self.assertTrue(compatible("short[][4]", "short[3][4]", True))
        self.assertFalse(compatible("short[][4]", "short[3][2]", True))
        self.assertFalse(compatible("short[2][4]", "short[3][4]", True))
        self.assertFalse(compatible("const char[]", "char[8]", True))
        self.assertFalse(compatible("int", "int[]", False))

    def test_same_typedef_and_size_with_missing_layout_array(self):
        def inspect(fields):
            source = f"typedef struct {{ {fields} }} Layout; extern const Layout *tables[];"
            unit = cindex.Index.create().parse('layout.c', args=CLANG_ARGS,
                                               unsaved_files=[('layout.c', source)])
            self.assertFalse(list(unit.diagnostics))
            decl = next(node for node in unit.cursor.get_children() if node.spelling == 'tables')
            ctype = decl.type.get_canonical()
            return ctype.spelling, record_layout(ctype)

        old_type, old_layout = inspect('int count;')
        current_type, current_layout = inspect('int count; int records[0];')
        self.assertEqual(old_type, current_type)
        self.assertEqual(old_layout[:2], current_layout[:2])
        self.assertNotEqual(old_layout, current_layout)
