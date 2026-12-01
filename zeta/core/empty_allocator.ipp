#pragma once

#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/empty_allocator.hpp>

namespace zeta::core {

constexpr void* empty_allocator::Allocator::GetReferedInstPtr(
    this Allocator const& self, allocator::Tag) {
    return const_cast<Allocator*>(&self);
}

constexpr size_t empty_allocator::Allocator::GetAlign(allocator::Tag) {
    return 1;
}

constexpr void* empty_allocator::Allocator::Allocate(allocator::Tag, size_t) {
    return nullptr;
}

constexpr void empty_allocator::Allocator::Deallocate(allocator::Tag,
                                                      void* ptr) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(ptr == nullptr);
}

}  // namespace zeta::core
