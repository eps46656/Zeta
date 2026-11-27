#pragma once

#include <zeta/core/conservative_staging_model.hpp>
#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/seq_cntr.ipp>

namespace zeta::core {

constexpr void conservative_staging_model::AssertIsValidCanonicalStagingSegSeq(
    std::deque<Seg> const& segs) {
    if (segs.empty()) { return; }

    size_t size{ segs.size() };

    size_t last_ref_end{ 0 };

    size_t acc_elem_cnt{ 0 };

    for (size_t i{ 0 }; i < size; ++i) {
        Seg const& prv_seg{ segs[i - 1] };
        Seg const& cur_seg{ segs[i] };

        ZETA_Core_DebugUtils_Diag_PromiseAssert(0 < cur_seg.elem_cnt);

        if (cur_seg.is_ref) {
            ZETA_Core_DebugUtils_Diag_PromiseAssert(
                seq_cntr::op_check::CanRefer(cur_seg.ref_beg, cur_seg.elem_cnt,
                                             seq_cntr::max_max_elem_cnt));

            ZETA_Core_DebugUtils_Diag_PromiseAssert(last_ref_end <=
                                                    cur_seg.ref_beg);

            if (prv_seg.is_ref) {
                ZETA_Core_DebugUtils_Diag_PromiseAssert(
                    prv_seg.ref_beg + prv_seg.elem_cnt < cur_seg.ref_beg);
            }

            last_ref_end = cur_seg.ref_beg + cur_seg.elem_cnt;
        } else {
            ZETA_Core_DebugUtils_Diag_PromiseAssert(cur_seg.ref_beg == 0);

            ZETA_Core_DebugUtils_Diag_PromiseAssert(cur_seg.elem_cnt <=
                                                    seq_cntr::max_max_elem_cnt);

            ZETA_Core_DebugUtils_Diag_PromiseAssert(prv_seg.is_ref);
        }

        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            acc_elem_cnt <= seq_cntr::max_max_elem_cnt - cur_seg.elem_cnt);

        acc_elem_cnt += cur_seg.elem_cnt;
    }
}

}  // namespace zeta::core
