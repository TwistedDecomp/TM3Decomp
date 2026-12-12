"""Exercise the shipped save and format paths through their BIOS sector requests."""
import csv
import unittest

from compare_tm3_versions import CARD_SAVE_ADDRESSES, default_data_verifier, parse_psx_exe
from test_entry_point_boundaries import FullGteRetailVM
from test_gte_scale_boundaries import ROM_PATH, ROOT

MENU = 0x80080A04
SUCCESS = 0x80080A38
ERROR = 0x80080A6C
TARGET = MENU + 0x18 + 4
SETTINGS = 0x800D26E0
SLOT = 3
HEAP = 0x80120000
BUILT = ROOT / "build/scus_942.49"


def run_save(image, card_status, settings=None):
    vm = FullGteRetailVM(image)
    vm.mem[0x120000:0x128000] = bytes([0xA5]) * 0x8000
    vm.call(0x8004A078, HEAP, 0x8000)
    vm.w32(0x80089A0C, MENU)
    vm.w32(0x80089C74, SLOT)
    vm.w32(0x80089A14, 1)
    callback = vm.r32(MENU + 0x10)
    writes, menu_frames = [], []

    def block(addr, size):
        mem, offset = vm._buf_off(addr)
        return bytes(mem[offset:offset + size])

    def write_sector(m):
        port, sector, buffer = m.regs[4:7]
        writes.append((port, sector, block(buffer, 128)))
        m.regs[2] = 1
        return m.regs[31]

    def status(m):
        m.regs[2] = card_status
        return m.regs[31]

    vm.hooks[0x800569EC] = write_sector  # BIOS _card_write
    vm.hooks[0x80056A1C] = status        # BIOS _card_status
    vm.hooks[0x80056A0C] = lambda m: m.regs[31]  # BIOS _new_card
    chunks = [(SETTINGS + 0x58, 28)]
    chunks.extend((SETTINGS + 0x104 + i * 0x90, 128) for i in range(4))
    if settings is not None and len(settings) != 540:
        raise ValueError("expected 540 bytes of settings")
    offset = 0
    for n, (start, size) in enumerate(chunks):
        for i in range(size):
            vm.w8(start + i, n * 29 + i if settings is None else settings[offset + i])
        offset += size
    expected_settings = b"".join(block(start, size) for start, size in chunks)

    for _ in range(90):
        vm.call(callback)
        target = vm.r32(TARGET)
        flags = tuple(vm.r32(0x80089A80 + 4 * i) for i in range(4))
        menu_frames.append((target, vm.r32(0x80089A20), flags))
        if target:
            break
    return (writes, menu_frames, expected_settings, vm.r16(0x800D1B28 + 24 + 10),
            vm.r32(0x80089A90), block(0x8008886C, 19))


class SaveTraceVM(FullGteRetailVM):
    # Direct entry SP is 0x801F0000. Watch the disputed eight bytes and
    # the adjacent s0 save throughout the writer and all its callees.
    def __init__(self, image):
        super().__init__(image)
        self.stack_offsets = set()
        self.directory_flag = None
        self.directory_states = []
        self.sectors = []

    def record_sector(self, machine):
        port, sector, buf = machine.regs[4:7]
        payload = bytes(self.r8(buf + i) for i in range(128))
        self.sectors.append((port, sector, buf, payload))
        return self.card_ready(machine)

    @staticmethod
    def card_ready(machine):
        machine.regs[2] = 1
        return machine.regs[31]

    def _buf_off(self, addr):
        offset = addr - (0x801F0000 - 56)
        if 16 <= offset < 28:
            self.stack_offsets.add(offset)
        return super()._buf_off(addr)

    def w32(self, addr, value):
        if addr == self.directory_flag:
            self.directory_states.append(value)
        super().w32(addr, value)


@unittest.skipUnless(ROM_PATH.exists() and BUILT.exists(), "requires retail and rebuilt images")
class CardSaveMenuTests(unittest.TestCase):
    @unittest.skipUnless(all((ROOT / p).is_file() for p in ("build/us10/scus_942.49", "build/opm17/SAMP.USA")),
                         "requires both earlier resident images")
    def test_save_storage_in_all_releases(self):
        with (ROOT / "versions/opm17/functions.csv").open() as source:
            rows = list(csv.DictReader(source))
        retail = parse_psx_exe(ROM_PATH)
        for column, path in (("rev1_address", ROM_PATH), ("us10_address", ROOT / "build/us10/scus_942.49"),
                             ("opm_address", ROOT / "build/opm17/SAMP.USA")):
            exe = parse_psx_exe(path)
            entries = {r["rev1_symbol"]: int(r[column], 16) for r in rows if r[column]}
            data = CARD_SAVE_ADDRESSES[exe.sha256]
            for slot in (0, 14):
                with self.subTest(image=column, slot=slot):
                    self.check_save_slot(exe, entries, data, slot, HEAP if slot == 0 else 0x80150000)
            for name, address in CARD_SAVE_ADDRESSES[retail.sha256].items():
                self.assertEqual(default_data_verifier(retail, exe, address, data[name])[0], "verified_relocation")
                self.assertEqual(default_data_verifier(retail, exe, address, data[name] + 4)[0], "unresolved")

    def check_save_slot(self, exe, entries, data, slot, heap):
        vm = SaveTraceVM.from_executable(exe)
        vm.directory_flag = data["saveDirectoryWritten"]
        vm.call(entries["initializeHeapFreeList"], heap, 0x8000)
        vm.hooks[entries["_card_write"]] = vm.record_sector
        vm.hooks[entries["_card_status"]] = vm.card_ready
        vm.hooks[entries["_new_card"]] = lambda m: m.regs[31]

        expected_settings = bytearray()
        options = data["menuBattleSettings.options"]
        first = data["menuBattleSettings.participants[0].settings"]
        chunks = [(options, 28)] + [(first + i * 144, 128) for i in range(4)]
        for n, (address, length) in enumerate(chunks):
            for i in range(length):
                value = (29 * n + i + slot) & 255
                vm.w8(address + i, value)
                expected_settings.append(value)

        phases = []
        flag_names = ("saveHeaderBuilt", "saveHeaderWritten", "saveSettingsWritten", "saveSettingsBuffer")
        vm.stack_offsets.clear()
        for tick in range(1, 70):
            status = vm.call(entries["stepCardSave"], slot)
            self.assertEqual(status, -1 if tick < 69 else 1)
            flags = tuple(vm.r32(data[name]) for name in flag_names)
            if not phases or phases[-1][1] != flags:
                phases.append((tick, flags))
            if tick == 1:
                vm.w32(data["cardFileHeaderReadMask"], 0xFFFFFFFF)
        self.assertEqual(vm.stack_offsets, {24})
        self.assertEqual(vm.directory_states, [1, 0])
        self.assertEqual(phases, [(1, (1, 0, 0, 0)), (6, (1, 1, 0, heap + 8)),
                                  (67, (1, 1, 1, 0)), (69, (0, 0, 0, 0))])
        mask = 0x80000000 >> slot
        self.assertEqual(vm.r32(data["cardFileHeaderReadMask"]), 0xFFFFFFFF ^ mask)
        self.assertEqual(vm.call(entries["cardSlotTitle"], slot), -1)
        vm.w32(data["cardFileHeaderReadMask"], mask)
        header = data["cardFileHeaders"] + 512 * slot
        self.assertEqual(vm.call(entries["cardSlotTitle"], slot) & 0xFFFFFFFF, header + 4)
        start = (slot + 1) * 64
        self.assertEqual([(p, s) for p, s, _, _ in vm.sectors],
                         [(0, s) for s in (*range(start, start + 64), slot + 1)])
        self.assertEqual([buf for _, _, buf, _ in vm.sectors],
                         [header + 128 * i for i in range(4)] + [heap + 8 + 128 * i for i in range(60)]
                         + [data["cardDirectoryEntries"] + 128 * slot])
        self.assertEqual(vm.sectors[0][3][:4], b"SC\x13\x01")
        self.assertEqual(vm.sectors[1][2], data["cardFileHeaders[0].icons"] + 512 * slot)
        self.assertEqual(b"".join(s[3] for s in vm.sectors[4:64])[:540], expected_settings)
        self.assertEqual(vm.sectors[-1][3][0], 0x51)

    def test_format_rejected_submission_and_busy_status(self):
        # The format state machine writes the same sector image at 0 and 63.
        for path in (ROM_PATH, BUILT):
            with self.subTest(image=path):
                vm = FullGteRetailVM(path.read_bytes())
                writes, statuses = [], []
                replies = iter((2, 4, 1, 1))

                def write_sector(m):
                    port, sector, buffer = m.regs[4:7]
                    writes.append((port, sector, bytes(m.r8(buffer + i) for i in range(128))))
                    m.regs[2] = int(len(writes) > 1)
                    return m.regs[31]

                def poll_status(m):
                    reply = next(replies)
                    statuses.append(reply)
                    m.regs[2] = reply
                    return m.regs[31]

                vm.hooks[0x800569EC] = write_sector
                vm.hooks[0x80056A0C] = lambda m: m.regs[31]
                vm.hooks[0x80056A1C] = poll_status
                # The header helper overwrites the signature and checksum only.
                for i in range(128):
                    vm.w8(0x800D4228 + i, i)
                steps = []
                for _ in range(8):
                    result = vm.call(0x8005115C)
                    steps.append((result, len(writes), len(statuses)))
                self.assertEqual(steps, [
                    (-1, 0, 0), (0x11, 1, 0), (-1, 2, 0), (-1, 2, 1),
                    (-1, 2, 2), (-1, 2, 3), (-1, 3, 3), (1, 3, 4),
                ])
                header = b'MC' + bytes(range(2, 127)) + bytes([0x0E])
                self.assertEqual(writes, [(0, 0, header), (0, 0, header), (0, 63, header)])

    def test_settings_directory_and_menu_completion(self):
        result = run_save(ROM_PATH.read_bytes(), 1)
        self.assertEqual(result, run_save(BUILT.read_bytes(), 1))
        writes, frames, settings, released, settings_buffer, filename = result
        self.assertEqual([s for port, s, data in writes], [*range(256, 320), 4])
        self.assertTrue(all(port == 0 for port, _, _ in writes))
        header = b"".join(data for _, _, data in writes[:4])
        self.assertEqual(header[:4], b"SC\x13\x01")
        saved = b"".join(data for _, _, data in writes[4:64])
        self.assertEqual(saved[:540], settings)
        self.assertEqual(saved[540:], bytes([0xA5]) * (60 * 128 - 540))
        directory = writes[-1][2]
        self.assertEqual(directory[:10], bytes.fromhex("5100000000200000ffff"))
        self.assertEqual(directory[10:29], filename)
        checksum = 0
        for value in directory[:127]:
            checksum ^= value
        self.assertEqual(directory[127], checksum)
        self.assertEqual(frames[0], (0, 1, (1, 0, 0, 0)))
        self.assertEqual(frames[-1], (SUCCESS, 0, (0, 0, 0, 0)))
        self.assertEqual((released, settings_buffer), (0x40, 0))

    def test_repeated_card_error_selects_error_menu(self):
        result = run_save(ROM_PATH.read_bytes(), 3)
        self.assertEqual(result, run_save(BUILT.read_bytes(), 3))
        writes, frames, _, released, settings_buffer, _ = result
        self.assertEqual([sector for _, sector, _ in writes], [256] * 10)
        self.assertEqual(frames[-1], (ERROR, 0, (1, 0, 0, 0)))
        self.assertEqual((released, settings_buffer), (0x40, 0))
