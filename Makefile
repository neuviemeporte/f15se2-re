MZRE := mzretools
MZRETOOLDIR := $(MZRE)/tools
DOSBOX ?= dosbox
DOSBUILD := DOSBOX=$(DOSBOX) $(MZRETOOLDIR)/dosbuild.sh
DISASM := $(MZRETOOLDIR)/disasm.sh
ASSEMBLER ?= UASM
ifeq ($(ASSEMBLER),JWasm)
ASMDIR := JWasm
ASM := $(ASMDIR)/build/GccUnixR/jwasm
ASM_BUILD_CMD := make -f GccUnix.mak -j
else
ASMDIR := UASM
ASM := $(ASMDIR)/GccUnixR/uasm
ASM_BUILD_CMD := make -j
endif
MZDIFF := $(MZRE)/debug/mzdiff
MZHDR := $(MZRE)/debug/mzhdr
TOOLDIR := tools
CXXFLAGS := -Wfatal-errors
# UASM/JWasm: no copyright info, 8086 instructions, MASM compatibility
ASMFLAGS := -q -0 -Zm
# DOS C compiler: no stack probes, debug mode
C_TOOLCHAIN ?= msc510
MSC_CFLAGS ?= /Gs /Zi /Id:\f15-se2
# DOS assembler
ASM_TOOLCHAIN ?= masm510
# masm: suppress output in case of successful assembly
ASFLAGS := /t
# DOS linker
LINK_TOOLCHAIN ?= msc510
# ms link: verbose, create mapfile
LINKFLAGS := /M /I
DOSDIR := dos
TOOLCHAIN_DIR := $(DOSDIR)/$(C_TOOLCHAIN)
VERIFY_FLAGS := --loose --ctx 20
# optional verbosity parameter (--verbose/--debug etc.)
V ?=

SRCDIR := src
BUILDDIR := build
MAPDIR := map
DEBUGDIR := debug_build
HDRFILES := log.h pointers.h offsets.h comm.h slot.h const.h struct.h \
	$(addprefix loader/,dosfunc.h biosfunc.h overlay.h f15util.h)
HDRS := $(addprefix $(SRCDIR)/,$(HDRFILES))

asmobj = $(addprefix $(1)/,$(2:.asm=.obj))
cobj = $(addprefix $(1)/,$(2:.c=.obj))

.PHONY: f15-se2 clean verify verify-start verify-egame verify-end verify-strict verify-exact verify-exact-start verify-exact-egame verify-exact-end verify-md5 test start debug debug-start debug-end debug-egame f15-tools noasm noasm-f15 noasm-start noasm-egame noasm-end release test-noasm test-driver test-driver-recorded record-driver
all: f15-se2

#
# main executable, aka loader, replacement for f15.com and su.exe combined
#
MAIN_EXE := $(BUILDDIR)/f15.exe
MAIN_SRCS := f15.c dosfunc.c biosfunc.c log.c overlay.c f15util.c
MAIN_OBJS := $(call cobj,$(BUILDDIR),$(MAIN_SRCS))
# The launcher's diagnostics are always-on (unlike the matched binaries, which
# compile logging out), so build it with DEBUG to keep the Log* calls live.
$(MAIN_OBJS): MSC_CFLAGS := /Gs /Zi /Id:\f15-se2 /DDEBUG

$(MAIN_EXE): | $(BUILDDIR)
$(MAIN_EXE): $(MAIN_OBJS)
	@$(DOSBUILD) link $(LINK_TOOLCHAIN) -i $(MAIN_OBJS) -o $@ -f "$(LINKFLAGS)"

#
# Modules that the programs share. Each has its own data, and they are linked in
# the order of the originals. Some differ between the programs, so they are
# assembled or compiled for each.
#
SHARED_C := text.c files.c pictures.c memory.c
SHARED_ASM := strmem.asm slots.asm draw2d.asm joystick.asm cbreak.asm fileio.asm picshow.asm picdec.asm dosmem.asm unpack.asm
SHARED_COBJ := $(call cobj,$(BUILDDIR),$(SHARED_C))
SHARED_DBG_OBJ := $(call cobj,$(DEBUGDIR),$(SHARED_C)) $(call asmobj,$(DEBUGDIR),$(SHARED_ASM))
# They replace some C library functions, which needs /NOE
$(BUILDDIR)/start.exe $(BUILDDIR)/end.exe $(BUILDDIR)/egame.exe $(DEBUGDIR)/start.exe $(DEBUGDIR)/end.exe $(DEBUGDIR)/egame.exe: LINKFLAGS := /M /I /NOE
sharedobj = $(addprefix $(BUILDDIR)/,$(addsuffix .obj,$(1)))
$(SHARED_COBJ) $(call cobj,$(DEBUGDIR),$(SHARED_C)): $(SRCDIR)/shared/common.h
TABLES_OBJ := stgen.obj egframe.obj endata.obj
$(foreach dir,$(BUILDDIR) $(DEBUGDIR) noasm_build,$(addprefix $(dir)/,$(TABLES_OBJ))): $(SRCDIR)/shared/tables.h
$(call sharedobj,text): MSC_CFLAGS := /Gs /Zi /I.. /Id:\f15-se2
$(call sharedobj,files pictures memory): MSC_CFLAGS := /Gs /I.. /Id:\f15-se2
$(call cobj,$(DEBUGDIR),text.c): MSC_CFLAGS := /Gs /Zi /I.. /Id:\f15-se2 /DDEBUG
$(call cobj,$(DEBUGDIR),files.c pictures.c memory.c): MSC_CFLAGS := /Gs /w /I.. /Id:\f15-se2 /DDEBUG
# These store zeros in _BSS, like the original, which UASM warns about
$(BUILDDIR)/picdec.obj $(DEBUGDIR)/picdec.obj $(BUILDDIR)/unpack.obj $(DEBUGDIR)/unpack.obj: ASMFLAGS += -W1
$(BUILDDIR)/stovlld.obj $(DEBUGDIR)/stovlld.obj: ASMFLAGS += -DLOADER
$(BUILDDIR)/sttimer.obj $(DEBUGDIR)/sttimer.obj: ASMFLAGS += -DMUSIC
EGAME_OWN_OBJ := egovlld.obj egtimer.obj egpicdec.obj
$(addprefix $(BUILDDIR)/,$(EGAME_OWN_OBJ)) $(addprefix $(DEBUGDIR)/,$(EGAME_OWN_OBJ)): ASMFLAGS += -DEGAME -W1
define shared_asm_rules
$(1)/stovlld.obj $(1)/enovlld.obj $(1)/egovlld.obj: $(SRCDIR)/shared/ovlload.asm | $(1) $(ASM)
	$$(ASM) $$(ASMFLAGS) -Fo$$@ $$<
$(1)/sttimer.obj $(1)/entimer.obj $(1)/egtimer.obj: $(SRCDIR)/shared/timer.asm | $(1) $(ASM)
	$$(ASM) $$(ASMFLAGS) -Fo$$@ $$<
$(1)/egpicdec.obj: $(SRCDIR)/shared/picdec.asm | $(1) $(ASM)
	$$(ASM) $$(ASMFLAGS) -Fo$$@ $$<
endef
$(eval $(call shared_asm_rules,$(BUILDDIR)))
$(eval $(call shared_asm_rules,$(DEBUGDIR)))
# egame's copy of pictures.c is not optimised
$(BUILDDIR)/egpictur.obj: MSC_CFLAGS := /Od /I.. /Id:\f15-se2
$(BUILDDIR)/egpictur.obj: $(SRCDIR)/shared/pictures.c $(SRCDIR)/shared/common.h $(HDRS) | $(BUILDDIR)
	@$(DOSBUILD) cc $(C_TOOLCHAIN) -i $< -o $@ -f "$(MSC_CFLAGS)"

#
# start.exe reconstruction
#
START_EXE := $(BUILDDIR)/start.exe
START_MAP := $(MAPDIR)/start.map
START_LINKMAP := $(BUILDDIR)/start.map:link
START_ASM := sttitle.asm
START_SRC := stmain.c stmissn.c stsprit.c stpilot.c stterr.c st3dload.c stgen.c stdata.c
START_BASEHDR = $(addprefix $(SRCDIR)/,shared/globals.h sttypes.h stdata.h stcode.h stmain.h stmissn.h stsprit.h stpilot.h stterr.h st3dload.h stgen.h)
START_COBJ := $(call cobj,$(BUILDDIR),$(START_SRC))
# In the order of map/start.map
START_OBJ := $(call sharedobj,stmain stmissn stsprit text sttimer sttitle stpilot \
	strmem stovlld slots joystick draw2d cbreak files fileio pictures picshow picdec memory dosmem \
	stterr st3dload unpack stgen stdata)

# reference and target entrypoints (offset of main()) for binary comparison
START_VRF_REF := bin/start.exe
START_VRF_REFEP := main
START_VRF_TGTEP := main

$(START_COBJ): $(START_BASEHDR)
$(BUILDDIR)/stpilot.obj: MSC_CFLAGS := /Gs /Id:\f15-se2
$(BUILDDIR)/stterr.obj: MSC_CFLAGS := /Gs /Zi /Id:\f15-se2
$(BUILDDIR)/st3dload.obj: MSC_CFLAGS := /Gs /Id:\f15-se2
$(BUILDDIR)/stsprit.obj: MSC_CFLAGS := /Gs /Id:\f15-se2
$(BUILDDIR)/stgen.obj: MSC_CFLAGS := /Gs /Zi /Id:\f15-se2

$(START_EXE): | $(BUILDDIR)
$(START_EXE): $(START_OBJ)
	@$(DOSBUILD) link $(LINK_TOOLCHAIN) -i $(START_OBJ) -o $@ -f "$(LINKFLAGS)"

# start.exe debug build
START_DEBUG := $(DEBUGDIR)/start.exe
# Set AUTOSTART=1 to build start.exe that skips the menu UI and chains
# straight into egame.exe (DEBUG_AUTOSTART block in stmain.c) — useful for
# runtime-testing egame changes without navigating the menus by hand.
AUTOSTART ?=
$(START_DEBUG): MSC_CFLAGS += /DDEBUG
$(DEBUGDIR)/stmain.obj: MSC_CFLAGS := /Gs /Zi /Id:\f15-se2 /DDEBUG $(if $(AUTOSTART),/DDEBUG_AUTOSTART)
START_DBG_OBJ := $(call cobj,$(DEBUGDIR),$(START_SRC)) $(call asmobj,$(DEBUGDIR),$(START_ASM)) $(SHARED_DBG_OBJ) $(DEBUGDIR)/stovlld.obj $(DEBUGDIR)/sttimer.obj $(DEBUGDIR)/log.obj
$(START_DBG_OBJ): $(START_BASEHDR)
$(START_DBG_OBJ): ASMFLAGS += -DDEBUG
$(START_DEBUG): $(DEBUGDIR) $(START_DBG_OBJ)
	@$(DOSBUILD) link $(LINK_TOOLCHAIN) -i $(START_DBG_OBJ) -o $@ -f "$(LINKFLAGS)" -l "slibce.lib"
	@if [ -n "$(F15_TESTDIR)" ]; then \
	    echo "Copying $@ to $(F15_TESTDIR)"; \
	    cp $@ "$(F15_TESTDIR)"; \
		ls -l $(F15_TESTDIR)/start.exe; \
	fi

#
# start.exe NO_ASM build
#
NOASMDIR := noasm_build
# BUGFIX fixes bugs of the original. STRICT_TYPES changes types and arguments that MSC accepts but a C++
# compiler does not, without a difference in what the game does.
NOASM_DEFS := /DNO_ASM /DBUGFIX /DSTRICT_TYPES
START_NOASM := $(NOASMDIR)/start.exe
NOASM_SRC := $(START_SRC) slottram.c ovlpatch.c
NOASM_SHARED_SRC := file_io.c timer.c miscimpl.c drawimpl.c picimpl.c ovlimpl.c asmdata.c
NOASM_SHARED_COBJ := $(call cobj,$(NOASMDIR),$(SHARED_C))
NOASM_COBJ := $(call cobj,$(NOASMDIR),$(NOASM_SRC)) $(addprefix $(NOASMDIR)/,$(NOASM_SHARED_SRC:.c=.obj))
NOASM_OBJ := $(NOASM_COBJ) $(NOASM_SHARED_COBJ) $(NOASMDIR)/egregsh.obj
$(NOASM_COBJ): $(START_BASEHDR)
# /Ox breaks the timer-polled busy-waits (MSC 5.1 hoists the non-volatile poll
# out of the loop and its `volatile` is non-functional), so stay at /Gs.
$(NOASM_COBJ): MSC_CFLAGS := /Gs /Id:\f15-se2 $(NOASM_DEFS)
$(NOASM_SHARED_COBJ): $(SRCDIR)/shared/common.h
$(NOASM_SHARED_COBJ): MSC_CFLAGS := /Gs /I.. /Id:\f15-se2 $(NOASM_DEFS)
$(START_NOASM): | $(NOASMDIR)
$(START_NOASM): $(NOASM_OBJ)
	@$(DOSBUILD) link $(LINK_TOOLCHAIN) -i $(NOASM_OBJ) -o $@ -f "$(LINKFLAGS)" -l "slibce.lib"
	@if [ -n "$(F15_TESTDIR)" ]; then \
	    echo "Copying $@ to $(F15_TESTDIR)"; \
	    cp $@ "$(F15_TESTDIR)"; \
		ls -l $(F15_TESTDIR)/start.exe; \
	fi

#
# f15.exe NO_ASM build (virtual gfx overlay — no Mgraphic.exe required)
#
F15_NOASM := $(NOASMDIR)/f15.exe
NOASM_F15_SRC := f15.c dosfunc.c biosfunc.c log.c overlay.c f15util.c gfx_impl.c gfx_blit.c
NOASM_F15_COBJ := $(call cobj,$(NOASMDIR),$(NOASM_F15_SRC))
# regshim.asm: register-call ABI glue for the register-passed gfx slots
NOASM_F15_OBJ := $(NOASM_F15_COBJ) $(NOASMDIR)/regshim.obj
# Not byte-matched against an original (no verify target), so build for
# maximum optimization. /Ox = max opt favoring speed (implies /Gs).
$(NOASM_F15_COBJ): MSC_CFLAGS := /Ox /Id:\f15-se2 $(NOASM_DEFS) /DDEBUG
# The pixel loops use the memset/memcpy intrinsics on far pointers, which takes the
# compact model (/AC). Its code is near, so it links with the small model; /Zl drops
# the record that would pull in the compact model's own library.
$(NOASMDIR)/gfx_blit.obj: MSC_CFLAGS := /Ox /AC /Zl /Id:\f15-se2 $(NOASM_DEFS)
$(F15_NOASM): | $(NOASMDIR)
$(F15_NOASM): $(NOASM_F15_OBJ)
	@$(DOSBUILD) link $(LINK_TOOLCHAIN) -i $(NOASM_F15_OBJ) -o $@ -f "$(LINKFLAGS)"

$(NOASMDIR):
	mkdir -p $@

$(NOASMDIR)/%.obj: $(SRCDIR)/%.c $(HDRS) | $(NOASMDIR)
	@$(DOSBUILD) cc $(C_TOOLCHAIN) -i $< -o $@ -f "$(MSC_CFLAGS)"

$(NOASMDIR)/%.obj: $(SRCDIR)/shared/%.c $(HDRS) | $(NOASMDIR)
	@$(DOSBUILD) cc $(C_TOOLCHAIN) -i $< -o $@ -f "/Gs /I.. /Id:\f15-se2 $(NOASM_DEFS)"

$(NOASMDIR)/%.obj: $(SRCDIR)/%.asm | $(NOASMDIR) $(ASM)
	$(ASM) $(ASMFLAGS) -Fo$@ $<

#
# egame.exe NO_ASM build (virtual gfx overlay)
#
EGAME_NOASM := $(NOASMDIR)/egame.exe
# Source set mirrors CMakeLists.txt's EGAME_SOURCES: the full eg*.c list plus
# egstubs.c (C stand-ins for the not-yet-migrated asm helpers) and the gfx
# trampolines (slottram.c/ovlpatch.c).
EGAME_NOASM_SRC := egmain.c egskygnd.c egframe.c eg3dview.c eg3dproj.c eg3dgrid.c eg3dload.c eg3dmap.c eg3dvp.c eg3dcam.c egflight.c egthreat.c egcombat.c egtacmap.c egdraw.c egscope.c egtarget.c egmath.c egkeys.c egdata.c egfarbuf.c eg3dmath.c eghudr.c eg3drast.c egsys.c egtick.c eginput.c egstubs.c slottram.c ovlpatch.c
# Shared gfx-slot / timer / misc / file / pic / overlay basics, the same C
# implementations noasm-start and noasm-end use. egame keeps its own string helpers
# in egdraw.c, so it omits text.c (which would redefine drawStringCentered).
# egstubs.c then only covers the egame-specific asm helpers that have no shared C
# implementation.
EGAME_NOASM_SHARED := timer.c miscimpl.c drawimpl.c picimpl.c ovlimpl.c file_io.c files.c pictures.c
EGAME_NOASM_COBJ := $(call cobj,$(NOASMDIR),$(EGAME_NOASM_SRC)) $(addprefix $(NOASMDIR)/,$(EGAME_NOASM_SHARED:.c=.obj))
EGAME_NOASM_OBJ := $(EGAME_NOASM_COBJ) $(NOASMDIR)/egregsh.obj
# /Os (favour size) keeps the egame C + shared basics inside the 64K _TEXT.
$(EGAME_NOASM_COBJ): MSC_CFLAGS := /Gs /Os /Id:\f15-se2 $(NOASM_DEFS)
# timer.c stays at /Gs: MSC's size/speed optimiser hoists its timer-polled
# busy-waits (its `volatile` is non-functional in 5.1), breaking frame pacing.
$(NOASMDIR)/timer.obj: MSC_CFLAGS := /Gs /Id:\f15-se2 $(NOASM_DEFS)
# The HUD and the 3D renderer are too large for the shared _TEXT, so they each get
# their own code segment (/NT). MSC emits near calls to its `long` math helpers in
# the small model, which can't leave the segment; the medium model (/AM) makes them
# far calls, to the copies in mlibcr.lib. /Zl drops the default library record, which
# would name the medium model's combined library.
$(NOASMDIR)/eghudr.obj: MSC_CFLAGS := /Gs /Ot /AM /Zl /Id:\f15-se2 $(NOASM_DEFS) /NT EGHUD_TEXT
$(NOASMDIR)/eg3drast.obj: MSC_CFLAGS := /Gs /Ot /AM /Zl /Id:\f15-se2 $(NOASM_DEFS) /NT EG3D_TEXT
# egtick.c (per-tick timer hook) lives in its own far segment: shared _TEXT is
# full and the hook is reached via a far function pointer (segment irrelevant).
$(NOASMDIR)/egtick.obj: MSC_CFLAGS := /Gs /Os /Id:\f15-se2 $(NOASM_DEFS) /NT EGTICK_TEXT
$(EGAME_NOASM): | $(NOASMDIR)
$(EGAME_NOASM): $(EGAME_NOASM_OBJ)
	@$(DOSBUILD) link $(LINK_TOOLCHAIN) -i $(EGAME_NOASM_OBJ) -o $@ -f "$(LINKFLAGS)" -l "slibce.lib mlibcr.lib"

#
# egame.exe reconstruction
#
EGAME_EXE := $(BUILDDIR)/egame.exe
EGAME_MAP := $(MAPDIR)/egame.map
EGAME_LINKMAP := $(BUILDDIR)/egame.map:link
# In the NO_ASM build eg3drast.c replaces egclip, eghoriz, egscene, egmodel and egraster, eg3dmath.c and
# egsys.c egtrig, egsys.c egloop, eghudr.c eghud and eginput.c egkbd.
EGAME_ASM := egdgtl.asm egclip.asm eghoriz.asm egscene.asm egmodel.asm egtrig.asm egraster.asm egloop.asm eghud.asm \
	egkbd.asm egline.asm egfarbu2.asm
# egmain.c split after gfxInit so drawHorizonGradient (egskygnd.c) links between
# gfxInit and updateMission, matching its early position in map/egame.map.
# The reference build gets world3dData/aircraftModels from egfarbu2.asm (two distinct
# symbols at fixed offsets); the NO_ASM build uses egfarbuf.c (single buffer) instead.
EGAME_SRC := egmain.c egskygnd.c egframe.c eg3dview.c eg3dproj.c eg3dgrid.c eg3dload.c eg3dmap.c eg3dvp.c eg3dcam.c egflight.c egthreat.c egcombat.c egtacmap.c egdraw.c egscope.c egtarget.c egmath.c egkeys.c egdata.c egvga.c
EGAME_BASEHDR = $(addprefix $(SRCDIR)/,shared/globals.h egtypes.h egdata.h egcode.h eg3dcam.h eg3dgrid.h eg3dload.h eg3dmap.h eg3dproj.h eg3dview.h eg3dvp.h egcombat.h egflight.h egframe.h egkeys.h egmath.h egskygnd.h egtacmap.h egdraw.h egtarget.h egthreat.h egscope.h)
EGAME_COBJ := $(call cobj,$(BUILDDIR),$(EGAME_SRC))
# In the order of map/egame.map
EGAME_OBJ := $(call sharedobj,egmain egdgtl egskygnd egovlld egframe slots eg3dview eg3dproj eg3dgrid eg3dload egclip \
	eg3dmap eghoriz egscene eg3dvp eg3dcam egmodel egtrig egraster cbreak egloop egtimer egvga eghud joystick egkbd \
	egflight egthreat egcombat egtacmap egdraw egscope egtarget egmath egkeys egline files fileio egpictur picshow egpicdec \
	egdata egfarbu2)
$(EGAME_EXE): | $(BUILDDIR)
$(EGAME_EXE): $(EGAME_OBJ)
	@$(DOSBUILD) link $(LINK_TOOLCHAIN) -i $(EGAME_OBJ) -o $@ -f "$(LINKFLAGS)" -l "slibce.lib"

$(EGAME_COBJ): $(EGAME_BASEHDR)
$(BUILDDIR)/egmain.obj: MSC_CFLAGS := /Gs /Zi /Id:\f15-se2
$(BUILDDIR)/egframe.obj: MSC_CFLAGS := /Gs /Zi /Id:\f15-se2
$(BUILDDIR)/egskygnd.obj: MSC_CFLAGS := /Gs /Id:\f15-se2
$(BUILDDIR)/eg3dproj.obj: MSC_CFLAGS := /Gs /Zi /Id:\f15-se2
$(BUILDDIR)/eg3dgrid.obj: MSC_CFLAGS := /Gs /Zi /Id:\f15-se2
$(BUILDDIR)/eg3dload.obj: MSC_CFLAGS := /Gs /Zi /Id:\f15-se2
$(BUILDDIR)/eg3dvp.obj: MSC_CFLAGS := /Gs /Zi /Ot /Id:\f15-se2
$(BUILDDIR)/egvga.obj: MSC_CFLAGS := /Id:\f15-se2
$(BUILDDIR)/egflight.obj: MSC_CFLAGS := /Gs /Zi /Id:\f15-se2
$(BUILDDIR)/egthreat.obj: MSC_CFLAGS := /Gs /Id:\f15-se2
$(BUILDDIR)/egtacmap.obj: MSC_CFLAGS := /Gs /Zi /Id:\f15-se2
$(BUILDDIR)/egdraw.obj: MSC_CFLAGS := /Gs /Zi /Id:\f15-se2
$(BUILDDIR)/egkeys.obj: MSC_CFLAGS := /Gs /Zi /Id:\f15-se2
$(BUILDDIR)/eg3dview.obj: MSC_CFLAGS := /Gs /Id:\f15-se2
$(BUILDDIR)/eg3dmap.obj: MSC_CFLAGS := /Gs /Id:\f15-se2
$(BUILDDIR)/eg3dcam.obj: MSC_CFLAGS := /Gs /Id:\f15-se2
$(BUILDDIR)/egcombat.obj: MSC_CFLAGS := /Gs /Id:\f15-se2
$(BUILDDIR)/egscope.obj: MSC_CFLAGS := /Gs /Id:\f15-se2
$(BUILDDIR)/egtarget.obj: MSC_CFLAGS := /Gs /Zi /Id:\f15-se2
$(BUILDDIR)/egmath.obj: MSC_CFLAGS := /Gs /Id:\f15-se2

# reference and target entrypoints (offset of main()) for binary comparison
EGAME_VRF_REF := bin/egame.exe
EGAME_VRF_REFEP := main
EGAME_VRF_TGTEP := main

# egame.exe debug build
EGAME_DEBUG := $(DEBUGDIR)/egame.exe
# egame's _TEXT sits right at the 64K small-model limit, so the whole debug
# build is compiled /Os (size) and without /Zi. The debug build isn't verified,
# so optimizing it freely is fine.
# DBG_DEFS: extra debug-only defines, to set on the make command line.
DBG_DEFS ?=
$(EGAME_DEBUG): MSC_CFLAGS := /Gs /Os /Id:\f15-se2 /DDEBUG $(DBG_DEFS)
EGAME_DBG_OBJ := $(call asmobj,$(DEBUGDIR),$(EGAME_ASM)) $(call cobj,$(DEBUGDIR),$(EGAME_SRC)) \
	$(addprefix $(DEBUGDIR)/,egovlld.obj slots.obj cbreak.obj egtimer.obj files.obj fileio.obj pictures.obj \
	picshow.obj egpicdec.obj joystick.obj) $(DEBUGDIR)/logdos.obj $(DEBUGDIR)/dbgio.obj
$(EGAME_DBG_OBJ): $(EGAME_BASEHDR)
$(EGAME_DBG_OBJ): ASMFLAGS += -DDEBUG
# Even at /Os egame's _TEXT can't absorb stdio's vfprintf/fopen, so its logging
# backend (LOG_DOS) formats by hand and writes through the raw DOS helpers in
# dbgio.asm. Built from the shared log.c into a distinct object so the stdio
# build the other binaries use can coexist.
$(DEBUGDIR)/logdos.obj: MSC_CFLAGS := /Gs /Os /Id:\f15-se2 /DDEBUG /DLOG_DOS
$(DEBUGDIR)/logdos.obj: $(SRCDIR)/debug/log.c $(HDRS) | $(DEBUGDIR)
	@$(DOSBUILD) cc $(C_TOOLCHAIN) -i $< -o $@ -f "/I.. $(MSC_CFLAGS)"
$(EGAME_DEBUG): $(DEBUGDIR) $(EGAME_DBG_OBJ)
	@$(DOSBUILD) link $(LINK_TOOLCHAIN) -i $(EGAME_DBG_OBJ) -o $@ -f "$(LINKFLAGS)" -l "slibce.lib"
	@if [ -n "$(F15_TESTDIR)" ]; then \
	    echo "Copying $@ to $(F15_TESTDIR)"; \
	    cp $@ "$(F15_TESTDIR)"; \
		ls -l $(F15_TESTDIR)/egame.exe; \
	fi

#
# end.exe reconstruction
#
END_EXE := $(BUILDDIR)/end.exe
END_MAP := $(MAPDIR)/end.map
END_LINKMAP := $(BUILDDIR)/end.map:link
END_SRC := enmain.c enworld.c eninput.c enaward.c endbrui.c endbrf.c endata.c
END_BASEHDR = $(addprefix $(SRCDIR)/,shared/globals.h endtypes.h endata.h enaward.h endbrui.h endbrf.h eninput.h enworld.h)
END_COBJ := $(call cobj,$(BUILDDIR),$(END_SRC))
# In the order of map/end.map
END_OBJ := $(call sharedobj,enmain enworld eninput endata text strmem enovlld slots draw2d joystick cbreak \
	files fileio pictures picshow picdec memory dosmem unpack entimer enaward endbrui endbrf)
$(END_COBJ): $(END_BASEHDR)
$(END_EXE): | $(BUILDDIR)
$(END_EXE): $(END_OBJ)
	@$(DOSBUILD) link $(LINK_TOOLCHAIN) -i $(END_OBJ) -o $@ -f "$(LINKFLAGS)"

$(END_COBJ): $(END_BASEHDR)
$(BUILDDIR)/enmain.obj: MSC_CFLAGS := /Gs /Oas /Id:\f15-se2
$(BUILDDIR)/endbrui.obj: MSC_CFLAGS := /Gs /Zi /Id:\f15-se2
$(BUILDDIR)/endbrf.obj: MSC_CFLAGS := /Gs /Id:\f15-se2
$(BUILDDIR)/eninput.obj: MSC_CFLAGS := /Gs /Oas /Id:\f15-se2
$(BUILDDIR)/enaward.obj: MSC_CFLAGS := /Gs /Id:\f15-se2
$(BUILDDIR)/enworld.obj: MSC_CFLAGS := /Gs /Oas /Id:\f15-se2

# reference and target entrypoints for binary comparison
END_VRF_REF := bin/end.exe
END_VRF_REFEP := main
END_VRF_TGTEP := main

# end.exe debug build
END_DEBUG := $(DEBUGDIR)/end.exe
$(END_DEBUG): MSC_CFLAGS += /DDEBUG
END_DBG_OBJ := $(call cobj,$(DEBUGDIR),$(END_SRC)) $(SHARED_DBG_OBJ) $(DEBUGDIR)/enovlld.obj $(DEBUGDIR)/entimer.obj $(DEBUGDIR)/log.obj
$(END_DBG_OBJ): $(END_BASEHDR)
$(END_DBG_OBJ): ASMFLAGS += -DDEBUG
$(END_DEBUG): $(DEBUGDIR) $(END_DBG_OBJ)
	@$(DOSBUILD) link $(LINK_TOOLCHAIN) -i $(END_DBG_OBJ) -o $@ -f "$(LINKFLAGS)" -l "slibce.lib"
	@if [ -n "$(F15_TESTDIR)" ]; then \
	    echo "Copying $@ to $(F15_TESTDIR)"; \
	    cp $@ "$(F15_TESTDIR)"; \
		ls -l $(F15_TESTDIR)/end.exe; \
	fi

#
# end.exe NO_ASM build
#
END_NOASM := $(NOASMDIR)/end.exe
NOASM_END_SRC := $(END_SRC) slottram.c ovlpatch.c
NOASM_END_COBJ := $(call cobj,$(NOASMDIR),$(NOASM_END_SRC)) $(addprefix $(NOASMDIR)/,$(NOASM_SHARED_SRC:.c=.obj))
NOASM_END_OBJ := $(NOASM_END_COBJ) $(NOASM_SHARED_COBJ) $(NOASMDIR)/egregsh.obj
$(NOASM_END_COBJ): $(END_BASEHDR)
# /Ox breaks the timer-polled busy-waits (MSC 5.1 hoists the non-volatile poll
# out of the loop and its `volatile` is non-functional), so stay at /Gs.
$(NOASM_END_COBJ): MSC_CFLAGS := /Gs /Id:\f15-se2 $(NOASM_DEFS)
$(NOASMDIR)/slottram.obj: MSC_CFLAGS := /Gs /Ox /Id:\f15-se2 $(NOASM_DEFS) /NT EGSLOT_TEXT
$(END_NOASM): | $(NOASMDIR)
$(END_NOASM): $(NOASM_END_OBJ)
	@$(DOSBUILD) link $(LINK_TOOLCHAIN) -i $(NOASM_END_OBJ) -o $@ -f "$(LINKFLAGS)" -l "slibce.lib"
	@if [ -n "$(F15_TESTDIR)" ]; then \
	    echo "Copying $@ to $(F15_TESTDIR)"; \
	    cp $@ "$(F15_TESTDIR)"; \
		ls -l $(F15_TESTDIR)/end.exe; \
	fi

#
# unit test executable
#
TEST_EXE := $(DEBUGDIR)/test.exe
TEST_SRCS := test.c log.c
TEST_OBJS := $(call cobj,$(DEBUGDIR),$(TEST_SRCS))
TEST_LIBS := slibce.lib

$(TEST_EXE): MSC_CFLAGS := /Gs /w /Id:\f15-se2 /DDEBUG
$(TEST_EXE): $(DEBUGDIR) $(TEST_OBJS) $(HDRS)
	@$(DOSBUILD) link $(LINK_TOOLCHAIN) -i $(TEST_OBJS) -o $@ -f "$(LINKFLAGS)" -l "$(TEST_LIBS)"

#
# Tests for the C versions in noasm/. Each is linked twice, with the original assembly
# and with the C, from the same objects as the games. Both have to print the same.
#
COMPARE_TESTS := render shared
$(BUILDDIR)/render.obj: MSC_CFLAGS := /Gs /Id:\f15-se2
$(NOASMDIR)/render.obj: MSC_CFLAGS := /Gs /Id:\f15-se2 $(NOASM_DEFS)
$(BUILDDIR)/render.obj $(NOASMDIR)/render.obj: $(EGAME_BASEHDR)

RENDER_ASM_OBJ := $(addprefix $(BUILDDIR)/,render.obj gfxlog.obj egdata.obj egclip.obj eghoriz.obj egscene.obj egmodel.obj \
	egtrig.obj egraster.obj slots.obj)
$(BUILDDIR)/render.exe: $(RENDER_ASM_OBJ)
	@$(DOSBUILD) link $(LINK_TOOLCHAIN) -i $(RENDER_ASM_OBJ) -o $@ -f "/M /I /ST:8192"
RENDER_C_OBJ := $(addprefix $(NOASMDIR)/,render.obj gfxlog.obj egdata.obj eg3drast.obj eg3dmath.obj slottram.obj egregsh.obj)
$(NOASMDIR)/render.exe: $(RENDER_C_OBJ)
	@$(DOSBUILD) link $(LINK_TOOLCHAIN) -i $(RENDER_C_OBJ) -o $@ -f "/M /I /ST:8192" -l "slibce.lib mlibcr.lib"

$(BUILDDIR)/shared.obj: MSC_CFLAGS := /Gs /Id:\f15-se2
$(NOASMDIR)/shared.obj: MSC_CFLAGS := /Gs /Id:\f15-se2 $(NOASM_DEFS)
# /NOE: strmem.asm has its own version of some functions of the C library
SHARED_ASM_TEST_OBJ := $(addprefix $(BUILDDIR)/,shared.obj gfxlog.obj slotcall.obj picshow.obj picdec.obj unpack.obj fileio.obj \
	draw2d.obj strmem.obj slots.obj)
$(BUILDDIR)/shared.exe: $(SHARED_ASM_TEST_OBJ)
	@$(DOSBUILD) link $(LINK_TOOLCHAIN) -i $(SHARED_ASM_TEST_OBJ) -o $@ -f "/M /I /NOE"
SHARED_C_TEST_OBJ := $(addprefix $(NOASMDIR)/,shared.obj gfxlog.obj slotcall.obj picimpl.obj drawimpl.obj file_io.obj asmdata.obj \
	slottram.obj egregsh.obj)
$(NOASMDIR)/shared.exe: $(SHARED_C_TEST_OBJ)
	@$(DOSBUILD) link $(LINK_TOOLCHAIN) -i $(SHARED_C_TEST_OBJ) -o $@ -f "/M /I"

# The graphics driver against the original one. This needs bin/mgraphic.exe, so test-noasm doesn't run it.
$(BUILDDIR)/driver.obj: MSC_CFLAGS := /Gs /Id:\f15-se2
$(NOASMDIR)/driver.obj: MSC_CFLAGS := /Gs /Id:\f15-se2 $(NOASM_DEFS)
DRIVER_ASM_OBJ := $(addprefix $(BUILDDIR)/,driver.obj slotcall.obj)
$(BUILDDIR)/driver.exe: $(DRIVER_ASM_OBJ)
	@$(DOSBUILD) link $(LINK_TOOLCHAIN) -i $(DRIVER_ASM_OBJ) -o $@ -f "/M /I"
DRIVER_C_OBJ := $(addprefix $(NOASMDIR)/,driver.obj slotcall.obj gfx_impl.obj gfx_blit.obj regshim.obj)
$(NOASMDIR)/driver.exe: $(DRIVER_C_OBJ)
	@$(DOSBUILD) link $(LINK_TOOLCHAIN) -i $(DRIVER_C_OBJ) -o $@ -f "/M /I"
$(BUILDDIR)/driver.out: bin/mgraphic.exe

# The emulator doesn't pass on the exit code, so each prints "done" at the end.
define compare_rules
$(1)/%.out: $(1)/%.exe
	@: > $$@
	@SDL_VIDEODRIVER=dummy timeout 300 $(DOSBOX) -conf conf/toolchain.conf -c "mount d $(1)" -c "mount e bin" -c "d:" -c "$$*.exe > $$*.out" -c "exit" > /dev/null 2>&1
	@tail -n 1 $$@ | grep -q "^done" || { echo "$$< didn't finish"; mv $$@ $$@.failed; exit 1; }
endef
$(foreach dir,$(BUILDDIR) $(NOASMDIR),$(eval $(call compare_rules,$(dir))))

.SECONDARY: $(foreach test,$(COMPARE_TESTS) driver,$(BUILDDIR)/$(test).out $(NOASMDIR)/$(test).out)
test-driver: test-noasm-driver
# Without bin/mgraphic.exe: against what the original printed, which only has sums and coordinates in it.
# Run record-driver after changing src/test/driver.c.
DRIVER_RECORDED := src/test/driver.txt
test-driver-recorded: $(NOASMDIR)/driver.out
	@if tr -d '\r' < $< | diff -U 2 $(DRIVER_RECORDED) - > $(NOASMDIR)/driver.diff; then \
	    echo "driver: the C gives the same results as the original did"; else \
	    echo "driver: the C (+) differs from the original (-):"; head -n 60 $(NOASMDIR)/driver.diff; exit 1; fi
record-driver: $(BUILDDIR)/driver.out
	tr -d '\r' < $< > $(DRIVER_RECORDED)
test-noasm: $(addprefix test-noasm-,$(COMPARE_TESTS))
test-noasm-%: $(BUILDDIR)/%.out $(NOASMDIR)/%.out
	@if cmp -s $^; then echo "$*: the C and the assembly give the same results"; else \
	    echo "$*: the C (+) differs from the assembly (-):"; diff -U 2 $^ | head -n 60; exit 1; fi

#
# release zipfile for upload
#
VERSION := $(shell git describe --tags --always --dirty 2>/dev/null || echo "unknown")
RELEASE := f15_se2-$(VERSION).zip
$(RELEASE): $(MAIN_EXE) $(START_EXE) $(EGAME_EXE) $(END_EXE)
	zip $@ $^
RELEASE_NOASM := f15_se2-$(VERSION)_noasm.zip
$(RELEASE_NOASM): $(F15_NOASM) $(START_NOASM) $(EGAME_NOASM) $(END_NOASM)
	zip $@ $^
release: $(RELEASE) $(RELEASE_NOASM)

f15-se2: $(BUILDDIR) $(TOOLCHAIN_DIR) $(ASM) $(MAIN_EXE) $(START_EXE) $(EGAME_EXE) $(END_EXE)
	@if [ -n "$$F15SE2_DIR" ]; then \
		cp $(MAIN_EXE) $(START_EXE) $(EGAME_EXE) $(END_EXE) "$$F15SE2_DIR" && \
		echo "=> Successfully copied executables to $$F15SE2_DIR"; \
	else \
		echo "=> F15SE2_DIR not set, skipping deployment."; \
	fi

start: $(START_EXE)
egame: $(EGAME_EXE)
end: $(END_EXE)

noasm: $(F15_NOASM) $(START_NOASM) $(EGAME_NOASM) $(END_NOASM)
	@if [ -n "$$F15SE2_DIR" ]; then \
		cp $^ "$$F15SE2_DIR" && \
		echo "=> Successfully copied NOASM executables to $$F15SE2_DIR"; \
	else \
		echo "=> F15SE2_DIR not set, skipping NOASM deployment."; \
	fi
noasm-f15: $(F15_NOASM)
noasm-start: $(START_NOASM)
noasm-egame: $(EGAME_NOASM)
noasm-end: $(END_NOASM)

debug: $(DEBUGDIR) $(START_DEBUG) $(END_DEBUG) $(EGAME_DEBUG)
debug-start: $(DEBUGDIR) $(START_DEBUG)
debug-end: $(DEBUGDIR) $(END_DEBUG)
debug-egame: $(DEBUGDIR) $(EGAME_DEBUG)

clean:
	-rm -rf $(BUILDDIR)
	-rm -rf $(DEBUGDIR)
	-rm -rf $(NOASMDIR)

# The emulator doesn't pass on the exit code, so look for the final message instead.
TEST_OUT := $(DEBUGDIR)/TEST.OUT
test: $(TEST_EXE)
	@: > $(TEST_OUT)
	@SDL_VIDEODRIVER=dummy $(DOSBOX) -conf conf/toolchain.conf -c "mount d $(DEBUGDIR)" -c "d:" \
		-c "$(notdir $(TEST_EXE)) > $(notdir $(TEST_OUT))" -c "exit" > /dev/null 2>&1
	@cat $(TEST_OUT)
	@grep -q "All tests passed" $(TEST_OUT)

$(BUILDDIR) $(DEBUGDIR) $(TOOLDIR):
	mkdir -p $@

$(TOOLCHAIN_DIR):
	@echo "Place a copy of the Microsoft C 5.1 compiler in $(TOOLCHAIN_DIR) to build" && exit 1

$(ASM):
	cd $(ASMDIR) && $(ASM_BUILD_CMD)

$(MZDIFF):
	cd $(MZRE) && ./build.sh

$(BUILDDIR)/%.obj: $(SRCDIR)/%.c $(HDRS) | $(BUILDDIR)
	@$(DOSBUILD) cc $(C_TOOLCHAIN) -i $< -o $@ -f "$(MSC_CFLAGS)"

$(DEBUGDIR)/%.obj: $(SRCDIR)/%.c $(HDRS) | $(DEBUGDIR)
	@$(DOSBUILD) cc $(C_TOOLCHAIN) -i $< -o $@ -f "$(MSC_CFLAGS)"

$(BUILDDIR)/%.obj: $(SRCDIR)/%.asm | $(BUILDDIR) $(ASM)
	$(ASM) $(ASMFLAGS) -Fo$@ $<

$(DEBUGDIR)/%.obj: $(SRCDIR)/%.asm | $(DEBUGDIR) $(ASM)
	$(ASM) $(ASMFLAGS) -Fo$@ $<

$(BUILDDIR)/%.obj: $(SRCDIR)/shared/%.c $(HDRS) | $(BUILDDIR)
	@$(DOSBUILD) cc $(C_TOOLCHAIN) -i $< -o $@ -f "$(MSC_CFLAGS)"

$(DEBUGDIR)/%.obj: $(SRCDIR)/shared/%.c $(HDRS) | $(DEBUGDIR)
	@$(DOSBUILD) cc $(C_TOOLCHAIN) -i $< -o $@ -f "$(MSC_CFLAGS)"

$(BUILDDIR)/%.obj: $(SRCDIR)/shared/%.asm | $(BUILDDIR) $(ASM)
	$(ASM) $(ASMFLAGS) -Fo$@ $<

$(DEBUGDIR)/%.obj: $(SRCDIR)/shared/%.asm | $(DEBUGDIR) $(ASM)
	$(ASM) $(ASMFLAGS) -Fo$@ $<
#	@$(DOSBUILD) as $(ASM_TOOLCHAIN) -i $< -o $@ -f "$(ASFLAGS)"

# What is not part of the original programs: the loader, the C versions of the
# assembly and the debug log. /I.. finds the headers in $(SRCDIR).
define extra_rules
$(1)/%.obj: $(SRCDIR)/$(2)/%.c $(HDRS) | $(1)
	@$$(DOSBUILD) cc $(C_TOOLCHAIN) -i $$< -o $$@ -f "/I.. $$(MSC_CFLAGS)"

$(1)/%.obj: $(SRCDIR)/$(2)/%.asm | $(1) $(ASM)
	$$(ASM) $$(ASMFLAGS) -Fo$$@ $$<

endef
$(foreach dir,$(BUILDDIR) $(DEBUGDIR) $(NOASMDIR),$(foreach sub,loader noasm debug test,$(eval $(call extra_rules,$(dir),$(sub)))))

verify: verify-start verify-egame verify-end verify-strict verify-exact verify-md5
verify-debug: VERIFY_FLAGS += --debug
verify-debug: verify-start

# The originals are unpacked from bin/*_packed.exe. Without those, files that were
# unpacked with something else will do, but then the whole header can't be compared.
UNLZEXE := $(TOOLDIR)/unlzexe.py
define unpack_rule
$(1): $(if $(wildcard $(1:.exe=_packed.exe)),$(1:.exe=_packed.exe) $(UNLZEXE))
	@if [ ! -f $(1:.exe=_packed.exe) ]; then \
	    echo "---> Place the original $(notdir $(1)) into bin/ as $(notdir $(1:.exe=_packed.exe)), see README.md"; \
	    exit 1; \
	fi
	$(UNLZEXE) $(1:.exe=_packed.exe) $$@
endef
$(foreach ref,$(START_VRF_REF) $(EGAME_VRF_REF) $(END_VRF_REF),$(eval $(call unpack_rule,$(ref))))

verify-start: $(MZDIFF) $(START_EXE) $(START_VRF_REF)
	$(MZDIFF) $(START_VRF_REF):$(START_VRF_REFEP) $(START_EXE):$(START_VRF_TGTEP) $(VERIFY_FLAGS) --asm $(V) --map $(START_MAP) --tmap $(START_LINKMAP)

verify-egame: $(MZDIFF) $(EGAME_EXE) $(EGAME_VRF_REF)
	$(MZDIFF) $(EGAME_VRF_REF):$(EGAME_VRF_REFEP) $(EGAME_EXE):$(EGAME_VRF_TGTEP) $(VERIFY_FLAGS) --asm $(V) --map $(EGAME_MAP) --tmap $(EGAME_LINKMAP)

verify-end: $(MZDIFF) $(END_EXE) $(END_VRF_REF)
	$(MZDIFF) $(END_VRF_REF):$(END_VRF_REFEP) $(END_EXE):$(END_VRF_TGTEP) $(VERIFY_FLAGS) --asm $(V) --map $(END_MAP) --tmap $(END_LINKMAP)

# mzdiff --loose accepts the wrong variable, this doesn't. It also checks that all
# locals are in their original stack slots; tools/msc_slots.py helps to name them.
verify-strict: $(START_EXE) $(EGAME_EXE) $(END_EXE) $(START_VRF_REF) $(EGAME_VRF_REF) $(END_VRF_REF)
	$(TOOLDIR)/strict_check.py start --max-moved 0
	$(TOOLDIR)/strict_check.py egame --max-moved 0
	$(TOOLDIR)/strict_check.py end --max-moved 0

# How far the rebuild is from byte-identical. Lower --max-different when more
# routines, including assembly and library ones, match apart from addresses.
verify-exact: verify-exact-start verify-exact-egame verify-exact-end
verify-exact-start: $(START_EXE) $(START_VRF_REF)
	$(TOOLDIR)/exact_check.py start --identical
verify-exact-egame: $(EGAME_EXE) $(EGAME_VRF_REF)
	$(TOOLDIR)/exact_check.py egame --identical
verify-exact-end: $(END_EXE) $(END_VRF_REF)
	$(TOOLDIR)/exact_check.py end --identical

# The final word: the rebuild is the original, as unpacked by tools/unlzexe.py.
# This doesn't need the originals. The other checks tell what is different.
START_MD5 := 4dbb0b34cb26b030a7f62fd5067603e1
EGAME_MD5 := a555cda031aeac8eb977df4f1b87c85b
END_MD5 := d966adcfb79d2bd15ef38bf5ff9ca7ca
verify-md5: $(START_EXE) $(EGAME_EXE) $(END_EXE)
	@printf '%s  %s\n' $(START_MD5) $(START_EXE) $(EGAME_MD5) $(EGAME_EXE) $(END_MD5) $(END_EXE) | md5sum -c -

# this does not work yet because the noasm build does not use correct cflags
verify-noasm: $(MZDIFF) $(START_VRF_REF) $(EGAME_VRF_REF) $(END_VRF_REF) $(START_NOASM) $(EGAME_NOASM) $(END_NOASM)
	$(MZDIFF) $(START_VRF_REF):$(START_VRF_REFEP) $(START_NOASM):$(START_VRF_TGTEP) $(VERIFY_FLAGS) $(V) --map $(START_MAP) --tmap $(START_NOASM:.exe=.map):link
	$(MZDIFF) $(EGAME_VRF_REF):$(EGAME_VRF_REFEP) $(EGAME_NOASM):$(EGAME_VRF_TGTEP) $(VERIFY_FLAGS) $(V) --map $(EGAME_MAP) --tmap $(EGAME_NOASM:.exe=.map):link
	$(MZDIFF) $(END_VRF_REF):$(END_VRF_REFEP) $(END_NOASM):$(END_VRF_TGTEP) $(VERIFY_FLAGS) $(V) --map $(END_MAP) --tmap $(END_NOASM:.exe=.map):link

TOOLS := $(TOOLDIR)/ovltool $(TOOLDIR)/wldparse
f15-tools: $(TOOLDIR) $(TOOLS)

$(TOOLDIR)/ovltool: $(TOOLDIR)/ovltool.cpp
	g++ $(CXXFLAGS) -o $@ $^

$(TOOLDIR)/wldparse: $(TOOLDIR)/wldparse.cpp
	g++ -o $@ $^ -I$(SRCDIR)
