// arch/sys_arch.h — sing-tun-zig lwIP OS 适配层
// NO_SYS=1 模式：类型定义为空，仅需声明 sys_now()

#ifndef LWIP_ARCH_SYS_ARCH_H
#define LWIP_ARCH_SYS_ARCH_H

#include "lwip/arch.h"

// sys_prot_t — 临界区保护类型（NO_SYS=1 时不需要，定义占位类型）
typedef int sys_prot_t;

// sys_sem_t — 信号量类型（NO_SYS=1 时不需要，sys.h 提供空宏）
typedef int sys_sem_t;

// sys_mbox_t — 邮箱类型（NO_SYS=1 时不需要，sys.h 提供空宏）
typedef int sys_mbox_t;

// sys_thread_t — 线程类型（NO_SYS=1 时不需要）
typedef int sys_thread_t;

u32_t sys_now(void);

#endif // LWIP_ARCH_SYS_ARCH_H
