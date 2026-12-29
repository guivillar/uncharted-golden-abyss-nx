/* the Switch program around the runtime: its folder, its log, its settings, its way out */
#include <pthread.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/stat.h>
#include <unistd.h>
#include <malloc.h>
#include <switch.h>
#define DIR_ "sdmc:/switch/uncharted-nx"
extern int abyss_main(int argc, char **argv);
extern size_t nx_committed(void);
extern uint64_t display_frames(void);
extern u32 __nx_applet_exit_mode;
NX_NORETURN void __libnx_exit(int rc);
void nx_log_close(void) { fflush(stderr); fflush(stdout); fsdevCommitDevice("sdmc"); }
/* the system is asked to close the application (svcExitProcess shows the "an error occurred" screen) */
NX_NORETURN void nx_quit(const char *why) {
	static int once;
	if (__atomic_exchange_n(&once, 1, __ATOMIC_SEQ_CST)) for (;;) svcSleepThread(1000000000);
	fprintf(stderr, "nx: %s, frame %llu, guest memory %zu MiB\n", why, (unsigned long long)display_frames(), nx_committed() >> 20);
	nx_log_close();
	__nx_applet_exit_mode = 1;
	__libnx_exit(0);
}
static void at_end(void) { nx_quit("exit"); }
static volatile int done;
static void *run(void *a) { (void)a; char *av[] = {"uncharted-nx", "game.img", "81009ffc", "100000000000", 0}; abyss_main(4, av); done = 1; return 0; }

int main(int argc, char **argv) {
	(void)argc; (void)argv;
	extern void nx_thread_pointer(void); nx_thread_pointer();
	__nx_applet_exit_mode = 1;   /* (every way out, _exit too, asks the system to close) */
	mkdir(DIR_, 0777); chdir(DIR_);
	remove(DIR_ "/log-anterior.txt"); rename(DIR_ "/log.txt", DIR_ "/log-anterior.txt");
	if (!freopen(DIR_ "/log.txt", "w", stderr)) return 0;
	setvbuf(stderr, 0, _IOLBF, 4096);
	dup2(fileno(stderr), 1);
	u64 tot = 0, used = 0; svcGetInfo(&tot, InfoType_TotalMemorySize, CUR_PROCESS_HANDLE, 0); svcGetInfo(&used, InfoType_UsedMemorySize, CUR_PROCESS_HANDLE, 0);
	u32 v = hosversionGet();
	fprintf(stderr, "uncharted-nx " NX_BUILD ", system %u.%u.%u, applet type %d, memory %lu of %lu MiB, own handle %#x\n", HOSVER_MAJOR(v), HOSVER_MINOR(v), HOSVER_MICRO(v), appletGetAppletType(), used >> 20, tot >> 20, envGetOwnProcessHandle());
	{ u64 id = 0; svcGetInfo(&id, InfoType_ProgramId, CUR_PROCESS_HANDLE, 0); fprintf(stderr, "nx: title %016lX\n", id); }
	if (tot < 2048ul << 20) fprintf(stderr, "nx: opened as an applet: too little memory (use the HOME shortcut)\n");
	appletSetMediaPlaybackState(true);
	static const char *const env[][2] = {
		{"RECOMP_MODULES", "libc.img,libgxm_es4.img,libgpu_es4.img,libfios2.img,libscemp4.img"}, {"RECOMP_TITLE", "PCSA00029"},
		{"RECOMP_GAME_NAME", "Uncharted: Golden Abyss"}, {"RECOMP_FS", "fs"}, {"RECOMP_LOG", "0"}, {"RECOMP_SAVEDATA", "savedata"},
		{"RECOMP_SETTINGS", "settings.ini"}, {"RECOMP_TARGET_SCALE", "720x408:2x1"}, {"RECOMP_SHADER_RECIPES_SHIPPED", "shaders.txt"}, {"RECOMP_GFX", "gpu"},
		{"RECOMP_AUDIO_FRAMES", "512"}, {"RECOMP_DECODE_THREADS", "2"}, {"RECOMP_GPU_ASYNC_THREADS", "2"}, {"HOME", DIR_},
		{"SDL_JOYSTICK_ALLOW_BACKGROUND_EVENTS", "1"}, {"NVK_I_WANT_A_BROKEN_VULKAN_DRIVER", "1"}, {"RECOMP_GPU_STATS", "1"}, {"SDL_LOGGING", "gpu=info,video=warn,audio=warn,system=warn,app=info,*=error"}};
	for (size_t i = 0; i < sizeof env / sizeof *env; i++) setenv(env[i][0], env[i][1], 0);
	FILE *ef = fopen("env.txt", "r");   /* NAME=value lines, for tests without a new build */
	if (ef) { char l[512]; while (fgets(l, sizeof l, ef)) { l[strcspn(l, "\r\n")] = 0; char *q = strchr(l, '='); if (q && l[0] != '#') { *q = 0; setenv(l, q + 1, 1); fprintf(stderr, "env.txt: %s=%s\n", l, q + 1); } } fclose(ef); }
	atexit(at_end);
	extern void nx_prof_start(void); nx_prof_start();
	pthread_attr_t at; pthread_attr_init(&at); pthread_attr_setstacksize(&at, 8 << 20);
	pthread_t g; if (pthread_create(&g, &at, run, 0)) { fprintf(stderr, "nx: no game thread\n"); return 0; }
	/* this thread only watches: the pace and the memory, every 5 s, and the log out to the card */
	for (uint64_t was = 0, t = 0; !done; t++) {
		svcSleepThread(1000000000);
		if (t % 5 != 4) continue;
		uint64_t f = display_frames(); struct mallinfo mi = mallinfo();
		fprintf(stderr, "nx: %llu s, frame %llu (%.1f fps), guest %zu MiB, heap in use %zu MiB\n", (unsigned long long)t + 1, (unsigned long long)f, (f - was) / 5.0, nx_committed() >> 20, (size_t)mi.uordblks >> 20);
		{ extern void gfx_queue_report(void); gfx_queue_report(); }
		was = f; nx_log_close();
	}
	nx_quit("the game ended");
}
