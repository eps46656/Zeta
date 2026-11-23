#pragma once

namespace zeta::core::mem_ops {

constexpr int MemCompare(void const* a, void const* b, size_t size);

constexpr void MemSwap(void* x, void* y, size_t size);

constexpr void MemCopy(void* dst, void const* src, size_t size);

constexpr void MemMove(void* dst, void const* src, size_t size);

constexpr void* MemRotate(void* data, size_t l_size, size_t r_size);

}  // namespace zeta::core::mem_ops
