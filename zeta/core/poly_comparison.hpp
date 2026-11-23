

#pragma once

#include <zeta/core/comparison.hpp>
#include <zeta/core/type_identity.hpp>

namespace zeta::core::poly_comparison {

struct Comparator {
    void const* target_cmptr;

    comparison::VTable const* vtable;

    constexpr Comparator();

    constexpr Comparator(Comparator const&) = default;

    template <typename InnerComparator, typename A, typename B>
        requires comparison::IsComparator<InnerComparator, A, B>
    constexpr Comparator(InnerComparator const& target_cmptr,
                         meta::TypeWrapper<A>, meta::TypeWrapper<B>);

    constexpr Comparator& operator=(Comparator const&) = default;

    constexpr void Set(this Comparator& self, Comparator const& other);

    template <typename InnerComparator, typename A, typename B>
        requires comparison::IsComparator<InnerComparator, A, B>
    constexpr void Set(this Comparator& self,
                       InnerComparator const& target_cmptr,
                       meta::TypeWrapper<A>, meta::TypeWrapper<B>);

    template <comparison::IsOpTag OpTag, typename A, typename B>
    constexpr auto Compare(this Comparator const& self, comparison::Tag, OpTag,
                           A const& a, B const& b);
};

}  // namespace zeta::core::poly_comparison
