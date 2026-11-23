#pragma once

#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/mem_ops.hpp>

namespace zeta::core {

constexpr int mem_ops::MemCompare(void const* a, void const* b, size_t size) {
    if (a == b || size == 0) { return 0; }

    ZETA_Core_DebugUtils_Diag_PromiseAssert(a != nullptr);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(b != nullptr);

    return __builtin_memcmp(a, b, size);
}

constexpr void mem_ops::MemSwap(void* x_, void* y_, size_t size) {
    auto* x{ static_cast<char*>(x_) };
    auto* y{ static_cast<char*>(y_) };

    if (x == y || size == 0) { return; }

    ZETA_Core_DebugUtils_Diag_PromiseAssert(x != nullptr);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(y != nullptr);

    for (size_t i{ 0 }; i < size; ++i) {
        char tmp_x{ x[i] };
        char tmp_y{ y[i] };
        x[i] = tmp_y;
        y[i] = tmp_x;
    }
}

constexpr void mem_ops::MemCopy(void* dst, void const* src, size_t size) {
    if (dst == src || size == 0) { return; }

    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst != nullptr);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(src != nullptr);

    __builtin_memcpy(dst, src, size);
}

constexpr void mem_ops::MemMove(void* dst, void const* src, size_t size) {
    if (dst == src || size == 0) { return; }

    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst != nullptr);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(src != nullptr);

    __builtin_memmove(dst, src, size);
}

constexpr void* mem_ops::MemRotate(void* data_, size_t l_size, size_t r_size) {
    auto* data{ static_cast<char*>(data_) };

    if (l_size == 0 && r_size == 0) { return data; }

    ZETA_Core_DebugUtils_Diag_PromiseAssert(data != nullptr);

    char* ret{ data + r_size };

    char* end{ data + l_size + r_size };

    for (char* iter{ data }; 0 < l_size && 0 < r_size;) {
        char* jter{ iter + l_size };

        for (; jter != end; ++iter, ++jter) {
            char tmp_i{ *iter };
            char tmp_j{ *jter };
            *iter = tmp_j;
            *jter = tmp_i;
        }

        r_size %= l_size;
        l_size -= r_size;
    }

    return ret;
}

}  // namespace zeta::core
