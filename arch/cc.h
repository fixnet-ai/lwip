// arch/cc.h — sing-tun-zig lwIP 编译器/平台适配
// 现代系统（macOS/Linux/Windows）均有 <stdint.h>，无需特殊定义

#ifndef LWIP_ARCH_CC_H
#define LWIP_ARCH_CC_H

// 使用标准 <stdint.h> 定义 u8_t, s8_t 等类型（arch.h 默认行为）
#define LWIP_NO_STDINT_H 0

// 使用标准 printf 格式宏
#include <inttypes.h>
#define U16_F PRIu16
#define S16_F PRId16
#define X16_F PRIx16
#define U32_F PRIu32
#define S32_F PRId32
#define X32_F PRIx32
#define SZT_F "zu"

// 结构体 packed 属性（由 arch.h 提供默认值，此处无需重定义）

#endif // LWIP_ARCH_CC_H
