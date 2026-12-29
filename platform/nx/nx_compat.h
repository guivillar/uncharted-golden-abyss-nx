/* force-included into every runtime file of the Switch build (what win32_compat.h is to the Windows one) */
#ifndef NX_COMPAT_H
#define NX_COMPAT_H
#include <setjmp.h>
#include <stddef.h>
#include <stdint.h>
#include <sys/types.h>
#include <time.h>
#ifdef __cplusplus
extern "C" {
#endif
#ifndef _setjmp
#define _setjmp setjmp
#endif
#ifndef _longjmp
#define _longjmp longjmp
#endif
time_t nx_timegm(struct tm *t);
#define timegm nx_timegm
void plat_commit(void *p, size_t bytes);   /* back this span of the guest's memory now: the kernel does not fault pages in for a service's buffer */
#ifdef __cplusplus
}
#endif
#endif
