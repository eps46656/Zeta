#pragma once

#include <zeta/core/poly_comparison.hpp>

namespace zeta::core {

constexpr poly_comparison::Comparator::Comparator()
    : target_cmptr{ nullptr }, vtable{ nullptr } {}

template <typename InnerComparator, typename A, typename B>
    requires comparison::IsComparator<InnerComparator, A, B>
constexpr poly_comparison::Comparator::Comparator(InnerComparator const& cmptr,
                                                  meta::TypeWrapper<A>,
                                                  meta::TypeWrapper<B>) {
    this->Set(cmptr, meta::TypeWrapper<A>{}, meta::TypeWrapper<B>{});
}

constexpr void poly_comparison::Comparator::Set(this Comparator& self,
                                                Comparator const& other) {
    self = other;
}

template <typename InnerComparator, typename A, typename B>
    requires comparison::IsComparator<InnerComparator, A, B>
constexpr void poly_comparison::Comparator::Set(
    this Comparator& self, InnerComparator const& target_cmptr,
    meta::TypeWrapper<A>, meta::TypeWrapper<B>) {
    self.target_cmptr = &target_cmptr;

    self.vtable = &comparison::GetVTable<InnerComparator, A, B>();
}

template <comparison::IsOpTag OpTag, typename A, typename B>
constexpr auto poly_comparison::Comparator::Compare(this Comparator const& self,
                                                    comparison::Tag, OpTag,
                                                    A const& a, B const& b) {
    if constexpr (meta::IsSame<OpTag, comparison::OpTags::Order>) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(self.vtable->order != nullptr);
        return self.vtable->order(self.target_cmptr, &a, &b);
    } else if constexpr (meta::IsSame<OpTag, comparison::OpTags::Equal>) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(self.vtable->equal != nullptr);
        return self.vtable->equal(self.target_cmptr, &a, &b);
    } else if constexpr (meta::IsSame<OpTag, comparison::OpTags::NotEqual>) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(self.vtable->not_equal !=
                                                nullptr);
        return self.vtable->not_equal(self.target_cmptr, &a, &b);
    } else if constexpr (meta::IsSame<OpTag, comparison::OpTags::Less>) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(self.vtable->less != nullptr);
        return self.vtable->less(self.target_cmptr, &a, &b);
    } else if constexpr (meta::IsSame<OpTag, comparison::OpTags::LessEqual>) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(self.vtable->less_equal !=
                                                nullptr);
        return self.vtable->less_equal(self.target_cmptr, &a, &b);
    } else if constexpr (meta::IsSame<OpTag, comparison::OpTags::Greater>) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(self.vtable->greater !=
                                                nullptr);
        return self.vtable->greater(self.target_cmptr, &a, &b);
    } else if constexpr (meta::IsSame<OpTag,
                                      comparison::OpTags::GreaterEqual>) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(self.vtable->greater_equal !=
                                                nullptr);
        return self.vtable->greater_equal(self.target_cmptr, &a, &b);
    } else {
        static_assert(false);
    }
}

}  // namespace zeta::core
