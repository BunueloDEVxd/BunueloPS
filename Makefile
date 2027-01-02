# BunueloPS 0.10.8
DEVKITPRO ?= /opt/devkitpro
DEVKITARM ?= $(DEVKITPRO)/devkitARM
export DEVKITPRO DEVKITARM
CROSS := $(DEVKITARM)/bin/arm-none-eabi-
CORE := third_party/pcsx_rearmed
MODE ?= safe
ifeq ($(MODE),jit)
BD := build-jit
APP := BunueloPS-JIT
CORE_TARGET := pcsx_rearmed_libretro_ctr_jit.a
CORE_OBJDIR := obj/libretro-ctr-arm-jit
CORE_DRC := ari64
APP_DEFS := -DBUNUELO_JIT
ASYNC_GPU := 0
CORE_EXPORTS := bunuelo_gpu_fast_div_set bunuelo_gpu_cache_set bunuelo_gpu_cache_take bunuelo_gpu_stats_take bunuelo_gpu_set_quality bunuelo_get_diag bunuelo_profile_take bunuelo_gpu_primitive_take bunuelo_gpu_skip_take bunuelo_gpu_async_active bunuelo_gpu_barrier bunuelo_gpu_worker_take bunuelo_gpu_pica_rect_set bunuelo_gpu_pica_sprite_set bunuelo_jit_prepare bunuelo_jit_release
else
BD := build
APP := BunueloPS
CORE_TARGET := pcsx_rearmed_libretro_ctr.a
CORE_OBJDIR := obj/libretro-ctr-arm
CORE_DRC :=
ASYNC_GPU := 0
CORE_EXPORTS := bunuelo_gpu_fast_div_set bunuelo_gpu_cache_set bunuelo_gpu_cache_take bunuelo_gpu_stats_take bunuelo_gpu_set_quality bunuelo_get_diag bunuelo_profile_take bunuelo_gpu_primitive_take bunuelo_gpu_skip_take bunuelo_gpu_async_active bunuelo_gpu_barrier bunuelo_gpu_worker_take bunuelo_gpu_pica_rect_set bunuelo_gpu_pica_sprite_set
endif
CORE_LIB := $(CORE)/$(CORE_TARGET)
INC := -Isource -I$(CORE)/deps/libretro-common/include -I$(DEVKITPRO)/libctru/include
ARCH := -march=armv6k -mtune=mpcore -mfloat-abi=hard -mfpu=vfp -mtp=soft -marm
JOBS ?= 4
.PHONY: all core clean test jit test-dual
all: $(BD)/$(APP).3dsx build/demo.iso build/demo.cue build/motion.cue
jit:
	$(MAKE) MODE=jit all
core:
	$(MAKE) -C $(CORE) -f Makefile.libretro platform=ctr DYNAREC=$(CORE_DRC) NDRC_THREAD=0 EXTRA_EXTERN_SYMS="$(CORE_EXPORTS)" TARGET=$(CORE_TARGET) OBJDIR=$(CORE_OBJDIR) USE_ASYNC_GPU=$(ASYNC_GPU) USE_ASYNC_SPU=0 USE_ASYNC_CDROM=0 -j$(JOBS)
build:
	mkdir -p build
ifneq ($(BD),build)
$(BD):
	mkdir -p $(BD)
endif
$(BD)/%.o: source/%.c | $(BD)
	$(CROSS)gcc $(ARCH) $(APP_DEFS) -D__3DS__ -std=gnu11 -O3 -Wall -Wextra -ffunction-sections -fdata-sections $(INC) -MMD -MP -c $< -o $@
$(BD)/$(APP).elf: $(BD)/main.o $(BD)/core.o $(BD)/video.o $(BD)/audio.o $(BD)/audio_buffer.o $(BD)/audio_stretch.o $(BD)/pica_video.o $(BD)/pica_tile.o $(BD)/pica_raster.o core
	$(CROSS)g++ $(ARCH) -specs=3dsx.specs -Wl,--gc-sections,-Map,$(BD)/$(APP).map $(BD)/main.o $(BD)/core.o $(BD)/video.o $(BD)/audio.o $(BD)/audio_buffer.o $(BD)/audio_stretch.o $(BD)/pica_video.o $(BD)/pica_tile.o $(BD)/pica_raster.o $(CORE_LIB) -L$(DEVKITPRO)/libctru/lib -lcitro2d -lcitro3d -lctru -lm -o $@
$(BD)/$(APP).smdh: | $(BD)
	$(DEVKITPRO)/tools/bin/smdhtool --create "$(APP)" "PS1 emulator for Old 3DS" "BunueloPS contributors" $(DEVKITPRO)/libctru/default_icon.png $@
$(BD)/$(APP).3dsx: $(BD)/$(APP).elf $(BD)/$(APP).smdh
	$(DEVKITPRO)/tools/bin/3dsxtool $< $@ --smdh=$(BD)/$(APP).smdh
build/demo.exe: tests/make_demo.py | build
	python3 $< $@
build/demo.iso: tests/make_iso.py build/demo.exe
	python3 $^ $@
build/demo.cue: tests/make_cue.py build/demo.iso
	python3 $^ build/demo
build/motion.exe: tests/make_motion.py | build
	python3 $< $@
build/motion.iso: tests/make_iso.py build/motion.exe
	python3 $^ $@
build/motion.cue: tests/make_cue.py build/motion.iso
	python3 $^ build/motion
build/hires.exe: tests/make_motion.py | build
	python3 $< $@ hires
build/hires.iso: tests/make_iso.py build/hires.exe
	python3 $^ $@
build/hires.cue: tests/make_cue.py build/hires.iso
	python3 $^ build/hires
build/gpu_stress.exe: tests/make_gpu_stress.py | build
	python3 $< $@
build/gpu_stress8.exe: tests/make_gpu_stress.py | build
	python3 $< $@ 8bpp
build/cache_stress.exe: tests/make_gpu_stress.py | build
	python3 $< $@ cache
build/cache_stress8.exe: tests/make_gpu_stress.py | build
	python3 $< $@ 8bpp cache
BLEND_TESTS := $(foreach m,1 2 3,build/blend$(m).exe build/blend$(m)8.exe)
build/blend%.exe: tests/make_gpu_stress.py | build
	python3 $< $@ blend$(firstword $(subst 8, ,$*)) $(if $(findstring 8,$*),8bpp)
build/flat_stress.exe: tests/make_gpu_stress.py | build
	python3 $< $@ flat
build/raw_stress.exe: tests/make_gpu_stress.py | build
	python3 $< $@ raw
build/pica_stress.exe: tests/make_gpu_stress.py | build
	python3 $< $@ pica
test: build/pica_stress.exe build/raw_stress.exe build/flat_stress.exe $(BLEND_TESTS) build/demo.iso build/demo.cue build/motion.cue build/hires.cue build/gpu_stress.exe build/gpu_stress8.exe build/cache_stress.exe build/cache_stress8.exe
	cc -std=gnu11 -O2 -Wall -Wextra -Werror native_pica/test_save_io.c -lz -o build/test_save_io
	build/test_save_io
	cc -std=gnu11 -O2 -Wall -Wextra -Werror native_pica/test_frameskip.c -o build/test_frameskip
	build/test_frameskip
	cc -std=gnu11 -O2 -Wall -Wextra -Werror -DBPS_TEST_RECIP -Ithird_party/psx3d_core/include -Ithird_party/psx3d_core/libpcsxcore native_pica/test_gte_recip.c third_party/psx3d_core/libpcsxcore/gte_divider.c -o build/test_gte_recip
	build/test_gte_recip
	cc -std=gnu11 -O2 -Wall -Wextra -Werror native_pica/test_gte_mac_nf.c -o build/test_gte_mac_nf
	build/test_gte_mac_nf
	cc -std=gnu11 -O2 -Wall -Wextra -Werror native_pica/test_gte_rtpt_reuse.c -o build/test_gte_rtpt_reuse
	build/test_gte_rtpt_reuse
	cc -std=gnu11 -O2 -Wall -Wextra -Werror native_pica/test_irq_scan.c -o build/test_irq_scan
	build/test_irq_scan
	cc -std=gnu11 -O2 -Wall -Wextra -Werror native_pica/test_texmemo.c -o build/test_texmemo
	build/test_texmemo
	cc -std=gnu11 -O2 -Wall -Wextra -Werror native_pica/test_gte_nclip.c -o build/test_gte_nclip
	build/test_gte_nclip
	cc -std=gnu11 -O2 -Wall -Wextra -Werror native_pica/test_nclip_inline.c -o build/test_nclip_inline
	build/test_nclip_inline
	cc -std=gnu11 -O2 -fwrapv -ffunction-sections -fdata-sections -Wl,--gc-sections -Ithird_party/psx3d_core/include -Ithird_party/psx3d_core/libpcsxcore native_pica/test_gte_light_specialize.c -o build/test_gte_light_specialize
	build/test_gte_light_specialize
	cc -std=gnu11 -O2 -fwrapv -ffunction-sections -fdata-sections -Wl,--gc-sections -DFLAGLESS -Ithird_party/psx3d_core/include -Ithird_party/psx3d_core/libpcsxcore native_pica/test_gte_light_specialize.c -o build/test_gte_light_specialize_nf
	build/test_gte_light_specialize_nf
	$(MAKE) -C $(CORE) -f Makefile.libretro platform=unix DYNAREC= BUILTIN_GPU=unai HAVE_PHYSICAL_CDROM=0 USE_ASYNC_GPU=0 USE_ASYNC_SPU=0 USE_ASYNC_CDROM=0 -j$(JOBS)
	cc -std=c11 -Wall -Wextra -Werror -Isource -I$(CORE)/deps/libretro-common/include tests/smoke.c source/core.c source/video.c -L$(CORE) -l:pcsx_rearmed_libretro.so -Wl,-rpath,$(abspath $(CORE)) -o build/smoke
	cc -std=c11 -Wall -Wextra -Werror -Isource -I$(CORE)/deps/libretro-common/include tests/log_buffer_test.c source/core.c -L$(CORE) -l:pcsx_rearmed_libretro.so -Wl,-rpath,$(abspath $(CORE)) -o build/log_buffer_test
	build/log_buffer_test
	cc -std=c11 -O2 -Wall -Wextra -Werror -Isource -I$(CORE)/deps/libretro-common/include tests/blit_test.c source/video.c -o build/blit_test
	build/blit_test
	cc -std=c11 -O2 -Wall -Wextra -Werror -Isource tests/pica_tile_test.c source/pica_tile.c -o build/pica_tile_test
	build/pica_tile_test
	cc -std=c11 -O2 -Wall -Wextra -Werror tests/pica_rect_test.c -o build/pica_rect_test
	build/pica_rect_test
	cd build && BUNUELO_PICA_TEST=1 BUNUELO_REPEAT=3 ./smoke pica_stress.exe
	cd build && BUNUELO_PICA_SPRITE_TEST=1 BUNUELO_REPEAT=3 ./smoke cache_stress.exe
	cd build && BUNUELO_PICA_SPRITE_TEST=1 BUNUELO_REPEAT=3 ./smoke cache_stress8.exe
	cc -std=c11 -O2 -Wall -Wextra -Werror -Isource tests/frame_pacing_test.c -o build/frame_pacing_test
	build/frame_pacing_test
	cc -std=c11 -O2 -Wall -Wextra -Werror -Isource tests/adaptive_quality_test.c -o build/adaptive_quality_test
	build/adaptive_quality_test
	cc -std=c11 -O2 -Wall -Wextra -Werror -I$(CORE)/plugins/gpu_unai tests/exact_div_test.c -o build/exact_div_test
	build/exact_div_test
	cc -std=c11 -O2 -Wall -Wextra -Werror -I$(CORE)/plugins/gpu_unai tests/flat_fill_test.c -o build/flat_fill_test
	build/flat_fill_test
	cd build && BUNUELO_FLAT_TEST=1 BUNUELO_REPEAT=2 ./smoke flat_stress.exe
	cd build && BUNUELO_RAW4_TEST=1 BUNUELO_REPEAT=2 ./smoke raw_stress.exe
	cc -std=c11 -Wall -Wextra -Werror $(INC) tests/standard_profile_test.c -o build/standard_profile_test
	build/standard_profile_test
	cc -std=c11 -O2 -Wall -Wextra -Werror -I$(CORE)/frontend tests/primitive_profile_test.c -o build/primitive_profile_test
	build/primitive_profile_test
	c++ -std=c++11 -O2 -Wall -Wextra -Werror -I$(CORE)/plugins/gpu_unai tests/palette_capacity_test.cpp -o build/palette_capacity_test
	build/palette_capacity_test
	cc -std=c11 -O2 -I$(CORE)/frontend -I$(CORE)/include tests/hires_scale_test.c $(CORE)/frontend/cspace.c -o build/hires_scale_test
	build/hires_scale_test
	cc -std=c11 -O2 -Wall -Wextra -Werror -I$(CORE)/libpcsxcore/new_dynarec tests/jit_permissions_test.c -o build/jit_permissions_test
	build/jit_permissions_test
	cc -std=c11 -O2 -Wall -Wextra -Werror -Isource tests/audio_buffer_test.c source/audio_buffer.c -o build/audio_buffer_test
	build/audio_buffer_test
	cc -std=c11 -O2 -Wall -Wextra -Werror -Isource tests/audio_stretch_test.c source/audio_stretch.c source/audio_buffer.c -o build/audio_stretch_test
	build/audio_stretch_test
	cc -std=c11 -O2 -Wall -Wextra -Werror -Itests/mock_ndsp -Isource -I$(CORE)/deps/libretro-common/include tests/audio_ndsp_test.c source/audio.c source/audio_stretch.c source/audio_buffer.c -o build/audio_ndsp_test
	build/audio_ndsp_test
	cd build && ./smoke demo.exe && ./smoke demo.iso && ./smoke demo.cue
	cd build && BUNUELO_HLE=1 BUNUELO_LEGACY_GPU=1 ./smoke demo.cue
	cd build && BUNUELO_MOTION=1 ./smoke motion.cue
	cd build && BUNUELO_ADAPTIVE=1 BUNUELO_MOTION=1 BUNUELO_REPEAT=2 ./smoke motion.cue hires.cue
	cd build && BUNUELO_STRESS=1 BUNUELO_ADAPTIVE=1 ./smoke gpu_stress.exe
	cd build && BUNUELO_DIV_TEST=1 BUNUELO_REPEAT=2 ./smoke gpu_stress.exe
	cd build && BUNUELO_DIV_TEST=1 BUNUELO_REPEAT=2 ./smoke gpu_stress8.exe
	cd build && BUNUELO_DIV_TEST=1 BUNUELO_ADAPTIVE=1 BUNUELO_REPEAT=2 ./smoke gpu_stress.exe
	cd build && BUNUELO_DIV_TEST=1 BUNUELO_ADAPTIVE=1 BUNUELO_REPEAT=2 ./smoke gpu_stress8.exe
	cd build && BUNUELO_STRESS=1 BUNUELO_PALETTE_TEST=1 BUNUELO_REPEAT=2 ./smoke gpu_stress.exe
	cd build && BUNUELO_STRESS=1 BUNUELO_PALETTE_TEST=1 BUNUELO_REPEAT=2 ./smoke gpu_stress8.exe
	cd build && for f in blend1.exe blend2.exe blend3.exe blend18.exe blend28.exe blend38.exe; do BUNUELO_PALETTE_TEST=1 BUNUELO_REPEAT=2 ./smoke $$f || exit $$?; done
	cd build && BUNUELO_CACHE_TEST=1 BUNUELO_REPEAT=2 ./smoke cache_stress.exe
	cd build && BUNUELO_CACHE_TEST=1 BUNUELO_REPEAT=2 ./smoke cache_stress8.exe
	cd build && BUNUELO_CACHE_TEST=1 BUNUELO_CACHE_SLOTS=1 BUNUELO_REPEAT=2 ./smoke cache_stress.exe
	cd build && BUNUELO_CACHE_TEST=1 BUNUELO_CACHE_SLOTS=1 BUNUELO_REPEAT=2 ./smoke cache_stress8.exe
	cd build && BUNUELO_CACHE_TEST=1 BUNUELO_CACHE_SLOTS=16 BUNUELO_REPEAT=2 ./smoke cache_stress.exe
	cd build && BUNUELO_CACHE_TEST=1 BUNUELO_CACHE_SLOTS=64 BUNUELO_REPEAT=2 ./smoke cache_stress8.exe
	cd build && BUNUELO_MOTION=1 BUNUELO_EXPECT_WIDTH=512 ./smoke hires.cue
	cd build && BUNUELO_MOTION=1 BUNUELO_DOWNSCALE=1 BUNUELO_EXPECT_WIDTH=320 ./smoke hires.cue
	cd build && BUNUELO_MOTION=1 BUNUELO_SKIP=1 ./smoke motion.cue
	cd build && BUNUELO_MOTION=1 BUNUELO_SKIP=3 ./smoke motion.cue
	cd build && BUNUELO_MOTION=1 BUNUELO_SKIP=4 BUNUELO_FAST_EFFECTS=1 ./smoke motion.cue
	cd build && BUNUELO_MOTION=1 BUNUELO_SKIP=3 BUNUELO_SKIPLINE=1 BUNUELO_FAST_EFFECTS=1 BUNUELO_FAST_LIGHTING=1 ./smoke motion.cue
	cd build && BUNUELO_MOTION=1 BUNUELO_LEGACY_GPU=1 BUNUELO_SKIPLINE=1 ./smoke motion.cue
	cd build && BUNUELO_MOTION=1 BUNUELO_CLOCK=45 ./smoke motion.cue
	cd build && BUNUELO_MOTION=1 BUNUELO_CLOCK=45 BUNUELO_SKIP=3 BUNUELO_FAST_EFFECTS=1 ./smoke motion.cue
	cd build && BUNUELO_CLOCK=45 BUNUELO_SKIP=3 BUNUELO_FAST_EFFECTS=1 ./smoke raw_stress.exe
	cd build && BUNUELO_MOTION=1 BUNUELO_CLOCK=35 BUNUELO_SKIP=3 BUNUELO_FAST_EFFECTS=1 ./smoke motion.cue
	cd build && BUNUELO_CLOCK=35 BUNUELO_SKIP=3 BUNUELO_FAST_EFFECTS=1 ./smoke raw_stress.exe
	cd build && BUNUELO_MOTION=1 BUNUELO_SKIP=1 BUNUELO_CLOCK=35 BUNUELO_LEGACY_GPU=1 ./smoke motion.cue
	cd build && BUNUELO_REPEAT=6 ./smoke demo.cue motion.cue
test-dual: build/motion.cue build/raw_stress.exe build/gpu_stress.exe build/cache_stress.exe
	$(MAKE) -C $(CORE) -f Makefile.libretro platform=unix DYNAREC= BUILTIN_GPU=unai HAVE_PHYSICAL_CDROM=0 USE_ASYNC_GPU=1 USE_ASYNC_SPU=0 USE_ASYNC_CDROM=0 TARGET=pcsx_rearmed_libretro_async.so OBJDIR=obj/libretro-unix-async -j$(JOBS)
	cc -std=c11 -Wall -Wextra -Werror -Isource -I$(CORE)/deps/libretro-common/include tests/smoke.c source/core.c source/video.c -L$(CORE) -l:pcsx_rearmed_libretro_async.so -Wl,-rpath,$(abspath $(CORE)) -o build/smoke-dual
	cd build && BUNUELO_DUAL=1 BUNUELO_MOTION=1 BUNUELO_CLOCK=35 BUNUELO_REPEAT=4 ./smoke-dual motion.cue
	cd build && BUNUELO_DUAL=1 BUNUELO_CLOCK=35 BUNUELO_SKIP=3 BUNUELO_FAST_EFFECTS=1 ./smoke-dual raw_stress.exe
	cd build && BUNUELO_DUAL=1 BUNUELO_ADAPTIVE=1 BUNUELO_STRESS=1 ./smoke-dual gpu_stress.exe
	cd build && BUNUELO_DUAL=1 BUNUELO_CACHE_TEST=1 BUNUELO_REPEAT=2 ./smoke-dual cache_stress.exe
clean:
	rm -rf build build-jit $(CORE)/obj $(CORE)/pcsx_rearmed_libretro_ctr.a $(CORE)/pcsx_rearmed_libretro.so $(CORE)/pcsx_rearmed_libretro_ctr_jit.a
-include $(wildcard $(BD)/*.d)
