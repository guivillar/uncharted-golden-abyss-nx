#!/bin/bash
# link.sh <objetos> <objetos do jogo> <saída sem extensão> <libvulkan.a>
R=$(cd "$(dirname "$0")/.." && pwd); export DEVKITPRO=/opt/devkitpro DEVKITA64=/opt/devkitpro/devkitA64; O=$1; G=$2; T=$3; export PATH=/opt/devkitpro/devkitA64/bin:/opt/devkitpro/tools/bin:$PATH
python3 -I $R/tools/link_order.py $R/platform/nx/hot_functions.txt /tmp/hot.ld /tmp/hot.specs || exit 1
aarch64-none-elf-g++ -specs=/tmp/hot.specs -Wl,--wrap=recomp_lookup -g1 -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -fPIE -Wl,--gc-sections -Wl,--wrap=pthread_create -Wl,-Map,$T.map \
  $O/rt/*.o $G/*.o -Wl,--start-group $O/sdl/*.o -Wl,--end-group -L/opt/devkitpro/portlibs/switch/lib -L/opt/devkitpro/libnx/lib $(PKG_CONFIG_LIBDIR=/opt/devkitpro/portlibs/switch/lib/pkgconfig pkg-config --static --libs libavcodec libavutil) -Wl,-u,vk_icdGetInstanceProcAddr -Wl,--start-group $4 -lexpat -lzstd -lz -lnx -lm -Wl,--end-group -o $T.elf || exit 1
aarch64-none-elf-size $T.elf
nacptool --create "Uncharted: Golden Abyss" "abyssport / uncharted-nx" "${VERSION:-0.13.0}" $T.nacp && elf2nro $T.elf $T.nro --nacp=$T.nacp && ls -la $T.nro
