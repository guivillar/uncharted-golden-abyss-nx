#!/bin/bash
# build.sh <recomp> [libvulkan.a]: monta out/uncharted-nx.nro. Roda dentro do container devkitpro/devkita64.
# O NRO sai do código do SEU jogo: é para uso próprio, não distribua.
set -e
R=$(cd "$(dirname "$0")/.." && pwd); W=${WORK:-$R/work}; VK=${2:-$W/libvulkan.a}
[ -s "$VK" ] || { echo "falta o driver Vulkan: $VK (docs/BUILDING.md, passo 3)"; exit 1; }
[ -e "$W/abyssport/.pronto" ] && [ -e "$W/sdl/.pronto" ] || bash "$R/scripts/setup.sh"
bash "$R/scripts/compile_game.sh" "$1" "$W/game-obj"
bash "$R/scripts/build_runtime.sh" "$W/abyssport" "$W/sdl" "$W/obj"
mkdir -p "$R/out"; bash "$R/scripts/link.sh" "$W/obj" "$W/game-obj" "$R/out/uncharted-nx" "$VK"
