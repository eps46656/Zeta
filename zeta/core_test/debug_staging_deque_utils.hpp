#pragma once

#include <zeta/core/debug_deque.ipp>
#include <zeta/core/debug_staging_deque.hpp>
#include <zeta/core/debug_staging_deque.ipp>
#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/seq_cntr.hpp>
#include <zeta/core/seq_cntr.ipp>
#include <zeta/core_test/seq_cntr_utils.hpp>
#include <zeta/core_test/seq_staging_utils.hpp>

namespace zeta::core_test::debug_staging_deque_utils {

template <typename Elem>
constexpr core::debug_staging_deque::Cntr<Elem>* Create() {
    auto* dsd{ new core::debug_staging_deque::Cntr<Elem>{} };

    static_assert(
        core::seq_cntr::IsSeqCntr<core::debug_staging_deque::Cntr<Elem>>);

    seq_cntr_utils::AddSanityCheckFunc(dsd, [](void const*) {});

    seq_cntr_utils::AddDestroyFunc(dsd, [](void* dd_) {
        auto* dd{ static_cast<core::debug_staging_deque::Cntr<Elem>*>(dd_) };

        if (dd_ == nullptr) { return; }

        delete dd;
    });

    return dsd;
}

template <typename Elem>
constexpr core::debug_staging_deque::Cntr<Elem>* Create(
    random::RandomContext& random_context,
    core::debug_deque::Cntr<Elem> const* origin_dd,
    seq_staging_utils::GenConfig const& seq_staging_schema_gen_config,
    size_t cnt) {
    auto* dsd{ (Create<Elem>)() };

    std::vector<core::seq_staging::Seg> seq_staging_schema{
        seq_staging_utils::GenSchema(random_context,
                                     seq_staging_schema_gen_config, 0,
                                     origin_dd->deque->size(), 0, cnt)
    };

    for (auto const& staging_seg : seq_staging_schema) {
        if (staging_seg.ref_beg == static_cast<size_t>(-1)) {
            for (size_t i{ 0 }; i < staging_seg.elem_cnt; ++i) {
                dsd->deque->push_back({
                    .elem{
                        new (core::debug_utils::memory::Malloc<Elem>(
                            sizeof(Elem)))
                            Elem{ random::GenRandom<Elem>(random_context) },
                    },
                    .ref_idx{ static_cast<size_t>(-1) },
                });
            }
        } else {
            for (size_t i{ 0 }; i < staging_seg.elem_cnt; ++i) {
                dsd->deque->push_back({
                    .elem{
                        new (core::debug_utils::memory::Malloc<Elem>(
                            sizeof(Elem))) Elem{
                            *(*origin_dd->deque)[staging_seg.ref_beg + i] },
                    },
                    .ref_idx{ staging_seg.ref_beg + i },
                });

                ZETA_Core_DebugUtils_Diag_PromiseAssert(
                    dsd->deque->back().ref_idx < origin_dd->deque->size());
            }
        }
    }

    return dsd;
}

}  // namespace zeta::core_test::debug_staging_deque_utils
