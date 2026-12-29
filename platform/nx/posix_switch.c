/* POSIX calls newlib/libnx do not have */
#include <errno.h>
#include <pthread.h>
#include <signal.h>
#include <sys/types.h>
#include <unistd.h>
#include <switch.h>
static pthread_mutex_t fl = PTHREAD_MUTEX_INITIALIZER;   /* (a positional read is seek, read, seek back: one at a time) */
static ssize_t at(int fd, void *b, size_t n, off_t off, int wr) {
	pthread_mutex_lock(&fl);
	off_t old = lseek(fd, 0, SEEK_CUR); ssize_t r = -1; size_t done = 0;
	if (old >= 0 && lseek(fd, off, SEEK_SET) >= 0) {
		r = 0;
		while (done < n) {   /* (a card read may come back short) */
			r = wr ? write(fd, (char *)b + done, n - done) : read(fd, (char *)b + done, n - done);
			if (r <= 0) break;
			done += (size_t)r;
		}
	}
	int e = errno; if (old >= 0) lseek(fd, old, SEEK_SET); errno = e;
	pthread_mutex_unlock(&fl);
	return done ? (ssize_t)done : r;
}
ssize_t pread(int fd, void *b, size_t n, off_t off) { plat_commit(b, n); return at(fd, b, n, off, 0); }
ssize_t pwrite(int fd, const void *b, size_t n, off_t off) { return at(fd, (void *)b, n, off, 1); }
void sync(void) { fsdevCommitDevice("sdmc"); }
int pthread_sigmask(int how, const sigset_t *s, sigset_t *o) { (void)how; (void)s; if (o) *o = 0; return 0; }
pid_t waitpid(pid_t p, int *st, int f) { (void)p; (void)st; (void)f; errno = ECHILD; return -1; }
int execvp(const char *f, char *const a[]) { (void)f; (void)a; errno = ENOSYS; return -1; }
