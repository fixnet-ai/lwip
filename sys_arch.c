// sys_arch.c — sing-tun-zig lwIP OS 适配层
// NO_SYS=1 模式：仅需 sys_now() 时间函数
// 信号量、互斥锁、邮箱、线程等均在 NO_SYS=1 时不使用

#define _POSIX_C_SOURCE 199309L // musl 需要此宏以启用 clock_gettime
#include "arch/sys_arch.h"
#include <time.h>

#include "lwip/netif.h"

u32_t sys_now(void) {
    struct timespec ts;
    clock_gettime(CLOCK_MONOTONIC, &ts);
    return (u32_t)(ts.tv_sec * 1000 + ts.tv_nsec / 1000000);
}

// Expose netif->state as a real function for Zig FFI
void *netif_get_state(struct netif *n) {
    return n->state;
}
