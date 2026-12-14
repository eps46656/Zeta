#pragma once

#include <zeta/core/debug_deque.hpp>
#include <zeta/core/debug_deque.ipp>
#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/seq_cntr.hpp>
#include <zeta/core/seq_cntr.ipp>
#include <zeta/core/seq_endpoint.ipp>
#include <zeta/core_test/random.hpp>
#include <zeta/core_test/seq_cntr_utils.hpp>

namespace zeta::core_test::debug_deque_utils {

template <typename Elem>
constexpr core::debug_deque::Cntr<Elem>* Create() {
    auto* dd{ new core::debug_deque::Cntr<Elem>{} };

    static_assert(core::seq_cntr::IsSeqCntr<core::debug_deque::Cntr<Elem>>);

    seq_cntr_utils::AddSanityCheckFunc(dd, [](void const*) {});

    seq_cntr_utils::AddDestroyFunc(dd, [](void* dd_) {
        auto* dd{ static_cast<core::debug_deque::Cntr<Elem>*>(dd_) };

        if (dd_ == nullptr) { return; }

        delete dd;
    });

    return dd;
}

template <typename Elem>
constexpr core::debug_deque::Cntr<Elem>* FuzzingCreate(
    random::RandomContext& random_context, size_t elem_cnt) {
    auto* dd{ (Create<Elem>)() };

    core::seq_cntr::PushR(
        *dd, elem_cnt, seq_cntr_utils::RandomProvider<Elem>{ random_context },
        nullptr, nullptr);

    return dd;
}

}  // namespace zeta::core_test::debug_deque_utils
