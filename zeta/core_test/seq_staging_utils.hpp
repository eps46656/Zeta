#pragma once

#include <cmath>
#include <zeta/core/seq_staging.ipp>
#include <zeta/core_test/random.hpp>

namespace zeta::core_test::seq_staging_utils {

struct GenConfig {
    size_t org_basic_len;
    size_t gen_basic_len;

    size_t dat_gen_weight;
    size_t ref_gen_weight;
};

constexpr bool TrySplit(random::RandomContext& random_context, size_t len,
                        size_t basic_len) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(0 < basic_len);

    return 2 <= len &&
           std::exp(-static_cast<double>(len) /
                    static_cast<double>(basic_len)) <
               random::GenUniformRandomDouble(random_context, 0, 1) - 1e-3;
}

constexpr size_t GenSplit(random::RandomContext& random_context, size_t len,
                          size_t basic_len) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(2 <= len);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(0 < basic_len);

    constexpr size_t cnt{ 4 };

    size_t k{ 0 };

    for (size_t i{ 0 }; i < cnt; ++i) {
        k += random::GenUniformRandomInt<size_t>(random_context, 1, len - 1);
    }

    k = (k + cnt / 2) / cnt;

    return k;
}

constexpr std::vector<core::seq_staging::Seg> GenSchema(
    random::RandomContext& random_context, GenConfig const& gen_config,
    size_t origin_beg_, size_t origin_len_, size_t gen_beg_, size_t gen_len_) {
    core::seq_staging::SchemaBuilder staging_seg_seq_builder{
        true,  // ignore_empty_seg
        true,  // try_merge_dat_seg
        true,  // try_merge_ref_seg
    };

    struct Task {
        size_t origin_beg;
        size_t origin_len;
        size_t gen_beg;
        size_t gen_len;
    };

    if (gen_len_ == 0) { return {}; }

    std::vector<Task> queue;

    queue.push_back({
        .origin_beg{ origin_beg_ },
        .origin_len{ origin_len_ },
        .gen_beg{ gen_beg_ },
        .gen_len{ gen_len_ },
    });

    std::vector<size_t> dat_ref_gen_weights{ gen_config.dat_gen_weight,
                                             gen_config.ref_gen_weight };

    while (!queue.empty()) {
        Task task{ queue.back() };
        queue.pop_back();

        size_t origin_beg{ task.origin_beg };
        size_t origin_len{ task.origin_len };
        size_t gen_beg{ task.gen_beg };
        size_t gen_len{ task.gen_len };

        if (origin_len == 0) {
            staging_seg_seq_builder.Append({
                .ref_beg{ static_cast<size_t>(-1) },
                .elem_cnt{ gen_len },
            });

            continue;
        }

        bool origin_split{ gen_len <= origin_len &&
                           (TrySplit)(random_context, origin_len,
                                      gen_config.org_basic_len) };

        bool gen_split{ origin_len < gen_len ||
                        (origin_len == gen_len &&
                         (TrySplit)(random_context, gen_len,
                                    gen_config.gen_basic_len)) };

        size_t sub_origin_len_l{ origin_split
                                     ? (GenSplit)(random_context, origin_len,
                                                  gen_config.org_basic_len)
                                     : origin_len };

        size_t sub_gen_len_l{ gen_split ? (GenSplit)(random_context, gen_len,
                                                     gen_config.gen_basic_len)
                                        : gen_len };

        if (origin_split || gen_split) {
            if (!origin_split && random::GenUniformRandomInt<size_t>(
                                     random_context, 0, 1) == 0) {
                sub_origin_len_l = 0;
            }

            if (!gen_split && random::GenUniformRandomInt<size_t>(
                                  random_context, 0, 1) == 0) {
                sub_gen_len_l = 0;
            }

            if (0 < gen_len - sub_gen_len_l) {
                queue.push_back({
                    .origin_beg{ origin_beg + sub_origin_len_l },
                    .origin_len{ origin_len - sub_origin_len_l },
                    .gen_beg{ gen_beg + sub_gen_len_l },
                    .gen_len{ gen_len - sub_gen_len_l },
                });
            }

            if (0 < sub_gen_len_l) {
                queue.push_back({
                    .origin_beg{ origin_beg },
                    .origin_len{ sub_origin_len_l },
                    .gen_beg{ gen_beg },
                    .gen_len{ sub_gen_len_l },
                });
            }

            continue;
        }

        ZETA_Core_DebugUtils_Diag_PromiseAssert(gen_len <= origin_len);

        if (random::WeightedChoose(random_context, dat_ref_gen_weights) == 0) {
            staging_seg_seq_builder.Append({
                .ref_beg{ static_cast<size_t>(-1) },
                .elem_cnt{ gen_len },
            });
        } else {
            staging_seg_seq_builder.Append({
                .ref_beg{ random::GenUniformRandomInt<size_t>(
                    random_context, origin_beg,
                    origin_beg + origin_len - gen_len) },
                .elem_cnt{ gen_len },
            });
        }
    }

    return staging_seg_seq_builder.schema;
}

}  // namespace zeta::core_test::seq_staging_utils
