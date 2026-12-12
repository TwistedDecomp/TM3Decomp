"""Identify the collision-cell head through the register, clear and traverse paths."""
from dataclasses import dataclass


# Scratchpad entity-frame entries identified by the full relocation-field comparison.
FRAME_ENTRIES = {
    "c3318fde2878ff86f91030f99a2c89119f35c538c90e2e0694460380fd04a29f": 0x8004AB6C,
    "6272d8922853cecf2d163089a0869f3a22bb4161af3c9bc8016d935a7a3bbcec": 0x8004AA74,
    "85eed4afbc87bbddbfc27a93fa4b942f52a40199c1bcc4f3abe46c65e7abd8e6": 0x80054A64,
}


@dataclass(frozen=True)
class CellLayout:
    frame: int
    grid: int
    dispatch: int
    head: int
    tile_map: int
    active: int
    attached: int


def collision_cell_layout(exe):
    frame = FRAME_ENTRIES[exe.sha256]
    if exe.gp is None:
        raise ValueError("startup did not establish GP")

    def word_at(pc):
        word, = exe.read_words(pc, 1)
        return word

    def target(pc):
        word = word_at(pc)
        if word >> 26 != 3:
            raise ValueError(f"expected jal at {pc:#x}")
        return ((pc + 4) & 0xF0000000) | ((word & 0x03FFFFFF) << 2)

    def gp_word(pc, instruction):
        word = word_at(pc)
        if word >> 16 != instruction:
            raise ValueError(f"unexpected GP access at {pc:#x}")
        return exe.gp + ((word & 0xFFFF) ^ 0x8000) - 0x8000

    grid = target(frame + 0x1C)
    clear = target(frame + 0x24)
    walker = target(frame + 0x30)
    if walker != target(frame + 0x3C):
        raise ValueError("lists use different walkers")
    register = target(walker + 0x8C)
    tile_lookup = target(register + 12)
    dispatch = target(grid + 0xE4)
    head = gp_word(grid + 8, 0x8F93)  # lw s3,head(gp)
    if any(pointer != head for pointer in (
        gp_word(clear, 0x8F83), gp_word(clear + 0x2C, 0xAF80),
        gp_word(register + 0x40, 0x8F82), gp_word(register + 0x44, 0xAF83),
    )):
        raise ValueError("cell reader, clear and insertion disagree on the head")
    high, low = word_at(tile_lookup + 0x44), word_at(tile_lookup + 0x48)
    if high >> 16 != 0x3C04 or low >> 16 != 0x8C84:
        raise ValueError("unexpected tile map load")
    tile_map = ((high & 65535) << 16) + (((low & 0xFFFF) ^ 0x8000) - 0x8000)
    return CellLayout(frame, grid, dispatch, head, tile_map,
                      gp_word(frame + 0x2C, 0x8F84), gp_word(frame + 0x38, 0x8F84))
