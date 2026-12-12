# Reading the Rev 1 results

The full file comparison, the compiler comparison and source classification answer separate questions.

- `make check` compares all 655,360 bytes with the supplied executable. This includes the header, data, alignment and trailing zeros.
- The [reference ledger](reference_audit.csv) records whole-function comparisons against independent compiler output. Only plain C and the approved GTE intrinsics contribute to the strict game count.
- The [mixed ledger](mixed_source_audit.csv) records 65 functions with explicit register conventions or inline assembly. For example, [main](../src/main.c) changes the stack pointer when it enters the scratchpad. The [identity matrix helper](../include/identity_rotation.h) fixes the register holding the Q12 value 4096. Run `python3 tools/compare_source_constructs.py` after building to list the 13 inline sites and the separate identity function and measure alternatives.
- The [held-out ledger](held_out_credits.csv) identifies five game functions and one SDK function. Their machine code matches, but a stack reservation or an unread position copy still lacks an independently established source explanation.
- The [other function inventory](open_function_inventory.csv) tracks 49 SDK functions in community assembly, 70 functions supplied by verified SDK objects and 15 individually imported functions. The startup object accounts for three of the 70. These are separate from the 1,097 reference rows.
- The [data ledger](data_byte_baseline.csv) tracks non-function ranges by origin. In particular, the 416-byte save-card icon is classified as extracted data even though the C compiler places it in the executable.

See [verification instructions](BUILD.md#verification) for commands and dependencies.

## Inline identity sites

The 13 inline sequences start at `0x80027cf8`, `0x80028250`, `0x8002a390`, `0x8002a67c`, `0x8002ad78`, `0x8002bd14`, `0x8002f6cc`, `0x8002fb38`, `0x80034750`, `0x80034d80`, `0x80034e50`, `0x800355e4`, `0x800361b4`. The standalone function at `0x80014128` puts its final store in the return delay slot.
