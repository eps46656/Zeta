#pragma once

#include <zeta/core/debug_utils/lifecycle_sanity.hpp>
#include <zeta/core/integral.hpp>
#include <zeta/core/llist.hpp>
#include <zeta/core/ptr_utils.hpp>

ZETA_Core_ClangdPreambleBarrier;

namespace zeta::core::basic_llist_node {

template <typename Link_, bool l_color_en_, bool r_color_en_>
struct Node {
    using Link = Link_;

    static constexpr bool l_color_en{ l_color_en_ };
    static constexpr bool r_color_en{ r_color_en_ };

#if ZETA_Core_DebugEnable
    debug_utils::lifecycle_sanity::ObjHook obj_hook;
#endif

    ptr_utils::AugPtrTpl<Link, l_color_en> l;
    ptr_utils::AugPtrTpl<Link, r_color_en> r;

    static constexpr bool is_rel_link{
        ptr_utils::AugPtrTpl<Link, l_color_en>::is_rel_link
    };

    constexpr Node();

    static constexpr bool IsConst(llist::Tag, meta::TypeWrapper<Node>);
    static constexpr bool IsConst(llist::Tag, meta::TypeWrapper<Node const>);

    constexpr Node* GetLPtr(this Node& self);
    constexpr Node* GetRPtr(this Node& self);

    constexpr Node* GetL(this Node& self, llist::Tag);
    constexpr Node* GetR(this Node& self, llist::Tag);

    constexpr Node const* GetLPtr(this Node const& self);
    constexpr Node const* GetRPtr(this Node const& self);

    constexpr Node const* GetL(this Node const& self, llist::Tag);
    constexpr Node const* GetR(this Node const& self, llist::Tag);

    constexpr unsigned GetLColor(this Node const& self);
    constexpr unsigned GetRColor(this Node const& self);

    constexpr void SetLPtr(this Node& self, Node* m);
    constexpr void SetRPtr(this Node& self, Node* m);

    constexpr void SetL(this Node& self, llist::Tag, Node* m);
    constexpr void SetR(this Node& self, llist::Tag, Node* m);

    constexpr void SetLColor(this Node& self, llist::Tag, unsigned color);
    constexpr void SetRColor(this Node& self, llist::Tag, unsigned color);
}
#if ZETA_Core_ullong_width == 32
__attribute__((aligned(4)));
#elif ZETA_Core_ullong_width == 64
__attribute__((aligned(8)));
#else
#error "Unsupported architecture."
#endif

}  // namespace zeta::core::basic_llist_node
