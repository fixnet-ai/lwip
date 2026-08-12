// lwip_alloc.c — lwIP 自定义内存分配桥接实现
//
// 提供默认 malloc/free 回退，zigbox 通过设置函数指针注入自定义实现。
// 函数指针声明为全局变量（非 static），zigbox 通过 @extern 直接设置。

#include "lwip_alloc.h"
#include <stdlib.h>
#include <string.h>
#include "lwip/pbuf.h"   // pbuf_custom 完整类型 (定义于 zigtun lwIP 源码)

// 全局函数指针：zigbox 在 lwip_init() 前设置，未设置时回退 malloc/free
lwip_malloc_fn g_lwip_custom_malloc = NULL;
lwip_free_fn   g_lwip_custom_free   = NULL;
lwip_calloc_fn g_lwip_custom_calloc = NULL;

void lwip_alloc_set_fns(lwip_malloc_fn malloc_fn,
                        lwip_free_fn free_fn,
                        lwip_calloc_fn calloc_fn) {
    g_lwip_custom_malloc = malloc_fn;
    g_lwip_custom_free   = free_fn;
    g_lwip_custom_calloc = calloc_fn;
}

void* lwip_custom_malloc(size_t size) {
    if (g_lwip_custom_malloc) return g_lwip_custom_malloc(size);
    return malloc(size);
}

void lwip_custom_free(void* ptr) {
    if (g_lwip_custom_free) { g_lwip_custom_free(ptr); return; }
    free(ptr);
}

void* lwip_custom_calloc(size_t count, size_t size) {
    if (g_lwip_custom_calloc) return g_lwip_custom_calloc(count, size);
    return calloc(count, size);
}

// ============================================================================
// S4: Custom pbuf — 零拷贝 TUN 包注入
// ============================================================================
//
// 缓冲区布局 (g_lwip_custom_malloc 分配):
//   [AllocHeader: 8B] [pbuf_custom: N bytes] [pad: 0-7B] [payload: data_len bytes]
//    ^                 ^                                  ^
//    buf.data.ptr      raw (malloc 返回值)                 payload 起始 (8B 对齐)
//                      = pbuf_custom 起始
//                      = custom_free_function 入参 (pbuf 指针)
//
// N = LWIP_MEM_ALIGN_SIZE(sizeof(struct pbuf_custom))
// payload_align = 8 (aarch64 严格要求, x86_64 容忍但保持一致性)
//
// 释放路径:
//   pbuf_free(p) → PBUF_FLAG_IS_CUSTOM → pc->custom_free_function(p)
//   p = &pc->pbuf = raw = g_lwip_custom_malloc 返回值
//   lwip_custom_free(p) → zigboxLwipFree(p)
//   → header_ptr = p - HEADER_SIZE → AllocHeader.index → pool.release()

static void lwip_custom_pbuf_free_fn(struct pbuf* p) {
    // p == raw == buf.data.ptr + HEADER_SIZE
    // zigboxLwipFree 内部 ptr - HEADER_SIZE → AllocHeader → BufferPool.release
    // 与 S3 PBUF_RAM 的 mem_free 路径完全一致
    lwip_custom_free(p);
}

struct pbuf* lwip_custom_pbuf_alloc(const void* data, u16_t data_len) {
    if (data == NULL || data_len == 0) return NULL;
    if (g_lwip_custom_malloc == NULL) return NULL;

    // 计算布局: pbuf_custom (对齐) + payload_align_pad + payload
    // payload_align_pad 确保 payload 8 字节对齐。
    // lwIP pbuf_alloced_custom 内部 LWIP_MEM_ALIGN 会再次对齐 payload_mem，
    // 所以必须保证 payload 指针本身就对齐 — 否则对齐调整后数据错位。
    size_t pbuf_custom_size = LWIP_MEM_ALIGN_SIZE(sizeof(struct pbuf_custom));
    size_t payload_align = 8;  // aarch64 严格要求
    size_t total_size = pbuf_custom_size + payload_align + data_len;

    // 从 BufferPool 分配 (超块走 C malloc fallback)
    void* raw = g_lwip_custom_malloc(total_size);
    if (raw == NULL) return NULL;

    // 布局: pc | pad | payload (payload 强制 8 字节对齐)
    struct pbuf_custom* pc = (struct pbuf_custom*)raw;
    void* payload_base = (u8_t*)raw + pbuf_custom_size;
    void* payload = (void*)(((uintptr_t)payload_base + (payload_align - 1)) & ~(uintptr_t)(payload_align - 1));

    // 拷贝 TUN 数据到已对齐的 payload
    memcpy(payload, data, data_len);

    // 设置释放回调 (复用 S3 zigboxLwipFree 路径)
    pc->custom_free_function = lwip_custom_pbuf_free_fn;

    // 构造 PBUF_RAM 等价类型 (与 S3 行为一致)
    pbuf_type custom_type = (pbuf_type)(
        PBUF_ALLOC_FLAG_DATA_CONTIGUOUS |
        PBUF_TYPE_FLAG_STRUCT_DATA_CONTIGUOUS |
        PBUF_TYPE_ALLOC_SRC_MASK_STD_HEAP
    );

    // 初始化 custom pbuf (PBUF_FLAG_IS_CUSTOM 由此设置)
    struct pbuf* p = pbuf_alloced_custom(
        PBUF_RAW,       // TUN L3 设备无链路层头
        data_len,
        custom_type,
        pc,
        payload,
        data_len
    );

    if (p == NULL) {
        // pbuf_alloced_custom 校验失败，清理已分配缓冲区
        lwip_custom_free(raw);
        return NULL;
    }

    return p;
}
