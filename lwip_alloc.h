// lwip_alloc.h — lwIP 自定义内存分配桥接头文件
//
// 通过函数指针注入机制，允许上层应用（zigbox）接管 lwIP 的 mem_malloc/mem_free。
// 默认回退到标准 malloc/free，注入后路由到应用层 BufferPool。
//
// 使用方式：
//   1. zigbox 编译时传 -DLWIP_CUSTOM_ALLOC=1
//   2. zigbox 启动时调用 lwip_alloc_set_fns() 注入自定义分配器
//   3. lwIP 所有 mem_malloc 调用路由到 zigbox BufferPool

#ifndef LWIP_LWIP_ALLOC_H
#define LWIP_LWIP_ALLOC_H

#include <stddef.h>
#include <stdint.h>

// 前向声明 — 完整类型定义在 lwip/pbuf.h，由 lwip_alloc.c 包含
// lwip_alloc.h 由 lwipopts.h 在 opt.h 早期阶段包含，此时 pbuf.h 尚不可用
struct pbuf;

#ifdef __cplusplus
extern "C" {
#endif

typedef void* (*lwip_malloc_fn)(size_t size);
typedef void  (*lwip_free_fn)(void* ptr);
typedef void* (*lwip_calloc_fn)(size_t count, size_t size);

/// 注入自定义分配器函数指针。传 NULL 恢复默认 malloc/free。
/// 必须在 lwip_init() 之前调用。
void lwip_alloc_set_fns(lwip_malloc_fn malloc_fn,
                        lwip_free_fn free_fn,
                        lwip_calloc_fn calloc_fn);

/// 内部函数：分配入口（lwipopts.h 中的 MEM_CUSTOM_MALLOC 宏调用此函数）
void* lwip_custom_malloc(size_t size);
void  lwip_custom_free(void* ptr);
void* lwip_custom_calloc(size_t count, size_t size);

// S4: custom pbuf 分配 — 零拷贝 TUN 包注入
// 单次分配完成 pbuf_custom + payload 布局，释放时自动归还 BufferPool
struct pbuf* lwip_custom_pbuf_alloc(const void* data, uint16_t data_len);
void lwip_custom_pbuf_free(struct pbuf* p);

#ifdef __cplusplus
}
#endif

#endif // LWIP_LWIP_ALLOC_H
