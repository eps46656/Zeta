#pragma once

#include <deque>
#include <list>
#include <zeta/core/meta.hpp>

namespace zeta::core::conservative_staging_model {

struct Seg {
    bool is_ref;

    size_t ref_beg;
    size_t elem_cnt;
};

constexpr void AssertIsValidCanonicalStagingSegSeq(std::deque<Seg> const& segs);

}  // namespace zeta::core::conservative_staging_model
