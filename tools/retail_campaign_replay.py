"""Replay the Rev 1 front end and battle setup against local disc data."""

import argparse
import csv
import json
import struct
from dataclasses import asdict, dataclass
from hashlib import sha256

from retail_combat_replay import BATTLE_STATE, FRAME_BACKEDGE, FRAME_LOOP, FRAME_NUMBER, INPUT_PACKETS, ROOT, _return
from test_gte_scale_boundaries import VEH_HEALTH
from retail_render_replay import RenderVM


@dataclass(frozen=True)
class DiscRead:
    index: int
    path: str
    destination: int
    size: int
    sectors: int


class CampaignVM(RenderVM):
    """Complete file-sector transfers below readDiscFileWithProgress."""

    def __init__(self, image, pads=1):
        super().__init__(image)
        if pads not in (1, 2):
            raise ValueError("expected one or two digital controllers")
        self.pads = pads
        self.reads = []
        self.prepared = []
        for pc in (0x80048608, 0x80048628, 0x80048688, 0x80048744, 0x80048B88):
            self.observers[pc] = self.prepare_asset
        self.callbacks = {}
        self.movie_calls = []
        self.serial = bytearray(16)
        self.serial[4] = 0x80  # LIBCOMB sees DSR high with the link cable unplugged
        self.sector = None
        self.blanks = 1
        with (ROOT / "docs/campaign_assets.csv").open() as file:
            self.assets = {bytes.fromhex(row["msf_bcd"]): row for row in csv.DictReader(file)}
        self.hooks[0x8005D318] = self.cd_control
        self.hooks[0x8005F66C] = self.cd_read
        self.hooks[0x8005F76C] = lambda m: _return(m, 0)  # CdReadSync, transfer complete
        self.hooks[0x8005F86C] = self.vsync
        # Device-facing GPU operations during loading and synchronous SPU DMA.
        for pc in (0x80057848, 0x800579CC, 0x80057AF4, 0x80057BB4, 0x80057DE0,
                   0x80057EAC, 0x80058078, 0x8006060C, 0x8006160C, 0x800615AC):
            self.hooks[pc] = lambda m: _return(m, 0)
        self.hooks[0x8006169C] = lambda m: _return(m, 1)  # SpuIsTransferCompleted

        self.hooks[0x8005B194] = lambda m: 0x8005B1C4  # InitGeom following the kernel patch
        # IRQ registration, SDK display reset, card/pad initialization and LIBCD initialization.
        for pc in (0x8005FA8C, 0x800574CC, 0x800577B0, 0x80056A2C, 0x80056A98,
                   0x80066144, 0x80063CC4, 0x8005D05C, 0x8005D2B0, 0x8005D304,
                   0x80056A0C, 0x80063E1C):
            self.hooks[pc] = lambda m: _return(m, 0)
        self.hooks[0x8005CE0C] = lambda m: _return(m, 1)  # data track only, no CD-DA output
        sockets = (0, 0x10)[:pads]
        self.hooks[0x80063D50] = lambda m: _return(m, 6 if m.regs[4] in sockets else 0)
        self.hooks[0x800569FC] = lambda m: _return(m, 1)  # accept card request
        self.hooks[0x80056A1C] = lambda m: _return(m, 3)  # card unavailable
        for pc in (0x80056AFC, 0x80056B0C, 0x80063C84, 0x80063C94, 0x80056F2C, 0x8005657C):
            # Enter/ExitCriticalSection, AddDrv, DelDrv, FlushCache and close.
            self.hooks[pc] = lambda m: _return(m, 1)
        self.hooks[0x8005654C] = lambda m: _return(m, 4 if m.regs[5] == 1 else 3)  # serial open
        for pc in (0xA0, 0xB0, 0xC0):
            self.hooks[pc] = self.unknown_bios
        for pc in (0x8005FB1C, 0x80057750):
            self.hooks[pc] = lambda m, entry=pc: self.register_callback(m, entry)
        stack_base, stack_offset = struct.unpack_from("<II", image, 0x30)
        def enter_main(m):
            m.regs[29] = stack_base + stack_offset
        self.observers[0x8003A18C] = enter_main
        for port in range(pads):
            self.w8(INPUT_PACKETS + port*34 + 1, 0x41)
            self.set_buttons(0, port)

    def _buf_off(self, addr):
        if 0x1F801050 <= addr < 0x1F801060:
            return self.serial, addr - 0x1F801050
        return super()._buf_off(addr)

    @staticmethod
    def unknown_bios(vm):
        raise RuntimeError(f"unhandled BIOS call {vm.regs[9]:#x} from {vm.regs[31]:#x}")

    def set_buttons(self, buttons, port=0):
        if not 0 <= port < self.pads:
            raise ValueError(f"controller port {port} is disconnected")
        packet = INPUT_PACKETS + port*34
        self.w8(packet + 2, ~buttons >> 8)
        self.w8(packet + 3, ~buttons)

    def register_callback(self, vm, entry):
        old = self.callbacks.get(entry, 0)
        self.callbacks[entry] = vm.regs[4]
        return _return(vm, old)

    def interrupt(self, entry):
        # These game IRQ handlers are leaves. Resume the interrupted CPU registers.
        callback = self.callbacks.get(entry)
        if callback:
            saved = self.regs.copy()
            self.call(callback)
            self.regs[:] = saved

    def signal_frame_ready(self, vm):
        self.interrupt(0x80057750)
        interval = 3 if vm.r32(BATTLE_STATE + 0x98) == 2 else 2
        for _ in range(interval):
            self.interrupt(0x8005FB1C)
            self.blanks += 1

    def vsync(self, vm):
        count = vm.regs[4]
        if count != 0xFFFFFFFF:
            for _ in range(max(1, count)):
                self.interrupt(0x8005FB1C)
                self.blanks += 1
        return _return(vm, self.blanks)

    def cd_control(self, vm):
        command, parameter = vm.regs[4:6]
        if command == 2:  # CdlSetloc
            self.sector = bytes(vm.r8(parameter + i) for i in range(3))
        return _return(vm, 1)

    def prepare_asset(self, vm):
        read = self.reads[-1]
        if tuple(vm.regs[4:6]) != (read.destination, read.size):
            raise ValueError(f"preparation arguments disagree with disc read for {read.path}")
        caller = vm.regs[31]
        def returned(m):
            self.prepared.append((read.index, read.destination, m.regs[2]))
            del self.observers[caller]
        self.observers[caller] = returned

    def cd_read(self, vm):
        sectors, destination, mode = vm.regs[4:7]
        row = self.assets[self.sector]
        data = (ROOT / row["path"]).read_bytes()
        if len(data) != int(row["bytes"]) or sha256(data).hexdigest() != row["sha256"]:
            raise ValueError(f"disc asset differs from the recorded file: {row['path']}")
        if sectors != (len(data) + 2047) // 2048 or mode != 0x80:
            raise ValueError(f"unexpected transfer for {row['path']}: {sectors=} {mode=:#x}")
        memory, start = vm._buf_off(destination)
        end = start + sectors * 2048
        if memory is not vm.mem or end > len(memory):
            raise ValueError(f"CD transfer exceeds RAM at {destination:#x}")
        memory[start:end] = data.ljust(end - start, b"\0")
        if row["path"] == "MOVIE_R.MOD":
            entry = destination + struct.unpack_from("<I", data)[0]
            def play(m):
                self.movie_calls.append(tuple(m.regs[4:6]))
                del self.hooks[entry]
                return _return(m, 0)
            self.hooks[entry] = play  # loader and relocations run, movie decoding is external
        self.reads.append(DiscRead(int(row["disc_index"]), row["path"], destination, len(data), sectors))
        return _return(vm, 1)


# Main menu, New Game, Tournament, select the next vehicle (Axel), then accept.
# Retail acts on the release edge of Cross. Right changes the selected driver on press.
AXEL_MENU_INPUTS = (0x40, 0, 0x40, 0, 0x40, 0, 0x2000, 0, 0x40, 0)


def first_battle_frame(vm, recording=AXEL_MENU_INPUTS):
    menus = []
    spawns = []
    initial = {}
    class FrameComplete(Exception):
        pass

    def begin(m):
        mode = m.r32(BATTLE_STATE + 0x98)
        if mode == 2:
            index = len(menus)
            if index >= len(recording):
                raise ValueError(f"menu recording exhausted at {m.r32(0x80089A0C):#x}")
            menus.append((m.r32(0x80089A0C), m.r32(0x800D26F8)))
            m.set_buttons(recording[index])
        elif mode == 0 and m.r32(BATTLE_STATE + 0x90) == 3:
            m.set_buttons(0)
            count = m.r32(BATTLE_STATE + 0x10)
            initial.update(level=m.r32(BATTLE_STATE + 0x14), seed=m.r32(BATTLE_STATE + 0x84),
                           roster=tuple(m.r32(BATTLE_STATE + 0x18 + 4*i) for i in range(count)),
                           heap=m.r32(0x80089C60))
        else:
            raise ValueError(f"unexpected battle mode {mode} during entry")

    def on_spawn(m):
        if m.regs[4] == 0 and m.r32(BATTLE_STATE + 0x90) == 3:
            position = m.r32(m.regs[29] + 20)
            mem, offset = m._buf_off(position)
            spawns.append((m.regs[5], m.regs[6], struct.unpack_from("<3h", mem, offset)))

    def end(m):
        if initial:
            raise FrameComplete

    vm.observers[FRAME_LOOP] = begin
    vm.observers[0x8004A38C] = on_spawn
    vm.observers[FRAME_BACKEDGE] = end
    try:
        vm.call(0x8003A18C, max_steps=20_000_000 + len(recording) * 1_000_000)
    except FrameComplete:
        pass
    else:
        raise RuntimeError("main returned before the first battle frame")
    cars = []
    for slot in range(vm.r32(BATTLE_STATE + 0x584)):
        vehicle = vm.r32(BATTLE_STATE + 0x590 + 4*slot)
        mem, offset = vm._buf_off(vehicle + 0x62C)
        cars.append((vm.r32(vehicle + 0xF50), struct.unpack_from("<3i", mem, offset), vm.r32(vehicle + VEH_HEALTH)))
    return dict(initial, menus=menus, movies=vm.movie_calls, reads=[asdict(r) for r in vm.reads],
                prepared=vm.prepared, spawns=spawns, vehicles=cars, frame=vm.r32(FRAME_NUMBER),
                submitted=asdict(vm.submissions[-1]))


if __name__ == "__main__":
    parser = argparse.ArgumentParser(description=__doc__)
    parser.add_argument("--image", default="SCUS_942.49")
    args = parser.parse_args()
    print(json.dumps(first_battle_frame(CampaignVM((ROOT / args.image).read_bytes())), indent=2))
