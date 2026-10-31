// Jolt's hook for a platform it does not know (Jolt/Core/Core.h, JPH_PLATFORM_BLUE): the PS Vita (vitasdk,
// newlib, ARMv7-A). Found ahead of Jolt's own tree by -Iport/third_party/jolt_vita; Jolt itself is unpatched.
// The game steps Jolt on one thread (JobSystemSingleThreaded), so the locks below are rarely taken.
#pragma once

#include <alloca.h>
#include <malloc.h>
#include <errno.h>
#include <pthread.h>
#include <psp2/kernel/processmgr.h>
#include <psp2/kernel/threadmgr.h>

// (newlib declares memalign, not posix_memalign; Jolt's default aligned allocator wants the latter. The game
// installs its own allocator hooks, so this is only the fallback)
static inline int posix_memalign(void **outBlock, size_t inAlignment, size_t inSize)
{
	*outBlock = memalign(inAlignment, inSize);
	return *outBlock ? 0 : ENOMEM;
}

#define JPH_BREAKPOINT __builtin_trap()
#define JPH_PLATFORM_BLUE_GET_TICKS() ((JPH::uint64)sceKernelGetProcessTimeWide())

#define JPH_PLATFORM_BLUE_MUTEX pthread_mutex_t
#define JPH_PLATFORM_BLUE_MUTEX_INIT(m) pthread_mutex_init(&(m), nullptr)
#define JPH_PLATFORM_BLUE_MUTEX_DESTROY(m) pthread_mutex_destroy(&(m))
#define JPH_PLATFORM_BLUE_MUTEX_TRYLOCK(m) (pthread_mutex_trylock(&(m)) == 0)
#define JPH_PLATFORM_BLUE_MUTEX_LOCK(m) pthread_mutex_lock(&(m))
#define JPH_PLATFORM_BLUE_MUTEX_UNLOCK(m) pthread_mutex_unlock(&(m))

#define JPH_PLATFORM_BLUE_RWLOCK pthread_rwlock_t
#define JPH_PLATFORM_BLUE_RWLOCK_INIT(l) pthread_rwlock_init(&(l), nullptr)
#define JPH_PLATFORM_BLUE_RWLOCK_DESTROY(l) pthread_rwlock_destroy(&(l))
#define JPH_PLATFORM_BLUE_RWLOCK_TRYWLOCK(l) (pthread_rwlock_trywrlock(&(l)) == 0)
#define JPH_PLATFORM_BLUE_RWLOCK_TRYRLOCK(l) (pthread_rwlock_tryrdlock(&(l)) == 0)
#define JPH_PLATFORM_BLUE_RWLOCK_WLOCK(l) pthread_rwlock_wrlock(&(l))
#define JPH_PLATFORM_BLUE_RWLOCK_WUNLOCK(l) pthread_rwlock_unlock(&(l))
#define JPH_PLATFORM_BLUE_RWLOCK_RLOCK(l) pthread_rwlock_rdlock(&(l))
#define JPH_PLATFORM_BLUE_RWLOCK_RUNLOCK(l) pthread_rwlock_unlock(&(l))

#define JPH_PLATFORM_BLUE_SEMAPHORE SceUID
#define JPH_PLATFORM_BLUE_SEMAPHORE_INIT(s) (((s) = sceKernelCreateSema("jolt", 0, 0, 0x7fffffff, nullptr)) >= 0)
#define JPH_PLATFORM_BLUE_SEMAPHORE_DESTROY(s) sceKernelDeleteSema(s)
#define JPH_PLATFORM_BLUE_SEMAPHORE_SIGNAL(s, n) sceKernelSignalSema((s), (n))
#define JPH_PLATFORM_BLUE_SEMAPHORE_WAIT(s, n) sceKernelWaitSema((s), (n), nullptr)
