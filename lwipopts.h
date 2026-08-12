// lwipopts.h — sing-tun-zig 自定义 lwIP 配置
// 覆盖 src/lwip/src/include/lwip/opt.h 中的默认值
// TUN 场景：静态 IP、不需要 ARP/DHCP/PPP，启用 IPv4+IPv6+TCP+UDP+ICMP
//
// 平台适配:
//   - 桌面 (macOS/Linux/Windows): 大 TCP buffer (44*MSS) — 4K 60fps 高吞吐
//   - 移动端 (Android/iOS): 中 TCP buffer (32*MSS) — 流畅 1080p H.265 30fps，通过 -DLWIP_MOBILE=1 启用
//     - 32*MSS ≈ 47KB → 12.5Mbps @ 30ms RTT，覆盖典型 1080p H.265 码率 (5-15Mbps)
//     - 减少 MEMP_NUM_* 上限防止连接数增长时内存膨胀

#ifndef LWIP_LWIPOPTS_H
#define LWIP_LWIPOPTS_H

// ---- 内存配置 ----
// 全平台启用预分配静态池 (MEMP_MEM_MALLOC=0)。
// MEMP_NUM_* 为各池实际容量，超限时 memp_malloc 返回 NULL，上层丢包或 RST。
// 桌面端: 128 PCB 支撑家庭网络多设备并发，512 pbuf 支撑窗口缩放后的在途数据量。
// 移动端: Android 16 PCB（后台进程多），iOS 8 PCB 够用但统一用 16。
// 参考: perf-tuning.md §4 推荐最优值
#ifdef LWIP_MOBILE
#define MEMP_NUM_TCP_SEG       256    // >= TCP_SND_QUEUELEN=128, 16 PCB × 16 seg
#define MEMP_NUM_TCP_PCB       16     // 8→16, Android 后台进程多
#define MEMP_NUM_TCP_PCB_LISTEN 4
#define MEMP_NUM_UDP_PCB       8
#define MEMP_NUM_RAW_PCB       2
#define MEMP_NUM_NETBUF        16
#define MEMP_NUM_NETCONN       8
#define MEMP_NUM_PBUF          256    // 128→256, 配合 16 PCB 基础在途数据
#define PBUF_POOL_SIZE         128    // 保持, 16 PCB 每连接 8 个 pool pbuf
#else
#define MEMP_NUM_TCP_SEG       512    // >= TCP_SND_QUEUELEN=360, 128 PCB × 4 seg
#define MEMP_NUM_TCP_PCB       128    // 32→128, 桌面代理多设备并发
#define MEMP_NUM_TCP_PCB_LISTEN 8
#define MEMP_NUM_UDP_PCB       32     // 16→32, DNS 查询并发
#define MEMP_NUM_RAW_PCB       4
#define MEMP_NUM_NETBUF        32
#define MEMP_NUM_NETCONN       16
#define MEMP_NUM_PBUF          512    // 256→512, 与 PBUF_POOL 等比例放大
#define PBUF_POOL_SIZE         256    // 128→256, 支撑 128 PCB 基础在途数据
#endif

// ---- TCP 配置 ----
#define LWIP_TCP               1
#define TCP_MSS                1460

// 移动端: 32*MSS ≈ 47KB — 流畅 1080p H.265 30fps (12.5Mbps @ 30ms RTT)
// 桌面端: 44*MSS ≈ 64KB 基础窗口, 配合 WND_SCALE 自动协商更大窗口
//   TCP_SND_BUF 60*MSS ≈ 88KB — u16_t 安全上限以内(59695), 比原 44*MSS 提升 36%
#ifdef LWIP_MOBILE
#define TCP_SND_BUF            (32 * TCP_MSS)
#define TCP_WND                (32 * TCP_MSS)
#else
#define TCP_SND_BUF            (60 * TCP_MSS)   // ~88KB, TCP_SNDLOWAT=44KB < 59695 安全上限
#define TCP_WND                (44 * TCP_MSS)   // 64KB 基础窗口, WND_SCALE 后可达 256KB+
#endif
// TCP_WND_MAX 由 tcp.h 按 LWIP_WND_SCALE 自动定义
#define TCP_SND_QUEUELEN       (4 * TCP_SND_BUF / TCP_MSS)
#define LWIP_TCP_SACK_OUT      1                     // 对齐 gVisor TCPSACKEnabled(true)

// 窗口缩放: 桌面端启用(突破 65535 字节硬限制)，移动端暂不启用(iOS NE 内存受限)
#ifndef LWIP_MOBILE
#define LWIP_WND_SCALE         1
#define TCP_RCV_SCALE          1
#endif

#define TCP_TMR_INTERVAL       250     // ms
#define TCP_FAST_INTERVAL      500     // ms
#define TCP_SYNMAXRTX          6
#define TCP_QUEUE_OOSEQ        1                     // 乱序队列: 提升有损连接吞吐
#define TCP_OOSEQ_MAX_BYTES    (TCP_WND)             // 限制乱序数据量
#define TCP_OOSEQ_MAX_PBUFS    16                    // 限制乱序 pbuf 数量

// ---- UDP 配置 ----
#define LWIP_UDP               1
#define UDP_TTL                64

// ---- IPv4 配置 ----
#define LWIP_IPV4              1
#define IP_FORWARD              1
#define IP_REASSEMBLY           1
#define IP_FRAG                 1

// ---- IPv6 配置 ----
#define LWIP_IPV6              1
#define LWIP_IPV6_FORWARD      1
#define LWIP_IPV6_REASS        0   // TUN 设备不需要分片重组，内核已组装
#define LWIP_IPV6_FRAG         1
#define LWIP_ICMP6             1

// ---- ICMP 配置 ----
#define LWIP_ICMP              1
#define LWIP_BROADCAST_PING    0
#define LWIP_MULTICAST_PING    0

// ---- 协议栈模式 ----
#define NO_SYS                 1      // 无 OS 层（单线程），Zig 侧管理所有 I/O
#define LWIP_NETCONN           0      // 不需要 netconn API
#define LWIP_SOCKET            0      // 不需要 socket API
#define LWIP_RAW               1      // 允许 raw PCB（ICMP 等）
#define LWIP_NETIF_HOSTNAME    0

// ---- 不需要的协议 ----
#define LWIP_ARP               0      // TUN 是 L3 设备，无 ARP
#define LWIP_ETHERNET          0      // 无以太网帧
#define LWIP_DHCP              0      // 静态 IP
#define LWIP_AUTOIP            0
#define LWIP_IGMP              0
#define LWIP_DNS               0      // DNS 由 Zig 侧处理
#define LWIP_SNMP              0
#define LWIP_PPP               0
#define LWIP_IPV6_MLD          0

// ---- 调试 ----
#define LWIP_DEBUG             0
#define LWIP_STATS             0
#define LWIP_STATS_DISPLAY     0

// ---- 杂项 ----
#define LWIP_CHECKSUM_CTRL_PER_NETIF 1
#define LWIP_NETIF_TX_SINGLE_PBUF    1
#define LWIP_SUPPORT_CUSTOM_PBUF    1   // S4: 零拷贝 TUN 包注入
#define LWIP_NETIF_API             0
#define LWIP_NETIF_LINK_CALLBACK   1
#define LWIP_NETIF_STATUS_CALLBACK 1
#define LWIP_SINGLE_NETIF          1   // 只有一个 TUN 网卡

// ---- 校验和 ----
// TUN 设备不需要硬件校验卸载（macOS utun 软件校验）
#define CHECKSUM_GEN_IP         1
#define CHECKSUM_GEN_UDP        1
#define CHECKSUM_GEN_TCP        1
#define CHECKSUM_GEN_ICMP       1
#define CHECKSUM_GEN_ICMP6      1
// 入站校验和验证: 始终关闭。TUN 设备数据已经内核 TCP/IP 栈校验，
// lwIP 重复验证是纯 CPU 浪费。仅 CHECKSUM_GEN_* 处理出站校验和生成。
#define CHECKSUM_CHECK_IP       0
#define CHECKSUM_CHECK_UDP      0
#define CHECKSUM_CHECK_TCP      0
#define CHECKSUM_CHECK_ICMP     0
#define CHECKSUM_CHECK_ICMP6    0

// 校验和算法: 3 = 32-bit unrolled (Broadcom 优化, 8 bytes/iteration, 最快)
// Zig 侧已通过 checksum_simd.zig 实现 @Vector SIMD 加速（覆盖 rawChecksum 调用路径）。
// C 侧 LWIP_CHKSUM 暂保留算法 3——export fn zigbox_lwip_chksum 已定义，
// 但 Zig addTest 中 C 编译单元无法解析跨编译单元 export symbol（构建系统限制，非 bug）。
// 两条路径均功能正确，C→Zig SIMD 桥接留待后续 addTest 机制改进后启用。
// lwipopts.h 在此处定义，覆盖 opt.h 中的默认值 2
#define LWIP_CHKSUM_ALGORITHM   3

// CHECKSUM_ON_COPY: 数据拷贝的同时计算校验和（单 pass，零额外开销）
// 当大量数据需要从 TUN 拷贝到协议栈时，此选项消除第二次数据遍历
#define LWIP_CHECKSUM_ON_COPY   1

// ---- 内存分配 ----
// MEMP_MEM_MALLOC=0: 预分配静态池 — MEMP_NUM_* 为各池容量，O(1) 空闲链表分配
// MEM_LIBC_MALLOC=1: mem.c 堆分配走 malloc/free (非 zigbox 构建的 PBUF_RAM 路径)
// MEM_ALIGNMENT=8: 64位系统 struct memp *next 需要 8 字节对齐
// LWIP_CUSTOM_ALLOC: zigbox 通过构建标志注入，mem_malloc 路由到 BufferPool
//   → 此时 MEM_LIBC_MALLOC 必须为 0，否则 opt.h 会用 malloc/free 覆写 MEM_CUSTOM_MALLOC 宏
#define MEMP_MEM_MALLOC         0
#define MEM_USE_POOLS           0
#define MEM_ALIGNMENT           8

// ---- 自定义分配器 (LWIP_CUSTOM_ALLOC=1 时启用于 zigbox) ----
#if LWIP_CUSTOM_ALLOC
#define MEM_LIBC_MALLOC 0
#include "lwip_alloc.h"
#define MEM_CUSTOM_ALLOCATOR 1
#define MEM_CUSTOM_MALLOC(size)      lwip_custom_malloc(size)
#define MEM_CUSTOM_CALLOC(count, sz) lwip_custom_calloc(count, sz)
#define MEM_CUSTOM_FREE(ptr)         lwip_custom_free(ptr)
#else
#define MEM_LIBC_MALLOC 1
#endif

// ---- 临界区保护 ----
// NO_SYS=1 时不需要线程间保护
#define SYS_LIGHTWEIGHT_PROT    0

// ---- 字节序 ----
// macOS/Linux 系统头文件已提供 htons/ntohs 等函数
#define LWIP_DONT_PROVIDE_BYTEORDER_FUNCTIONS 1

#endif // LWIP_LWIPOPTS_H
