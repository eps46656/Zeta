#pragma once

#include <vector>
#include <zeta/core/meta.hpp>

namespace zeta::core::seq_staging {

struct Seg {
    size_t ref_beg;
    size_t elem_cnt;

    constexpr void AssertIsValid(this Seg const& self);

    constexpr bool IsDat(this Seg const& self);
    constexpr bool IsRef(this Seg const& self);

    constexpr bool operator==(Seg const&) const = default;
    constexpr bool operator!=(Seg const&) const = default;
};

struct SchemaBuilder {
    std::vector<Seg> schema;
    size_t last_ref_end;
    size_t total_elem_cnt;

    bool ignore_empty_seg : 1;
    bool try_merge_dat_seg : 1;
    bool try_merge_ref_seg : 1;

    constexpr SchemaBuilder(bool ignore_empty_seg, bool try_merge_dat_seg,
                            bool try_merge_ref_seg);

    constexpr void Append(this SchemaBuilder& self, Seg const& seg);
};

template <bool check_empty_seg, bool check_mergeable_seg>
constexpr void AssertIsValidSchema(std::vector<Seg> const& segs);

}  // namespace zeta::core::seq_staging
