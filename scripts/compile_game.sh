#!/bin/bash
# compile_game.sh <recomp> [objetos]: compila o C que o abyssport gerou a partir da SUA cópia do jogo.
# Usa platform/rt/rt.h no lugar do rt.h original. O que já foi compilado é pulado.
R=$(cd "$(dirname "$0")/.." && pwd); IN=$1; export OUT=${2:-$R/work/game-obj} RT=$R/platform/rt REC=$1
[ -s "$IN/game.c" ] || { echo "uso: compile_game.sh <pasta recomp, com game.c>"; exit 1; }
mkdir -p "$OUT" /tmp/n
cat > /tmp/r.awk <<'A'
# "restrict" no Cpu de cada função, menos nas que chamam setjmp
function flush(){ if(n){ if(!sj) sub(/\(Cpu \*c\) \{/,"(Cpu *restrict c) {",L[1]); for(i=1;i<=n;i++) print L[i]; n=0; sj=0 } }
/^(static )?void fn_[0-9a-f]*\(Cpu \*c\) \{/ { flush(); infn=1 }
infn { L[++n]=$0; if(/setjmp/) sj=1; if(/^}/){ flush(); infn=0 } next }
{ print }
END { flush() }
A
one() { f=$1; o=$OUT/${f%.c}.o; [ -s "$o" ] && return 0
	tr -d '\r' < "$REC/$f" | awk -f /tmp/r.awk > "/tmp/n/$f"
	if /opt/devkitpro/devkitA64/bin/aarch64-none-elf-gcc -O2 -fno-math-errno -fno-trapping-math -ffp-contract=off -w -std=gnu11 -D__SWITCH__ -D_GNU_SOURCE -D_FILE_OFFSET_BITS=64 -D_POSIX_THREAD_SAFE_FUNCTIONS -march=armv8-a+crc+crypto -mtune=cortex-a57 -mtp=soft -D_setjmp=setjmp -D_longjmp=longjmp -fPIE -ffunction-sections -I"$RT" -I"$REC" -I/opt/devkitpro/libnx/include -c "/tmp/n/$f" -o "$o.tmp" 2> "$o.log"
	then mv "$o.tmp" "$o"; rm -f "$o.log" "/tmp/n/$f"; echo "ok $f"; else echo "FALHA $f (veja $o.log)"; return 1; fi; }
export -f one
(cd "$IN" && ls -S game*.c mod_*.c) | xargs -P "${JOBS:-6}" -I{} bash -c 'one {}'
