#pragma once

#include <zeta/core/allocator.hpp>

namespace zeta::core::empty_allocator {

struct Allocator {
    constexpr void* GetReferedInstPtr(this Allocator const& self,
                                      allocator::Tag);

    static constexpr size_t GetAlign(allocator::Tag);

    static constexpr void* Allocate(allocator::Tag, size_t size);

    static constexpr void Deallocate(allocator::Tag, void* ptr);
};

}  // namespace zeta::core::empty_allocator
