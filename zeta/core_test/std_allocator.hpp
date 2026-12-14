#pragma once

#include <cstddef>
#include <cstdlib>
#include <unordered_set>
#include <vector>
#include <zeta/core/allocator.hpp>
#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/debug_utils/mem_recording.ipp>
#include <zeta/core/debug_utils/memory.ipp>
#include <zeta/core/define.hpp>
#include <zeta/core/meta.hpp>

namespace zeta::core_test::std_allocator {

constexpr unsigned long long lifecycle_sanity_token_{ 0x86D8D4EA93A79123 };

struct Allocator {
    core::debug_utils::lifecycle_sanity::ObjHook obj_hook;

    core::debug_utils::mem_recording::MemRecorder mem_recorder;

    size_t usage{ 0 };

    size_t buffered_size_{ 0 };
    size_t max_buffered_ptrs_num_{ 0 };
    std::vector<void*> buffered_ptrs_;

    constexpr Allocator()
        : obj_hook{
              this,
              sizeof(*this),
              {
                  ZETA_Core_DebugUtils_LifecycleSanity_ObjHook_DeclareMember(
                      mem_recorder),
              },
              lifecycle_sanity_token_,
          } {}

    constexpr void* GetReferedInstPtr(this Allocator const& alctr,
                                      core::allocator::Tag) {
        return const_cast<void*>(static_cast<void const*>(&alctr));
    }

    constexpr size_t GetAlign(this Allocator const& alctr,
                              core::allocator::Tag) {
        alctr.Check();
        return alignof(max_align_t);
    }

    constexpr void* Allocate(this Allocator& alctr, core::allocator::Tag,
                             size_t size) {
        alctr.Check();

        if (size == 0) { return nullptr; }

        void* ptr{ core::debug_utils::memory::Malloc<void>(size) };

#if ZETA_Core_DebugEnable
        alctr.mem_recorder.Add(ptr, size);
        alctr.usage += size;
#endif

        return ptr;
    }

    constexpr void Deallocate(this Allocator& alctr, core::allocator::Tag,
                              void* ptr) {
        alctr.Check();

        if (ptr == nullptr) { return; }

        alctr.mem_recorder.Remove(ptr);

        core::debug_utils::memory::Free(ptr);
    }

    constexpr void Check(this Allocator const&) {}
};

struct AllocatorManager {
    std::unordered_set<Allocator*> alctrs;

    constexpr Allocator* Create(this AllocatorManager& self) {
        Allocator* alctr{ new Allocator{} };

        self.alctrs.insert(alctr);

        return alctr;
    }

    constexpr void Destroy(this AllocatorManager& self, Allocator* alctr) {
        if (alctr == nullptr) { return; }

        auto iter{ self.alctrs.find(alctr) };

        ZETA_Core_DebugUtils_Diag_PromiseAssert(iter != self.alctrs.end());

        self.alctrs.erase(iter);

        delete alctr;
    }

    constexpr void DestroyAll(this AllocatorManager& self) {
        for (Allocator* alctr : self.alctrs) { delete alctr; }

        self.alctrs.clear();
    }
};

}  // namespace zeta::core_test::std_allocator
