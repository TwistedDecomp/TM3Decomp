"""Regression cases for function-level SDK object verification."""
import unittest

from verify_sdk_text import text_ranges


class TextRanges(unittest.TestCase):
    def test_default_selects_complete_member_text(self):
        self.assertEqual(text_ranges([], 0x120), [(0, 0x120)])

    def test_repeated_ranges_accept_decimal_and_prefixed_hex(self):
        self.assertEqual(text_ranges(['16:32', '0x40:0x18'], 0x100),
                         [(0x10, 0x20), (0x40, 0x18)])

    def test_invalid_or_out_of_bounds_ranges_are_rejected(self):
        for value in ['10', '-1:4', '0:0', '0xF0:0x11']:
            with self.subTest(value=value), self.assertRaises(ValueError):
                text_ranges([value], 0x100)


if __name__ == '__main__':
    unittest.main()
