/* where the threads spend their time: every 10 ms each registered thread is held for a moment, its program counter and
 * callers read, and let go. prof.bin: 'NXP1', then records of 40 bytes (Rec), a thread's name as a record with n = 255.
 * NX_PROF=0 in env.txt turns it off. GPL-2.0-or-later */
#include <malloc.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <switch.h>
#define SLOTS 128
#define DEPTH 8
typedef struct { uint8_t slot, n; uint16_t dt; uint32_t round; uint32_t at[DEPTH]; } Rec;   /* dt: the thread's processor time since its last sample, in 10 us */
typedef struct { Handle h; int live, named; char name[31]; u64 last; } Slot;
static Slot slot[SLOTS];
static __thread int mine = -1;
extern char _start;
void nx_prof_enter(void) {
	for (int i = 0; i < SLOTS; i++) { int z = 0; if (__atomic_compare_exchange_n(&slot[i].live, &z, 2, 0, __ATOMIC_ACQ_REL, __ATOMIC_RELAXED)) {
		slot[i].h = threadGetCurHandle(); slot[i].last = 0; slot[i].name[0] = 0; slot[i].named = 0; mine = i; __atomic_store_n(&slot[i].live, 1, __ATOMIC_RELEASE); return; } }
}
void nx_prof_leave(void) { if (mine >= 0) { __atomic_store_n(&slot[mine].live, 0, __ATOMIC_RELEASE); mine = -1; } }
void nx_prof_name(const char *n) { if (mine >= 0) { snprintf(slot[mine].name, sizeof slot[mine].name, "%s", n); __atomic_store_n(&slot[mine].named, 0, __ATOMIC_RELEASE); } }

#define CAP 16384
static Rec *buf; static int nbuf; static size_t written;
static void out(void) {
	if (!nbuf) return;
	FILE *f = fopen("prof.bin", "ab"); if (f) { fwrite(buf, sizeof *buf, nbuf, f); fclose(f); }
	written += nbuf * sizeof *buf; nbuf = 0;
}
static Thread th;
static void sampler(void *a) {
	(void)a; const u64 base = (u64)&_start; u32 round = 0; MemoryInfo code; u32 pi;
	svcQueryMemory(&code, &pi, base); const u64 cend = code.addr + code.size;
	int bad = 0;
	for (;; round++) {
		svcSleepThread(10000000);
		for (int i = 0; i < SLOTS; i++) {
			if (__atomic_load_n(&slot[i].live, __ATOMIC_ACQUIRE) != 1) continue;
			ThreadContext c; Rec r = {i, 0, 0, round, {0}}; u64 t = 0; const Handle h = slot[i].h;
			Result rc = svcSetThreadActivity(h, ThreadActivity_Paused);
			if (R_FAILED(rc)) { if (bad++ < 4) fprintf(stderr, "nx prof: thread %d (%s) not held (%#x)\n", i, slot[i].name, rc); if (rc == 0xFA01) { int one = 1; __atomic_compare_exchange_n(&slot[i].live, &one, 0, 0, __ATOMIC_ACQ_REL, __ATOMIC_RELAXED); } else if (bad > 2000) return; continue; }   /* (0xfa01: the thread ended) */
			svcGetInfo(&t, InfoType_ThreadTickCount, h, UINT64_MAX);
			const u64 d = t - slot[i].last; const int want = slot[i].last && (d > 1920 || round % 20 == 0);   /* (0.1 ms of 19.2 MHz ticks; a waiting thread: five times a second, for what it waits in) */
			slot[i].last = t;
			rc = want ? svcGetThreadContext3(&c, h) : 0;
			if (want && R_SUCCEEDED(rc)) {
				r.at[r.n++] = (u32)(c.pc.x - base); r.at[r.n++] = (u32)(c.lr - base);
				MemoryInfo mi;
				if (R_SUCCEEDED(svcQueryMemory(&mi, &pi, c.sp)) && (mi.perm & Perm_R)) {
					const u64 end = mi.addr + mi.size; u64 fp = c.fp;
					while (r.n < DEPTH && fp >= c.sp && fp + 16 <= end && !(fp & 7)) { const u64 next = ((u64 *)fp)[0], ra = ((u64 *)fp)[1]; if (ra < base || ra >= cend) break; r.at[r.n++] = (u32)(ra - base); if (next <= fp) break; fp = next; }
				}
			}
			svcSetThreadActivity(h, ThreadActivity_Runnable);
			if (!want || !r.n) continue;
			const u64 us10 = d * 10 / 1920 ; r.dt = us10 > 65535 ? 65535 : us10;
			if (!slot[i].named && nbuf < CAP) { Rec nm = {i, 255, 0, round, {0}}; slot[i].named = 1; memcpy(nm.at, slot[i].name, 31); buf[nbuf++] = nm; }
			if (nbuf < CAP) buf[nbuf++] = r;
		}
		if (nbuf > CAP - 2 * SLOTS || round % 300 == 299) out();
		if (written > 48u << 20) { fprintf(stderr, "nx prof: enough\n"); return; }
	}
}
void nx_prof_start(void) {
	const char *e = getenv("NX_PROF"); if (e && *e == '0') return;
	if (!(buf = malloc(CAP * sizeof *buf))) return;
	FILE *f = fopen("prof.bin", "wb"); if (!f) return; fwrite("NXP1", 1, 4, f); fclose(f);
	Result rc = threadCreate(&th, sampler, 0, 0, 0x10000, 0x2C, 3); if (R_SUCCEEDED(rc)) rc = threadStart(&th);
	fprintf(stderr, "nx prof: on (%#x)\n", rc);
}
