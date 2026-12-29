#!/bin/bash
# Baixa o abyssport e o SDL nas revisões em que este port se baseia e aplica os patches, em work/.
set -e
R=$(cd "$(dirname "$0")/.." && pwd); W=${WORK:-$R/work}; mkdir -p "$W"
get() { # pasta, endereço, revisão, patch
	[ -e "$W/$1/.pronto" ] && { echo "$1: já pronto"; return; }
	rm -rf "${W:?}/$1"; git init -q "$W/$1"
	git -C "$W/$1" config core.autocrlf false
	git -C "$W/$1" fetch -q --depth 1 "$2" "$3"
	git -C "$W/$1" checkout -q FETCH_HEAD
	git -C "$W/$1" apply --whitespace=nowarn "$R/patches/$4"
	touch "$W/$1/.pronto"; echo "$1: $3 + $4"
}
get abyssport https://github.com/SickSartori/abyssport 72809513f40a4312cfe7821871dbee4f9e5b34f7 0001-abyssport-switch.patch
get sdl https://github.com/libsdl-org/SDL b26247a096782728c4f7dca6e45ed100a51144a1 0002-sdl-switch.patch
