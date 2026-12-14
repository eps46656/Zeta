#pragma once

#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/seq_cntr.ipp>
#include <zeta/core/seq_staging.hpp>

namespace zeta::core {

constexpr void seq_staging::Seg::AssertIsValid(this Seg const& self) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(self.elem_cnt <=
                                            seq_cntr::max_max_elem_cnt);

    if (self.ref_beg != static_cast<size_t>(-1)) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(seq_cntr::op_check::CanRefer(
            self.ref_beg, self.elem_cnt, seq_cntr::max_max_elem_cnt));
    }
}

constexpr bool seq_staging::Seg::IsDat(this Seg const& self) {
    self.AssertIsValid();

    return self.ref_beg == static_cast<size_t>(-1);
}

constexpr bool seq_staging::Seg::IsRef(this Seg const& self) {
    self.AssertIsValid();

    return self.ref_beg != static_cast<size_t>(-1);
}

constexpr seq_staging::SchemaBuilder::SchemaBuilder(bool ignore_empty_seg,
                                                    bool try_merge_dat_seg,
                                                    bool try_merge_ref_seg)
    : schema{},
      last_ref_end{ 0 },
      total_elem_cnt{ 0 },
      ignore_empty_seg{ ignore_empty_seg },
      try_merge_dat_seg{ try_merge_dat_seg },
      try_merge_ref_seg{ try_merge_ref_seg } {}

constexpr void seq_staging::SchemaBuilder::Append(this SchemaBuilder& self,
                                                  Seg const& seg) {
    seg.AssertIsValid();

    if (self.ignore_empty_seg && seg.elem_cnt == 0) { return; }

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        seg.elem_cnt <= seq_cntr::max_max_elem_cnt - self.total_elem_cnt);

    if (seg.IsRef()) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(self.last_ref_end <=
                                                seg.ref_beg);

        self.last_ref_end = seg.ref_beg + seg.elem_cnt;
    }

    self.total_elem_cnt += seg.elem_cnt;

    if (!self.schema.empty()) {
        bool cat;

        Seg& prv_seg{ self.schema.back() };

        if (prv_seg.IsDat()) {
            cat = self.try_merge_dat_seg && seg.IsDat();
        } else {
            cat = self.try_merge_ref_seg && seg.IsRef() &&
                  prv_seg.ref_beg + prv_seg.elem_cnt == seg.ref_beg;
        }

        if (cat) {
            prv_seg.elem_cnt += seg.elem_cnt;
            return;
        }
    }

    self.schema.push_back(seg);
}

template <bool check_empty_seg, bool check_mergeable_seg>
constexpr void seq_staging::AssertIsValidSchema(std::vector<Seg> const& segs) {
    if (segs.empty()) { return; }

    size_t size{ segs.size() };

    size_t last_ref_end{ 0 };

    size_t acc_elem_cnt{ 0 };

    for (size_t i{ 0 }; i < size; ++i) {
        Seg const& cur_seg{ segs[i] };

        cur_seg.AssertIsValid();

        if constexpr (check_empty_seg) {
            ZETA_Core_DebugUtils_Diag_PromiseAssert(0 < cur_seg.elem_cnt);
        }

        if (cur_seg.IsRef()) {
            ZETA_Core_DebugUtils_Diag_PromiseAssert(last_ref_end <=
                                                    cur_seg.ref_beg);

            last_ref_end = cur_seg.ref_beg + cur_seg.elem_cnt;
        }

        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            cur_seg.elem_cnt <= seq_cntr::max_max_elem_cnt - acc_elem_cnt);

        acc_elem_cnt += cur_seg.elem_cnt;

        if (i == 0) { continue; }

        Seg const& prv_seg{ segs[i - 1] };

        if (prv_seg.IsDat()) {
            ZETA_Core_DebugUtils_Diag_PromiseAssert(cur_seg.IsRef());
        } else if (cur_seg.IsRef()) {
            if constexpr (check_mergeable_seg) {
                ZETA_Core_DebugUtils_Diag_PromiseAssert(
                    prv_seg.ref_beg + prv_seg.elem_cnt < cur_seg.ref_beg);
            }
        }
    }
}

}  // namespace zeta::core
