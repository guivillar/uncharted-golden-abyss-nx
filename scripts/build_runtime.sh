#!/bin/bash
# build_runtime.sh <abyssport> <SDL> <objetos>: o runtime e o SDL compilados para o Switch
A=$1; S=$2; O=$3; R=$(cd "$(dirname "$0")/.." && pwd); N=$R/platform/nx; mkdir -p $O/rt $O/sdl
export PATH=/opt/devkitpro/devkitA64/bin:$PATH
export B="-O2 -g1 -w -D__SWITCH__ -D_GNU_SOURCE -D_FILE_OFFSET_BITS=64 -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE -ffunction-sections -fdata-sections -I/opt/devkitpro/libnx/include -I/opt/devkitpro/portlibs/switch/include"
export SF="$B -I$N/sdlcfg -DUSING_GENERATED_CONFIG_H -I$S/include -I$S/src -I$S/include/build_config -I$S/src/video/khronos -I$N/include"
export RF="$B -ffp-contract=off -include $N/nx_compat.h -I$N/include -I$A -I$A/src/recomp -I$A/src/core -I$A/src/gfx -I$A/src/platform -I$A/src/ui -I$A/src/launcher -I$A/src/debug -I$A/src/media -I$A/src/audio -I$A/src/input -I$A/src -I$S/include -I$A/third_party/imgui -I$A/third_party/imgui/backends -I$O/gen -DRECOMP_AVCODEC -DABYSS_VERSION=\"0.1.4-nx\""
mkdir -p $O/gen
[ -s $O/gen/prompts_png.h ] || python3 -I $R/tools/bin2h.py $A/third_party/kenney-prompts/prompts.png $O/gen/prompts_png.h
python3 -I $R/tools/gen_text.py $A $O/gen/game_text.cpp.new; cmp -s $O/gen/game_text.cpp.new $O/gen/game_text.cpp || cp $O/gen/game_text.cpp.new $O/gen/game_text.cpp
one() { local f=$1 o=$2 k=$3; [ $o -nt $f ] && return 0
  case $k in s) c="aarch64-none-elf-gcc -std=gnu11 $SF";; c) c="aarch64-none-elf-gcc -std=gnu11 $RF"; case $f in */core/main.c) c="$c -Dmain=abyss_main";; */gfx/gfx_gpu.c|*/gfx/usse.c) c="$c -O3";; */nx_main.c) c="$c -DNX_BUILD=\"$(date +%m%d-%H%M)\"";; esac;; x) c="aarch64-none-elf-g++ -std=gnu++20 $RF";; esac
  if $c -c $f -o $o > $o.log 2>&1; then rm -f $o.log; else rm -f $o; echo "FALHA $f: $(grep -m2 error $o.log)"; fi; }
export -f one
{ for f in $S/src/*.c $S/src/{atomic,audio,camera,cpuinfo,dynapi,events,filesystem,gpu,haptic,hidapi,io,joystick,libm,locale,main,misc,power,process,render,sensor,stdlib,storage,thread,time,timer,tray,video,dialog,core}/*.c \
  $S/src/{audio,camera,haptic,filesystem,joystick,loadso,locale,misc,process,sensor,tray,video,dialog}/dummy/*.c $S/src/filesystem/posix/*.c $S/src/joystick/virtual/*.c $S/src/{io,main,storage}/generic/*.c $S/src/thread/pthread/*.c $S/src/{time,timer}/unix/*.c $S/src/video/yuv2rgb/*.c $S/src/render/software/*.c $S/src/gpu/vulkan/*.c $N/sdlsrc/*.c; do
    [ -f $f ] && echo "$f $O/sdl/$(echo ${f#$S/src/} | sed "s,.*/sdlsrc/,nx_," | tr / _).o s"; done
  for f in $(grep -oE '^    src/[a-z_/0-9]+\.c$' $A/CMakeLists.txt | grep -v win32) ; do echo "$A/$f $O/rt/$(echo ${f#src/} | tr / _).o c"; done
  for f in $A/third_party/libatrac9/*.c $N/*.c; do echo "$f $O/rt/$(basename $f).o c"; done
  for f in $A/src/ui/overlay.cpp $A/third_party/imgui/{imgui,imgui_draw,imgui_tables,imgui_widgets}.cpp $A/third_party/imgui/backends/{imgui_impl_sdl3,imgui_impl_sdlgpu3}.cpp $N/ui_stub.cpp $O/gen/game_text.cpp; do echo "$f $O/rt/$(basename $f).o x"; done
} | xargs -P 6 -L 1 bash -c 'one $0 $1 $2'
aarch64-none-elf-objcopy --weaken-symbol=SDL_SYS_GetCurrentDirectory $O/sdl/filesystem_dummy_SDL_sysfilesystem.c.o
echo "objetos: sdl $(ls $O/sdl/*.o | wc -l) motor $(ls $O/rt/*.o | wc -l)"
