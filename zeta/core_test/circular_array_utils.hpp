#pragma once

#include <cstdlib>
#include <zeta/core/circular_array.hpp>
#include <zeta/core/circular_array.ipp>
#include <zeta/core/debug_deque.ipp>
#include <zeta/core/seq_cntr.hpp>
#include <zeta/core/seq_cntr.ipp>
#include <zeta/core_test/seq_cntr_utils.hpp>

namespace zeta::core_test::circular_array_utils {

template <typename Elem>
constexpr void SanityCheck(void const* ca);

template <typename Elem>
constexpr core::circular_array::Cntr<Elem>* Create(size_t elem_stride,
                                                   size_t slot_cnt) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(sizeof(Elem) <= elem_stride);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(elem_stride % alignof(Elem) == 0);

    auto* ca{ new core::circular_array::Cntr<Elem>{
        .data{ static_cast<Elem*>(std::malloc(elem_stride * slot_cnt)) },
        .elem_stride{ elem_stride },
        .elem_cnt{ 0 },
        .slot_cnt{ slot_cnt },
        .rot{ 0 },
#if ZETA_Core_DebugEnable
        .stamp{ core::debug_utils::revision::GetStamp() },
#endif
    } };

    seq_cntr_utils::AddSanityCheckFunc(ca, (SanityCheck<Elem>));

    seq_cntr_utils::AddDestroyFunc(ca, [](void* ca_) {
        auto* ca{ static_cast<core::circular_array::Cntr<Elem>*>(ca_) };

        if (ca == nullptr) { return; }

        delete ca;
    });

    static_assert(core::seq_cntr::IsSeqCntr<core::circular_array::Cntr<Elem>>);

    return ca;
}

template <typename Elem>
constexpr void SanityCheck(void const* ca_) {
    core::circular_array::Cntr<Elem> const* ca{
        static_cast<core::circular_array::Cntr<Elem> const*>(ca_)
    };

    core::circular_array::detail::CheckCntr_(*ca);
}

template <typename Elem>
constexpr core::circular_array::Cntr<Elem>* FuzzingCreate(
    random::RandomContext& random_context, size_t elem_stride, size_t slot_cnt,
    core::debug_deque::Cntr<Elem> const* dd, size_t beg, size_t cnt) {
    auto* ca{ (Create<Elem>)(elem_stride, slot_cnt) };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(core::seq_cntr::op_check::CanRefer(
        beg, cnt, core::seq_cntr::GetElemCnt(*dd)));

    ZETA_Core_DebugUtils_Diag_PromiseAssert(cnt <= ca->slot_cnt);

    ca->rot = random::GenUniformRandomInt<size_t>(random_context, 0,
                                                  ca->slot_cnt - 1);

    ca->elem_cnt = cnt;

    for (size_t i{ 0 }; i < cnt; ++i) {
        core::lifecycle::StorageTransfer(
            core::lifecycle::ConstructingMemToObjView<Elem>{
                core::circular_array::ReferElem(ca->data, ca->elem_stride,
                                                ca->slot_cnt, ca->rot, i) },
            core::lifecycle::ConstLeftObjView<Elem>{ (*dd->deque)[beg + i] });
    }

    (SanityCheck<Elem>)(ca);

    return ca;
}

}  // namespace zeta::core_test::circular_array_utils
