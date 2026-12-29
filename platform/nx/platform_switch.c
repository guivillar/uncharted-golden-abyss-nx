/* platform.h on the Switch (libnx). GPL-2.0-or-later, as the runtime it joins.
 *
 * Guest memory: 4 GiB of address space reserved and nothing behind it. 2 MiB chunks of the heap are mapped into it as
 * process code memory, which is the one kind whose pages an application may switch between read-write, read-only and
 * none (guestwatch.c needs it). A chunk is mapped when guest_alloc hands its addresses out (plat_commit), or at the
 * first touch, from the fault handler.
 */
#include <malloc.h>
#include <pthread.h>
#include <stdarg.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <switch.h>
#include "platform.h"

#define CHUNK 0x200000ul
#define MAXRES 4
typedef struct { uint8_t *base; size_t bytes; uint8_t *up; int lazy; } Res;
static Res res[MAXRES]; static int nres;
static RMutex mem_lock;   /* (recursive: a fault inside a commit is a bug to report, not a deadlock) */
static size_t committed;
size_t nx_committed(void) { return committed; }
static Handle proc(void) { Handle h = envGetOwnProcessHandle(); return h != INVALID_HANDLE ? h : CUR_PROCESS_HANDLE; }

static int map_chunk(Res *r, size_t i) {
	if (__atomic_load_n(&r->up[i], __ATOMIC_ACQUIRE)) return 1;
	void *back = memalign(CHUNK, CHUNK);
	if (!back) { fprintf(stderr, "nx: no memory for guest chunk %#zx (%zu MiB in use)\n", i * CHUNK, committed >> 20); return 0; }
	memset(back, 0, CHUNK);
	uint8_t *at = r->base + i * CHUNK;
	Result rc = 0;
	for (int t = 0; t < 50; t++) { rc = svcMapProcessCodeMemory(proc(), (u64)at, (u64)back, CHUNK); if (rc != 0xD001 && rc != 0xCE01) break; svcSleepThread(20000000); }
	if (R_FAILED(rc)) { fprintf(stderr, "nx: map of guest chunk %#zx failed (%#x)\n", i * CHUNK, rc); free(back); return 0; }
	rc = svcSetProcessMemoryPermission(proc(), (u64)at, CHUNK, Perm_Rw);
	if (R_FAILED(rc)) { fprintf(stderr, "nx: guest chunk %#zx not writable (%#x)\n", i * CHUNK, rc); return 0; }
	committed += CHUNK;
	__atomic_store_n(&r->up[i], 1, __ATOMIC_RELEASE);
	return 1;
}
static int commit(uint8_t *p, size_t n) {
	int hit = 0;
	for (int k = 0; k < nres; k++) {
		Res *r = &res[k];
		if (!r->lazy || p < r->base || p >= r->base + r->bytes) continue;
		size_t a = (size_t)(p - r->base) / CHUNK, b = ((size_t)(p - r->base) + (n ? n : 1) - 1) / CHUNK;
		if (b >= r->bytes / CHUNK) b = r->bytes / CHUNK - 1;
		int need = 0; for (size_t i = a; i <= b; i++) if (!__atomic_load_n(&r->up[i], __ATOMIC_ACQUIRE)) need = 1;
		if (!need) return 2;   /* there already */
		rmutexLock(&mem_lock); hit = 1;
		for (size_t i = a; i <= b; i++) if (!map_chunk(r, i)) hit = 0;
		rmutexUnlock(&mem_lock);
	}
	return hit;
}
void plat_commit(void *p, size_t n) { commit(p, n); }

void *plat_reserve(size_t bytes) {
	if (bytes < 64ul << 20) {   /* guestwatch.c's tables: plain memory */
		void *p = memalign(0x1000, bytes); if (p) memset(p, 0, bytes); return p;
	}
	if (nres >= MAXRES) return 0;
	Res *r = &res[nres];
	virtmemLock();
	uint8_t *p = virtmemFindCodeMemory(bytes + CHUNK, CHUNK);
	if (p) { p = (uint8_t *)(((uintptr_t)p + CHUNK - 1) & ~(CHUNK - 1)); if (!virtmemAddReservation(p, bytes)) p = 0; }
	virtmemUnlock();
	if (!p) { fprintf(stderr, "nx: no address space for %#zx bytes\n", bytes); return 0; }
	r->up = calloc(bytes / CHUNK, 1); r->base = p; r->bytes = bytes; r->lazy = 1; nres++;
	return p;
}
size_t plat_page_size(void) { return 0x4000; }   /* 16 KiB: fewer, larger watched runs (each run costs the kernel a memory block) */
/* a mapped chunk that was made writable is "alias code data" to the kernel: svcSetMemoryPermission changes it (none, R,
 * RW), svcSetProcessMemoryPermission only code that never was. Either wants pages that are all alike: run by run. A run in
 * use by a system call (a file being read or written) is refused until that call ends */
int plat_protect(void *p, size_t bytes, int writable) {
	if (!commit(p, bytes)) return -1;
	const u32 want = writable < 0 ? Perm_None : writable ? Perm_Rw : Perm_R;
	Result rc = svcSetMemoryPermission(p, bytes, want);
	if (R_FAILED(rc)) {
		int tries = 0;
		for (u64 a = (u64)p, end = a + bytes; a < end;) {
			MemoryInfo mi; u32 pi; rc = svcQueryMemory(&mi, &pi, a); if (R_FAILED(rc)) break;
			u64 e = mi.addr + mi.size; if (e > end) e = end;
			if (mi.perm != want || (mi.attr & MemAttr_IsIpcMapped)) rc = svcSetMemoryPermission((void *)a, e - a, want);
			if (R_FAILED(rc)) {
				if (rc == 0xD401 && tries++ < 200) { svcSleepThread(500000); continue; }
				static int said; if (said++ < 8) fprintf(stderr, "nx: run %#lx+%#lx type %#x attr %#x perm %u\n", a, e - a, mi.type, mi.attr, mi.perm);
				break;
			}
			a = e;
		}
	}
	if (R_FAILED(rc)) { static int said; if (said++ < 8) fprintf(stderr, "nx: protect %p+%#zx to %d failed (%#x)\n", p, bytes, writable, rc); return -1; }
	return 0;
}

/* faults */
extern void RexResumeFromException(ThreadExceptionDump *ctx) __attribute__((noreturn));
static PlatFaultHook hooks[4]; static int nhooks;
static PlatCrashFn crash_fn;
void plat_add_fault_hook(PlatFaultHook h) { if (nhooks < 4) hooks[nhooks++] = h; }
void plat_set_crash_handler(PlatCrashFn fn) { crash_fn = fn; }
extern char _start, __text_end__ __attribute__((weak));
static ThreadExceptionDump *crash_ctx;
static int readable(u64 a, MemoryInfo *mi) { u32 pi; return R_SUCCEEDED(svcQueryMemory(mi, &pi, a)) && (mi->perm & Perm_R); }
static void scan_stack(FILE *f, u64 sp) {   /* values on the stack that follow a call instruction in our code */
	MemoryInfo code, mi; u64 base = (u64)&_start;
	if (!readable(base, &code) || !readable(sp & ~7ul, &mi)) return;
	u64 end = mi.addr + mi.size; if (end > sp + 0x8000) end = sp + 0x8000;
	int n = 0;
	for (u64 p = sp & ~7ul; p + 8 <= end && n < 40; p += 8) {
		u64 v = *(u64 *)p; if (v < code.addr + 4 || v >= code.addr + code.size || (v & 3)) continue;
		u32 i = *(u32 *)(v - 4); if ((i & 0xFC000000u) != 0x94000000u && (i & 0xFFFFFC1Fu) != 0xD63F0000u) continue;
		fprintf(f, "  image+%#lx\n", v - base); n++;
	}
}
void plat_backtrace(FILE *f) { u64 sp; __asm__("mov %0, sp" : "=r"(sp)); scan_stack(f, crash_ctx ? crash_ctx->sp.x : sp); }
void nx_log_close(void);
void __libnx_exception_handler(ThreadExceptionDump *c) {
	u32 ec = c->esr >> 26; void *addr = (void *)c->far.x;
	if (ec == 0x24 || ec == 0x25) {
		for (int i = nhooks - 1; i >= 0; i--) if (hooks[i](addr)) RexResumeFromException(c);
		int k = commit(addr, 1); MemoryInfo mi; u32 pi;
		if (k == 1) RexResumeFromException(c);
		/* mapped or opened by another thread since this one faulted: the access is good now */
		if (k == 2 && R_SUCCEEDED(svcQueryMemory(&mi, &pi, (u64)addr)) && mi.perm == Perm_Rw) RexResumeFromException(c);
	}
	static int again; if (again++) svcExitProcess();
	crash_ctx = c;
	fprintf(stderr, "\n== fault: ec %#x esr %#x far %p\n   pc image+%#lx  lr image+%#lx  sp %#lx\n", ec, c->esr, addr, c->pc.x - (u64)&_start, c->lr.x - (u64)&_start, c->sp.x);
	for (int i = 0; i < 29; i++) fprintf(stderr, "   x%-2d %016lx%s", i, c->cpu_gprs[i].x, i % 4 == 3 ? "\n" : "");
	fputc('\n', stderr); fflush(stderr);
	if (crash_fn) crash_fn("access violation", addr); else plat_backtrace(stderr);
	nx_log_close();
	svcExitProcess();
}

/* threads: libnx starts every one on the default core. Cores 0-2, at the priority the kernel time-slices */
static __thread char tname[32];
void plat_thread_name(char *b, size_t n) { if (n) snprintf(b, n, "%s", tname); }
int pthread_setname_np(pthread_t t, const char *name) { if (pthread_equal(t, pthread_self())) { extern void nx_prof_name(const char *); snprintf(tname, sizeof tname, "%s", name); nx_prof_name(name); } return 0; }
int pthread_getname_np(pthread_t t, char *b, size_t n) { (void)t; plat_thread_name(b, n); return 0; }
typedef struct { void *(*fn)(void *); void *arg; } Boot;
extern int __real_pthread_create(pthread_t *, const pthread_attr_t *, void *(*)(void *), void *);
/* the Vulkan driver's shader compiler is Rust built for Linux: it finds its per-thread data through TPIDR_EL0, which libnx
 * leaves at 0 (its own thread pointer is in ThreadVars.tls_tp): copied over on every thread before anything else runs */
extern void *__aarch64_read_tp(void);
void nx_thread_pointer(void) { __asm__ volatile("msr tpidr_el0, %0" :: "r"(__aarch64_read_tp())); }
void nx_thread_setup(void) {
	nx_thread_pointer();
	static int next; u64 cores = 0; svcGetInfo(&cores, InfoType_CoreMask, CUR_PROCESS_HANDLE, 0);
	u32 want = cores & 7; if (!want) return;
	int k = __atomic_fetch_add(&next, 1, __ATOMIC_RELAXED) % 3; if (!(want >> k & 1)) k = __builtin_ctz(want);
	svcSetThreadCoreMask(CUR_THREAD_HANDLE, k, want);
	svcSetThreadPriority(CUR_THREAD_HANDLE, 0x3B);
}
extern void nx_prof_enter(void), nx_prof_leave(void), nx_prof_name(const char *);
static void *boot(void *p) { Boot b = *(Boot *)p; free(p); nx_thread_setup(); nx_prof_enter(); void *r = b.fn(b.arg); nx_prof_leave(); return r; }
int __wrap_pthread_create(pthread_t *t, const pthread_attr_t *a, void *(*fn)(void *), void *arg) {
	Boot *b = malloc(sizeof *b); if (!b) return 12; b->fn = fn; b->arg = arg;
	pthread_attr_t mine; size_t ss = 0;
	if (a) { mine = *a; pthread_attr_getstacksize(a, &ss); } else { pthread_attr_init(&mine); ss = 0x400000; pthread_attr_setstacksize(&mine, ss); }   /* (the Vulkan driver compiles shaders on these: deep) */
	if (ss < 0x80000) pthread_attr_setstacksize(&mine, 0x80000);   /* (libnx's default 128 KiB is too little for recompiled code) */
	int e = __real_pthread_create(t, &mine, boot, b);
	if (e) { free(b); fprintf(stderr, "nx: pthread_create failed (%d)\n", e); }
	return e;
}

int plat_cpu_count(void) { return 3; }
uint64_t plat_now_us(void) { return armTicksToNs(armGetSystemTick()) / 1000; }
double plat_cpu_seconds(void) { u64 t = 0; svcGetInfo(&t, InfoType_ThreadTickCount, CUR_THREAD_HANDLE, UINT64_MAX); return armTicksToNs(t) / 1e9; }
void plat_random(void *b, size_t n) { randomGet(b, n); }
void plat_pass_foreground(void) {}
void plat_sleep_ns(uint64_t ns) { svcSleepThread((s64)ns); }

time_t nx_timegm(struct tm *t) {   /* days from the civil date, no time zone */
	int64_t y = t->tm_year + 1900, m = t->tm_mon + 1; y += (m - 1) / 12; m = (m - 1) % 12 + 1; if (m <= 2) y--;
	int64_t era = (y >= 0 ? y : y - 399) / 400, yoe = y - era * 400, doy = (153 * (m + (m > 2 ? -3 : 9)) + 2) / 5 + t->tm_mday - 1, doe = yoe * 365 + yoe / 4 - yoe / 100 + doy;
	return (time_t)((era * 146097 + doe - 719468) * 86400 + t->tm_hour * 3600 + t->tm_min * 60 + t->tm_sec);
}

/* work that waits for nobody: the fourth core, which the system shares, at the priority that is time-sliced there */
void nx_background(void) {
	Result a = svcSetThreadCoreMask(CUR_THREAD_HANDLE, 3, 1u << 3), b = svcSetThreadPriority(CUR_THREAD_HANDLE, 0x3F);
	fprintf(stderr, "nx: a background thread on core 3 (%#x %#x)\n", a, b);
}
