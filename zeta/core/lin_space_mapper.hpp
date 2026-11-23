#pragma once

#include <zeta/core/allocator.hpp>
#include <zeta/core/basic_bin_tree_node.hpp>
#include <zeta/core/bin_tree.hpp>
#include <zeta/core/debug_utils/lifecycle_sanity.hpp>
#include <zeta/core/mem_recorder.hpp>

namespace zeta::core::lin_space_mapper {

using Node = basic_bin_tree_node::Node<
    void*,                                // Link
    true,                                 // p_color_en
    false,                                // l_color_en
    false,                                // r_color_en
    false,                                // acc_size_en
    basic_bin_tree_node::PrimaryColor::P  // primary_color
    >;

template <integral::IsUnsignedIntegralType Integral_>
struct Seg {
    using Integral = Integral_;

#if ZETA_Core_DebugEnable
    debug_utils::lifecycle_sanity::ObjHook obj_hook;
#endif

    Node n;

    Integral src_beg;
    Integral dst_beg;
    Integral size;

    constexpr Seg();
};

template <integral::IsUnsignedIntegralType Integral_,
          allocator::IsAllocatorLike SegAllocatorLike_>
struct Mapper {
    using Integral         = Integral_;
    using SegAllocatorLike = SegAllocatorLike_;

#if ZETA_Core_DebugEnable
    debug_utils::lifecycle_sanity::ObjHook obj_hook;
#endif

    Seg<Integral>* root;

    SegAllocatorLike seg_alctr;

    template <typename SegAllocatorInitArg>
    constexpr Mapper(SegAllocatorInitArg&& seg_alctr_init_arg);

    constexpr ~Mapper();

    constexpr pair::Pair<bool, Integral> LookUp(this Mapper const& self,
                                                Integral src_pos);

    constexpr void SetSeg(this Mapper& self, Integral src_beg, Integral dst_beg,
                          Integral size);

    constexpr void ClearSeg(this Mapper& self, Integral src_beg, Integral size);

    constexpr void SanityCheck(
        this Mapper const& self,
        debug_utils::mem_recording::MemRecorder& dst_seg);
};

}  // namespace zeta::core::lin_space_mapper
