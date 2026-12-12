/* Retail RAM locations. NOLOAD keeps startup-cleared storage out of the PS-X EXE. */
.runtime.renderBuffers 0x8008AAF0 (NOLOAD) : { build/src/battle_runtime_storage.o(.runtime.renderBuffers) }
ASSERT(SIZEOF(.runtime.renderBuffers) == 0x46F10, "unexpected renderBuffers extent")
.runtime.controllerPortPackets 0x800D1A00 (NOLOAD) : { build/src/battle_runtime_storage.o(.runtime.controllerPortPackets) }
ASSERT(SIZEOF(.runtime.controllerPortPackets) == 0x44, "unexpected controllerPortPackets extent")
.runtime.controllerMotorOutputs 0x800D1A48 (NOLOAD) : { build/src/battle_runtime_storage.o(.runtime.controllerMotorOutputs) }
ASSERT(SIZEOF(.runtime.controllerMotorOutputs) == 0xE0, "unexpected controllerMotorOutputs extent")
.runtime.controllerInputSlots 0x800D1B28 (NOLOAD) : { build/src/battle_runtime_storage.o(.runtime.controllerInputSlots) }
ASSERT(SIZEOF(.runtime.controllerInputSlots) == 0xC0, "unexpected controllerInputSlots extent")
.runtime.playerViews 0x800D1BE8 (NOLOAD) : { build/src/battle_runtime_storage.o(.runtime.playerViews) }
ASSERT(SIZEOF(.runtime.playerViews) == 0x21C, "unexpected playerViews extent")
.runtime.discReadPollCount 0x800D1E08 (NOLOAD) : { build/src/battle_runtime_storage.o(.runtime.discReadPollCount) }
ASSERT(SIZEOF(.runtime.discReadPollCount) == 0x4, "unexpected discReadPollCount extent")
.runtime.hudMessageQueues 0x800D2210 (NOLOAD) : { build/src/battle_runtime_storage.o(.runtime.hudMessageQueues) }
ASSERT(SIZEOF(.runtime.hudMessageQueues) == 0x320, "unexpected hudMessageQueues extent")
.runtime.cdAudioPlaylist 0x800D2530 (NOLOAD) : { build/src/battle_runtime_storage.o(.runtime.cdAudioPlaylist) }
ASSERT(SIZEOF(.runtime.cdAudioPlaylist) == 0x20, "unexpected cdAudioPlaylist extent")
.runtime.cdTrackTable 0x800D2550 (NOLOAD) : { build/src/battle_runtime_storage.o(.runtime.cdTrackTable) }
ASSERT(SIZEOF(.runtime.cdTrackTable) == 0x190, "unexpected cdTrackTable extent")
.runtime.menuBattleSettings 0x800D26E0 (NOLOAD) : { build/src/battle_runtime_storage.o(.runtime.menuBattleSettings) }
ASSERT(SIZEOF(.runtime.menuBattleSettings) == 0x5D0, "unexpected menuBattleSettings extent")
.runtime.gBattleState 0x800D2CB0 (NOLOAD) : { build/src/battle_runtime_storage.o(.runtime.gBattleState) }
ASSERT(SIZEOF(.runtime.gBattleState) == 0x5D0, "unexpected gBattleState extent")
.runtime.linkSession 0x800D3280 (NOLOAD) : { build/src/battle_runtime_storage.o(.runtime.linkSession) }
ASSERT(SIZEOF(.runtime.linkSession) == 0x88, "unexpected linkSession extent")
.runtime.savedMenuOptions 0x800D3528 (NOLOAD) : { build/src/battle_runtime_storage.o(.runtime.savedMenuOptions) }
ASSERT(SIZEOF(.runtime.savedMenuOptions) == 0x1C, "unexpected savedMenuOptions extent")
.runtime.savedMenuParticipantSettings 0x800D3548 (NOLOAD) : { build/src/battle_runtime_storage.o(.runtime.savedMenuParticipantSettings) }
ASSERT(SIZEOF(.runtime.savedMenuParticipantSettings) == 0x200, "unexpected savedMenuParticipantSettings extent")
.runtime.menuCornerColors 0x800D3748 (NOLOAD) : { build/src/battle_runtime_storage.o(.runtime.menuCornerColors) }
ASSERT(SIZEOF(.runtime.menuCornerColors) == 0x50, "unexpected menuCornerColors extent")
.runtime.cardGlyphUploadBuffer 0x800D3798 (NOLOAD) : { build/src/card_runtime_storage.o(.runtime.cardGlyphUploadBuffer) }
ASSERT(SIZEOF(.runtime.cardGlyphUploadBuffer) == 0x400, "unexpected cardGlyphUploadBuffer extent")
.runtime.cardSlotPackets 0x800D3BE8 (NOLOAD) : { build/src/card_runtime_storage.o(.runtime.cardSlotPackets) }
ASSERT(SIZEOF(.runtime.cardSlotPackets) == 0x50, "unexpected cardSlotPackets extent")
.runtime.cardSlotBackdropTiles 0x800D3C38 (NOLOAD) : { build/src/card_runtime_storage.o(.runtime.cardSlotBackdropTiles) }
ASSERT(SIZEOF(.runtime.cardSlotBackdropTiles) == 0x20, "unexpected cardSlotBackdropTiles extent")
.runtime.cardGridPackets 0x800D3C58 (NOLOAD) : { build/src/card_runtime_storage.o(.runtime.cardGridPackets) }
ASSERT(SIZEOF(.runtime.cardGridPackets) == 0x348, "unexpected cardGridPackets extent")
.runtime.cardGridBackdropTiles 0x800D3FA8 (NOLOAD) : { build/src/card_runtime_storage.o(.runtime.cardGridBackdropTiles) }
ASSERT(SIZEOF(.runtime.cardGridBackdropTiles) == 0x1E0, "unexpected cardGridBackdropTiles extent")
.runtime.cardGridSelectionTiles 0x800D4188 (NOLOAD) : { build/src/card_runtime_storage.o(.runtime.cardGridSelectionTiles) }
ASSERT(SIZEOF(.runtime.cardGridSelectionTiles) == 0x20, "unexpected cardGridSelectionTiles extent")
.runtime.erasedCardSector 0x800D41A8 (NOLOAD) : { build/src/card_runtime_storage.o(.runtime.erasedCardSector) }
ASSERT(SIZEOF(.runtime.erasedCardSector) == 0x80, "unexpected erasedCardSector extent")
.runtime.cardHeaderSector 0x800D4228 (NOLOAD) : { build/src/card_runtime_storage.o(.runtime.cardHeaderSector) }
ASSERT(SIZEOF(.runtime.cardHeaderSector) == 0x80, "unexpected cardHeaderSector extent")
.runtime.cardDirectoryEntries 0x800D42B8 (NOLOAD) : { build/src/card_runtime_storage.o(.runtime.cardDirectoryEntries) }
ASSERT(SIZEOF(.runtime.cardDirectoryEntries) == 0x780, "unexpected cardDirectoryEntries extent")
.runtime.cardFileHeaders 0x800D4A38 (NOLOAD) : { build/src/card_runtime_storage.o(.runtime.cardFileHeaders) }
ASSERT(SIZEOF(.runtime.cardFileHeaders) == 0x1E00, "unexpected cardFileHeaders extent")

/* Splat does not see the references inside the external SNMAIN member.
   The original US link translates both addresses with the other RAM labels. */
PROVIDE(D_80089D00 = 0x80089D00);
PROVIDE(D_800D8CC8 = 0x800D8CC8);
