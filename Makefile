### Twisted Metal 3 (PSX) — matching decomp build
###
### Link the reconstructed game, SDK and split data using splat's linker
### script. `make check` compares every byte against the Rev 1 SCUS_942.49.

TARGET   := scus_942.49
ORIGINAL := SCUS_942.49
.DEFAULT_GOAL := all
.DELETE_ON_ERROR:

ifneq ($(wildcard tools/cross/bin/mipsel-linux-gnu-as),)
export PATH := $(CURDIR)/tools/cross/bin:$(PATH)
endif
CROSS    := mipsel-linux-gnu-
AS       := $(CROSS)as
LD       := $(CROSS)ld
OBJCOPY  := $(CROSS)objcopy

# Psy-Q-flavored gcc 2.7.2 (Linux-native i386 build from decompals/old-gcc).
# Static i386 binaries — no libc deps, just need the kernel's 32-bit ELF loader.
PSYQ_DIR := tools/old-gcc
CPP_PSYQ := $(PSYQ_DIR)/cpp
# Native GCC handles initialized data, common storage and selected SDK units.
CC1_ORIG := $(PSYQ_DIR)/cc1.original
CC1      := $(CC1_ORIG)
# The REAL original compiler: PsyQ 4.4 cc1psx (GNU C 2.8.1 SN32 BUILD 4.0.0010)
# via the tools/cc1psx44 wibo wrapper. See docs/BUILD.md.
CC1PSX41 := tools/psyq_cc1 4.1
CC1PSX46 := tools/psyq_cc1 4.6
CC1PSX44 := tools/cc1psx44

# maspsx rewrites cc1's aspsx-flavor .s into something GAS can consume,
# then pipes it through mipsel-linux-gnu-as in one shot.
# NOTE: do NOT pass `--` between maspsx flags and as flags — argparse leaks
# the literal `--` to as, which silently corrupts the invocation.
MASPSX_DIR    := tools/maspsx-upstream
MASPSX         = tools/.venv/bin/python $(MASPSX_DIR)/maspsx.py
MASPSX_ASFLAGS = $(ASFLAGS)
GAS_PDR_FLAG := -mno-pdr
GAS_281       := tools/gas-2.8.1/as
ASPSX_VERSION := 2.56   # TM3 fingerprint: `li $rt, 2` matches addiu-not-ori, which requires
                       # maspsx's expand_li=False path (aspsx >= 2.50). Verified at func_8001C9F8.

# -EL          little-endian (PSX is LE MIPS)
# -mips1       R3000A is MIPS-I
# -march/-mtune r3000  match the original target
# -no-pad-sections  splat-emitted sections are already aligned by hand
# -I include   so .include "macro.inc" / "gte_macros.inc" resolve
# -G8: explicit small-data threshold. Required so maspsx's sdata_limit
# matches GAS's, which is what enables maspsx's load-delay nop logic for
# `.extern SYM, size ≤ 8` symbols (see feedback_maspsx_extern_sdata in memory).
# The asm files themselves use explicit %gp_rel/%hi/%lo decorators, so they're
# insensitive to -G.
ASFLAGS  := -EL -mips1 -march=r3000 -mtune=r3000 -G8 -no-pad-sections -I include

# -EL                little-endian
# --no-check-sections quiet warnings about overlap from splat's layout
LDFLAGS  := -EL --no-check-sections -nostdlib

CONFIG    := config/scus_942.49.yaml
LD_SCRIPT := $(TARGET).ld
LD_SYMS   := undefined_syms_auto.txt
BUILD_DIR := build
ASM_DIR   := asm
SRC_DIR   := src

# Psy-Q gcc 2.7.2 baseline flags. -O2 with the default small-data threshold
# (-G8) is the standard for Psy-Q matching: it lets cc1 emit one-insn
# gp-relative loads for externals smaller than 8 bytes, which is what the
# original linker placed in .sdata/.sbss. Hand-set per-file via PER_FILE_CFLAGS
# if a specific TU needs a different -G or -O level.
CPPFLAGS := -nostdinc -undef -I include
CFLAGS   := -O2 -mips1 -msoft-float -fno-builtin -fsigned-char -gcoff

PSYQ_LIB_DIR   ?= tools/psyq_lib
PSYQ41_LIB_DIR ?= $(PSYQ_LIB_DIR)/4.1
PSYQ41_LIBCD   ?= $(PSYQ41_LIB_DIR)/libcd.lib
PSYQ44_LIB_DIR ?= $(PSYQ_LIB_DIR)/4.4
PSYQ44_LIBGTE  ?= $(PSYQ44_LIB_DIR)/libgte.lib
PSYQ44_LIBCD   ?= $(PSYQ44_LIB_DIR)/libcd.lib
PSYQ44_LIBPAD  ?= $(PSYQ44_LIB_DIR)/libpad.lib
PSYQ45_LIB_DIR ?= $(PSYQ_LIB_DIR)/4.5
PSYQ45_LIBSN   ?= $(PSYQ45_LIB_DIR)/libsn.lib
SDKOBJ_STEMS := libsn45_startup libapi_a40 libapi_a41 libcard_a79 libcard_a92 libapi_a71 libapi_a72 \
	libc2_prnt libc2_setjmp libsn45_udivmoddi4 \
	libgte44_msc01 libgte44_msc09 \
	libgte_mtx_000 libgte_mtx_003 libgte_mtx_004 libgte44_mtx_006 libgte_mtx_03 libgte_mtx_05 \
	libgte_mtx_06 libgte_mtx_08 libgte_mtx_09 libgte_mtx_10 libgte_mtx_11 \
	libgte_mtx_12 libgte_reg08 libgte_reg10 \
	libgte44_smp libgte44_smp_00 libgte44_smp_01 \
	libgte_smp_02 libgte_smp_03 libgte_smp_04 \
	libgte_cmb_00 libgte_cmb_04 libgte_cmb_05 libgte_fgo_00 \
	libgte44_fgo_01 libgte44_fgo_04 libgte44_fgo_05 libgte44_fgo_06 \
	libgte44_ratan
# A section receipt binds each data-only object to its user-supplied archive.
SDK_DATA_INPUTS := $(shell awk -F, 'NR > 1 {print $$1 ":" $$2}' docs/sdk_data_sections.csv)
SDK_DATA_STEMS := $(foreach input,$(SDK_DATA_INPUTS),$(firstword $(subst :, ,$(input))))
SDKFUNC_STEMS := libcd_toc_cdgettoc2 libcd44_bios_cd_cw libcd44_bios_cd_init \
	libcd41_cdread_retry libcd41_cdread_cdread \
	libcomb_comb_siosyncrowrite libcomb_comb_r_sioinit \
	libpad44_padcmd_loadactinfo libpad44_padcmd_setmainmode \
	libpad44_padportm_padinitmtap libpad44_padportm_800663f0 libpad44_padportm_8006665c \
	libgpu_sys_dws libgpu_sys_drs \
	libetc_intr_8005fcf8

ASM_SRCS := $(shell find $(ASM_DIR) -name '*.s' -not -path '$(ASM_DIR)/nonmatchings/*')
C_SRCS   := $(shell find $(SRC_DIR) -name '*.c' 2>/dev/null)
BIN_SRCS := $(shell find assets -name '*.bin' 2>/dev/null)
ASM_OBJS := $(ASM_SRCS:%.s=$(BUILD_DIR)/%.o)
C_OBJS   := $(C_SRCS:%.c=$(BUILD_DIR)/%.o)
BIN_OBJS := $(BIN_SRCS:%.bin=$(BUILD_DIR)/%.o)
SDKOBJ_OBJS  := $(addprefix $(BUILD_DIR)/sdkobj/,$(addsuffix .o,$(SDKOBJ_STEMS) $(SDK_DATA_STEMS)))
SDKFUNC_OBJS := $(SDKFUNC_STEMS:%=$(BUILD_DIR)/sdkfunc/%.o)
ALL_OBJS := $(ASM_OBJS) $(C_OBJS) $(BIN_OBJS) $(SDKOBJ_OBJS) $(SDKFUNC_OBJS)

# Existing build trees acquire dependency files the next time each object is used.
DEPFILES := $(C_OBJS:.o=.d) $(ASM_OBJS:.o=.d)
EXISTING_DEPFILES := $(wildcard $(DEPFILES))
.PHONY: missing-depfile
$(ASM_OBJS) $(C_OBJS): tools/make_deps.awk
$(patsubst %.d,%.o,$(filter-out $(EXISTING_DEPFILES),$(DEPFILES))): missing-depfile

# Publish only after successful assembly. PsyQ cpp names a basename.o target,
# so use the actual output path for both the retail and version-specific builds.
define finish-depfile
	@awk -v target="$@" -v source="$<" -f tools/make_deps.awk $(@:.o=.d.raw) > $(@:.o=.d.tmp)
	@mv $(@:.o=.d.tmp) $(@:.o=.d)
	@rm -f $(@:.o=.d.raw)
endef

ELF := $(BUILD_DIR)/$(TARGET).elf
BIN := $(BUILD_DIR)/$(TARGET)

.PHONY: all check split clean distclean tools-check diff expected dashboard

# static progress dashboard -> docs/dashboard/index.html (linked symbols and audit ledgers)
dashboard:
	python3 tools/gen_dashboard.py

all: check

.PHONY: setup setup-tools setup-sdk
SDK ?= sdk
export SDK
setup: setup-tools
	python3 tools/import_sdk.py "$$SDK"
	$(MAKE) --no-print-directory tools-check

setup-tools:
	bash tools/setup_tools.sh

setup-sdk:
	python3 tools/import_sdk.py "$$SDK"

# Pass paths through the environment so spaces in disc names survive the shell.
.PHONY: extract disc check-assets
export DISC
extract disc:
	python3 tools/import_disc.py $@ "$$DISC"
disc: check

check-assets:
	python3 tools/check_assets.py

# Run after make split. The separate reference audit needs its own assembler checkout.
.PHONY: verify
verify: check-us10
	sha256sum -c --quiet docs/rev1_build_inputs.sha256
	sha256sum -c --quiet docs/sdk_assembler_objects.sha256
	python3 tools/match_integrity.py
	python3 tools/data_byte_audit.py --write-csv build/data_byte_audit.csv
	cmp build/data_byte_audit.csv docs/data_byte_baseline.csv
	python3 tools/audit_campaign_relocations.py
	python3 tools/audit_mixed_source.py > build/mixed_source_audit.csv
	cmp build/mixed_source_audit.csv docs/mixed_source_audit.csv
	$(if $(wildcard tools/.venv/lib/python*/site-packages/clang/cindex.py),tools/.venv/bin/python,python3) -m unittest discover -s tools

check: $(BIN)
	@cmp $(BIN) $(ORIGINAL) && \
	  printf '\033[32mMATCH\033[0m  build/%s == %s (%s bytes)\n' \
	    $(TARGET) $(ORIGINAL) $$(stat -c%s $(BIN)) || \
	  { printf '\033[31mMISMATCH\033[0m  diffs:\n'; \
	    cmp -l $(BIN) $(ORIGINAL) | head -20; exit 1; }

# US v1.0 reuses the Rev 1 relocatable objects with a distinct main and layout.
.PHONY: us10 check-us10
us10: $(BIN)
	$(MAKE) BUILD_DIR=build/us10 CPPFLAGS="$(CPPFLAGS) -DTM3_US_10" build/us10/src/main.o
	python3 tools/build_us10.py "$(PSYQ44_LIBGTE)"

check-us10: us10 check
	python3 tools/verify_us10.py $(if $(US10_ORIGINAL),--original "$(US10_ORIGINAL)")

# The separately loaded movie player links against three PsyQ 4.2 archives.
MOVIE_SDK_DIR ?= $(if $(wildcard tools/psyq_lib/rtl42src/LIB/LIBPRESS.LIB),tools/psyq_lib/rtl42src/LIB,build/tmp/rtl42src/LIB)

.PHONY: movie-overlay check-movie-overlay
movie-overlay:
	python3 tools/build_movie_overlay.py --sdk-dir "$(MOVIE_SDK_DIR)"

check-movie-overlay:
	python3 tools/build_movie_overlay.py --sdk-dir "$(MOVIE_SDK_DIR)" --verify MOVIE_R.MOD

.PHONY: opm17 check-opm17
opm17: us10
	python3 tools/build_opm17.py --sdk-dir "$(MOVIE_SDK_DIR)" $(if $(OPM17_ORIGINAL),--verify "$(OPM17_ORIGINAL)")

check-opm17: opm17 check
	python3 tools/verify_us10.py $(if $(US10_ORIGINAL),--original "$(US10_ORIGINAL)")
	python3 tools/verify_opm17.py --sdk-dir "$(MOVIE_SDK_DIR)"

$(BIN): $(ELF)
	$(OBJCOPY) -O binary $< $@

$(ELF): $(ALL_OBJS) $(LD_SCRIPT) $(LD_SYMS) config/runtime_bss.ld
	@mkdir -p $(@D)
	$(LD) $(LDFLAGS) -T $(LD_SCRIPT) -T $(LD_SYMS) -Map $(@:.elf=.map) -o $@ $(ALL_OBJS)

$(BUILD_DIR)/%.o: %.s
	@mkdir -p $(@D)
	$(AS) $(ASFLAGS) --MD $(@:.o=.d.raw) -o $@ $<
	$(finish-depfile)

# Historical assembler comparisons use this address map for small-data symbols.
# Keep it available after a build. The release assemblers do not read it.
$(BUILD_DIR)/all_syms.txt: $(ASM_SRCS) symbol_addrs.txt
	@mkdir -p $(@D)
	@awk '\
	  /^[[:space:]]*dlabel[[:space:]]+/ { sym=$$2; getline; if (match($$0, /\/\* [0-9A-Fa-f]+ ([0-9A-Fa-f]+) /, m)) print sym " = 0x" m[1] ";"; next } \
	  /^[[:space:]]*glabel[[:space:]]+func_/ { sym=$$2; getline; if (match($$0, /\/\* [0-9A-Fa-f]+ ([0-9A-Fa-f]+) /, m)) print sym " = 0x" m[1] ";"; next } \
	' $(ASM_SRCS) > $@
	@cat symbol_addrs.txt >> $@

# .c -> .s -> .o. cpp preprocesses, cc1 compiles, maspsx rewrites the asm
# and feeds GNU as via stdin. The .s artifact is kept in the build tree
# for asm-differ's --source mode and for inspection.
# --dont-force-G0 stops maspsx from clamping the assembler's small-data
# threshold to 0 — without it, every cc1-emitted `lw rt, SYM` falls back
# to a 4-insn lui/lw pair instead of the 1-insn gp-relative form.
#
# Per-file overrides: set CFLAGS_<basename> to override CFLAGS for one file.
# The pattern below falls back to CFLAGS when the object has no override.
get-cflags = $(if $(strip $(CFLAGS_$(basename $(notdir $1)))),$(CFLAGS_$(basename $(notdir $1))),$(CFLAGS))
# Per-file CC1_<basename> selects the compiler independently of its flags.
get-cc1 = $(if $(strip $(CC1_$(basename $(notdir $1)))),$(CC1_$(basename $(notdir $1))),$(CC1))

# include_asm.h emits assembler includes after C preprocessing.
$(C_OBJS): include/labels.inc include/macro.inc include/gte_macros.inc

build/save_card_pixels.inc: $(ORIGINAL) tools/extract_card_icon.py docs/rev1_build_inputs.sha256
	@mkdir -p $(@D)
	python3 tools/extract_card_icon.py $< $@

$(BUILD_DIR)/src/save_card_icon.o: build/save_card_pixels.inc

$(BUILD_DIR)/%.o: %.c | $(BUILD_DIR)/all_syms.txt
	@mkdir -p $(@D)
	$(CPP_PSYQ) $(CPPFLAGS) -MMD $(@:.o=.d.raw) $< > $(@:.o=.i)
	$(call get-cc1,$<) -quiet $(call get-cflags,$<) -o $(@:.o=.s) < $(@:.o=.i)
	@rm -f $(@:.o=.i)
	$(if $(VECTOR_LENGTH_TAIL),python3 tools/check_vector_length_tail.py $(@:.o=.s) $(VECTOR_LENGTH_TAIL))
	$(if $(USE_VENDOR_AS),python3 tools/psyq_text_object.py $(ASPSXFLAGS_$(basename $(notdir $<))) $(@:.o=.s) $@,$(if $(USE_GAS_281_LIB),test -x $(GAS_281) || { echo "missing: $(GAS_281) (run tools/build_gas_281.sh)"; exit 1; }; $(GAS_281) -EL -G0 -mcpu=r3000 -I include $(@:.o=.s) -o $@ && $(OBJCOPY) $@ $@,$(if $(USE_GAS_LIB),cat include/mips1_move.inc $(@:.o=.s) | tr -d '\r' | $(AS) -EL -march=r3000 -mabi=32 $(GAS_PDR_FLAG) -G0 -no-pad-sections -I include -o $@ -,$(MASPSX) --aspsx-version=$(ASPSX_VERSION) --dont-force-G0 --run-assembler --gnu-as-path=$(AS) $(MASPSX_ASFLAGS) -o $@ < $(@:.o=.s))))
	$(finish-depfile)

# Game units sharing the stock PsyQ 4.4 / ASPSX -G8 recipe. Per-unit
# overrides below still take precedence in get-cc1 and get-cflags.
PSYQ44_GAME_STEMS := $(file <config/psyq44_game_units.txt)
PSYQ44_GAME_OBJECTS := $(addprefix $(BUILD_DIR)/src/,$(addsuffix .o,$(PSYQ44_GAME_STEMS)))
CC1_PSYQ44_GAME := $(CC1PSX44)
CFLAGS_PSYQ44_GAME := -O2 -G 8
$(PSYQ44_GAME_OBJECTS): private override CC1 := $(CC1_PSYQ44_GAME)
$(PSYQ44_GAME_OBJECTS): private override CFLAGS := $(CFLAGS_PSYQ44_GAME)
# Removing a unit from the stock group must also invalidate its old object.
$(C_OBJS): Makefile config/psyq44_game_units.txt

# Per-file CFLAGS overrides
# (rationale: per-function compiler-quirk workarounds; comment what each is for)
#
CC1_psyq_memmove := $(CC1PSX41)
CFLAGS_psyq_memmove := -O2 -G 8
CC1_lookup_entity_collision_handler := $(CC1PSX41)
CFLAGS_lookup_entity_collision_handler := -O2 -G 8
CFLAGS_start_stereo_sample_at_default_pitch := -O2 -G 8
CC1_func_8005686C := $(CC1PSX41)
CFLAGS_func_8005686C := -O2 -G 8 -fsigned-char -msoft-float
CC1_decode_card_title_string := $(CC1PSX44)
CFLAGS_decode_card_title_string := -O2 -G 8
CC1_func_8005769C := $(CC1PSX44)
CFLAGS_func_8005769C := -O2 -G 0 -mno-split-addresses -fno-cse-skip-blocks
CC1_initialize_collision_corner := $(CC1PSX44)
CFLAGS_initialize_collision_corner := -O2 -G 8
CC1_position_tim_image := $(CC1PSX44)
CFLAGS_position_tim_image := -O2 -G 8
CC1_sdk_printf := $(CC1PSX41)
CFLAGS_sdk_printf := -O2 -G 8
CC1_outlaw_part_matrix := $(CC1PSX44)
CFLAGS_outlaw_part_matrix := -O2 -G 8
CC1_auger_part_matrix := $(CC1PSX44)
CFLAGS_auger_part_matrix := -O2 -G 8
CC1_axel_part_matrix := $(CC1PSX44)
CFLAGS_axel_part_matrix := -O2 -G 8
CC1_firestarter_part_matrix := $(CC1PSX44)
CFLAGS_firestarter_part_matrix := -O2 -G 8
CC1_grimm_part_matrix := $(CC1PSX44)
CFLAGS_grimm_part_matrix := -O2 -G 8
CC1_minion_part_matrix := $(CC1PSX44)
CFLAGS_minion_part_matrix := -O2 -G 8
CC1_darkside_part_matrix := $(CC1PSX44)
CFLAGS_darkside_part_matrix := -O2 -G 8
CC1_sweet_tooth_part_matrix := $(CC1PSX44)
CFLAGS_sweet_tooth_part_matrix := -O2 -G 8
CC1_stop_all_sample_voices := $(CC1PSX44)
CFLAGS_stop_all_sample_voices := -O2 -G 8
CC1_stop_sample_voice := $(CC1PSX44)
CFLAGS_stop_sample_voice := -O2 -G 8
CC1_set_player_view_direction := $(CC1PSX44)
CFLAGS_set_player_view_direction := -O2 -G 8
CC1_build_player_view_matrix := $(CC1PSX44)
CFLAGS_build_player_view_matrix := -O2 -G 8 -fno-schedule-insns
CC1_aim_player_view_at := $(CC1PSX44)
CFLAGS_aim_player_view_at := -O2 -G 8
CC1_set_link_role := $(CC1PSX44)
CFLAGS_set_link_role := -O2 -G 8
CC1_destroy_entity_list := $(CC1PSX44)
CFLAGS_destroy_entity_list := -O2 -G 8
CC1_upload_masked_vram_image := $(CC1PSX44)
CFLAGS_upload_masked_vram_image := -O2 -G 8 -fno-strength-reduce


CC1_func_800567BC := $(CC1PSX44)
CFLAGS_func_800567BC := -O2 -G 8

CC1_card_title_character := $(CC1PSX44)
CFLAGS_card_title_character := -O2 -G 8
CC1_menu_image := $(CC1PSX44)
CFLAGS_menu_image := -O2 -G 8
ASPSXFLAGS_menu_image := -0
CC1_card_title_decode := $(CC1PSX44)
CFLAGS_card_title_decode := -O2 -G 8
ASPSXFLAGS_card_title_decode := -0
CC1_card_title_encoding := $(CC1PSX44)
CFLAGS_card_title_encoding := -O2 -G 8

CC1_mark_frame_draw_complete         := $(CC1PSX44)
CFLAGS_mark_frame_draw_complete      := -O2 -G 0
CC1_get_vehicle_weapon_mount_position := $(CC1PSX44)
CFLAGS_get_vehicle_weapon_mount_position := -O2 -G 8
CC1_cd_audio_track_table    := $(CC1PSX44)
CFLAGS_cd_audio_track_table := -O2 -G 8
CC1_project_vec16_onto_axis         := $(CC1PSX44)
CFLAGS_project_vec16_onto_axis      := -O2 -G 8
CC1_dispatch_80065350 := $(CC1_ORIG)
CC1_select_off_path_recovery_state       := $(CC1PSX44)
CFLAGS_select_off_path_recovery_state    := -O2 -G 8
CC1_initialize_frame_sync_callbacks := $(CC1PSX44)
CFLAGS_initialize_frame_sync_callbacks := -O2 -G 0
CC1_spu_key_status := $(CC1PSX41)
CFLAGS_spu_key_status := -O2 -G 8 -fno-expensive-optimizations

CC1_memchr_8005663c := $(CC1PSX41)
CFLAGS_memchr_8005663c := -O2 -G 8
CC1_toupper_800565cc := $(CC1PSX44)
CFLAGS_toupper_800565cc := -O2 -G 8 -mno-split-addresses
CC1_tolower_80056600 := $(CC1PSX44)
CFLAGS_tolower_80056600 := -O2 -G 8 -mno-split-addresses
CC1_append_wheel_trail := $(CC1PSX44)
CFLAGS_append_wheel_trail := -O2 -G 8
CC1_link_wait_within_timeout := $(CC1PSX44)
CFLAGS_link_wait_within_timeout := -O2 -G 8

# Per-file CC1 overrides — these source files were compiled by the original
# build with cc1's reorder-branch epilogue (`addu sp; j; nop`). The
# unpatched compiler is selected explicitly for these units.
CC1_func_800624AC         := $(CC1_ORIG)
CC1_state_80063d50        := $(CC1_ORIG)
CC1_wait_80056d80         := $(CC1_ORIG)
CC1_pollwait_80064e70     := $(CC1_ORIG)
CC1_wrap_80056ad0         := $(CC1_ORIG)
CC1_abscall_8005b01c      := $(CC1_ORIG)
CC1_init_8006021c         := $(CC1_ORIG)
CC1_wrap_80059698         := $(CC1_ORIG)
CC1_wrap_8005ce0c         := $(CC1_ORIG)
CC1_wrap_8005d734         := $(CC1_ORIG)
CC1_multicall_80056c98    := $(CC1_ORIG)
CC1_calc_80059e58         := $(CC1_ORIG)
CC1_fourcall_80064580     := $(CC1_ORIG)
CC1_call_8005a488         := $(CC1_ORIG)
CC1_wrap_8005d108         := $(CC1_ORIG)
CC1_wrap_8005d130         := $(CC1_ORIG)
CC1_wrap_8005d214         := $(CC1_ORIG)
CC1_wrap_800612ec         := $(CC1_ORIG)
CC1_vtcall_8005fb1c       := $(CC1_ORIG)
CC1_flagcall_80065a28     := $(CC1_ORIG)
CC1_vtcall_8005fa8c       := $(CC1_ORIG)
CC1_vtcall_8005fb50       := $(CC1_ORIG)
CC1_vtcall_8005fb80       := $(CC1_ORIG)
CC1_vtcall_8005fbb0       := $(CC1_ORIG)
CC1_vtcall_8005fabc       := $(CC1_ORIG)
CC1_vtcall_8005faec       := $(CC1_ORIG)
CC1_wrap4_80056a98        := $(CC1_ORIG)
CC1_wrap_8005d0e0         := $(CC1_ORIG)
CC1_wrap_8005d2d0         := $(CC1_ORIG)
CC1_wrap_8005d2b0         := $(CC1_ORIG)
CC1_callret1_8005d6d4     := $(CC1_ORIG)
CC1_negcall_8005d6f4 := $(CC1PSX44)
CFLAGS_negcall_8005d6f4 := -O2 -G 8
CC1_negcall_8005d714 := $(CC1PSX44)
CFLAGS_negcall_8005d714 := -O2 -G 8
CC1_wrap_8005d758         := $(CC1_ORIG)
CC1_init_8006033c         := $(CC1_ORIG)
CC1_switch3_80064f50      := $(CC1_ORIG)
CC1_condfp_800642a8       := $(CC1_ORIG)
CC1_condcall_8005acc8     := $(CC1_ORIG)
CC1_wrap0_8006060c        := $(CC1_ORIG)
CC1_wrap_80063cc4         := $(CC1_ORIG)
CC1_wrap_80063ce4         := $(CC1_ORIG)

# Verified Sony PsyQ archive member -> relocatable ELF .o (0 strict C credit).
# Reads user-supplied gitignored archives from PSYQ_LIB_DIR and verifies both
# archive SHA-256 and member/function SHA-256 against docs/lib*_sdk_object_reuse.csv.
$(BUILD_DIR)/sdkobj/libapi_%.o: $(wildcard $(PSYQ_LIB_DIR)/libapi.lib) tools/extract_sdk_obj.py tools/psyq_text_object.py tools/verify_sdk_text.py docs/libapi_sdk_object_reuse.csv
	@mkdir -p $(@D)
	python3 tools/extract_sdk_obj.py --archive-dir $(PSYQ_LIB_DIR) libapi_$* $@

$(BUILD_DIR)/sdkobj/libcard_%.o: $(wildcard $(PSYQ_LIB_DIR)/libcard.lib) tools/extract_sdk_obj.py tools/psyq_text_object.py tools/verify_sdk_text.py docs/libcard_sdk_object_reuse.csv
	@mkdir -p $(@D)
	python3 tools/extract_sdk_obj.py --archive-dir $(PSYQ_LIB_DIR) libcard_$* $@

$(BUILD_DIR)/sdkobj/libc2_%.o: $(wildcard $(PSYQ_LIB_DIR)/libc2.lib) tools/extract_sdk_obj.py tools/psyq_text_object.py tools/verify_sdk_text.py docs/libc2_sdk_object_reuse.csv
	@mkdir -p $(@D)
	python3 tools/extract_sdk_obj.py --archive-dir $(PSYQ_LIB_DIR) libc2_$* $@

$(BUILD_DIR)/sdkobj/libgte_%.o: $(wildcard $(PSYQ_LIB_DIR)/libgte.lib) tools/extract_sdk_obj.py tools/psyq_text_object.py tools/verify_sdk_text.py docs/libgte_sdk_object_reuse.csv
	@mkdir -p $(@D)
	python3 tools/extract_sdk_obj.py --archive-dir $(PSYQ_LIB_DIR) libgte_$* $@

define sdk_data_input
$(BUILD_DIR)/sdkobj/$(1).o: SDK_DATA_ARCHIVE := $(2)
$(BUILD_DIR)/sdkobj/$(1).o: $(wildcard $(2))
endef
sdk_archive_path = $(if $(filter 4.4/libgte.lib,$(1)),$(PSYQ44_LIBGTE),$(PSYQ_LIB_DIR)/$(1))
$(foreach input,$(SDK_DATA_INPUTS),$(eval $(call sdk_data_input,$(firstword $(subst :, ,$(input))),$(call sdk_archive_path,$(lastword $(subst :, ,$(input)))))))

$(SDK_DATA_STEMS:%=$(BUILD_DIR)/sdkobj/%.o): $(BUILD_DIR)/sdkobj/%.o: tools/extract_sdk_data.py tools/extract_sdk_func.py tools/psyq_libmatch.py tools/verify_sdk_text.py docs/sdk_data_sections.csv
	@mkdir -p $(@D)
	python3 tools/extract_sdk_data.py $* $(SDK_DATA_ARCHIVE) $@

$(BUILD_DIR)/sdkobj/libgte44_%.o: $(wildcard $(PSYQ44_LIBGTE)) tools/extract_sdk_obj.py tools/psyq_text_object.py tools/verify_sdk_text.py docs/libgte_sdk_object_reuse.csv
	@mkdir -p $(@D)
	python3 tools/extract_sdk_obj.py --archive $(PSYQ44_LIBGTE) libgte44_$* $@

# The startup object stays in the local SDK. Convert its relocations for GNU ld.
$(BUILD_DIR)/sdkobj/libsn45_startup.o: $(PSYQ45_LIBSN) tools/extract_startup.py tools/verify_sdk_text.py tools/psyq_libmatch.py
	@mkdir -p $(@D)
	python3 tools/extract_startup.py $< $(@:.o=.s)
	$(AS) $(ASFLAGS) -o $@ $(@:.o=.s)

$(BUILD_DIR)/sdkobj/libsn45_%.o: $(wildcard $(PSYQ45_LIBSN)) tools/extract_sdk_obj.py tools/psyq_text_object.py tools/verify_sdk_text.py docs/libsn_sdk_object_reuse.csv
	@mkdir -p $(@D)
	python3 tools/extract_sdk_obj.py --archive $(PSYQ45_LIBSN) libsn45_$* $@

# Verified single-function Sony PsyQ archive slice -> relocatable ELF .o (0 strict C credit).
# Tracked distinctly from whole-object SDK reuse (build/sdkobj/) in docs/sdk_func_reuse.csv.
$(BUILD_DIR)/sdkfunc/libcd_%.o: $(wildcard $(PSYQ_LIB_DIR)/libcd.lib) tools/extract_sdk_func.py tools/verify_sdk_text.py docs/sdk_func_reuse.csv
	@mkdir -p $(@D)
	python3 tools/extract_sdk_func.py --archive-dir $(PSYQ_LIB_DIR) libcd_$* $@

$(BUILD_DIR)/sdkfunc/libcd41_%.o: $(wildcard $(PSYQ41_LIBCD)) tools/extract_sdk_func.py tools/verify_sdk_text.py docs/sdk_func_reuse.csv
	@mkdir -p $(@D)
	python3 tools/extract_sdk_func.py --archive $(PSYQ41_LIBCD) libcd41_$* $@

$(BUILD_DIR)/sdkfunc/libcd44_%.o: $(wildcard $(PSYQ44_LIBCD)) tools/extract_sdk_func.py tools/verify_sdk_text.py docs/sdk_func_reuse.csv
	@mkdir -p $(@D)
	python3 tools/extract_sdk_func.py --archive $(PSYQ44_LIBCD) libcd44_$* $@

$(BUILD_DIR)/sdkfunc/libcomb_%.o: $(wildcard $(PSYQ_LIB_DIR)/libcomb.lib) tools/extract_sdk_func.py tools/verify_sdk_text.py docs/sdk_func_reuse.csv
	@mkdir -p $(@D)
	python3 tools/extract_sdk_func.py --archive-dir $(PSYQ_LIB_DIR) libcomb_$* $@

$(BUILD_DIR)/sdkfunc/libpad44_%.o: $(wildcard $(PSYQ44_LIBPAD)) tools/extract_sdk_func.py tools/verify_sdk_text.py docs/sdk_func_reuse.csv
	@mkdir -p $(@D)
	python3 tools/extract_sdk_func.py --archive $(PSYQ44_LIBPAD) libpad44_$* $@

$(BUILD_DIR)/sdkfunc/libgpu_%.o: $(wildcard $(PSYQ_LIB_DIR)/libgpu.lib) tools/extract_sdk_func.py tools/verify_sdk_text.py docs/sdk_func_reuse.csv
	@mkdir -p $(@D)
	python3 tools/extract_sdk_func.py --archive-dir $(PSYQ_LIB_DIR) libgpu_$* $@

$(BUILD_DIR)/sdkfunc/libetc_%.o: $(wildcard $(PSYQ_LIB_DIR)/libetc.lib) tools/extract_sdk_func.py tools/verify_sdk_text.py docs/sdk_func_reuse.csv
	@mkdir -p $(@D)
	python3 tools/extract_sdk_func.py --archive-dir $(PSYQ_LIB_DIR) libetc_$* $@

# Raw .bin -> .o. Wraps the binary into a minimal ELF object so the linker
# script can pull the bytes via the standard `(.data)` selector. Used for
# splat-generated `bin` subsegments (raw byte blobs that don't fit a section).
$(BUILD_DIR)/assets/%.o: assets/%.bin
	@mkdir -p $(@D)
	$(OBJCOPY) -I binary -O elf32-tradlittlemips -B mips --rename-section .data=.data $< $@

# Re-run splat from the YAML config (regenerates asm/ + linker script).
# We wipe `asm/` first — splat creates new `asm/<HEX>.s` files when YAML
# subseg boundaries shift but doesn't delete the old ones, causing
# `multiple definition` link errors. Re-disassembling everything is fast
# (~3s for TM3-sized binaries), so the safety beats the cache hit.
# Post-process: strip splat's default `. = ALIGN(., 16)` between section
# boundaries. The original SCUS_942.49 packs .rodata/.text/.data tightly
# with no padding, and that alignment gap shifts every data reference
# downstream (~108K diffs from one bad ld line).
split:
	if [ -d asm ]; then find asm -mindepth 1 -maxdepth 1 ! -name sdk ! -name game -exec rm -rf {} +; fi
	tools/.venv/bin/splat split $(CONFIG)
	sed -i '/^        \. = ALIGN(\., 16);$$/d' $(LD_SCRIPT)
	tools/.venv/bin/python tools/fix_ld_placements.py $(LD_SCRIPT)

tools-check:
	@command -v $(AS)      >/dev/null || { echo "missing: $(AS) (install mipsel-linux-gnu-binutils)"; exit 1; }
	@command -v $(LD)      >/dev/null || { echo "missing: $(LD)"; exit 1; }
	@command -v $(OBJCOPY) >/dev/null || { echo "missing: $(OBJCOPY)"; exit 1; }
	@test -x tools/.venv/bin/splat || { echo "missing: tools/.venv (run python -m venv tools/.venv && tools/.venv/bin/pip install splat64[mips])"; exit 1; }
	@test -x $(CC1) || { echo "missing: $(CC1) (install the stock 2.7.2-psx compiler as tools/old-gcc/cc1.original)"; exit 1; }
	@test -x $(CPP_PSYQ) || { echo "missing: $(CPP_PSYQ)"; exit 1; }
	@test -f $(MASPSX_DIR)/maspsx.py || { echo "missing maspsx installation (see docs/BUILD.md)"; exit 1; }
	@echo "toolchain OK"

# Refresh the expected/ baseline from the current build/ outputs.
# Run this once after the byte-match build is green; asm-differ then compares
# every future build against this snapshot per-function.
expected: $(BIN)
	rm -rf expected/build
	mkdir -p expected
	cp -a $(BUILD_DIR) expected/build
	@echo "expected/build refreshed from $(BUILD_DIR)"

# Interactive per-function diff. Usage: `make diff FUNC=func_80010b1c`
DIFFER := tools/.venv/bin/python tools/asm-differ/diff.py
diff:
	@test -f tools/asm-differ/diff.py || { echo "missing: tools/asm-differ (git clone https://github.com/simonlindholm/asm-differ)"; exit 1; }
	@test -n "$(FUNC)" || { echo "usage: make diff FUNC=<name_or_address>"; exit 1; }
	$(DIFFER) -mwo $(FUNC)

clean:
	rm -rf $(BUILD_DIR)

# Wipe everything splat regenerates (keeps tools/, src/, include/include_asm.h backups intact)
distclean: clean
	if [ -d asm ]; then find asm -mindepth 1 -maxdepth 1 ! -name sdk ! -name game -exec rm -rf {} +; fi
	rm -rf $(LD_SCRIPT) $(TARGET).d undefined_funcs_auto.txt undefined_syms_auto.txt
CC1_draw_otag_env := $(CC1PSX44)
CC1_put_draw_env := $(CC1PSX44)
CFLAGS_draw_otag_env := -O2 -G 8 -mno-split-addresses
CFLAGS_put_draw_env := -O2 -G 8 -mno-split-addresses
CC1_clear_otag := $(CC1PSX44)
CC1_clear_otag_r := $(CC1PSX44)
CFLAGS_clear_otag := -O2 -G 8 -mno-split-addresses
CFLAGS_clear_otag_r := -O2 -G 8 -mno-split-addresses


CC1_pad_recv_at_load_info := $(CC1PSX44)
CFLAGS_pad_recv_at_load_info := -O2 -G 0 -mno-split-addresses
CC1_pad_recv_at_load_act := tools/psyq_cc1 4.3
CFLAGS_pad_recv_at_load_act := -O2 -G 0 -fno-force-mem
CC1_pad_sio_rw := $(CC1PSX44)
CFLAGS_pad_sio_rw := -O2 -G 0 -mno-split-addresses
CC1_draw_environment_packets := $(CC1PSX44)
CFLAGS_draw_environment_packets := -O2 -G 8 -mno-split-addresses -ffunction-sections
CC1_pad_enable_com := $(CC1PSX44)
CFLAGS_pad_enable_com := -O2 -G 8 -mno-split-addresses
CC1_gpu_timeout := $(CC1PSX41)
CFLAGS_gpu_timeout := -O2 -G 8 -fpic
CC1_func_80060508 := $(CC1PSX41)
CFLAGS_func_80060508 := -O2 -G 8 -fpic
CC1_dma_interrupt := $(CC1PSX44)
CFLAGS_dma_interrupt := -O2 -G 8 -mno-split-addresses
CC1_quaternion_matrix := $(CC1PSX44)
CFLAGS_quaternion_matrix := -O2 -G 8
CC1_contact_points := $(CC1PSX44)
CFLAGS_contact_points := -O2 -G 8 -fno-strength-reduce
CC1_particle_update := $(CC1PSX44)
CFLAGS_particle_update := -O2 -G 8 -mno-split-addresses

CC1_particle_draw := $(CC1PSX44)
CFLAGS_particle_draw := -O2 -G 8 -mno-split-addresses

CC1_projected_line := $(CC1PSX44)
CFLAGS_projected_line := -O2 -G 8

CC1_asset_section := $(CC1PSX44)
CFLAGS_asset_section := -O2 -G 8

CC1_entity_forward_test := $(CC1PSX44)
CFLAGS_entity_forward_test := -O2 -G 8

CC1_sprite_effect := $(CC1PSX44)
CFLAGS_sprite_effect := -O2 -G 8 -ffunction-sections
ASPSXFLAGS_sprite_effect := -0
CC1_animated_effect_update := $(CC1PSX44)
CFLAGS_animated_effect_update := -O2 -G 8
CC1_vehicle_model := $(CC1PSX44)
CFLAGS_vehicle_model := -O2 -G 8
ASPSXFLAGS_vehicle_model := -0

CC1_actor_navigation_update := $(CC1PSX44)
CFLAGS_actor_navigation_update := -O2 -G 8
ASPSXFLAGS_actor_navigation_update := -0

CC1_model_debris := $(CC1PSX44)
CFLAGS_model_debris := -O2 -G 8
ASPSXFLAGS_model_debris := -0

CC1_vehicle_frame := $(CC1PSX44)
CFLAGS_vehicle_frame := -O2 -G 8
ASPSXFLAGS_vehicle_frame := -0
CC1_vehicle_drill := $(CC1PSX44)
CFLAGS_vehicle_drill := -O2 -G 8
ASPSXFLAGS_vehicle_drill := -0

CC1_contact_point_collision := $(CC1PSX44)
CFLAGS_contact_point_collision := -O2 -G 8
ASPSXFLAGS_contact_point_collision := -0

CC1_projectile_shadow := $(CC1PSX44)
CFLAGS_projectile_shadow := -O2 -G 8
ASPSXFLAGS_projectile_shadow := -0

CC1_bullet_flight := $(CC1PSX44)
CFLAGS_bullet_flight := -O2 -G 8
ASPSXFLAGS_bullet_flight := -0

CC1_bullet_init := $(CC1PSX44)
CFLAGS_bullet_init := -O2 -G 8
ASPSXFLAGS_bullet_init := -0

CC1_ribbon_path := $(CC1PSX44)
CFLAGS_ribbon_path := -O2 -G 8
ASPSXFLAGS_ribbon_path := -0

CC1_burst_particle := $(CC1PSX44)
CFLAGS_burst_particle := -O2 -G 8
ASPSXFLAGS_burst_particle := -0
CC1_radial_burst := $(CC1PSX44)
CFLAGS_radial_burst := -O2 -G 8
CC1_rotating_quad_update := $(CC1PSX44)
CFLAGS_rotating_quad_update := -O2 -G 8
CC1_projectile_trail_sample := $(CC1PSX44)
CFLAGS_projectile_trail_sample := -O2 -G 8
ASPSXFLAGS_projectile_trail_sample := -0
CC1_projectile_init := $(CC1PSX44)
CFLAGS_projectile_init := -O2 -G 8
ASPSXFLAGS_projectile_init := -0
CC1_textured_ribbon := $(CC1PSX44)
CFLAGS_textured_ribbon := -O2 -G 0 -mno-split-addresses
CC1_projectile_trail := $(CC1PSX44)
CFLAGS_projectile_trail := -O2 -G 8

CC1_projectile_fan := $(CC1PSX44)
CFLAGS_projectile_fan := -O2 -G 8

CC1_homing_projectile := $(CC1PSX44)
CFLAGS_homing_projectile := -O2 -G 8
ASPSXFLAGS_homing_projectile := -0

CC1_steering_projectile := $(CC1PSX44)
CFLAGS_steering_projectile := -O2 -G 8

CC1_traveling_quad_update := $(CC1PSX44)
CFLAGS_traveling_quad_update := -O2 -G 8

CC1_ring_contact_damage := $(CC1PSX44)
CFLAGS_ring_contact_damage := -O2 -G 8
ASPSXFLAGS_ring_contact_damage := -0

CC1_ground_contact_impulse := $(CC1PSX44)
CFLAGS_ground_contact_impulse := -O2 -G 8
ASPSXFLAGS_ground_contact_impulse := -0

CC1_nearest_spawn := $(CC1PSX44)
CFLAGS_nearest_spawn := -O2 -G 8
CC1_ground_area_effect_update := $(CC1PSX44)
CFLAGS_ground_area_effect_update := -O2 -G 8
CC1_moving_area_effect_update := $(CC1PSX44)
CFLAGS_moving_area_effect_update := -O2 -G 8
CC1_entity_pair_collision := $(CC1PSX44)
CFLAGS_entity_pair_collision := -O2 -G 8
CC1_contact_damage := $(CC1PSX44)
CFLAGS_contact_damage := -O2 -G 8 -ffunction-sections
CC1_ring_projectile_update := $(CC1PSX44)
CFLAGS_ring_projectile_update := -O2 -G 8

CC1_vehicle_effect := $(CC1PSX44)
CFLAGS_vehicle_effect := -O2 -G 8
CC1_moving_effect := $(CC1PSX44)
CFLAGS_moving_effect := -O2 -G 8
CC1_tracked_effect_position := $(CC1PSX44)
CFLAGS_tracked_effect_position := -O2 -G 8
CC1_jittered_effect_transform := $(CC1PSX44)
CFLAGS_jittered_effect_transform := -O2 -G 8
CC1_owner_effect_transform := $(CC1PSX44)
CFLAGS_owner_effect_transform := -O2 -G 8
CC1_entity_render := $(CC1PSX44)
CFLAGS_entity_render := -O2 -G 8 -ffunction-sections
CC1_doppler_pitch := $(CC1PSX44)
CFLAGS_doppler_pitch := -O2 -G 8
ASPSXFLAGS_doppler_pitch := -0

CC1_sound_bank := $(CC1PSX44)
CFLAGS_sound_bank := -O2 -G 8 -ffunction-sections
CC1_set_proportional_glyph_sprite := $(CC1PSX44)
CFLAGS_set_proportional_glyph_sprite := -O2 -G 8
CC1_grid_entity := $(CC1PSX44)
CFLAGS_grid_entity := -O2 -G 8 -ffunction-sections
ASPSXFLAGS_grid_entity := -0
CC1_get_battle_frame_number := $(CC1PSX44)
CFLAGS_get_battle_frame_number := -O2 -G 8
CC1_game_random := $(CC1PSX44)
CFLAGS_game_random := -O2 -G 8
CC1_battle_overlay := $(CC1PSX44)
CFLAGS_battle_overlay := -O2 -G 0
CC1_battle_messages := $(CC1PSX44)
CFLAGS_battle_messages := -O2 -G 8
CC1_text_lines := $(CC1PSX44)
CFLAGS_text_lines := -O2 -G 8
CC1_draw_centered_text_block := $(CC1PSX44)
CFLAGS_draw_centered_text_block := -O2 -G 8
ASPSXFLAGS_frame_sync := -0
CC1_frame_sync := $(CC1PSX44)
CFLAGS_frame_sync := -O2 -G 8 -ffunction-sections
CC1_terrain_background := $(CC1PSX44)
CFLAGS_terrain_background := -O2 -G 8 -mno-split-addresses
CC1_cd_audio := $(CC1PSX44)
CFLAGS_cd_audio := -O2 -G 8 -ffunction-sections
ASPSXFLAGS_cd_audio := -0
CC1_heap_allocation := $(CC1PSX44)
CFLAGS_heap_allocation := -O2 -G 8 -ffunction-sections
CC1_entity_storage := $(CC1PSX44)
CFLAGS_entity_storage := -O2 -G 8 -ffunction-sections
CC1_step_card_format := $(CC1PSX44)
CFLAGS_step_card_format := -O2 -G 8
CC1_collision_cells := $(CC1PSX44)
CFLAGS_collision_cells := -O2 -G 8 -ffunction-sections
CC1_card_state := $(CC1PSX44)
CFLAGS_card_state := -O2 -G 8 -ffunction-sections
CC1_map_polygon_centroid := $(CC1PSX44)
CFLAGS_map_polygon_centroid := -O2 -G 8
ASPSXFLAGS_map_polygon_centroid := -0
CC1_map_polygon := $(CC1PSX44)
CFLAGS_map_polygon := -O2 -G 8

CC1_map_shade := $(CC1PSX44)
CFLAGS_map_shade := -O2 -G 8 -fno-schedule-insns

CC1_tile_map := $(CC1PSX44)
CFLAGS_tile_map := -O2 -G 8 -ffunction-sections
CC1_player_menu := $(CC1PSX44)
CFLAGS_player_menu := -O2 -G 8 -ffunction-sections
CC1_heap_cursor := $(CC1PSX44)
CFLAGS_heap_cursor := -O2 -G 8 -ffunction-sections
CC1_measure_vehicle_wheel_part := $(CC1PSX44)
CFLAGS_measure_vehicle_wheel_part := -O2 -G 8 -fno-strength-reduce
CC1_update_bullet_flight := $(CC1PSX44)
CFLAGS_update_bullet_flight := -O2 -G 8 -mno-split-addresses
CC1_fire_tri_color_special := $(CC1PSX44)
CFLAGS_fire_tri_color_special := -O2 -G 8
CC1_initialize_textured_ribbon := $(CC1PSX44)
CFLAGS_initialize_textured_ribbon := -O2 -G 8
CC1_initialize_vehicle_transform_trigger := $(CC1PSX44)
CFLAGS_initialize_vehicle_transform_trigger := -O2 -G 8
CC1_direct_gpu_image := $(CC1PSX44)
CFLAGS_direct_gpu_image := -O2 -G 8 -mno-split-addresses -ffunction-sections
CC1_gpu_queue_sync := $(CC1PSX44)
CFLAGS_gpu_queue_sync := -O2 -G 8
CC1_guardchain_8005d1a8 := $(CC1PSX44)
CFLAGS_guardchain_8005d1a8 := -O2 -G 8
CC1_cd_int_to_pos := $(CC1PSX44)
CFLAGS_cd_int_to_pos := -O2 -G 8
# ======================================================================
# Stock SN 2.8.1 game compilation
# (PsyQ 4.4 cc1psx via $(CC1PSX44)); clean C + flags, no recipes.
# docs/BUILD.md. Tier: MATCH_SN28 in match_integrity.
# ======================================================================
CC1_find_map_ground_height := $(CC1PSX44)
CFLAGS_find_map_ground_height := -O2 -G 8
CC1_trace_navigation_segment := $(CC1PSX44)
CFLAGS_trace_navigation_segment := -O2 -G 8
CC1_reassign_remaining_actor_phases := $(CC1PSX44)
CFLAGS_reassign_remaining_actor_phases := -O2 -G 8
CC1_refresh_actor_path_after_relocation := $(CC1PSX44)
CFLAGS_refresh_actor_path_after_relocation := -O2 -G 8
CC1_actor_pickup_behavior := $(CC1PSX44)
CFLAGS_actor_pickup_behavior := -O2 -G 8
CC1_try_timed_roaming_path := $(CC1PSX44)
CFLAGS_try_timed_roaming_path := -O2 -G 8
CC1_has_nearby_actor_in_region := $(CC1PSX44)
CFLAGS_has_nearby_actor_in_region := -O2 -G 8
CC1_find_vehicle_model_part := $(CC1PSX44)
CFLAGS_find_vehicle_model_part := -O2 -G 8
CC1_update_burst_particle := $(CC1PSX44)
CFLAGS_update_burst_particle := -O2 -G 8
CC1_extinguish_vehicle_burn_effect := $(CC1PSX44)


CC1_actor_state_sequence := $(CC1PSX44)
CFLAGS_actor_state_sequence := -O2 -G 8
CC1_actor_state_timer := $(CC1PSX44)
CFLAGS_actor_state_timer := -O2 -G 8
CC1_actor_state_update := $(CC1PSX44)
CFLAGS_actor_state_update := -O2 -G 8
CC1_gpu_draw_area := $(CC1PSX44)
CFLAGS_gpu_draw_area := -O2 -G 0 -mno-split-addresses
CC1_gpupkt_80058bd8 := tools/psyq_cc1 4.3
CFLAGS_gpupkt_80058bd8 := -O2 -G 8

CC1_gpupkt2_8005afec := $(CC1PSX44)
CFLAGS_gpupkt2_8005afec := -O2 -G 8

CC1_timer_reset := $(CC1PSX44)
CFLAGS_timer_reset := -O2 -G 8 -ffunction-sections
CC1_point_distance := $(CC1PSX44)
CFLAGS_point_distance := -O2 -G 8
CC1_approximate_distance2d := $(CC1PSX44)
CFLAGS_approximate_distance2d := -O2 -G 8

CC1_equal_password_button_sequences := $(CC1PSX44)
CFLAGS_equal_password_button_sequences := -O2 -G 8
CFLAGS_extinguish_vehicle_burn_effect := -O2 -G 8
CC1_compute_part_model_bounds := $(CC1PSX44)
CFLAGS_compute_part_model_bounds := -O2 -G 8
CC1_func_80057750 := $(CC1PSX44)
CFLAGS_func_80057750 := -O2 -G 8 -mno-split-addresses

CC1_insert_unique_entity := $(CC1PSX44)
CFLAGS_insert_unique_entity := -O2 -G 8
CC1_clear_linked_pickup_list := $(CC1PSX44)
CFLAGS_clear_linked_pickup_list := -O2 -G 8
CC1_update_pickup_respawn := $(CC1PSX44)
CFLAGS_update_pickup_respawn := -O2 -G 8
CC1_apply_missile_vehicle_impact := $(CC1PSX44)
CFLAGS_apply_missile_vehicle_impact := -O2 -G 8
CC1_prepare_weapon_aim_target := $(CC1PSX44)
CFLAGS_prepare_weapon_aim_target := -O2 -G 8
CC1_step_selected_weapon_slot := $(CC1PSX44)
CFLAGS_step_selected_weapon_slot := -O2 -G 8
CC1_is_detonable_weapon_selected := $(CC1PSX44)
CFLAGS_is_detonable_weapon_selected := -O2 -G 8
CC1_find_reusable_ribbon_slot := $(CC1PSX44)
CFLAGS_find_reusable_ribbon_slot := -O2 -G 8
CC1_find_ribbon_for_vehicle := $(CC1PSX44)
CFLAGS_find_ribbon_for_vehicle := -O2 -G 8
CC1_run_battle_pause_menu := $(CC1PSX44)
CFLAGS_run_battle_pause_menu := -O2 -G 8
CC1_set_player_rumble_enabled := $(CC1PSX44)
CFLAGS_set_player_rumble_enabled := -O2 -G 8
CC1_initialize_controller_motors := $(CC1PSX44)
CFLAGS_initialize_controller_motors := -O2 -G 8
CC1_reset_controller_motors := $(CC1PSX44)
CFLAGS_reset_controller_motors := -O2 -G 8
CC1_set_sample_voices_to_minimum_volume := $(CC1PSX44)
CFLAGS_set_sample_voices_to_minimum_volume := -O2 -G 8
CC1_choose_regular_campaign_driver := $(CC1PSX44)
CFLAGS_choose_regular_campaign_driver := -O2 -G 8
CC1_spawn_campaign_roster := $(CC1PSX44)
CFLAGS_spawn_campaign_roster := -O2 -G 8
CC1_update_battle_round_outcome := $(CC1PSX44)
CFLAGS_update_battle_round_outcome := -O2 -G 8
CC1_schedule_link_error_exit := $(CC1PSX44)
CFLAGS_schedule_link_error_exit := -O2 -G 8
CC1_count_vehicles_outside_viewport := $(CC1PSX44)
CFLAGS_count_vehicles_outside_viewport := -O2 -G 8
CC1_announce_player_match_loss := $(CC1PSX44)
CFLAGS_announce_player_match_loss := -O2 -G 8
CC1_vehicle_roster_lookup := $(CC1PSX44)
CFLAGS_vehicle_roster_lookup := -O2 -G 8
CC1_link_port := $(CC1PSX44)
CFLAGS_link_port := -O2 -G 8
CC1_matches_encoded_cheat := $(CC1PSX44)
CFLAGS_matches_encoded_cheat := -O2 -G 8
CC1_activate_password_cheat := $(CC1PSX44)
CFLAGS_activate_password_cheat := -O2 -G 8
CC1_is_reserved_cheat_password := $(CC1PSX44)
CFLAGS_is_reserved_cheat_password := -O2 -G 8
CC1_prepare_world_image_pack := $(CC1PSX44)
CFLAGS_prepare_world_image_pack := -O2 -G 8
CC1_prepare_car_asset := $(CC1PSX44)
CFLAGS_prepare_car_asset := -O2 -G 8
CC1_link_or_merge_free_block := $(CC1PSX44)
CFLAGS_link_or_merge_free_block := -O2 -G 8
CC1_entity_list_contains_header := $(CC1PSX44)
CFLAGS_entity_list_contains_header := -O2 -G 8
CC1_handle_vehicle_pickup_contact := $(CC1PSX44)
CFLAGS_handle_vehicle_pickup_contact := -O2 -G 8
CC1_apply_map_strip_contact := $(CC1PSX44)
CFLAGS_apply_map_strip_contact := -O2 -G 8
CC1_reset_main_menu_link_state := $(CC1PSX44)
CFLAGS_reset_main_menu_link_state := -O2 -G 8
CC1_get_local_player_choice_limit := $(CC1PSX44)
CFLAGS_get_local_player_choice_limit := -O2 -G 8
CC1_update_player_count_choice := $(CC1PSX44)
CFLAGS_update_player_count_choice := -O2 -G 8
CC1_update_menu_link_choice := $(CC1PSX44)
CFLAGS_update_menu_link_choice := -O2 -G 8
CC1_can_choose_cpu_ally := $(CC1PSX44)
CFLAGS_can_choose_cpu_ally := -O2 -G 8
CC1_set_menu_display_position := $(CC1PSX44)
CFLAGS_set_menu_display_position := -O2 -G 8

# pin-strip conversions (REAL PsyQ 4.4 compiler; pins removed)
CC1_trace_map_ground_height := $(CC1PSX44)
CFLAGS_trace_map_ground_height := -O2 -G 8
CC1_initialize_wheel_trail_quad := $(CC1PSX44)
CFLAGS_initialize_wheel_trail_quad := -O2 -G 8
# jtbl conversion: C owns its switch table via the .rodata subsegment @0x787C4
CC1_initialize_delayed_callback := $(CC1PSX44)
CFLAGS_initialize_delayed_callback := -O2 -G 8
CC1_update_delayed_callback := $(CC1PSX44)
CFLAGS_update_delayed_callback := -O2 -G 8

# maspsx dialect-gating fix conversion
CC1_reset_controller_input_slots := $(CC1PSX44)
CFLAGS_reset_controller_input_slots := -O2 -G 8
# lw-carrier dialect-fix conversions
CC1_func_8006169C := $(CC1PSX44)
CFLAGS_func_8006169C := -O2 -G 8
CC1_func_80065C54 := $(CC1PSX44)
CFLAGS_func_80065C54 := -O2 -G 8

# per-TU flag-matrix conversions (five -G 0 + one -fno-schedule-insns2)
CC1_menu_lines := $(CC1PSX44)
CFLAGS_menu_lines := -O2 -G 8
CC1_player_count_menu := $(CC1PSX44)
CFLAGS_player_count_menu := -O2 -G 0
CC1_tracked_sound := $(CC1PSX44)
CFLAGS_tracked_sound := -O2 -G 0
ASPSXFLAGS_tracked_sound := -0
CC1_gouraud_quad := $(CC1PSX44)
CFLAGS_gouraud_quad := -O2 -G 0
CC1_flat_quad := $(CC1PSX44)
CFLAGS_flat_quad := -O2 -G 0
CC1_textured_quad := $(CC1PSX44)
CFLAGS_textured_quad := -O2 -G 8
CC1_motion_step := $(CC1PSX44)
CFLAGS_motion_step := -O2 -G 8
CC1_actor_owner := $(CC1PSX44)
CFLAGS_actor_owner := -O2 -G 8
CC1_start_disc_file_read := $(CC1PSX44)
CFLAGS_start_disc_file_read := -O2 -G 0
CC1_apply_vehicle_transform_trigger := $(CC1PSX44)
CFLAGS_apply_vehicle_transform_trigger := -O2 -G 0
CC1_battle_settings := $(CC1PSX44)
CFLAGS_battle_settings := -O2 -G 8
ASPSXFLAGS_battle_settings := -0
CC1_request_battle_exit := $(CC1PSX44)
CFLAGS_request_battle_exit := -O2 -G 0
CC1_spawn_initial_battle_roster := $(CC1PSX44)
CFLAGS_spawn_initial_battle_roster := -O2 -G 0
CC1_count_battle_opponents := $(CC1PSX44)
CFLAGS_count_battle_opponents := -O2 -G 0
CC1_write_invalid_card_signature := $(CC1PSX44)
CFLAGS_write_invalid_card_signature := -O2 -G 0
CC1_poll_format_card_backup_header := $(CC1PSX44)
CFLAGS_poll_format_card_backup_header := -O2 -G 0
CC1_poll_format_card_header := $(CC1PSX44)
CFLAGS_poll_format_card_header := -O2 -G 0
CC1_spawn_elimination_roster := $(CC1PSX44)
CFLAGS_spawn_elimination_roster := -O2 -G 8
CC1_draw_cpu_ally_choice := $(CC1PSX44)
CFLAGS_draw_cpu_ally_choice := -O2 -G 0
CC1_draw_pool_lives_choice := $(CC1PSX44)
CFLAGS_draw_pool_lives_choice := -O2 -G 0
CC1_draw_cpu_selection_rule := $(CC1PSX44)
CFLAGS_draw_cpu_selection_rule := -O2 -G 0
CC1_draw_menu_link_choice := $(CC1PSX44)
CFLAGS_draw_menu_link_choice := -O2 -G 0
CC1_draw_deathmatch_world_rule := $(CC1PSX44)
CFLAGS_draw_deathmatch_world_rule := -O2 -G 0
CC1_draw_match_end_mode := $(CC1PSX44)
CFLAGS_draw_match_end_mode := -O2 -G 0
CC1_draw_difficulty_choice := $(CC1PSX44)
CFLAGS_draw_difficulty_choice := -O2 -G 0
CC1_draw_dither_choice := $(CC1PSX44)
CFLAGS_draw_dither_choice := -O2 -G 0
CC1_draw_in_game_menu_choice := $(CC1PSX44)
CFLAGS_draw_in_game_menu_choice := -O2 -G 0
CC1_draw_skip_frames_choice := $(CC1PSX44)
CFLAGS_draw_skip_frames_choice := -O2 -G 0
CC1_draw_game_type_choice := $(CC1PSX44)
CFLAGS_draw_game_type_choice := -O2 -G 0
CC1_vehicle_damage := $(CC1PSX44)
CFLAGS_vehicle_damage := -O2 -G 8
CC1_consider_damage_source_as_target := $(CC1PSX44)
CFLAGS_consider_damage_source_as_target := -O2 -G 0
CC1_scale_throttle_to_probe_hit := $(CC1PSX44)
CFLAGS_scale_throttle_to_probe_hit := -O2 -G 8
ASPSXFLAGS_scale_throttle_to_probe_hit := -0
ASPSXFLAGS_actor_pickup_path := -0
CC1_actor_pickup_path := $(CC1PSX44)
CFLAGS_actor_pickup_path := -O2 -G 8
CC1_draw_animated_effect := $(CC1PSX44)
CFLAGS_draw_animated_effect := -O2 -G 8
CC1_poll_disc_file_read := $(CC1PSX44)
CFLAGS_poll_disc_file_read := -O2 -G 0
CC1_find_tracked_sound_in_range := $(CC1PSX44)
CFLAGS_find_tracked_sound_in_range := -O2 -G 8
CC1_find_save_slot := $(CC1PSX44)
CFLAGS_find_save_slot := -O2 -G 8
CC1_card_glyphs := $(CC1PSX44)
CFLAGS_card_glyphs := -O2 -G 8

CC1_card_timeout := $(CC1PSX44)
CFLAGS_card_timeout := -O2 -G 8

CC1_card_status_text := $(CC1PSX44)
CFLAGS_card_status_text := -O2 -G 8 -ffunction-sections

CC1_card_menu := $(CC1PSX44)
CFLAGS_card_menu := -O2 -G 8 -ffunction-sections
CC1_adjust_menu_screen_position := $(CC1PSX44)
CFLAGS_adjust_menu_screen_position := -O2 -G 0
CC1_update_sound_volume_choice := $(CC1PSX44)
CFLAGS_update_sound_volume_choice := -O2 -G 0
CC1_func_80059BCC := $(CC1PSX44)
CFLAGS_func_80059BCC := -O2 -G 8 -mno-split-addresses
CC1_func_80060010 := $(CC1PSX44)
CFLAGS_func_80060010 := -O2 -G 8 -mno-split-addresses
CC1_func_8005FEC8 := $(CC1PSX44)
CFLAGS_func_8005FEC8 := -O2 -G 8 -mno-split-addresses -funroll-loops -funroll-max=100 -mdebugc
CC1_count_frame_vblank := $(CC1PSX44)
CFLAGS_count_frame_vblank := -O2 -G 0
# jtbl conversion #2 (rodata subsegment @0x79CA0)
CC1_func_80063F14 := $(CC1PSX44)
CFLAGS_func_80063F14 := -O2 -G 8 -mno-split-addresses

# Plain-C conversions verified with the PsyQ reference assembler.
CC1_remove_vector_projection32 := $(CC1PSX44)
CFLAGS_remove_vector_projection32 := -O2 -G 8
CC1_right_overturned_vehicle := $(CC1PSX44)
CFLAGS_right_overturned_vehicle := -O2 -G 8
CC1_update_sprite_effect := $(CC1PSX44)
CFLAGS_update_sprite_effect := -O2 -G 8
CC1_initialize_flame_emitter := $(CC1PSX44)
CFLAGS_initialize_flame_emitter := -O2 -G 8
CC1_update_flame_emitter := $(CC1PSX44)
CFLAGS_update_flame_emitter := -O2 -G 8
CC1_destroy_projectile_from_definition := $(CC1PSX44)
CFLAGS_destroy_projectile_from_definition := -O2 -G 8
CC1_fire_freeze_flame_special := $(CC1PSX44)
CFLAGS_fire_freeze_flame_special := -O2 -G 8
CC1_cycle_selected_weapon := $(CC1PSX44)
CFLAGS_cycle_selected_weapon := -O2 -G 8
CC1_start_stereo_sample_at_default_pitch := $(CC1PSX44)
CC1_silence_sample_voices := $(CC1PSX44)
CFLAGS_silence_sample_voices := -O2 -G 8
CC1_generate_campaign_password := $(CC1PSX44)
CFLAGS_generate_campaign_password := -O2 -G 8
CC1_upload_tim_image := $(CC1PSX44)
CFLAGS_upload_tim_image := -O2 -G 8
CC1_right_align_game_text := $(CC1PSX44)
CFLAGS_right_align_game_text := -O2 -G 8
CC1_center_game_text := $(CC1PSX44)
CFLAGS_center_game_text := -O2 -G 8
CC1_measure_game_text := $(CC1PSX44)
CFLAGS_measure_game_text := -O2 -G 8
CC1_record_projectile_vehicle_contact := $(CC1PSX44)
CFLAGS_record_projectile_vehicle_contact := -O2 -G 8
CC1_draw_sprite_effect := $(CC1PSX44)
CFLAGS_draw_sprite_effect := -O2 -G 8
CC1_spawn_burst_and_triangle_effects := $(CC1PSX44)
CFLAGS_spawn_burst_and_triangle_effects := -O2 -G 0
CC1_compute_vehicle_forward_effect_step := $(CC1PSX44)
CFLAGS_compute_vehicle_forward_effect_step := -O2 -G 8
CC1_update_vehicle_camera_basis := $(CC1PSX44)
CFLAGS_update_vehicle_camera_basis := -O2 -G 0
CC1_draw_sound_volume_bar := $(CC1PSX44)
CFLAGS_draw_sound_volume_bar := -O2 -G 0
CC1_draw_music_volume_bar := $(CC1PSX44)
CFLAGS_draw_music_volume_bar := -O2 -G 0
CC1_poll_8005f76c := $(CC1PSX44)
CFLAGS_poll_8005f76c := -O2 -G 8
CC1_can_pool_tournament_lives := $(CC1PSX44)
CFLAGS_can_pool_tournament_lives := -O2 -G 0

CC1_clamp_local_player_settings := $(CC1PSX44)
CFLAGS_clamp_local_player_settings := -O2 -G 8

CC1_skip_unavailable_menu_vehicle := $(CC1PSX44)
CFLAGS_skip_unavailable_menu_vehicle := -O2 -G 8 -fforce-addr

# Assemble the compiler output directly with Sony ASPSX for this translation unit.
CC1_byte_getter_8005d16c := $(CC1PSX44)
CFLAGS_byte_getter_8005d16c := -O2 -G 8
CC1_func_8005F31C := $(CC1PSX44)
CFLAGS_func_8005F31C := -O2 -G 8 -mno-split-addresses
CC1_func_8005FC20 := $(CC1PSX44)
CFLAGS_func_8005FC20 := -O2 -G 8 -mno-split-addresses
CC1_serial_device_io := $(CC1PSX44)
CFLAGS_serial_device_io := -O2 -G 0
CC1_serial_receive := $(CC1PSX44)
CFLAGS_serial_receive := -O2 -G 0 -mno-split-addresses
CC1_serial_transmit := $(CC1PSX44)
CFLAGS_serial_transmit := -O2 -G 0 -mno-split-addresses
CC1_serial_transmit_irq := tools/psyq_cc1 4.3
CFLAGS_serial_transmit_irq := -O2 -G 0
CC1_collect_weapon_ammo := $(CC1PSX44)
CFLAGS_collect_weapon_ammo := -O2 -G 8
CC1_remove_vector_projection := $(CC1PSX44)
CFLAGS_remove_vector_projection := -O2 -G 8
CC1_textured_quad_effect := $(CC1PSX44)
CFLAGS_textured_quad_effect := -O2 -G 8
CC1_moving_map_sprite := $(CC1PSX44)
CFLAGS_moving_map_sprite := -O2 -G 8
CC1_moving_map_sprite_frame := $(CC1PSX44)
CFLAGS_moving_map_sprite_frame := -O2 -G 8
ASPSXFLAGS_moving_map_sprite_frame := -0
CC1_spawn_grid_destruction_burst := $(CC1PSX44)
CFLAGS_spawn_grid_destruction_burst := -O2 -G 8 -mno-split-addresses
CC1_dispatch_entity_collision := $(CC1PSX44)
CFLAGS_dispatch_entity_collision := -O2 -G 8
CC1_find_entity_map_tile := $(CC1PSX44)
CFLAGS_find_entity_map_tile := -O2 -G 8
CC1_falling_map_sprite := $(CC1PSX44)
CFLAGS_falling_map_sprite := -O2 -G 8
CC1_vehicle_spawn_callbacks := $(CC1PSX44)
CFLAGS_vehicle_spawn_callbacks := -O2 -G 0 -ffunction-sections
CC1_vehicle_contact_acceleration := $(CC1PSX44)
CFLAGS_vehicle_contact_acceleration := -O2 -G 8
CC1_contact_impulse := $(CC1PSX44)
CFLAGS_contact_impulse := -O2 -G 8
CC1_controller_preset := $(CC1PSX44)
CFLAGS_controller_preset := -O2 -G 8
CC1_pad_acknowledgment := $(CC1PSX44)
CFLAGS_pad_acknowledgment := -O2 -G 0
CC1_pad_port_reset := tools/psyq_cc1 4.3
CFLAGS_pad_port_reset := -O2 -G 8
CC1_pad_alignment := tools/psyq_cc1 4.3
CFLAGS_pad_alignment := -O2 -G 8
CC1_check_pad_vsync := tools/psyq_cc1 4.3
CFLAGS_check_pad_vsync := -O2 -G 8
CC1_link_timeout := $(CC1PSX44)
CFLAGS_link_timeout := -O2 -G 8
CC1_normalize_vec32_to16 := $(CC1PSX44)
CFLAGS_normalize_vec32_to16 := -O2 -G 8
ASPSXFLAGS_normalize_vec32_to16 := -0
CC1_normalize_vec32_to16_with_q12_length := $(CC1PSX44)
CFLAGS_normalize_vec32_to16_with_q12_length := -O2 -G 8
ASPSXFLAGS_normalize_vec32_to16_with_q12_length := -0
CC1_schedule_actor_turbo := $(CC1PSX44)
CFLAGS_schedule_actor_turbo := -O2 -G 8
ASPSXFLAGS_schedule_actor_turbo := -0
CC1_choose_eligible_actor_owner := $(CC1PSX44)
CFLAGS_choose_eligible_actor_owner := -O2 -G 8
ASPSXFLAGS_choose_eligible_actor_owner := -0
CC1_longitudinal_wheel_slip_fraction := $(CC1PSX44)
CFLAGS_longitudinal_wheel_slip_fraction := -O2 -G 8
ASPSXFLAGS_longitudinal_wheel_slip_fraction := -0
CC1_actor_speed_controls := $(CC1PSX44)
CFLAGS_actor_speed_controls := -O2 -G 8
ASPSXFLAGS_actor_speed_controls := -0
CC1_update_vehicle_damage_appearance := $(CC1PSX44)
CFLAGS_update_vehicle_damage_appearance := -O2 -G 8
ASPSXFLAGS_update_vehicle_damage_appearance := -0
CC1_ramp_large_controller_motor := $(CC1PSX44)
CFLAGS_ramp_large_controller_motor := -O2 -G 8
ASPSXFLAGS_ramp_large_controller_motor := -0
CC1_set_fixed_glyph_sprite := $(CC1PSX44)
CFLAGS_set_fixed_glyph_sprite := -O2 -G 8
ASPSXFLAGS_set_fixed_glyph_sprite := -0
CC1_wheel_slip_fraction := $(CC1PSX44)
CFLAGS_wheel_slip_fraction := -O2 -G 8
ASPSXFLAGS_wheel_slip_fraction := -0
CC1_update_patriot_missile := $(CC1PSX44)
CFLAGS_update_patriot_missile := -O2 -G 8
ASPSXFLAGS_update_patriot_missile := -0
CC1_restore_map_strip_tint := $(CC1PSX44)
CFLAGS_restore_map_strip_tint := -O2 -G 8 -mno-split-addresses
CC1_destroy_rotating_quad := $(CC1PSX44)
CFLAGS_destroy_rotating_quad := -O2 -G 8 -mno-split-addresses
VENDOR_AS_STEMS := player_menu map_polygon_centroid card_menu draw_centered_text_block spawn_campaign_roster frame_sync scale_throttle_to_probe_hit actor_pickup_path restore_map_strip_tint destroy_rotating_quad entity_render update_patriot_missile set_fixed_glyph_sprite wheel_slip_fraction actor_speed_controls update_vehicle_damage_appearance ramp_large_controller_motor schedule_actor_turbo choose_eligible_actor_owner longitudinal_wheel_slip_fraction normalize_vec32_to16 normalize_vec32_to16_with_q12_length link_wait_within_timeout set_link_role check_pad_vsync memchr_8005663c toupper_800565cc tolower_80056600 func_8005686C psyq_memmove lookup_entity_collision_handler func_8005FC20 func_8005F31C skip_unavailable_menu_vehicle update_textured_quad_phase resolve_vehicle_contact_collisions fire_sweet_tooth_special
VENDOR_AS_STEMS += pad_mtap_send pad_mtap_fail_auto navigation_target_search navigation_roaming_search navigation_pickup_search controller_packet_decode
CC1_navigation_target_search := $(CC1PSX44)
CFLAGS_navigation_target_search := -O2 -G 8
CC1_navigation_roaming_search := $(CC1PSX44)
CFLAGS_navigation_roaming_search := -O2 -G 8
CC1_navigation_pickup_search := $(CC1PSX44)
CFLAGS_navigation_pickup_search := -O2 -G 8
CC1_controller_packet_decode := $(CC1PSX44)
CFLAGS_controller_packet_decode := -O2 -G 8
CC1_pad_mtap_send := $(CC1PSX41)
CFLAGS_pad_mtap_send := -O2 -G 0 -fpic -fno-cse-skip-blocks
VENDOR_AS_STEMS += func_8005769C map_shade pad_enable_com pad_recv_at_load_info pad_recv_at_load_act pad_sio_rw func_8005FEC8 func_80060508 gpu_timeout draw_environment_packets
VENDOR_AS_STEMS += func_8005F5D8 func_80056CD0 traveling_quad negcall_8005d6f4 negcall_8005d714 gpusend_8005ee8c spu_delay direct_gpu_image gpu_queue_sync spu_key_status navigation_region map_sprite particle_draw particle_update sprite_effect vehicle_effect moving_effect serial_device_io serial_receive serial_transmit serial_transmit_irq battle_overlay collect_weapon_ammo initialize_vehicle_transform_trigger remove_vector_projection spawn_grid_destruction_burst dispatch_entity_collision find_entity_map_tile textured_quad_effect moving_map_sprite moving_map_sprite_frame falling_map_sprite vehicle_spawn_callbacks vehicle_contact_acceleration contact_impulse controller_preset pad_alignment pad_acknowledgment battle_messages text_lines dma_interrupt quaternion_matrix contact_points draw_otag_env put_draw_env clear_otag clear_otag_r update_bullet_flight resolve_projectile_impact set_map_sprite_frame set_falling_map_sprite_frame
CC1_navigation_region := $(CC1PSX44)
CFLAGS_navigation_region := -O2 -G 8
CC1_map_sprite := $(CC1PSX44)
CFLAGS_map_sprite := -O2 -G 8
CC1_set_map_sprite_frame := $(CC1PSX44)
CFLAGS_set_map_sprite_frame := -O2 -G 8 -mno-split-addresses
CC1_set_falling_map_sprite_frame := $(CC1PSX44)
CFLAGS_set_falling_map_sprite_frame := -O2 -G 8 -mno-split-addresses
CC1_level_preview_lighting := $(CC1PSX44)
CFLAGS_level_preview_lighting := -O2 -G 8
VENDOR_AS_STEMS += level_preview_lighting

CC1_draw_level_preview := $(CC1PSX44)
CFLAGS_draw_level_preview := -O2 -G 8
CC1_upload_next_texture_frame := $(CC1PSX44)
CFLAGS_upload_next_texture_frame := -O2 -G 8
CC1_vehicle_weapons := $(CC1PSX44)
CFLAGS_vehicle_weapons := -O2 -G 0
CC1_fire_selected_weapon := $(CC1PSX44)
CFLAGS_fire_selected_weapon := -O2 -G 0
VENDOR_AS_STEMS += menu_image card_title_decode card_title_character vehicle_weapons fire_selected_weapon update_pickup_respawn clear_linked_pickup_list

CC1_segment_intersection := $(CC1PSX44)
CFLAGS_segment_intersection := -O2 -G 8
ASPSXFLAGS_segment_intersection := -0
VENDOR_AS_STEMS += segment_intersection
CC1_intersect_segments_excluding_second_end := $(CC1PSX44)
CFLAGS_intersect_segments_excluding_second_end := -O2 -G 8
VENDOR_AS_STEMS += intersect_segments_excluding_second_end

CC1_navigation_bindings := $(CC1PSX44)
CFLAGS_navigation_bindings := -O2 -G 8 -ffunction-sections
VENDOR_AS_STEMS += navigation_bindings

CC1_pivot_axis := $(CC1PSX44)
CFLAGS_pivot_axis := -O2 -G 8
VENDOR_AS_STEMS += pivot_axis

CC1_menu_bar := $(CC1PSX44)
CFLAGS_menu_bar := -O2 -G 8 -fno-cse-skip-blocks
VENDOR_AS_STEMS += grid_entity vehicle_drill contact_point_collision projectile_shadow bullet_flight bullet_init ribbon_path burst_particle radial_burst rotating_quad_update projectile_trail_sample textured_ribbon projectile_trail projectile_fan homing_projectile steering_projectile traveling_quad_update ring_contact_damage ground_contact_impulse nearest_spawn ground_area_effect_update initialize_collision_corner moving_area_effect_update entity_pair_collision contact_damage animated_effect_update ring_projectile_update stop_all_sample_voices stop_sample_voice find_tracked_sound_in_range doppler_pitch menu_bar upload_next_texture_frame draw_level_preview sound_bank level_preview_asset menu_options cpu_car_count_menu match_end_limit_menu disc_file_read loading_progress controller_poll controller_bindings menu_grid menu_lines player_count_menu tracked_sound gouraud_quad flat_quad textured_quad motion_step spu_transfer_address actor_owner actor_path_to_node actor_roaming_path
CC1_battle_link_settings := $(CC1PSX44)
CFLAGS_battle_link_settings := -O2 -G 8
VENDOR_AS_STEMS += battle_link_settings projectile_init actor_action_select vehicle_contact_setup vehicle_wheel_update ring_projectile_draw pickup_draw navigation_slot_intersection falling_map_sprite_draw moving_map_sprite_draw flat_map_primitive_draw gouraud_map_primitive_draw terrain_gouraud_draw model_gouraud_draw model_part_textured_draw flat_map_quad_subdivide gouraud_map_quad_subdivide
CC1_flat_map_quad_subdivide := $(CC1PSX44)
CFLAGS_flat_map_quad_subdivide := -O2 -G 8
CC1_gouraud_map_quad_subdivide := $(CC1PSX44)
CFLAGS_gouraud_map_quad_subdivide := -O2 -G 8
CC1_terrain_gouraud_draw := $(CC1PSX44)
CFLAGS_terrain_gouraud_draw := -O2 -G 8
ASPSXFLAGS_terrain_gouraud_draw := -0
CC1_model_gouraud_draw := $(CC1PSX44)
CFLAGS_model_gouraud_draw := -O2 -G 8
ASPSXFLAGS_model_gouraud_draw := -0
CC1_model_part_textured_draw := $(CC1PSX44)
CFLAGS_model_part_textured_draw := -O2 -G 8
ASPSXFLAGS_model_part_textured_draw := -0
CC1_flat_map_primitive_draw := $(CC1PSX44)
CFLAGS_flat_map_primitive_draw := -O2 -G 8
ASPSXFLAGS_flat_map_primitive_draw := -0
CC1_gouraud_map_primitive_draw := $(CC1PSX44)
CFLAGS_gouraud_map_primitive_draw := -O2 -G 8
ASPSXFLAGS_gouraud_map_primitive_draw := -0
CC1_navigation_slot_intersection := $(CC1PSX44)
CFLAGS_navigation_slot_intersection := -O2 -G 8
ASPSXFLAGS_navigation_slot_intersection := -0
CC1_falling_map_sprite_draw := $(CC1PSX44)
CFLAGS_falling_map_sprite_draw := -O2 -G 8
ASPSXFLAGS_falling_map_sprite_draw := -0
CC1_moving_map_sprite_draw := $(CC1PSX44)
CFLAGS_moving_map_sprite_draw := -O2 -G 8
ASPSXFLAGS_moving_map_sprite_draw := -0
CC1_ring_projectile_draw := $(CC1PSX44)
CFLAGS_ring_projectile_draw := -O2 -G 8
ASPSXFLAGS_ring_projectile_draw := -0
CC1_pickup_draw := $(CC1PSX44)
CFLAGS_pickup_draw := -O2 -G 8
ASPSXFLAGS_pickup_draw := -0
CC1_vehicle_wheel_update := $(CC1PSX44)
CFLAGS_vehicle_wheel_update := -O2 -G 8
ASPSXFLAGS_vehicle_wheel_update := -0
CC1_vehicle_contact_setup := $(CC1PSX44)
CFLAGS_vehicle_contact_setup := -O2 -G 8
ASPSXFLAGS_vehicle_contact_setup := -0
CC1_actor_action_select := $(CC1PSX44)
CFLAGS_actor_action_select := -O2 -G 8
ASPSXFLAGS_actor_action_select := -0
CC1_actor_behavior_path := $(CC1PSX44)
CFLAGS_actor_behavior_path := -O2 -G 8
CC1_campaign_round := $(CC1PSX44)
CFLAGS_campaign_round := -O2 -G 8
ASPSXFLAGS_campaign_round := -0
CC1_elimination_round := $(CC1PSX44)
CFLAGS_elimination_round := -O2 -G 8
ASPSXFLAGS_elimination_round := -0

CC1_battle_round_reset := $(CC1PSX44)
CFLAGS_battle_round_reset := -O2 -G 0
CC1_movie_relocations := $(CC1PSX44)
CFLAGS_movie_relocations := -O2 -G 8
CC1_password_buttons := $(CC1PSX44)
CFLAGS_password_buttons := -O2 -G 8
ASPSXFLAGS_password_buttons := -0
VENDOR_AS_STEMS += campaign_round elimination_round password_buttons movie_relocations heap_allocation battle_round_reset choose_regular_campaign_driver vehicle_damage consider_damage_source_as_target actor_behavior_path
CC1_find_navigation_cell := $(CC1PSX44)
CFLAGS_find_navigation_cell := -O2 -G 8
VENDOR_AS_STEMS += find_navigation_cell
VENDOR_AS_STEMS += set_wheel_trail_edge set_wheel_trail_start_edge set_wheel_trail_end_edge
CC1_set_wheel_trail_edge := $(CC1PSX44)
CFLAGS_set_wheel_trail_edge := -O2 -G 8
CC1_set_wheel_trail_start_edge := $(CC1PSX44)
CFLAGS_set_wheel_trail_start_edge := -O2 -G 8
CC1_set_wheel_trail_end_edge := $(CC1PSX44)
CFLAGS_set_wheel_trail_end_edge := -O2 -G 8
VENDOR_AS_STEMS += draw_grid_entity
CC1_draw_grid_entity := $(CC1PSX44)
CFLAGS_draw_grid_entity := -O2 -G 8
CC1_rotation_columns := $(CC1PSX44)
CFLAGS_rotation_columns := -O2 -G 8
ASPSXFLAGS_rotation_columns := -0
VENDOR_AS_STEMS += rotation_columns
CC1_battle_setup := $(CC1PSX44)
CFLAGS_battle_setup := -O2 -G 8
ASPSXFLAGS_battle_setup := -0
VENDOR_AS_STEMS += battle_setup
CC1_vehicle_respawn := $(CC1PSX44)
CFLAGS_vehicle_respawn := -O2 -G 8
ASPSXFLAGS_vehicle_respawn := -0
VENDOR_AS_STEMS += vehicle_respawn
CC1_drill_contact := $(CC1PSX44)
CFLAGS_drill_contact := -O2 -G 8
ASPSXFLAGS_drill_contact := -0
VENDOR_AS_STEMS += drill_contact

CC1_vehicle_entity_init := $(CC1PSX44)
CFLAGS_vehicle_entity_init := -O2 -G 8
ASPSXFLAGS_vehicle_entity_init := -0
VENDOR_AS_STEMS += vehicle_entity_init
CC1_vehicle_spawn := $(CC1PSX44)
CFLAGS_vehicle_spawn := -O2 -G 8
ASPSXFLAGS_vehicle_spawn := -0
VENDOR_AS_STEMS += vehicle_spawn
CC1_vehicle_contact_update := $(CC1PSX44)
CFLAGS_vehicle_contact_update := -O2 -G 8
ASPSXFLAGS_vehicle_contact_update := -0
VENDOR_AS_STEMS += vehicle_contact_update
CC1_vehicle_contact_springs := $(CC1PSX44)
CFLAGS_vehicle_contact_springs := -O2 -G 8
ASPSXFLAGS_vehicle_contact_springs := -0
VENDOR_AS_STEMS += vehicle_contact_springs battle_settings

CC1_vehicle_drive_update := $(CC1PSX44)
CFLAGS_vehicle_drive_update := -O2 -G 8
VENDOR_AS_STEMS += vehicle_drive_update

CC1_vehicle_contact_recovery := $(CC1PSX44)
CFLAGS_vehicle_contact_recovery := -O2 -G 8
ASPSXFLAGS_vehicle_contact_recovery := -0
VENDOR_AS_STEMS += vehicle_contact_recovery
CC1_contact_friction := $(CC1PSX44)
CFLAGS_contact_friction := -O2 -G 8
ASPSXFLAGS_contact_friction := -0
VENDOR_AS_STEMS += contact_friction
CC1_map_strip_init := $(CC1PSX44)
CFLAGS_map_strip_init := -O2 -G 8
ASPSXFLAGS_map_strip_init := -0
VENDOR_AS_STEMS += map_strip_init
CC1_strip_subdivision := $(CC1PSX44)
CFLAGS_strip_subdivision := -O2 -G 8 -ffunction-sections
ASPSXFLAGS_strip_subdivision := -0
VENDOR_AS_STEMS += structinit_800573dc ptrget_800605f0
VENDOR_AS_STEMS += strip_subdivision
VENDOR_AS_STEMS += append_wheel_trail cd_audio vehicle_frame model_debris actor_navigation_update
CC1_car_texture_relocation := $(CC1PSX44)
CFLAGS_car_texture_relocation := -O2 -G 8
ASPSXFLAGS_car_texture_relocation := -0
VENDOR_AS_STEMS += car_texture_relocation
CC1_weapon_impulse_thresholds := $(CC1PSX44)
CFLAGS_weapon_impulse_thresholds := -O2 -G 8
ASPSXFLAGS_weapon_impulse_thresholds := -0
VENDOR_AS_STEMS += weapon_impulse_thresholds
CC1_terrain_loader := $(CC1PSX44)
CFLAGS_terrain_loader := -O2 -G 8
VENDOR_AS_STEMS += terrain_loader
CC1_map_segment_projection := $(CC1PSX44)
CFLAGS_map_segment_projection := -O2 -G 8
ASPSXFLAGS_map_segment_projection := -0
VENDOR_AS_STEMS += map_segment_projection
VENDOR_AS_STEMS += projected_line
CC1_pulse_small_controller_motor := $(CC1PSX44)
CFLAGS_pulse_small_controller_motor := -O2 -G 8
VENDOR_AS_STEMS += run_battle_pause_menu set_player_rumble_enabled pulse_small_controller_motor
VENDOR_AS_STEMS += init_800657f0 draw_otag
VENDOR_AS_STEMS += fpcall_80060274
CC1_fpcall_80060274 := $(CC1PSX46)
CFLAGS_fpcall_80060274 := -O2 -G 0 -mno-split-addresses -fno-rerun-loop-opt
CC1_draw_otag := $(CC1PSX46)
CFLAGS_draw_otag := -Os -G 0 -mno-split-addresses
CC1_init_800657f0 := $(CC1PSX46)
CFLAGS_init_800657f0 := -Os -G 0 -mno-split-addresses

VENDOR_AS_STEMS += spu_dma_read
CC1_spu_dma_read := $(CC1PSX44)
CFLAGS_spu_dma_read := -O2 -G 8

VENDOR_AS_STEMS += spu_dma_complete
CC1_spu_dma_complete := $(CC1PSX41)
CFLAGS_spu_dma_complete := -O2 -G 8

VENDOR_AS_STEMS += setshift_800610b8
CC1_setshift_800610b8 := $(CC1PSX41)
CFLAGS_setshift_800610b8 := -O2 -G 8

VENDOR_AS_STEMS += twoshorts_8006229c twoshorts_800622bc
CC1_twoshorts_8006229c := $(CC1PSX44)
CC1_twoshorts_800622bc := $(CC1PSX44)
CFLAGS_twoshorts_8006229c := -O2 -G 8
CFLAGS_twoshorts_800622bc := -O2 -G 8

VENDOR_AS_STEMS += bitset_800622dc
CC1_bitset_800622dc := $(CC1PSX41)
CFLAGS_bitset_800622dc := -O2 -G 8

VENDOR_AS_STEMS += spu_pitch_to_note
CC1_spu_pitch_to_note := tools/psyq_cc1 4.3
CFLAGS_spu_pitch_to_note := -O2 -G 8

VENDOR_AS_STEMS += func_800618BC func_8006193C
CC1_func_800618BC := $(CC1PSX44)
CC1_func_8006193C := $(CC1PSX44)
CFLAGS_func_800618BC := -O2 -G 8
CFLAGS_func_8006193C := -O2 -G 8

VENDOR_AS_STEMS += actor_pursuit
CC1_actor_pursuit := $(CC1PSX44)
CFLAGS_actor_pursuit := -O2 -G 8
ASPSXFLAGS_actor_pursuit := -0
VENDOR_AS_STEMS += actor_evasion
CC1_actor_evasion := $(CC1PSX44)
CFLAGS_actor_evasion := -O2 -G 8
ASPSXFLAGS_actor_evasion := -0
VENDOR_AS_STEMS += actor_off_path
CC1_actor_off_path := $(CC1PSX44)
CFLAGS_actor_off_path := -O2 -G 8
ASPSXFLAGS_actor_off_path := -0

VENDOR_AS_STEMS += navigation_segment_hit
CC1_navigation_segment_hit := $(CC1PSX44)
CFLAGS_navigation_segment_hit := -O2 -G 8
ASPSXFLAGS_navigation_segment_hit := -0

VENDOR_AS_STEMS += actor_navigation_node
CC1_actor_navigation_node := $(CC1PSX44)
CFLAGS_actor_navigation_node := -O2 -G 8
ASPSXFLAGS_actor_navigation_node := -0

VENDOR_AS_STEMS += actor_target_list
CC1_actor_target_list := $(CC1PSX44)
CFLAGS_actor_target_list := -O2 -G 8
ASPSXFLAGS_actor_target_list := -0

VENDOR_AS_STEMS += actor_path_speed
CC1_actor_path_speed := $(CC1PSX44)
CFLAGS_actor_path_speed := -O2 -G 8
ASPSXFLAGS_actor_path_speed := -0

VENDOR_AS_STEMS += actor_navigation_trigger
CC1_actor_navigation_trigger := $(CC1PSX44)
CFLAGS_actor_navigation_trigger := -O2 -G 8
ASPSXFLAGS_actor_navigation_trigger := -0

VENDOR_AS_STEMS += collect_health_pickup
CC1_collect_health_pickup := $(CC1PSX44)
CFLAGS_collect_health_pickup := -O2 -G 8
ASPSXFLAGS_collect_health_pickup := -0
VENDOR_AS_STEMS += vehicle_aim_target
CC1_vehicle_aim_target := $(CC1PSX44)
CFLAGS_vehicle_aim_target := -O2 -G 8
ASPSXFLAGS_vehicle_aim_target := -0

VENDOR_AS_STEMS += ricochet_projectile
CC1_ricochet_projectile := $(CC1PSX44)
CFLAGS_ricochet_projectile := -O2 -G 8
ASPSXFLAGS_ricochet_projectile := -0

CC1_vab_sample_upload := $(CC1PSX44)
CFLAGS_vab_sample_upload := -O2 -G 8 -fno-strength-reduce
ASPSXFLAGS_vab_sample_upload := -0
VENDOR_AS_STEMS += vab_sample_upload

# main is the project's one mixed-source function. Its game logic is C built by
# stock PsyQ 4.4 and ASPSX. The five scratchpad stack-switch instructions come
# from the macros in include/scratchpad_stack.h. It is recorded in
# docs/mixed_source_audit.csv and never in the assembly-free C total.
VENDOR_AS_STEMS += main
CC1_main := $(CC1PSX44)
CFLAGS_main := -O2 -G 8

# Map sprite initializers (entity types 26, 27 and 28), stock PsyQ 4.4.
VENDOR_AS_STEMS += map_sprite_init
CC1_map_sprite_init := $(CC1PSX44)
CFLAGS_map_sprite_init := -O2 -G 8
ASPSXFLAGS_map_sprite_init := -0
VENDOR_AS_STEMS += moving_map_sprite_init
CC1_moving_map_sprite_init := $(CC1PSX44)
CFLAGS_moving_map_sprite_init := -O2 -G 8
ASPSXFLAGS_moving_map_sprite_init := -0
VENDOR_AS_STEMS += falling_map_sprite_init
CC1_falling_map_sprite_init := $(CC1PSX44)
CFLAGS_falling_map_sprite_init := -O2 -G 8
ASPSXFLAGS_falling_map_sprite_init := -0

VENDOR_AS_STEMS += polygon_debris_update
CC1_polygon_debris_update := $(CC1PSX44)
CFLAGS_polygon_debris_update := -O2 -G 8
VENDOR_AS_STEMS += actor_steering_state
CC1_actor_steering_state := $(CC1PSX44)
CFLAGS_actor_steering_state := -O2 -G 8
ASPSXFLAGS_actor_steering_state := -0

# Map-target strip launcher at 0x800334B8, stock PsyQ 4.4.
VENDOR_AS_STEMS += map_target_strip
CC1_map_target_strip := $(CC1PSX44)
CFLAGS_map_target_strip := -O2 -G 8

# Traveling quad initializer at 0x8002FF60, stock PsyQ 4.4.
VENDOR_AS_STEMS += traveling_quad_init
CC1_traveling_quad_init := $(CC1PSX44)
CFLAGS_traveling_quad_init := -O2 -G 8
ASPSXFLAGS_traveling_quad_init := -0

# Map entry fragment spawner at 0x800127C4, stock PsyQ 4.4.
VENDOR_AS_STEMS += map_entry_fragments
CC1_map_entry_fragments := $(CC1PSX44)
CFLAGS_map_entry_fragments := -O2 -G 8

# Campaign roster setup at 0x800448CC, stock PsyQ 4.4.
VENDOR_AS_STEMS += campaign_roster
CC1_campaign_roster := $(CC1PSX44)
CFLAGS_campaign_roster := -O2 -G 8

# Battle asset loader at 0x80048CA4, stock PsyQ 4.4.
VENDOR_AS_STEMS += battle_asset_load
CC1_battle_asset_load := $(CC1PSX44)
CFLAGS_battle_asset_load := -O2 -G 8

# New-game menu and link exchange at 0x80051DFC, stock PsyQ 4.4.
VENDOR_AS_STEMS += new_game_menu_link
CC1_new_game_menu_link := $(CC1PSX44)
CFLAGS_new_game_menu_link := -O2 -G 8

# Controller binding list at 0x8004F8F4, stock PsyQ 4.4.
VENDOR_AS_STEMS += binding_list_draw
CC1_binding_list_draw := $(CC1PSX44)
CFLAGS_binding_list_draw := -O2 -G 8
ASPSXFLAGS_binding_list_draw := -0

# Options panel layout and drawing at 0x8004E5B0, stock PsyQ 4.4.
VENDOR_AS_STEMS += options_panel_draw
CC1_options_panel_draw := $(CC1PSX44)
CFLAGS_options_panel_draw := -O2 -G 8

# Player view list drawing at 0x8003DDC4, stock PsyQ 4.4.
VENDOR_AS_STEMS += view_list_draw
CC1_view_list_draw := $(CC1PSX44)
CFLAGS_view_list_draw := -O2 -G 8

# Link handshake at 0x80047D3C, stock PsyQ 4.4.
VENDOR_AS_STEMS += link_handshake
CC1_link_handshake := $(CC1PSX44)
CFLAGS_link_handshake := -O2 -G 8

# Split-screen viewport setup at 0x8003CE84, stock PsyQ 4.4.
VENDOR_AS_STEMS += viewport_setup
CC1_viewport_setup := $(CC1PSX44)
CFLAGS_viewport_setup := -O2 -G 8

# Vehicle collision box faces at 0x8001EA18, stock PsyQ 4.4; ASPSX -0 keeps the bare divide.
VENDOR_AS_STEMS += vehicle_bounds_faces
CC1_vehicle_bounds_faces := $(CC1PSX44)
CFLAGS_vehicle_bounds_faces := -O2 -G 8
ASPSXFLAGS_vehicle_bounds_faces := -0

# Scattered effect spawn at 0x80028C7C, stock PsyQ 4.4; ASPSX -0 keeps the bare divides.
VENDOR_AS_STEMS += scattered_effect_spawn
CC1_scattered_effect_spawn := $(CC1PSX44)
CFLAGS_scattered_effect_spawn := -O2 -G 8
ASPSXFLAGS_scattered_effect_spawn := -0

# Lunge hit check at 0x800223E0, stock PsyQ 4.4.
VENDOR_AS_STEMS += lunge_hit
CC1_lunge_hit := $(CC1PSX44)
CFLAGS_lunge_hit := -O2 -G 8

# Vehicle explosion at 0x80023744, stock PsyQ 4.4.
VENDOR_AS_STEMS += vehicle_explode
CC1_vehicle_explode := $(CC1PSX44)
CFLAGS_vehicle_explode := -O2 -G 8

# Memory card contents poll at 0x800552A4, stock PsyQ 4.4; two 8-byte small-data rectangles.
VENDOR_AS_STEMS += card_contents_poll
CC1_card_contents_poll := $(CC1PSX44)
CFLAGS_card_contents_poll := -O2 -G 8

# Frame overlays at 0x80041D8C, stock PsyQ 4.4; one 2-byte small-data symbol.
VENDOR_AS_STEMS += frame_overlays
CC1_frame_overlays := $(CC1PSX44)
CFLAGS_frame_overlays := -O2 -G 8

# Vehicle HUD text at 0x8004270C, stock PsyQ 4.4; two 2-byte small-data symbols; ASPSX -0 keeps the bare divides.
VENDOR_AS_STEMS += vehicle_hud_text
CC1_vehicle_hud_text := $(CC1PSX44)
CFLAGS_vehicle_hud_text := -O2 -G 8
ASPSXFLAGS_vehicle_hud_text := -0

# Overlay packet setup at 0x8003B0A0, stock PsyQ 4.4.
VENDOR_AS_STEMS += overlay_packets_init
CC1_overlay_packets_init := $(CC1PSX44)
CFLAGS_overlay_packets_init := -O2 -G 8

# Vehicle physics setup at 0x8001E54C, stock PsyQ 4.4; ASPSX -0 keeps the bare divides.
VENDOR_AS_STEMS += vehicle_physics_init
CC1_vehicle_physics_init := $(CC1PSX44)
CFLAGS_vehicle_physics_init := -O2 -G 8
ASPSXFLAGS_vehicle_physics_init := -0

# Model part bounding radius at 0x80026248, stock PsyQ 4.4; ASPSX -0 keeps the bare divides.
VENDOR_AS_STEMS += model_part_radius
CC1_model_part_radius := $(CC1PSX44)
CFLAGS_model_part_radius := -O2 -G 8
ASPSXFLAGS_model_part_radius := -0

# Actor control setup at 0x8001978C, stock PsyQ 4.4; ASPSX -0 keeps the bare divides.
VENDOR_AS_STEMS += actor_control_init
CC1_actor_control_init := $(CC1PSX44)
CFLAGS_actor_control_init := -O2 -G 8
ASPSXFLAGS_actor_control_init := -0

# Ground effect damage rays at 0x8002F488, stock PsyQ 4.4.
VENDOR_AS_STEMS += ground_effect_rays
CC1_ground_effect_rays := $(CC1PSX44)
CFLAGS_ground_effect_rays := -O2 -G 8

# Map strip effect update at 0x80037D18, stock PsyQ 4.4.
VENDOR_AS_STEMS += map_strip_update
CC1_map_strip_update := $(CC1PSX44)
CFLAGS_map_strip_update := -O2 -G 8 -ftest-coverage

# Heap block free at 0x8004A1F0, stock PsyQ 4.4.
VENDOR_AS_STEMS += heap_block_free
CC1_heap_block_free := $(CC1PSX44)
CFLAGS_heap_block_free := -O2 -G 8

# Text renderer at 0x8004937C, stock PsyQ 4.4; ASPSX -0 keeps the bare divides.
VENDOR_AS_STEMS += text_renderer
CC1_text_renderer := $(CC1PSX44)
CFLAGS_text_renderer := -O2 -G 8
ASPSXFLAGS_text_renderer := -0

# drawRotatingQuad at 0x80034D08 is mixed source: C plus the approved identity-rotation macro in include/identity_rotation.h. Recorded in docs/mixed_source_audit.csv, never in the assembly-free C total.
VENDOR_AS_STEMS += rotating_quad_draw
CC1_rotating_quad_draw := $(CC1PSX44)
CFLAGS_rotating_quad_draw := -O2 -G 8

# func_8003607C is mixed source: C plus the approved identity-rotation macro in include/identity_rotation.h. Recorded in docs/mixed_source_audit.csv, never in the assembly-free C total.
VENDOR_AS_STEMS += textured_quad_effect_draw
CC1_textured_quad_effect_draw := $(CC1PSX44)
CFLAGS_textured_quad_effect_draw := -O2 -G 8

# Ground-effect initializers at 0x8002F6A0 and 0x8002FB14 are mixed source: C plus the approved identity-rotation macro.
VENDOR_AS_STEMS += ground_effect_init ground_area_effect_init
CC1_ground_effect_init := $(CC1PSX44)
CFLAGS_ground_effect_init := -O2 -G 8
CC1_ground_area_effect_init := $(CC1PSX44)
CFLAGS_ground_area_effect_init := -O2 -G 8

# initializeRotatingQuad at 0x8003467C is mixed source: C plus the approved identity-rotation macro.
VENDOR_AS_STEMS += rotating_quad_init
CC1_rotating_quad_init := $(CC1PSX44)
CFLAGS_rotating_quad_init := -O2 -G 8

# Remaining 8 approved identity-rotation mixed-source functions, scratchpad_entity_update (0x8004AB6C),
# collision_grid (0x8004A82C, include/lo_multiply.h), background_quads_draw (0x8003E314, adapted Sony PsyQ 4.4 INLINE_C.H),
# and C+GTE map_sprite_draw (0x80039040).
VENDOR_AS_STEMS += collision_grid scratchpad_entity_update particle_init ring_effect_init billboard_quad_draw billboard_quad_direct_draw flat_billboard_draw pickup_init map_transition_init grid_entity_init map_sprite_draw background_quads_draw
VENDOR_AS_STEMS += gte_dot_vec16 gte_dot_vec16_q12 gte_vec_length_sq
CC1_gte_dot_vec16 := $(CC1PSX44)
CFLAGS_gte_dot_vec16 := -O2 -G 8
CC1_gte_dot_vec16_q12 := $(CC1PSX44)
CFLAGS_gte_dot_vec16_q12 := -O2 -G 8
CC1_gte_vec_length_sq := $(CC1PSX44)
CFLAGS_gte_vec_length_sq := -O2 -G 8
VENDOR_AS_STEMS += gte_rotate_vec16_to32
CC1_gte_rotate_vec16_to32 := $(CC1PSX44)
CFLAGS_gte_rotate_vec16_to32 := -O2 -G 8
VENDOR_AS_STEMS += gte_rotate_vec16_to16
CC1_gte_rotate_vec16_to16 := $(CC1PSX44)
CFLAGS_gte_rotate_vec16_to16 := -O2 -G 8 -fno-schedule-insns2
VENDOR_AS_STEMS += gte_cross_vec16_q12
CC1_gte_cross_vec16_q12 := $(CC1PSX44)
CFLAGS_gte_cross_vec16_q12 := -O2 -G 8
VENDOR_AS_STEMS += gte_cross_vec16
CC1_gte_cross_vec16 := $(CC1PSX44)
CFLAGS_gte_cross_vec16 := -O2 -G 8
VENDOR_AS_STEMS += gte_scale_vec16_to32
CC1_gte_scale_vec16_to32 := $(CC1PSX44)
CFLAGS_gte_scale_vec16_to32 := -O2 -G 8
VENDOR_AS_STEMS += gte_scale_vec16_to32_q12
CC1_gte_scale_vec16_to32_q12 := $(CC1PSX44)
CFLAGS_gte_scale_vec16_to32_q12 := -O2 -G 8
VENDOR_AS_STEMS += gte_scale_vec16_to16_q12
CC1_gte_scale_vec16_to16_q12 := $(CC1PSX44)
CFLAGS_gte_scale_vec16_to16_q12 := -O2 -G 8 -fno-schedule-insns2
VENDOR_AS_STEMS += gte_add_scaled_vec16_to32
CC1_gte_add_scaled_vec16_to32 := $(CC1PSX44)
CFLAGS_gte_add_scaled_vec16_to32 := -O2 -G 8
VENDOR_AS_STEMS += gte_add_scaled_vec16_to32_q12
CC1_gte_add_scaled_vec16_to32_q12 := $(CC1PSX44)
CFLAGS_gte_add_scaled_vec16_to32_q12 := -O2 -G 8
VENDOR_AS_STEMS += gte_add_scaled_vec16_to16_q12
CC1_gte_add_scaled_vec16_to16_q12 := $(CC1PSX44)
CFLAGS_gte_add_scaled_vec16_to16_q12 := -O2 -G 8 -fno-schedule-insns2
VENDOR_AS_STEMS += set_identity_rotation_matrix
CC1_set_identity_rotation_matrix := $(CC1PSX44)
CFLAGS_set_identity_rotation_matrix := -O2 -G 8
VENDOR_AS_STEMS += set_rotation_matrix_x
CC1_set_rotation_matrix_x := $(CC1PSX44)
CFLAGS_set_rotation_matrix_x := -O2 -G 8 -fno-schedule-insns
VENDOR_AS_STEMS += set_rotation_matrix_y
CC1_set_rotation_matrix_y := $(CC1PSX44)
CFLAGS_set_rotation_matrix_y := -O2 -G 8 -fno-schedule-insns
VENDOR_AS_STEMS += set_rotation_matrix_z
CC1_set_rotation_matrix_z := $(CC1PSX44)
CFLAGS_set_rotation_matrix_z := -O2 -G 8 -fno-schedule-insns
VENDOR_AS_STEMS += multiply_shift_rounded
CC1_multiply_shift_rounded := $(CC1PSX44)
CFLAGS_multiply_shift_rounded := -O2 -G 8

# Keep the explicit trapping return slot adjacent to its jump in source order.
VENDOR_AS_STEMS += dot_vec32_by16 dot_vec32_by32
CC1_dot_vec32_by16 := $(CC1PSX44)
CC1_dot_vec32_by32 := $(CC1PSX44)
CFLAGS_dot_vec32_by16 := -O2 -G 0 -fno-schedule-insns -fno-schedule-insns2
CFLAGS_dot_vec32_by32 := -O2 -G 0 -fno-schedule-insns -fno-schedule-insns2
# ASPSX omits only the unreachable cc1psx return after each explicit tail jump.
VENDOR_AS_STEMS += vec32_length vec32_length_q12
CC1_vec32_length := $(CC1PSX44)
CC1_vec32_length_q12 := $(CC1PSX44)
CFLAGS_vec32_length := -O2 -G 0 -fno-schedule-insns -fno-schedule-insns2
CFLAGS_vec32_length_q12 := -O2 -G 0 -fno-schedule-insns -fno-schedule-insns2
$(BUILD_DIR)/src/vec32_length.o: private VECTOR_LENGTH_TAIL := vec32Length
$(BUILD_DIR)/src/vec32_length_q12.o: private VECTOR_LENGTH_TAIL := vec32LengthQ12
$(BUILD_DIR)/src/vec32_length.o $(BUILD_DIR)/src/vec32_length_q12.o: tools/check_vector_length_tail.py

VENDOR_AS_STEMS += sqrt_q12 sqrt64_fixed gte_vec_length gte_vec_length_q12 sum_t3_t4_t5
CC1_sqrt_q12 := $(CC1PSX44)
CFLAGS_sqrt_q12 := -O2 -G 8
CC1_sqrt64_fixed := $(CC1PSX44)
CFLAGS_sqrt64_fixed := -O2 -G 8
CC1_gte_vec_length := $(CC1PSX44)
CFLAGS_gte_vec_length := -O2 -G 0 -fno-schedule-insns -fno-schedule-insns2
CC1_gte_vec_length_q12 := $(CC1PSX44)
CFLAGS_gte_vec_length_q12 := -O2 -G 0 -fno-schedule-insns -fno-schedule-insns2
CC1_sum_t3_t4_t5 := $(CC1PSX44)
CFLAGS_sum_t3_t4_t5 := -O2 -G 8 -fno-delayed-branch
$(BUILD_DIR)/src/gte_vec_length.o: private VECTOR_LENGTH_TAIL := gteVecLength
$(BUILD_DIR)/src/gte_vec_length.o: tools/check_vector_length_tail.py
$(BUILD_DIR)/src/gte_vec_length_q12.o: private VECTOR_LENGTH_TAIL := gteVecLengthQ12
$(BUILD_DIR)/src/gte_vec_length_q12.o: tools/check_vector_length_tail.py

VENDOR_AS_STEMS += norm_long_short norm_long_long norm_short_short norm_store_short norm_register_core multiply_shift_rounded64
CC1_norm_long_short := $(CC1PSX44)
CFLAGS_norm_long_short := -O2 -G 0 -fno-schedule-insns -fno-schedule-insns2
$(BUILD_DIR)/src/norm_long_short.o: private VECTOR_LENGTH_TAIL := gteNormalizeVec32To16
$(BUILD_DIR)/src/norm_long_short.o: tools/check_vector_length_tail.py
CC1_norm_long_long := $(CC1PSX44)
CFLAGS_norm_long_long := -O2 -G 0 -fno-schedule-insns -fno-schedule-insns2
$(BUILD_DIR)/src/norm_long_long.o: private VECTOR_LENGTH_TAIL := gteNormalizeVec32To32
$(BUILD_DIR)/src/norm_long_long.o: tools/check_vector_length_tail.py
CC1_norm_short_short := $(CC1PSX44)
CFLAGS_norm_short_short := -O2 -G 0 -fno-schedule-insns -fno-schedule-insns2
$(BUILD_DIR)/src/norm_short_short.o: private VECTOR_LENGTH_TAIL := gteNormalizeVec16To16
$(BUILD_DIR)/src/norm_short_short.o: tools/check_vector_length_tail.py
CC1_norm_store_short := $(CC1PSX44)
CFLAGS_norm_store_short := -O2 -G 0 -fno-schedule-insns -fno-schedule-insns2
$(BUILD_DIR)/src/norm_store_short.o: private VECTOR_LENGTH_TAIL := normalizeAndStoreVec16
$(BUILD_DIR)/src/norm_store_short.o: tools/check_vector_length_tail.py
CC1_norm_register_core := $(CC1PSX44)
CFLAGS_norm_register_core := -O2 -G 0 -fno-schedule-insns -fno-schedule-insns2
CC1_multiply_shift_rounded64 := $(CC1PSX44)
CFLAGS_multiply_shift_rounded64 := -O2 -G 0 -fno-schedule-insns -fno-schedule-insns2

VENDOR_AS_STEMS += build_three_angle_rotation
CC1_build_three_angle_rotation := $(CC1PSX44)
CFLAGS_build_three_angle_rotation := -O2 -G 0 -fno-schedule-insns -fno-schedule-insns2

VENDOR_AS_STEMS += set_rotation_matrix_xy
CC1_set_rotation_matrix_xy := $(CC1PSX44)
CFLAGS_set_rotation_matrix_xy := -O2 -G 0 -fno-schedule-insns -fno-schedule-insns2

VENDOR_AS_STEMS += intersect_segment_with_face
CC1_intersect_segment_with_face := $(CC1PSX44)
CFLAGS_intersect_segment_with_face := -O2 -G 0 -fno-schedule-insns -fno-schedule-insns2 -fno-strength-reduce

VEHICLE_PROTOTYPES := vehicle_prototype_40 vehicle_prototype_76 vehicle_prototype_36
VENDOR_AS_STEMS += $(VEHICLE_PROTOTYPES)
CC1_vehicle_prototype_40 := $(CC1PSX44)
CFLAGS_vehicle_prototype_40 := -O2 -G 0 -fno-schedule-insns -fno-schedule-insns2
CC1_vehicle_prototype_76 := $(CC1PSX44)
CFLAGS_vehicle_prototype_76 := -O2 -G 0 -fno-schedule-insns -fno-schedule-insns2
CC1_vehicle_prototype_36 := $(CC1PSX44)
CFLAGS_vehicle_prototype_36 := -O2 -G 0 -fno-schedule-insns -fno-schedule-insns2
$(BUILD_DIR)/src/vehicle_prototype_40.o: private VECTOR_LENGTH_TAIL := drawVehiclePrototype40ByteBudget
$(BUILD_DIR)/src/vehicle_prototype_76.o: private VECTOR_LENGTH_TAIL := drawVehiclePrototype76ByteBudget
$(BUILD_DIR)/src/vehicle_prototype_36.o: private VECTOR_LENGTH_TAIL := drawVehiclePrototype36ByteBudget
$(addprefix $(BUILD_DIR)/src/,$(addsuffix .o,$(VEHICLE_PROTOTYPES))): tools/check_vector_length_tail.py

VENDOR_AS_STEMS += draw_visible_terrain_tiles
CC1_draw_visible_terrain_tiles := $(CC1PSX44)
CFLAGS_draw_visible_terrain_tiles := -O2 -G 0 -fno-schedule-insns -fno-schedule-insns2
$(BUILD_DIR)/src/draw_visible_terrain_tiles.o: private VECTOR_LENGTH_TAIL := drawVisibleTerrainTiles
$(BUILD_DIR)/src/draw_visible_terrain_tiles.o: tools/check_vector_length_tail.py

CC1_collision_grid := $(CC1PSX44)
CFLAGS_collision_grid := -O2 -G 8

CC1_scratchpad_entity_update := $(CC1PSX44)
CFLAGS_scratchpad_entity_update := -O2 -G 8

CC1_particle_init := $(CC1PSX44)
CFLAGS_particle_init := -O2 -G 8

CC1_ring_effect_init := $(CC1PSX44)
CFLAGS_ring_effect_init := -O2 -G 8
ASPSXFLAGS_ring_effect_init := -0

CC1_billboard_quad_draw := $(CC1PSX44)
CFLAGS_billboard_quad_draw := -O2 -G 8

CC1_billboard_quad_direct_draw := $(CC1PSX44)
CFLAGS_billboard_quad_direct_draw := -O2 -G 8

CC1_flat_billboard_draw := $(CC1PSX44)
CFLAGS_flat_billboard_draw := -O2 -G 8

CC1_pickup_init := $(CC1PSX44)
CFLAGS_pickup_init := -O2 -G 8
ASPSXFLAGS_pickup_init := -0

CC1_map_transition_init := $(CC1PSX44)
CFLAGS_map_transition_init := -O2 -G 8

CC1_grid_entity_init := $(CC1PSX44)
CFLAGS_grid_entity_init := -O2 -G 8

CC1_map_sprite_draw := $(CC1PSX44)
CFLAGS_map_sprite_draw := -O2 -G 8

CC1_background_quads_draw := $(CC1PSX44)
CFLAGS_background_quads_draw := -O2 -G 8

# Card slot icon at 0x80055684, stock PsyQ 4.4.
VENDOR_AS_STEMS += card_slot_icon
CC1_card_slot_icon := $(CC1PSX44)
CFLAGS_card_slot_icon := -O2 -G 8

# Card slot grid at 0x800559FC, stock PsyQ 4.4.
VENDOR_AS_STEMS += card_slot_grid
CC1_card_slot_grid := $(CC1PSX44)
CFLAGS_card_slot_grid := -O2 -G 8
ASPSXFLAGS_card_slot_grid := -0

# Card save step at 0x800509F4, stock PsyQ 4.4.
VENDOR_AS_STEMS += card_save_step
CC1_card_save_step := $(CC1PSX44)
CFLAGS_card_save_step := -O2 -G 8

# Ring effect draw at 0x800285EC, stock PsyQ 4.4.
VENDOR_AS_STEMS += ring_effect_draw
CC1_ring_effect_draw := $(CC1PSX44)
CFLAGS_ring_effect_draw := -O2 -G 8

# Vehicle contact bounds test at 0x8004ABCC, stock PsyQ 4.4.
VENDOR_AS_STEMS += vehicle_contact_test
CC1_vehicle_contact_test := $(CC1PSX44)
CFLAGS_vehicle_contact_test := -O2 -G 8

# Map transition update at 0x80034FDC, stock PsyQ 4.4 with ASPSX -0.
VENDOR_AS_STEMS += map_transition_update
CC1_map_transition_update := $(CC1PSX44)
CFLAGS_map_transition_update := -O2 -G 8
ASPSXFLAGS_map_transition_update := -0

# Grid entity update at 0x80035768, stock PsyQ 4.4 with ASPSX -0.
VENDOR_AS_STEMS += grid_entity_update
CC1_grid_entity_update := $(CC1PSX44)
CFLAGS_grid_entity_update := -O2 -G 8
ASPSXFLAGS_grid_entity_update := -0

# Vehicle radar contacts at 0x80042348, stock PsyQ 4.4 with ASPSX -0.
VENDOR_AS_STEMS += vehicle_radar_contacts
CC1_vehicle_radar_contacts := $(CC1PSX44)
CFLAGS_vehicle_radar_contacts := -O2 -G 8
ASPSXFLAGS_vehicle_radar_contacts := -0

# Map segment collision query at 0x80013484, stock PsyQ 4.4.
VENDOR_AS_STEMS += map_segment_collision
CC1_map_segment_collision := $(CC1PSX44)
CFLAGS_map_segment_collision := -O2 -G 8

# Vehicle bounding-box face intersection at 0x80021F60 (+ D_80087E48 .rodata), stock PsyQ 4.4 with ASPSX -0.
VENDOR_AS_STEMS += vehicle_box_face
CC1_vehicle_box_face := $(CC1PSX44)
CFLAGS_vehicle_box_face := -O2 -G 8
ASPSXFLAGS_vehicle_box_face := -0

# Sound voice update at 0x80041014, stock PsyQ 4.4 with ASPSX -0.
VENDOR_AS_STEMS += sound_voices_update
CC1_sound_voices_update := $(CC1PSX44)
CFLAGS_sound_voices_update := -O2 -G 8
ASPSXFLAGS_sound_voices_update := -0

# String formatter (vsprintf) at 0x80049808 (+ jtbl_800882B8 .rodata), stock PsyQ 4.4.
VENDOR_AS_STEMS += format_string
CC1_format_string := $(CC1PSX44)
CFLAGS_format_string := -O2 -G 8

# Vehicle graphical HUD at 0x80042CC4, stock PsyQ 4.4 with ASPSX -0.
VENDOR_AS_STEMS += vehicle_hud
CC1_vehicle_hud := $(CC1PSX44)
CFLAGS_vehicle_hud := -O2 -G 8
ASPSXFLAGS_vehicle_hud := -0

# Post-round summary HUD overlay at 0x800461C0, stock PsyQ 4.4.
VENDOR_AS_STEMS += round_summary_hud
CC1_round_summary_hud := $(CC1PSX44)
CFLAGS_round_summary_hud := -O2 -G 8

# Link-cable checksummed block transfer at 0x80047728, stock PsyQ 4.4.
VENDOR_AS_STEMS += link_block_transfer draw_effect_model_textured draw_effect_model_tinted model_debris_init polygon_debris_init map_rebase level_preview_mesh vehicle_input_update model_debris_draw polygon_debris_draw map_quad_draw hud_frame_init menu_frame_init player_camera_update wheel_friction_update weapon_tables_init vehicle_ice_draw vehicle_shadow_draw vehicle_overlay_draw pause_menu vehicle_draw vehicle_parts_draw vehicle_pair_collision
CC1_vehicle_input_update := $(CC1PSX44)
CFLAGS_vehicle_input_update := -O2 -G 8

CC1_model_debris_draw := $(CC1PSX44)
CFLAGS_model_debris_draw := -O2 -G 8

CC1_polygon_debris_draw := $(CC1PSX44)
CFLAGS_polygon_debris_draw := -O2 -G 8

CC1_map_quad_draw := $(CC1PSX44)
CFLAGS_map_quad_draw := -O2 -G 8

CC1_hud_frame_init := $(CC1PSX44)
CFLAGS_hud_frame_init := -O2 -G 8

CC1_menu_frame_init := $(CC1PSX44)
CFLAGS_menu_frame_init := -O2 -G 8

CC1_player_camera_update := $(CC1PSX44)
CFLAGS_player_camera_update := -O2 -G 8
ASPSXFLAGS_player_camera_update := -0

CC1_wheel_friction_update := $(CC1PSX44)
CFLAGS_wheel_friction_update := -O2 -G 8
ASPSXFLAGS_wheel_friction_update := -0

CC1_weapon_tables_init := $(CC1PSX44)
CFLAGS_weapon_tables_init := -O2 -G 8 -g

CC1_vehicle_ice_draw := $(CC1PSX44)
CFLAGS_vehicle_ice_draw := -O2 -G 8

CC1_vehicle_shadow_draw := $(CC1PSX44)
CFLAGS_vehicle_shadow_draw := -O2 -G 8

CC1_vehicle_overlay_draw := $(CC1PSX44)
CFLAGS_vehicle_overlay_draw := -O2 -G 8

CC1_pause_menu := $(CC1PSX44)
CFLAGS_pause_menu := -O2 -G 8

CC1_vehicle_draw := $(CC1PSX44)
CFLAGS_vehicle_draw := -O2 -G 8

CC1_vehicle_parts_draw := $(CC1PSX44)
CFLAGS_vehicle_parts_draw := -O2 -G 8


CC1_vehicle_pair_collision := $(CC1PSX44)
CFLAGS_vehicle_pair_collision := -O2 -G 8
ASPSXFLAGS_vehicle_pair_collision := -0


CC1_level_preview_mesh := $(CC1PSX44)
CFLAGS_level_preview_mesh := -O2 -G 8
ASPSXFLAGS_level_preview_mesh := -0

CC1_map_rebase := $(CC1PSX44)
CFLAGS_map_rebase := -O2 -G 8

CC1_model_debris_init := $(CC1PSX44)
CFLAGS_model_debris_init := -O2 -G 8
ASPSXFLAGS_model_debris_init := -0

CC1_polygon_debris_init := $(CC1PSX44)
CFLAGS_polygon_debris_init := -O2 -G 8
ASPSXFLAGS_polygon_debris_init := -0
CC1_draw_effect_model_textured := $(CC1PSX44)
CFLAGS_draw_effect_model_textured := -O2 -G 8
ASPSXFLAGS_draw_effect_model_textured := -0

CC1_draw_effect_model_tinted := $(CC1PSX44)
CFLAGS_draw_effect_model_tinted := -O2 -G 8
ASPSXFLAGS_draw_effect_model_tinted := -0
CC1_link_block_transfer := $(CC1PSX44)
CFLAGS_link_block_transfer := -O2 -G 8

VENDOR_AS_STEMS += spu_t func_8006654C spu_set_voice_attr
CC1_spu_t := $(CC1PSX44)
CFLAGS_spu_t := -O2 -G 8
CC1_func_8006654C := $(CC1PSX41)
CFLAGS_func_8006654C := -O2 -G 0 -fpic

# SDK units with independent reference-compiler matches in docs/reference_audit.csv.
# Each assembler group shares -O2 -G 8 except for the explicit CFLAGS below.
SDK_ASPSX_UNITS := addr_8005d19c andpred_80056de8 bitcombine_80058d28 bitpack_8005ae2c bitshuffle_8005ae6c \
	byte_getter_80057740 byte_getter_8005d17c byte_getter_8005d18c byteshuf_80066508 \
	call2_8006157c callcond_80062b54 callcond_80062b98 callsetcall_80065b34 cb_800585d4 \
	cb_8005868c clampcall_800615ac cond_setfields_800586f4 condbits_800611dc \
	condvtcall_80057848 cos_8005b0ec dispatch_80060fd0 dispatch_80064090 dmacopy_800595e0 \
	find_800668d8 flagchk_80063d04 func_8005668C func_8005696C func_800577B0 func_800579CC \
	func_80057A5C func_80058D44 func_80059FD0 func_8005A38C func_8005E908 func_80061830 \
	func_80063E1C func_80065B7C func_80066954 getter_80056b38 hwget_8005fbf0 \
	hword_getter_8005fbe0 hwswap_8005fc08 init_80056a2c init_80056d48 init_8005e834 \
	iowindow_80067474 lookup2d_80063fe8 lookupshift_800611a0 lookuptab_8005d248 \
	lookuptab_8005d27c memcpy_800566dc memset_8005678c memset_8005a4b0 memzero_8005659c \
	msf2lba_8005d87c ptrptrget_80058dc4 ret0_80063aec ret0_80063af4 ret0_80063c74 \
	sb_setfields_800586cc set1_8005aebc set2_8005ae8c setbits2_8006125c setbits_80061234 \
	setcalls_8005871c setentry_80065aa8 setentry_80065b1c setfields3_80064f40 \
	setfields_C_80065a88 setfields_F_80065adc setfields_G_80065afc setfields_L_80065abc \
	setfields_M_80065858 setget_80059668 setifne_800602e0 setpair1_8005aeec setpair2_8005af0c \
	setpair3_8005af2c setpair4_8005af4c setpair5_8005af6c setpair6_8005af8c setpair7_8005afac \
	setpair8_8005afcc setregs_80059620 setter_8005e7ac setter_80064f34 setvtable_8006427c \
	sin_8005b058 sizecalc_80065244 strcpy0_80058044 strcpy1_80058570 strcpy_800568dc \
	strlen_8005692c structinit_80057490 stub_80062be4 switch_800659d4 threecall_80061054 \
	veccalc_8005860c vtcall_800640c8 vtcall_80064110 vtdispatch_80057af4 vtdispatch_80057b54 \
	vtdispatch_80057de0 vtsign_800585a4 vtwrite_80057bb4 wrap3ret1_80056c68 zfill_80060128 \
	zfill_8006030c zfill_800605b4
SDK_GAS_PDR_UNITS := bytetable_800595cc cd_getsector clearret_800644a0 getset_8005d234 getset_8005d2f0 \
	getset_8005d304 getset_8005f834 getset_800605dc ioread_80067454 pad_mtap_chk_eng_cmd \
	set_init_pad_flag setbool_8006166c setter_8005ef78 setvtable_800669c4 spin_80064f00 storeidx_800595a8
SDK_GAS_MIPS1_UNITS := dispatch_8005722c dmastart_80058ddc init_80056b48 init_80056bd8 lerp_80061fac \
	reset_8006062c wrap_80057314 wrap_80057378

SDK_REFERENCE_OBJECTS := $(addprefix $(BUILD_DIR)/src/,$(addsuffix .o,$(SDK_ASPSX_UNITS) $(SDK_GAS_PDR_UNITS) $(SDK_GAS_MIPS1_UNITS)))
$(SDK_REFERENCE_OBJECTS): private override CFLAGS := -O2 -G 8

CC1_addr_8005d19c := $(CC1PSX44)
CC1_andpred_80056de8 := tools/psyq_cc1 4.3
CC1_bitcombine_80058d28 := $(CC1PSX44)
CC1_bitpack_8005ae2c := $(CC1PSX44)
CC1_bitshuffle_8005ae6c := $(CC1PSX44)
CC1_byte_getter_80057740 := $(CC1PSX44)
CC1_byte_getter_8005d17c := $(CC1PSX44)
CC1_byte_getter_8005d18c := $(CC1PSX44)
CC1_byteshuf_80066508 := $(CC1PSX44)
CFLAGS_byteshuf_80066508 := -O1 -G 8 -fsigned-char -msoft-float
CC1_bytetable_800595cc := $(CC1PSX44)
CFLAGS_bytetable_800595cc := -O2 -G 8 -mno-split-addresses
CC1_call2_8006157c := $(CC1PSX44)
CC1_callcond_80062b54 := $(CC1PSX44)
CFLAGS_callcond_80062b54 := -O2 -G 8 -mno-split-addresses
CC1_callcond_80062b98 := $(CC1PSX44)
CFLAGS_callcond_80062b98 := -O2 -G 8 -mno-split-addresses
CC1_callsetcall_80065b34 := $(CC1PSX44)
CC1_cb_800585d4 := $(CC1PSX44)
CC1_cb_8005868c := $(CC1PSX44)
CC1_clampcall_800615ac := $(CC1PSX44)
CC1_clearret_800644a0 := $(CC1PSX44)
CC1_cond_setfields_800586f4 := $(CC1PSX44)
CC1_condbits_800611dc := $(CC1PSX44)
CC1_condvtcall_80057848 := $(CC1PSX44)
CC1_cos_8005b0ec := tools/psyq_cc1 4.3
CC1_dispatch_8005722c := tools/psyq_cc1 4.3
CC1_dispatch_80060fd0 := $(CC1PSX44)
CC1_dispatch_80064090 := $(CC1PSX44)
CC1_dmacopy_800595e0 := tools/psyq_cc1 4.3
CC1_dmastart_80058ddc := tools/psyq_cc1 4.3
CC1_find_800668d8 := tools/psyq_cc1 4.3
CC1_flagchk_80063d04 := tools/psyq_cc1 4.3
CC1_func_8005668C := tools/psyq_cc1 4.3
CC1_func_8005696C := tools/psyq_cc1 4.3
CC1_func_800577B0 := $(CC1PSX44)
CFLAGS_func_800577B0 := -O2 -G 8 -mno-split-addresses
CC1_func_800579CC := $(CC1PSX44)
CC1_func_80057A5C := $(CC1PSX44)
CC1_func_80058D44 := $(CC1PSX44)
CC1_func_80059FD0 := tools/psyq_cc1 4.3
CC1_func_8005A38C := $(CC1PSX44)
CFLAGS_func_8005A38C := -O2 -G 8 -mno-split-addresses
CC1_func_8005E908 := $(CC1PSX44)
CC1_func_80061830 := tools/psyq_cc1 4.3
CC1_func_80063E1C := $(CC1PSX44)
CC1_func_80065B7C := $(CC1PSX44)
CC1_func_80066954 := tools/psyq_cc1 4.3
CC1_getset_8005d234 := $(CC1PSX44)
CC1_getset_8005d2f0 := $(CC1PSX44)
CC1_getset_8005d304 := $(CC1PSX44)
CC1_getset_8005f834 := $(CC1PSX44)
CC1_getset_800605dc := $(CC1PSX44)
CC1_getter_80056b38 := $(CC1PSX44)
CC1_hwget_8005fbf0 := $(CC1PSX44)
CC1_hword_getter_8005fbe0 := $(CC1PSX44)
CC1_hwswap_8005fc08 := tools/psyq_cc1 4.3
CC1_init_80056a2c := $(CC1PSX44)
CC1_init_80056b48 := tools/psyq_cc1 4.3
CC1_init_80056bd8 := tools/psyq_cc1 4.3
CC1_init_80056d48 := $(CC1PSX44)
CFLAGS_init_80056d48 := -O2 -G 8 -mno-split-addresses
CC1_init_8005e834 := $(CC1PSX44)
CFLAGS_init_8005e834 := -O2 -G 8 -mno-split-addresses
CC1_ioread_80067454 := tools/psyq_cc1 4.3
CC1_iowindow_80067474 := tools/psyq_cc1 4.3
CC1_lerp_80061fac := tools/psyq_cc1 4.3
CC1_lookup2d_80063fe8 := $(CC1PSX44)
CC1_lookupshift_800611a0 := tools/psyq_cc1 4.3
CC1_lookuptab_8005d248 := tools/psyq_cc1 4.3
CC1_lookuptab_8005d27c := tools/psyq_cc1 4.3
CC1_memcpy_800566dc := tools/psyq_cc1 4.3
CC1_memset_8005678c := tools/psyq_cc1 4.3
CC1_memset_8005a4b0 := $(CC1PSX44)
CC1_memzero_8005659c := tools/psyq_cc1 4.3
CC1_msf2lba_8005d87c := $(CC1PSX44)
CC1_ptrptrget_80058dc4 := $(CC1PSX44)
CC1_reset_8006062c := $(CC1PSX41)
CFLAGS_reset_8006062c := -O2 -G 0 -fpic
CC1_ret0_80063aec := $(CC1PSX44)
CC1_ret0_80063af4 := $(CC1PSX44)
CC1_ret0_80063c74 := $(CC1PSX44)
CC1_sb_setfields_800586cc := $(CC1PSX44)
CC1_set1_8005aebc := tools/psyq_cc1 4.3
CC1_set2_8005ae8c := tools/psyq_cc1 4.3
CC1_setbits2_8006125c := $(CC1PSX44)
CFLAGS_setbits2_8006125c := -O2 -G 8 -mno-split-addresses
CC1_setbits_80061234 := $(CC1PSX44)
CFLAGS_setbits_80061234 := -O2 -G 8 -mno-split-addresses
CC1_setbool_8006166c := $(CC1PSX44)
CC1_setcalls_8005871c := $(CC1PSX44)
CC1_setentry_80065aa8 := $(CC1PSX44)
CC1_setentry_80065b1c := $(CC1PSX44)
CC1_setfields3_80064f40 := $(CC1PSX44)
CC1_setfields_C_80065a88 := $(CC1PSX44)
CC1_setfields_F_80065adc := $(CC1PSX44)
CC1_setfields_G_80065afc := $(CC1PSX44)
CC1_setfields_L_80065abc := $(CC1PSX44)
CC1_setfields_M_80065858 := $(CC1PSX44)
CC1_setget_80059668 := $(CC1PSX44)
CFLAGS_setget_80059668 := -O2 -G 8 -mno-split-addresses
CC1_setifne_800602e0 := $(CC1PSX44)
CC1_setpair1_8005aeec := $(CC1PSX44)
CC1_setpair2_8005af0c := $(CC1PSX44)
CC1_setpair3_8005af2c := $(CC1PSX44)
CC1_setpair4_8005af4c := $(CC1PSX44)
CC1_setpair5_8005af6c := $(CC1PSX44)
CC1_setpair6_8005af8c := $(CC1PSX44)
CC1_setpair7_8005afac := $(CC1PSX44)
CC1_setpair8_8005afcc := $(CC1PSX44)
CC1_setregs_80059620 := $(CC1PSX44)
CC1_setter_8005e7ac := $(CC1PSX44)
CC1_setter_8005ef78 := $(CC1PSX44)
CFLAGS_setter_8005ef78 := -O2 -G 8 -mno-split-addresses
CC1_setter_80064f34 := $(CC1PSX44)
CC1_setvtable_8006427c := $(CC1PSX44)
CFLAGS_setvtable_8006427c := -O2 -G 8 -mno-split-addresses
CC1_setvtable_800669c4 := $(CC1PSX44)
CC1_sin_8005b058 := tools/psyq_cc1 4.3
CC1_sizecalc_80065244 := $(CC1PSX44)
CC1_spin_80064f00 := $(CC1PSX44)
CC1_storeidx_800595a8 := $(CC1PSX44)
CFLAGS_storeidx_800595a8 := -O2 -G 8 -mno-split-addresses
CC1_strcpy0_80058044 := $(CC1PSX44)
CC1_strcpy1_80058570 := $(CC1PSX44)
CC1_strcpy_800568dc := tools/psyq_cc1 4.3
CC1_strlen_8005692c := tools/psyq_cc1 4.3
CC1_structinit_80057490 := $(CC1PSX44)
CC1_stub_80062be4 := $(CC1PSX44)
CC1_switch_800659d4 := tools/psyq_cc1 4.3
CC1_threecall_80061054 := $(CC1PSX44)
CC1_veccalc_8005860c := $(CC1PSX44)
CC1_vtcall_800640c8 := $(CC1PSX44)
CC1_vtcall_80064110 := $(CC1PSX44)
CC1_vtdispatch_80057af4 := $(CC1PSX44)
CC1_vtdispatch_80057b54 := $(CC1PSX44)
CC1_vtdispatch_80057de0 := $(CC1PSX44)
CC1_vtsign_800585a4 := $(CC1PSX44)
CC1_vtwrite_80057bb4 := $(CC1PSX44)
CFLAGS_vtwrite_80057bb4 := -O2 -G 8 -mno-split-addresses
CC1_wrap3ret1_80056c68 := $(CC1PSX44)
CC1_wrap_80057314 := tools/psyq_cc1 4.3
CC1_wrap_80057378 := tools/psyq_cc1 4.3
CC1_zfill_80060128 := $(CC1PSX44)
CC1_zfill_8006030c := $(CC1PSX44)
CC1_zfill_800605b4 := $(CC1PSX44)

VENDOR_AS_STEMS += $(PSYQ44_GAME_STEMS) $(SDK_ASPSX_UNITS)
VENDOR_AS_OBJECTS := $(addprefix $(BUILD_DIR)/src/,$(addsuffix .o,$(VENDOR_AS_STEMS)))
$(VENDOR_AS_OBJECTS): private USE_VENDOR_AS := 1
ORACLE_INPUTS := tools/aspsx_oracle.py tools/maspsx-upstream/aspsx/util.py tools/psyq_real/wibo
$(VENDOR_AS_OBJECTS): tools/psyq_text_object.py tools/psyq_libmatch.py tools/func_index.py \
                      tools/psyq_real/4.3/ASPSX.EXE $(ORACLE_INPUTS)

CC1_project_vec32_onto_axis := $(CC1PSX44)
CFLAGS_project_vec32_onto_axis := -O2 -G 8

CC1_should_reload_round_assets := $(CC1PSX44)
CFLAGS_should_reload_round_assets := -O2 -G 8

CC1_update_cpu_car_count_choice := $(CC1PSX44)
CFLAGS_update_cpu_car_count_choice := -O2 -G 8

CC1_resolve_projectile_impact := $(CC1PSX44)
CFLAGS_resolve_projectile_impact := -O2 -G 8 -mno-split-addresses

CC1_update_special_weapon_regen := $(CC1PSX44)
CFLAGS_update_special_weapon_regen := -O2 -G 8

CC1_update_textured_quad_phase := $(CC1PSX44)
CFLAGS_update_textured_quad_phase := -O2 -G 8

CC1_apply_traveling_quad_contact := $(CC1PSX44)
CFLAGS_apply_traveling_quad_contact := -O2 -G 8

CC1_resolve_vehicle_contact_collisions := $(CC1PSX44)
CFLAGS_resolve_vehicle_contact_collisions := -O2 -G 8

CC1_calculate_spatial_volume := $(CC1PSX44)
CFLAGS_calculate_spatial_volume := -O2 -G 8

CC1_preview_menu_dithering := $(CC1PSX44)
CFLAGS_preview_menu_dithering := -O2 -G 8

CC1_update_music_volume_choice := $(CC1PSX44)
CFLAGS_update_music_volume_choice := -O2 -G 8

CC1_fire_sweet_tooth_special := $(CC1PSX44)
CFLAGS_fire_sweet_tooth_special := -O2 -G 8

CC1_count_computer_vehicles := $(CC1PSX44)
CFLAGS_count_computer_vehicles := -O2 -G 8

CC1_classify_participant_menu := $(CC1PSX44)
CFLAGS_classify_participant_menu := -O2 -G 8

CC1_toggle_attached_entity := $(CC1PSX44)
CFLAGS_toggle_attached_entity := -O2 -G 8
CC1_has_active_detonable_weapon := $(CC1PSX44)
CFLAGS_has_active_detonable_weapon := -O2 -G 8
CC1_get_controller_button_label := $(CC1PSX44)
CFLAGS_get_controller_button_label := -O2 -G 8
CC1_get_controller_button_glyph := $(CC1PSX44)
CFLAGS_get_controller_button_glyph := -O2 -G 8
CC1_find_controller_button_entry := $(CC1PSX44)
CFLAGS_find_controller_button_entry := -O1 -G 8

CC1_spawn_collision_corners := $(CC1PSX44)
CFLAGS_spawn_collision_corners := -O2 -G 8

CC1_update_match_end_mode := $(CC1PSX44)
CFLAGS_update_match_end_mode := -O2 -G 8

CC1_reset_vehicle_transform_and_motion := $(CC1PSX44)
CFLAGS_reset_vehicle_transform_and_motion := -O2 -G 8


CC1_hud_message_remove := $(CC1PSX44)
CFLAGS_hud_message_remove := -O2 -G 8

CC1_hud_message_panel := $(CC1PSX44)
CFLAGS_hud_message_panel := -O2 -G 8

CC1_vehicle_roster := $(CC1PSX41)
CFLAGS_vehicle_roster := -O2 -G 8

CC1_vehicle_roster_remove := $(CC1PSX44)
CFLAGS_vehicle_roster_remove := -O2 -G 8


CC1_actor_path_to_node := $(CC1PSX44)
CFLAGS_actor_path_to_node := -O2 -G 8
ASPSXFLAGS_actor_path_to_node := -0

CC1_actor_roaming_path := $(CC1PSX44)
CFLAGS_actor_roaming_path := -O2 -G 8
ASPSXFLAGS_actor_roaming_path := -0


CC1_gpusend_8005ee8c := $(CC1PSX44)
CFLAGS_gpusend_8005ee8c := -O2 -G 8


CC1_func_8005F5D8 := $(CC1PSX44)
CFLAGS_func_8005F5D8 := -O2 -G 0 -mno-split-addresses -fno-schedule-insns

CC1_func_80056CD0 := $(CC1PSX44)
CFLAGS_func_80056CD0 := -O2 -G 0 -mno-split-addresses -fno-schedule-insns2

CC1_traveling_quad := $(CC1PSX44)
CFLAGS_traveling_quad := -O2 -G 8

CC1_spu_delay := $(CC1PSX44)
CFLAGS_spu_delay := -O2 -G 8

CC1_spu_transfer_address := $(CC1PSX41)
CFLAGS_spu_transfer_address := -O2 -G 0 -fpic


CC1_menu_grid := $(CC1PSX44)
CFLAGS_menu_grid := -O2 -G 8
ASPSXFLAGS_menu_grid := -0

CC1_controller_bindings := $(CC1PSX44)
CFLAGS_controller_bindings := -O2 -G 8 -ffunction-sections

CC1_controller_poll := $(CC1PSX44)
CFLAGS_controller_poll := -O2 -G 8 -fno-strength-reduce

CC1_loading_progress := $(CC1PSX44)
CFLAGS_loading_progress := -O2 -G 8
ASPSXFLAGS_loading_progress := -0

CC1_disc_file_read := $(CC1PSX44)
CFLAGS_disc_file_read := -O2 -G 0
ASPSXFLAGS_disc_file_read := -0

CC1_match_end_limit_menu := $(CC1PSX44)
CFLAGS_match_end_limit_menu := -O2 -G 8

CC1_cpu_car_count_menu := $(CC1PSX44)
CFLAGS_cpu_car_count_menu := -O2 -G 0

CC1_menu_options := $(CC1PSX44)
CFLAGS_menu_options := -O2 -G 0

CC1_level_preview_asset := $(CC1PSX44)
CFLAGS_level_preview_asset := -O2 -G 8


CC1_structinit_800573dc := $(CC1PSX44)
CFLAGS_structinit_800573dc := -O2 -G 8
CC1_ptrget_800605f0 := $(CC1PSX44)
CFLAGS_ptrget_800605f0 := -O2 -G 8


# PsyQ SDK library functions assembled via maspsx --aspsx-version=2.56
CC1_set_init_pad_flag := $(CC1PSX44)
CFLAGS_set_init_pad_flag := -O2 -G 8

CC1_cd_getsector := $(CC1PSX44)
CFLAGS_cd_getsector := -O2 -G 8

CC1_pad_mtap_chk_eng_cmd := tools/psyq_cc1 4.3
CFLAGS_pad_mtap_chk_eng_cmd := -O2 -G 8

# PsyQ SDK library functions assembled directly via stock GNU as (MIPS-I move=addu)
GAS_LIB_STEMS := set_graph_debug cd_init cd_init_intr func_8005EF84 libc2_puts vsync func_800600B0 spu_start spu_init spu_quit spu_note_to_pitch func_800648F8 reset_graph func_80064310 func_80058078 func_80058EBC pad_start_com func_8005D8FC func_800596BC func_8005996C func_8005ABCC func_8005AD04 cd_control cd_control_f cd_control_b func_8005DE58 func_8005E0D8 func_8005EC24 func_8005F0BC cd_read_mode func_80060A2C spu_set_key func_800645C4 func_80064BF8 func_80065D8C mtap_recv_auto log_gpu_image_rect func_80062C44 func_8006369C r_sioremove

CC1_set_graph_debug := $(CC1PSX44)
CFLAGS_set_graph_debug := -O2 -G 0 -mno-split-addresses

CC1_cd_init := tools/psyq_cc1 4.3
CFLAGS_cd_init := -O2 -G 0

CC1_cd_init_intr := tools/psyq_cc1 4.3
CFLAGS_cd_init_intr := -O2 -G 0

CC1_func_8005EF84 := tools/psyq_cc1 4.3
CFLAGS_func_8005EF84 := -O2 -G 0

CC1_libc2_puts := tools/psyq_cc1 4.3
CFLAGS_libc2_puts := -O2 -G 0

CC1_vsync := tools/psyq_cc1 4.3
CFLAGS_vsync := -O2 -G 0

CC1_func_800600B0 := $(CC1PSX44)
CFLAGS_func_800600B0 := -O2 -G 0 -mno-split-addresses

CC1_spu_start := tools/psyq_cc1 4.3
CFLAGS_spu_start := -O2 -G 0

CC1_spu_init := $(CC1PSX41)
CFLAGS_spu_init := -O2 -G 0 -fpic

CC1_spu_quit := tools/psyq_cc1 4.3
CFLAGS_spu_quit := -O2 -G 0

CC1_spu_set_voice_attr := $(CC1PSX44)
CFLAGS_spu_set_voice_attr := -O2 -G 8 -mno-split-addresses

CC1_spu_note_to_pitch := tools/psyq_cc1 4.3
CFLAGS_spu_note_to_pitch := -O2 -G 0

CC1_func_800648F8 := $(CC1PSX44)
CFLAGS_func_800648F8 := -O2 -G 0 -mno-split-addresses

CC1_reset_graph := $(CC1PSX44)
CFLAGS_reset_graph := -O2 -G 0 -mno-split-addresses

CC1_func_80064310 := tools/psyq_cc1 4.3
CFLAGS_func_80064310 := -O2 -G 0

CC1_func_80058078 := $(CC1PSX41)
CFLAGS_func_80058078 := -O2 -G 0 -fpic

CC1_func_80058EBC := $(CC1PSX41)
CFLAGS_func_80058EBC := -O2 -G 0 -fpic

CC1_pad_start_com := $(CC1PSX41)
CFLAGS_pad_start_com := -O2 -G 0 -fpic

CC1_func_8005D8FC := $(CC1PSX41)
CFLAGS_func_8005D8FC := -O2 -G 0 -fpic

CC1_func_800596BC := $(CC1PSX41)
CFLAGS_func_800596BC := -O2 -G 0 -fpic

CC1_func_8005996C := $(CC1PSX41)
CFLAGS_func_8005996C := -O2 -G 0 -fpic -mhard-float

CC1_func_8005ABCC := $(CC1PSX41)
CFLAGS_func_8005ABCC := -O2 -G 0 -fpic

CC1_func_8005AD04 := $(CC1PSX41)
CFLAGS_func_8005AD04 := -O2 -G 0 -fpic

CC1_cd_control := tools/psyq_cc1 4.3
CFLAGS_cd_control := -O2 -G 0

CC1_cd_control_f := tools/psyq_cc1 4.3
CFLAGS_cd_control_f := -O2 -G 0

CC1_cd_control_b := tools/psyq_cc1 4.3
CFLAGS_cd_control_b := -O2 -G 0

CC1_func_8005DE58 := tools/psyq_cc1 4.3
CFLAGS_func_8005DE58 := -O2 -G 0 -fno-expensive-optimizations

CC1_func_8005E0D8 := tools/psyq_cc1 4.3
CFLAGS_func_8005E0D8 := -O2 -G 0 -fno-expensive-optimizations

CC1_func_8005EC24 := $(CC1PSX41)
CFLAGS_func_8005EC24 := -O2 -G 0 -fpic -fno-expensive-optimizations

CC1_func_8005F0BC := $(CC1PSX41)
CFLAGS_func_8005F0BC := -O2 -G 0 -fpic

CC1_cd_read_mode := $(CC1PSX41)
CFLAGS_cd_read_mode := -O2 -G 0 -fpic

CC1_func_80060A2C := $(CC1PSX41)
CFLAGS_func_80060A2C := -O2 -G 0 -fpic

CC1_spu_set_key := $(CC1PSX41)
CFLAGS_spu_set_key := -O2 -G 0 -fpic

CC1_func_800645C4 := $(CC1PSX41)
CFLAGS_func_800645C4 := -O2 -G 0 -fpic

CC1_func_80064BF8 := $(CC1PSX41)
CFLAGS_func_80064BF8 := -O2 -G 0 -fpic

CC1_func_80065D8C := $(CC1PSX41)
CFLAGS_func_80065D8C := -O2 -G 0 -fpic

CC1_mtap_recv_auto := $(CC1PSX41)
CFLAGS_mtap_recv_auto := -O2 -G 0 -fpic -fno-cse-skip-blocks

CC1_pad_mtap_fail_auto := $(CC1PSX44)
CFLAGS_pad_mtap_fail_auto := -O2 -G 8

CC1_log_gpu_image_rect := $(CC1PSX44)
CFLAGS_log_gpu_image_rect := -O2 -G 0 -mno-split-addresses

VENDOR_AS_STEMS += func_8005F9E4
CC1_func_8005F9E4 := $(CC1PSX41)
CFLAGS_func_8005F9E4 := -O2 -G 8

CC1_func_80062C44 := $(CC1PSX41)
CFLAGS_func_80062C44 := -O2 -G 0 -fpic

CC1_func_8006369C := $(CC1PSX41)
CFLAGS_func_8006369C := -O2 -G 0 -fpic

CC1_r_sioremove := $(CC1PSX41)
CFLAGS_r_sioremove := -O2 -G 0 -fpic

# Preserve the procedure descriptors and their relocations in the former maspsx objects.
$(addprefix $(BUILD_DIR)/src/,$(addsuffix .o,$(SDK_GAS_PDR_UNITS))): private GAS_PDR_FLAG := -mpdr
GAS_LIB_STEMS += $(SDK_GAS_MIPS1_UNITS) $(SDK_GAS_PDR_UNITS)
GAS_LIB_OBJECTS := $(addprefix $(BUILD_DIR)/src/,$(addsuffix .o,$(GAS_LIB_STEMS)))
$(GAS_LIB_OBJECTS): private USE_GAS_LIB := 1
$(GAS_LIB_OBJECTS): include/mips1_move.inc

# PsyQ SDK library functions assembled via unmodified historical GNU as 2.8.1
# (secondary evidence tier, 0 strict stock-assembler credit; build with tools/build_gas_281.sh).
GAS_281_LIB_STEMS := spu_fset_rxxa comb_control

CC1_spu_fset_rxxa := $(CC1PSX41)
CFLAGS_spu_fset_rxxa := -O2 -G 0 -fpic

CC1_comb_control := $(CC1PSX41)
CFLAGS_comb_control := -O2 -G 1 -fpic

GAS_281_LIB_OBJECTS := $(addprefix $(BUILD_DIR)/src/,$(addsuffix .o,$(GAS_281_LIB_STEMS)))
$(GAS_281_LIB_OBJECTS): private USE_GAS_281_LIB := 1
$(GAS_281_LIB_OBJECTS): $(GAS_281)

# The -G setting here is for the assembler.
MASPSX_G0_STEMS := calc_80059e58 call_8005a488 condcall_8005acc8 condfp_800642a8 entity_storage \
	flagcall_80065a28 fourcall_80064580 func_80059BCC func_8005F9E4 func_80060010 func_8006169C \
	func_80063F14 func_80065C54 heap_cursor link_timeout multicall_80056c98 poll_8005f76c \
	pollwait_80064e70 state_80063d50 vtcall_8005fa8c vtcall_8005fabc vtcall_8005faec \
	vtcall_8005fb1c vtcall_8005fb50 vtcall_8005fb80 vtcall_8005fbb0 wait_80056d80
$(addprefix $(BUILD_DIR)/src/,$(addsuffix .o,$(MASPSX_G0_STEMS))): private MASPSX_ASFLAGS = $(filter-out -G%,$(ASFLAGS)) -G0

MASPSX_G2_STEMS := func_80057750 init_8006021c init_8006033c
$(addprefix $(BUILD_DIR)/src/,$(addsuffix .o,$(MASPSX_G2_STEMS))): private MASPSX_ASFLAGS = $(filter-out -G%,$(ASFLAGS)) -G2

# Use the same per-object compiler selection as the recipe. The wrapper's
# version argument chooses the executable, including the capitalized 4.6 name.
compiler-inputs = $(firstword $(1)) \
    $(if $(filter tools/cc1psx44,$(1)),tools/psyq_real/wibo tools/psyq_real/4.4/cc1psx.exe) \
    $(if $(filter tools/psyq_cc1,$(1)),$(ORACLE_INPUTS) tools/psyq_real/$(word 2,$(1))/$(if $(filter 4.6,$(1)),CC1PSX.EXE,cc1psx.exe))

# Resolve these prerequisites after Make knows the tools selected for each object.
.SECONDEXPANSION:
$(C_OBJS): $(CPP_PSYQ) $$(call compiler-inputs,$$(call get-cc1,$$@))
$(C_OBJS): $$(if $$(or $$(USE_VENDOR_AS),$$(USE_GAS_LIB),$$(USE_GAS_281_LIB)),,$$(MASPSX_DIR)/maspsx.py $$(MASPSX_DIR)/maspsx/__init__.py)

-include $(EXISTING_DEPFILES)
