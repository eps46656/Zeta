#include <iostream>
#include <stacktrace>
#include <zeta/core/allocator.hpp>
#include <zeta/core/allocator.ipp>
#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/integral.hpp>
#include <zeta/core/seq_cntr.hpp>
#include <zeta/core/seq_cntr.ipp>
#include <zeta/core/seq_staging.ipp>
#include <zeta/core/utils.ipp>
#include <zeta/core_test/circular_array_utils.hpp>
#include <zeta/core_test/debug_deque_utils.hpp>
#include <zeta/core_test/debug_staging_deque_utils.hpp>
#include <zeta/core_test/multi_level_circular_array_utils.hpp>
#include <zeta/core_test/pod_value.hpp>
#include <zeta/core_test/ptr_iter.ipp>
#include <zeta/core_test/random.hpp>
#include <zeta/core_test/sample_object.hpp>
#include <zeta/core_test/seg_vector_utils.hpp>
#include <zeta/core_test/seq_cntr_utils.hpp>
#include <zeta/core_test/staging_seg_vector_utils.hpp>
#include <zeta/core_test/timer.hpp>

using Elem = zeta::core_test::sample_object::SampleObject;

using CircularArray = zeta::core::circular_array::Cntr<Elem>;

using DebugDeque = zeta::core::debug_deque::Cntr<Elem>;

constexpr void test_seq_cntr() {
    unsigned random_seed{ static_cast<unsigned>(time(nullptr)) };
    unsigned fixed_seed{ 1'480'863'989 };

    // unsigned seed{ random_seed };
    unsigned seed{ fixed_seed };

    ZETA_Core_DebugUtils_Logging_ImmLogCurPos();

    ZETA_Core_DebugUtils_Logging_ImmLogVar(random_seed);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(fixed_seed);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(seed);

    zeta::core_test::random::RandomContext& random_context{
        zeta::core_test::random::default_random_context
    };

    random_context.SetSeed(seed);

    auto* seq_cntr_a{ zeta::core_test::debug_deque_utils::Create<Elem>() };

    /*
    auto* seq_cntr_a{ zeta::core_test::debug_deque_utils::FuzzingCreate<Elem>(
        random_context, 1024) };
    */

    /*
    auto* seq_cntr_b{
        zeta::core_test::debug_deque_utils::Create<Elem>()
    };
    */

    auto* seq_cntr_b{ zeta::core_test::circular_array_utils::Create<Elem>(
        sizeof(Elem) * 3, 1024 * 1024) };

    /*
    auto* seq_cntr_b{
        zeta::core_test::circular_array_utils::FuzzingCreate<Elem>(
            random_context, sizeof(Elem) * 3, 1024 * 1024, seq_cntr_a, 0,
            zeta::core::seq_cntr::GetElemCnt(*seq_cntr_a))
    };
    */

    /*
    auto* seq_cntr_b{ zeta::core_test::seg_vector_utils::Create<Elem>(7) };
    */

    /*
    auto* seq_cntr_b{
        zeta::core_test::multi_level_circular_array_utils::Create<Elem>()
    };
    */

    size_t max_op_size{ 64 };

    for (size_t _{ 0 }; _ < 16; ++_) {
        ZETA_Core_DebugUtils_Logging_ImmLogVar(_);

        // zeta::core::SeqCntr_Assign(seq_cntr_a, seq_cntr_a_origin);
        // zeta::core::SeqCntr_Assign(seq_cntr_b, seq_cntr_a_origin);

        zeta::core_test::seq_cntr_utils::DoRandomOperations(
            random_context,  // random_context

            256,  // iter_cnt

            max_op_size,  // read_max_op_size
            max_op_size,  // write_max_op_size
            max_op_size,  // push_l_max_op_size
            max_op_size,  // push_r_max_op_size
            max_op_size,  // pop_l_max_op_size
            max_op_size,  // pop_r_max_op_size
            max_op_size,  // insert_max_op_size
            max_op_size,  // erase_max_op_size

            max_op_size,  // cursor_step_l_max_op_size
            max_op_size,  // cursor_step_r_max_op_size
            max_op_size,  // cursor_advance_l_op_size
            max_op_size,  // cursor_advance_r_op_size

            []() {},

            seq_cntr_a,
            seq_cntr_b  //
        );
    }

    zeta::core_test::seq_cntr_utils::Destroy(seq_cntr_a);
    zeta::core_test::seq_cntr_utils::Destroy(seq_cntr_b);
}

#if 1

template <bool conservative>
constexpr void test_staging_seg_vector() {
    unsigned random_seed{ static_cast<unsigned>(time(nullptr)) };
    unsigned fixed_seed{ 1735673467U };

    // unsigned seed{ random_seed };
    unsigned seed{ fixed_seed };

    ZETA_Core_DebugUtils_Logging_ImmLogCurPos();

    ZETA_Core_DebugUtils_Logging_ImmLogVar(random_seed);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(fixed_seed);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(seed);

    zeta::core_test::random::RandomContext& random_context{
        zeta::core_test::random::default_random_context
    };

    random_context.SetSeed(seed);

    auto* seq_cntr_a_origin{
        zeta::core_test::debug_deque_utils::Create<Elem>()
    };

    auto* seq_cntr_b_origin{
        zeta::core_test::debug_deque_utils::Create<Elem>()
    };

    size_t origin_size{ 1024 };

    zeta::core_test::seq_cntr_utils::MirrorRandomInit(
        random_context, origin_size, seq_cntr_a_origin);

    zeta::core::debug_staging_deque::Cntr<Elem>* seq_cntr_a{
        zeta::core_test::debug_staging_deque_utils::Create<Elem>()
    };

    constexpr zeta::core::seg_vector::MaterializationPolicy mat_policy{
        conservative
            ? zeta::core::seg_vector::MaterializationPolicy::Conservative
            : zeta::core::seg_vector::MaterializationPolicy::Opportunistic
    };

    zeta::core::seg_vector::StagingSegVector<
        zeta::core::seg_vector::StagingMode::StagingFromHetero,
        // staging_mode,

        zeta::core::meta::RemoveConstReference<decltype(*seq_cntr_b_origin)>,
        // HeteroOriginInst

        mat_policy,
        // mat_policy

        zeta::core_test::std_allocator::Allocator,
        // SegAllocatorLike

        zeta::core_test::std_allocator::Allocator
        // DataAllocatorLike
        >* seq_cntr_b{
        zeta::core_test::staging_seg_vector_utils::Create<
            zeta::core::seg_vector::StagingMode::StagingFromHetero,
            // staging_mode

            zeta::core::meta::RemoveConstReference<
                decltype(*seq_cntr_b_origin)>,
            // HeteroOriginInst

            mat_policy,
            // mat_policy

            zeta::core_test::std_allocator::Allocator,
            // SegAllocatorLike

            zeta::core_test::std_allocator::Allocator
            // DataAllocatorLike
            >(  //
            7U,
            // seg_elem_slot_cnt

            seq_cntr_b_origin,
            // origin_construct_arg

            ZETA_Core_Lifecycle_PackConstructArgs(),
            //  seg_alctr_like_construct_arg

            ZETA_Core_Lifecycle_PackConstructArgs()
            // data_alctr_like_construct_arg
            )
    };

    size_t max_op_size{ 256 };

    for (size_t _ = 0; _ < 32; ++_) {
        ZETA_Core_DebugUtils_Logging_ImmLogVar(_);

        zeta::core::seq_cntr_utils::Transfer(*seq_cntr_a, *seq_cntr_a_origin);

        {
            zeta::core::debug_staging_deque::Cursor pos_cursor;

            zeta::core::seq_cntr::PeekL(*seq_cntr_a, &pos_cursor, nullptr);

            seq_cntr_a->SetRefIdx(zeta::core::seq_cntr::Tag{}, &pos_cursor,
                                  zeta::core::seq_cntr::GetElemCnt(*seq_cntr_a),
                                  0);
        }

        zeta::core::seq_cntr_utils::Transfer(*seq_cntr_b_origin,
                                             *seq_cntr_a_origin);

        seq_cntr_b->Reset();

        zeta::core_test::seq_cntr_utils::SanityCheck(seq_cntr_b);

        zeta::core_test::seq_cntr_utils::DoRandomOperations(
            random_context,  // random_context

            256,  // iter_cnt

            max_op_size,  // read_max_op_size
            max_op_size,  // write_max_op_size
            max_op_size,  // push_l_max_op_size
            max_op_size,  // push_r_max_op_size
            max_op_size,  // pop_l_max_op_size
            max_op_size,  // pop_r_max_op_size
            max_op_size,  // insert_max_op_size
            max_op_size,  // erase_max_op_size

            max_op_size,  // cursor_step_l_max_op_size
            max_op_size,  // cursor_step_r_max_op_size
            max_op_size,  // cursor_advance_l_op_size
            max_op_size,  // cursor_advance_r_op_size

            [seq_cntr_a, seq_cntr_b]() {
                ZETA_Core_Unused(seq_cntr_a);
                ZETA_Core_Unused(seq_cntr_b);

                if constexpr (conservative) {
                    auto canon_seq_staging_schema_a{
                        seq_cntr_a->GetCanonSeqStagingSchema()
                    };

                    auto canon_seq_staging_schema_b{
                        seq_cntr_b->GetCanonSeqStagingSchema()
                    };

                    ZETA_Core_DebugUtils_Diag_LogCurPos();

                    zeta::core::seq_staging::AssertIsValidSchema<true, true>(
                        canon_seq_staging_schema_a);

                    ZETA_Core_DebugUtils_Diag_LogCurPos();

                    zeta::core::seq_staging::AssertIsValidSchema<true, true>(
                        canon_seq_staging_schema_b);

                    if (canon_seq_staging_schema_a !=
                        canon_seq_staging_schema_b) {
                        size_t min_size{ std::min(
                            canon_seq_staging_schema_a.size(),
                            canon_seq_staging_schema_b.size()) };

                        for (size_t i{ 0 }; i < min_size; ++i) {
                            if (canon_seq_staging_schema_a[i] ==
                                canon_seq_staging_schema_b[i]) {
                                continue;
                            }

                            ZETA_Core_DebugUtils_Diag_LogVar(i);
                            ZETA_Core_DebugUtils_Diag_LogVar(
                                canon_seq_staging_schema_a[i].IsRef());
                            ZETA_Core_DebugUtils_Diag_LogVar(
                                canon_seq_staging_schema_b[i].IsRef());
                            ZETA_Core_DebugUtils_Diag_LogVar(
                                canon_seq_staging_schema_a[i].ref_beg);
                            ZETA_Core_DebugUtils_Diag_LogVar(
                                canon_seq_staging_schema_b[i].ref_beg);
                            ZETA_Core_DebugUtils_Diag_LogVar(
                                canon_seq_staging_schema_a[i].elem_cnt);
                            ZETA_Core_DebugUtils_Diag_LogVar(
                                canon_seq_staging_schema_b[i].elem_cnt);

                            break;
                        }
                    }

                    ZETA_Core_DebugUtils_Diag_PromiseAssert(
                        canon_seq_staging_schema_a ==
                        canon_seq_staging_schema_b);
                }
            },

            seq_cntr_a,
            seq_cntr_b  //
        );
    }

    zeta::core_test::seq_cntr_utils::Destroy(seq_cntr_a);
    zeta::core_test::seq_cntr_utils::Destroy(seq_cntr_b);

    zeta::core_test::seq_cntr_utils::Destroy(seq_cntr_a_origin);
    zeta::core_test::seq_cntr_utils::Destroy(seq_cntr_b_origin);
}

template <bool conservative>
constexpr void test_staging_seg_vector_fuzzing() {
    unsigned random_seed{ static_cast<unsigned>(time(nullptr)) };
    unsigned fixed_seed{ 1735673467U };

    // unsigned seed{ random_seed };
    unsigned seed{ fixed_seed };

    ZETA_Core_DebugUtils_Logging_ImmLogCurPos();

    ZETA_Core_DebugUtils_Logging_ImmLogVar(random_seed);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(fixed_seed);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(seed);

    zeta::core_test::random::RandomContext& random_context{
        zeta::core_test::random::default_random_context
    };

    random_context.SetSeed(seed);

    auto* seq_cntr_b_origin{
        zeta::core_test::debug_deque_utils::Create<Elem>()
    };

    size_t origin_size{ 1024 };

    zeta::core_test::seq_cntr_utils::MirrorRandomInit(
        random_context, origin_size, seq_cntr_b_origin);

    zeta::core::debug_staging_deque::Cntr<Elem>* seq_cntr_a{
        zeta::core_test::debug_staging_deque_utils::Create(
            random_context,     // random_context
            seq_cntr_b_origin,  // origin_dd

            {
                .org_basic_len{ 41 },
                .gen_basic_len{ 23 },

                .dat_gen_weight{ 1 },
                .ref_gen_weight{ 1 },
            },
            // seq_staging_schema_gen_config

            origin_size * 2
            // cnt
            )
    };

    constexpr zeta::core::seg_vector::MaterializationPolicy mat_policy{
        conservative
            ? zeta::core::seg_vector::MaterializationPolicy::Conservative
            : zeta::core::seg_vector::MaterializationPolicy::Opportunistic
    };

    zeta::core::seg_vector::StagingSegVector<
        zeta::core::seg_vector::StagingMode::StagingFromHetero,
        // staging_mode,

        zeta::core::meta::RemoveConstReference<decltype(*seq_cntr_b_origin)>,
        // HeteroOriginInst

        mat_policy,
        // mat_policy

        zeta::core_test::std_allocator::Allocator,
        // SegAllocatorLike

        zeta::core_test::std_allocator::Allocator
        // DataAllocatorLike
        >* seq_cntr_b{
        zeta::core_test::staging_seg_vector_utils::FuzzingCreate<
            zeta::core::seg_vector::StagingMode::StagingFromHetero,
            // staging_mode

            zeta::core::meta::RemoveConstReference<
                decltype(*seq_cntr_b_origin)>,
            // HeteroOriginInst

            mat_policy,
            // mat_policy

            zeta::core_test::std_allocator::Allocator,
            // SegAllocatorLike

            zeta::core_test::std_allocator::Allocator
            // DataAllocatorLike
            >(  //
            random_context,
            // random_context

            seq_cntr_a,
            // dsd

            7U,
            // seg_elem_slot_cnt

            seq_cntr_b_origin,
            // origin_construct_arg

            ZETA_Core_Lifecycle_PackConstructArgs(),
            //  seg_alctr_like_construct_arg

            ZETA_Core_Lifecycle_PackConstructArgs()
            // data_alctr_like_construct_arg
            )
    };

    size_t max_op_size{ 256 };

    for (size_t _ = 0; _ < 32; ++_) {
        ZETA_Core_DebugUtils_Logging_ImmLogVar(_);

        zeta::core_test::seq_cntr_utils::SanityCheck(seq_cntr_b);

        zeta::core_test::seq_cntr_utils::DoRandomOperations(
            random_context,  // random_context

            256,  // iter_cnt

            max_op_size,  // read_max_op_size
            max_op_size,  // write_max_op_size
            max_op_size,  // push_l_max_op_size
            max_op_size,  // push_r_max_op_size
            max_op_size,  // pop_l_max_op_size
            max_op_size,  // pop_r_max_op_size
            max_op_size,  // insert_max_op_size
            max_op_size,  // erase_max_op_size

            max_op_size,  // cursor_step_l_max_op_size
            max_op_size,  // cursor_step_r_max_op_size
            max_op_size,  // cursor_advance_l_op_size
            max_op_size,  // cursor_advance_r_op_size

            [seq_cntr_a, seq_cntr_b]() {
                ZETA_Core_Unused(seq_cntr_a);
                ZETA_Core_Unused(seq_cntr_b);

                if constexpr (conservative) {
                    auto canon_seq_staging_schema_a{
                        seq_cntr_a->GetCanonSeqStagingSchema()
                    };

                    auto canon_seq_staging_schema_b{
                        seq_cntr_b->GetCanonSeqStagingSchema()
                    };

                    ZETA_Core_DebugUtils_Diag_LogCurPos();

                    zeta::core::seq_staging::AssertIsValidSchema<true, true>(
                        canon_seq_staging_schema_a);

                    ZETA_Core_DebugUtils_Diag_LogCurPos();

                    zeta::core::seq_staging::AssertIsValidSchema<true, true>(
                        canon_seq_staging_schema_b);

                    if (canon_seq_staging_schema_a !=
                        canon_seq_staging_schema_b) {
                        size_t min_size{ std::min(
                            canon_seq_staging_schema_a.size(),
                            canon_seq_staging_schema_b.size()) };

                        for (size_t i{ 0 }; i < min_size; ++i) {
                            if (canon_seq_staging_schema_a[i] ==
                                canon_seq_staging_schema_b[i]) {
                                continue;
                            }

                            ZETA_Core_DebugUtils_Diag_LogVar(i);
                            ZETA_Core_DebugUtils_Diag_LogVar(
                                canon_seq_staging_schema_a[i].IsRef());
                            ZETA_Core_DebugUtils_Diag_LogVar(
                                canon_seq_staging_schema_b[i].IsRef());
                            ZETA_Core_DebugUtils_Diag_LogVar(
                                canon_seq_staging_schema_a[i].ref_beg);
                            ZETA_Core_DebugUtils_Diag_LogVar(
                                canon_seq_staging_schema_b[i].ref_beg);
                            ZETA_Core_DebugUtils_Diag_LogVar(
                                canon_seq_staging_schema_a[i].elem_cnt);
                            ZETA_Core_DebugUtils_Diag_LogVar(
                                canon_seq_staging_schema_b[i].elem_cnt);

                            break;
                        }
                    }

                    ZETA_Core_DebugUtils_Diag_PromiseAssert(
                        canon_seq_staging_schema_a ==
                        canon_seq_staging_schema_b);
                }
            },

            seq_cntr_a,
            seq_cntr_b  //
        );
    }

    zeta::core_test::seq_cntr_utils::Destroy(seq_cntr_a);
    zeta::core_test::seq_cntr_utils::Destroy(seq_cntr_b);

    zeta::core_test::seq_cntr_utils::Destroy(seq_cntr_b_origin);
}

#endif

#if 1

template <bool conservative>
constexpr void test_staging_seg_vector_copy_init() {
    unsigned random_seed{ static_cast<unsigned>(time(nullptr)) };
    unsigned fixed_seed{ 1735452158 };

    // unsigned seed = random_seed;
    unsigned seed = fixed_seed;

    ZETA_Core_DebugUtils_Logging_ImmLogCurPos();

    ZETA_Core_DebugUtils_Logging_ImmLogVar(random_seed);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(fixed_seed);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(seed);

    zeta::core_test::random::RandomContext& random_context{
        zeta::core_test::random::default_random_context
    };

    random_context.SetSeed(seed);

    auto* dd_a{
        zeta::core_test::debug_deque_utils::Create<zeta::core_test::PODValue>()
    };

    auto* dd_b{
        zeta::core_test::debug_deque_utils::Create<zeta::core_test::PODValue>()
    };

    size_t origin_size{ 1024 };

    zeta::core_test::seq_cntr_utils::MirrorRandomInit(random_seed, origin_size,
                                                      dd_a);

    auto* dd_c{ zeta::core_test::debug_staging_deque_utils::Create<
        zeta::core_test::PODValue>() };

    auto* sv_a{ zeta::core_test::staging_seg_vector_utils::Create<
        zeta::core::seg_vector::StagingMode::StagingFromHetero,
        // staging_mode

        zeta::core::meta::RemoveConstReference<decltype(*dd_b)>,
        // HeteroOriginInst

        conservative
            ? zeta::core::seg_vector::MaterializationPolicy::Conservative
            : zeta::core::seg_vector::MaterializationPolicy::Opportunistic,
        // mat_policy

        zeta::core_test::std_allocator::Allocator,
        // SegAllocatorLike

        zeta::core_test::std_allocator::Allocator
        // DataAllocatorLike
        >(7U,
          // seg_elem_slot_cnt

          dd_b,
          // origin_construct_arg

          ZETA_Core_Lifecycle_PackConstructArgs(),
          //  seg_alctr_like_construct_arg

          ZETA_Core_Lifecycle_PackConstructArgs()
          // data_alctr_like_construct_arg
          ) };

    size_t max_op_size = 128;

    for (size_t _ = 0; _ < 16; ++_) {
        ZETA_Core_DebugUtils_Logging_ImmLogVar(_);

        zeta::core::seq_cntr_utils::Transfer(*dd_b, *dd_a);
        zeta::core::seq_cntr_utils::Transfer(*dd_c, *dd_a);

        sv_a->Reset();

        zeta::core_test::seq_cntr_utils::SanityCheck(dd_c);
        zeta::core_test::seq_cntr_utils::SanityCheck(sv_a);

        {
            zeta::core::debug_staging_deque::Cursor pos_cursor;

            zeta::core::seq_cntr::PeekL(*dd_c, &pos_cursor, nullptr);

            dd_c->SetRefIdx(zeta::core::seq_cntr::Tag{}, &pos_cursor,
                            zeta::core::seq_cntr::GetElemCnt(*dd_c), 0);
        }

        zeta::core_test::seq_cntr_utils::DoRandomOperations(
            random_context,  // random_context

            256,  // iter_cnt

            max_op_size,  // read_max_op_size
            max_op_size,  // write_max_op_size
            max_op_size,  // push_l_max_op_size
            max_op_size,  // push_r_max_op_size
            max_op_size,  // pop_l_max_op_size
            max_op_size,  // pop_r_max_op_size
            max_op_size,  // insert_max_op_size
            max_op_size,  // erase_max_op_size

            max_op_size,  // cursor_step_l_max_op_size
            max_op_size,  // cursor_step_r_max_op_size
            max_op_size,  // cursor_advance_l_op_size
            max_op_size,  // cursor_advance_r_op_size

            [dd_c, sv_a]() {
                ZETA_Core_Unused(dd_c);
                ZETA_Core_Unused(sv_a);

                if constexpr (conservative) {
                    auto canon_staging_seq_seq_a{
                        dd_c->GetCanonSeqStagingSchema()
                    };

                    auto canon_staging_seq_seq_b{
                        sv_a->GetCononicalStagingSegSeq()
                    };

                    ZETA_Core_DebugUtils_Diag_LogCurPos();

                    zeta::core::seq_staging::AssertIsValidSchema<true, true>(
                        canon_staging_seq_seq_a);

                    ZETA_Core_DebugUtils_Diag_LogCurPos();

                    zeta::core::seq_staging::AssertIsValidSchema<true, true>(
                        canon_staging_seq_seq_b);

                    if (canon_staging_seq_seq_a != canon_staging_seq_seq_b) {
                        size_t min_size{ std::min(
                            canon_staging_seq_seq_a.size(),
                            canon_staging_seq_seq_b.size()) };

                        for (size_t i{ 0 }; i < min_size; ++i) {
                            if (canon_staging_seq_seq_a[i] ==
                                canon_staging_seq_seq_b[i]) {
                                continue;
                            }

                            ZETA_Core_DebugUtils_Diag_LogVar(i);
                            ZETA_Core_DebugUtils_Diag_LogVar(
                                canon_staging_seq_seq_a[i].IsRef());
                            ZETA_Core_DebugUtils_Diag_LogVar(
                                canon_staging_seq_seq_b[i].IsRef());
                            ZETA_Core_DebugUtils_Diag_LogVar(
                                canon_staging_seq_seq_a[i].ref_beg);
                            ZETA_Core_DebugUtils_Diag_LogVar(
                                canon_staging_seq_seq_b[i].ref_beg);
                            ZETA_Core_DebugUtils_Diag_LogVar(
                                canon_staging_seq_seq_a[i].elem_cnt);
                            ZETA_Core_DebugUtils_Diag_LogVar(
                                canon_staging_seq_seq_b[i].elem_cnt);

                            break;
                        }
                    }

                    ZETA_Core_DebugUtils_Diag_PromiseAssert(
                        canon_staging_seq_seq_a == canon_staging_seq_seq_b);
                }
            },

            dd_c, sv_a);

        auto* sv_b{ zeta::core_test::staging_seg_vector_utils::Create<
            zeta::core::seg_vector::StagingMode::StagingFromHetero,
            // staging_mode

            zeta::core::meta::RemoveConstReference<decltype(*dd_b)>,
            // HeteroOriginInst

            conservative
                ? zeta::core::seg_vector::MaterializationPolicy::Conservative
                : zeta::core::seg_vector::MaterializationPolicy::Opportunistic,
            // mat_policy

            zeta::core_test::std_allocator::Allocator,
            // SegAllocatorLike

            zeta::core_test::std_allocator::Allocator
            // DataAllocatorLike
            >(7U,
              // seg_elem_slot_cnt

              dd_b,
              // origin_construct_arg

              ZETA_Core_Lifecycle_PackConstructArgs(),
              //  seg_alctr_like_construct_arg

              ZETA_Core_Lifecycle_PackConstructArgs(),
              // data_alctr_like_construct_arg

              *sv_a) };

        zeta::core_test::seq_cntr_utils::SanityCheck(sv_b);

        zeta::core_test::seq_cntr_utils::MirrorCompare(dd_c, sv_a, sv_b);

        zeta::core_test::seq_cntr_utils::Destroy(sv_b);
    }

    zeta::core_test::seq_cntr_utils::Destroy(sv_a);

    zeta::core_test::seq_cntr_utils::Destroy(dd_a);
    zeta::core_test::seq_cntr_utils::Destroy(dd_b);
    zeta::core_test::seq_cntr_utils::Destroy(dd_c);
}

#endif

#if 0

void test_staging_vector_copy() {
    unsigned random_seed = time(nullptr);
    unsigned fixed_seed = 1729615114;

    unsigned seed = random_seed;
    // unsigned seed = fixed_seed;

    ZETA_Core_DebugUtils_Logging_ImmLogCurPos();

    ZETA_Core_DebugUtils_Logging_ImmLogVar(random_seed);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(fixed_seed);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(seed);

    zeta::core_test::SetRandomSeed(seed);

    zeta::core::poly_seq_cntr::Cntr seq_cntr_a_origin{
        debug_deque_utils::Create<zeta::core_test::PODValue>()
    };

    zeta::core::poly_seq_cntr::Cntr seq_cntr_b_origin{
        debug_deque_utils::Create<zeta::core_test::PODValue>()
    };

    zeta::core::poly_seq_cntr::Cntr seq_cntr_c_origin{
        debug_deque_utils::Create<zeta::core_test::PODValue>()
    };

    ZETA_Core_DebugUtils_Logging_ImmLogCurPos();

    size_t origin_size{ 1024 * 1024 };

    ZETA_Core_DebugUtils_Logging_ImmLogCurPos();

    seq_cntr_utils::MirrorRandomInit<zeta::core_test::PODValue>(
        { seq_cntr_a_origin }, origin_size);

    ZETA_Core_DebugUtils_Logging_ImmLogCurPos();

    zeta::core::poly_seq_cntr::Cntr seq_cntr_a{
        debug_deque_utils::Create<zeta::core_test::PODValue>()
    };

    zeta::core::poly_seq_cntr::Cntr seq_cntr_b{
        zeta::core_test::StagingVector_Create<zeta::core_test::PODValue>(
            seq_cntr_b_origin, sizeof(zeta::core_test::PODValue) * 3, 7)
    };

    zeta::core::poly_seq_cntr::Cntr seq_cntr_c{
        zeta::core_test::StagingVector_Create<zeta::core_test::PODValue>(
            seq_cntr_c_origin, sizeof(zeta::core_test::PODValue) * 3, 7)
    };

    for (size_t _ = 0; _ < 16; ++_) {
        ZETA_Core_DebugUtils_Logging_ImmLogVar(_);

        zeta::core::SeqCntr_Assign(seq_cntr_a_origin, seq_cntr_a);
        zeta::core::SeqCntr_Assign(seq_cntr_b_origin, seq_cntr_a);
        zeta::core::SeqCntr_Assign(seq_cntr_c_origin, seq_cntr_a);

        Zeta_Core_StagingVector_Reset(seq_cntr_b.context);
        Zeta_Core_StagingVector_Reset(seq_cntr_c.context);

        seq_cntr_utils::DoRandomOperations<
            zeta::core_test::PODValue>({ seq_cntr_a, seq_cntr_b },

                                       512,  // iter_cnt

                                       16,  // read_max_op_size
                                       16,  // write_max_op_size
                                       16,  // push_l_max_op_size
                                       16,  // push_r_max_op_size
                                       16,  // pop_l_max_op_size
                                       16,  // pop_r_max_op_size
                                       16,  // insert_max_op_size
                                       16,  // erase_max_op_size

                                       16,  // cursor_step_l_max_op_size
                                       16,  // cursor_step_r_max_op_size
                                       16,  // cursor_advance_l_op_size
                                       16   // cursor_advance_r_op_size
        );

        seq_cntr_utils::DoRandomOperations<
            zeta::core_test::PODValue>({ seq_cntr_c },

                                       512,  // iter_cnt

                                       16,  // read_max_op_size
                                       16,  // write_max_op_size
                                       16,  // push_l_max_op_size
                                       16,  // push_r_max_op_size
                                       16,  // pop_l_max_op_size
                                       16,  // pop_r_max_op_size
                                       16,  // insert_max_op_size
                                       16,  // erase_max_op_size

                                       16,  // cursor_step_l_max_op_size
                                       16,  // cursor_step_r_max_op_size
                                       16,  // cursor_advance_l_op_size
                                       16   // cursor_advance_r_op_size
        );

        Zeta_Core_StagingVector_Copy(seq_cntr_c.context, seq_cntr_b.context);

        seq_cntr_utils::Sanitize(seq_cntr_b);
        seq_cntr_utils::Sanitize(seq_cntr_c);

        seq_cntr_utils::DoRandomOperations<
            zeta::core_test::PODValue>({ seq_cntr_a, seq_cntr_c },

                                       512,  // iter_cnt

                                       16,  // read_max_op_size
                                       16,  // write_max_op_size
                                       16,  // push_l_max_op_size
                                       16,  // push_r_max_op_size
                                       16,  // pop_l_max_op_size
                                       16,  // pop_r_max_op_size
                                       16,  // insert_max_op_size
                                       16,  // erase_max_op_size

                                       16,  // cursor_step_l_max_op_size
                                       16,  // cursor_step_r_max_op_size
                                       16,  // cursor_advance_l_op_size
                                       16   // cursor_advance_r_op_size
        );
    }

    seq_cntr_utils::Destroy(seq_cntr_a);
    seq_cntr_utils::Destroy(seq_cntr_b);
    seq_cntr_utils::Destroy(seq_cntr_c);

    seq_cntr_utils::Destroy(seq_cntr_a_origin);
    seq_cntr_utils::Destroy(seq_cntr_b_origin);
    seq_cntr_utils::Destroy(seq_cntr_c_origin);
}

#endif

#if 0

constexpr void test_staging_vector_collapse() {
    unsigned random_seed{ static_cast<unsigned>(time(nullptr)) };
    unsigned fixed_seed{ 1775408345 };

    // unsigned seed = random_seed;
    unsigned seed = fixed_seed;

    ZETA_Core_DebugUtils_Logging_ImmLogCurPos();

    ZETA_Core_DebugUtils_Logging_ImmLogVar(random_seed);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(fixed_seed);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(seed);

    zeta::core_test::SetRandomSeed(seed);

    /*

    seq_cntr_base <- seq_cntr_b <- seq_cntr_c

    seq_cntr_a

    collapse

    seq_cntr_base <- seq_cntr_c

    seq_cntr_base <- seq_cntr_b

    seq_cntr_a

    */

    zeta::core::poly_seq_cntr::Cntr seq_cntr_base{
        zeta::core_test::debug_deque_utils::Create<zeta::core_test::PODValue>()
    };

    size_t origin_size{ 1024 * 32 };

    zeta::core_test::seq_cntr_utils::MirrorRandomInit(
        std::vector<zeta::core::poly_seq_cntr::Cntr*>{ &seq_cntr_base },
        origin_size);

    zeta::core::poly_seq_cntr::Cntr seq_cntr_a{
        zeta::core_test::debug_deque_utils::Create<zeta::core_test::PODValue>()
    };

    zeta::core::poly_seq_cntr::Cntr seq_cntr_b{
        zeta::core_test::staging_seg_vector_utils::Create(
            sizeof(zeta::core_test::PODValue) * 3, 7, seq_cntr_base)
    };

    for (size_t _ = 0; _ < 16; ++_) {
        ZETA_Core_DebugUtils_Logging_ImmLogVar(_);

        zeta::core::seq_cntr::Assign(seq_cntr_a, seq_cntr_base);

        static_cast<
            zeta::core_test::staging_seg_vector_utils::StagingSegVector*>(
            seq_cntr_b.target_cntr)
            ->Reset();

        zeta::core_test::seq_cntr_utils::DoRandomOperations(
            std::vector<zeta::core::poly_seq_cntr::Cntr*>{ &seq_cntr_a,
                                                           &seq_cntr_b },

            16,  // iter_cnt

            16,  // read_max_op_size
            16,  // write_max_op_size
            16,  // push_l_max_op_size
            16,  // push_r_max_op_size
            16,  // pop_l_max_op_size
            16,  // pop_r_max_op_size
            16,  // insert_max_op_size
            16,  // erase_max_op_size

            16,  // cursor_step_l_max_op_size
            16,  // cursor_step_r_max_op_size
            16,  // cursor_advance_l_op_size
            16   // cursor_advance_r_op_size
        );

        ZETA_Core_DebugUtils_Logging_ImmLogCurPos();

        zeta::core::poly_seq_cntr::Cntr seq_cntr_c{
            zeta::core_test::staging_seg_vector_utils::Create(
                sizeof(zeta::core_test::PODValue) * 3, 7, seq_cntr_b)
        };

        ZETA_Core_DebugUtils_Logging_ImmLogCurPos();

        zeta::core_test::seq_cntr_utils::DoRandomOperations(
            std::vector<zeta::core::poly_seq_cntr::Cntr*>{ &seq_cntr_a,
                                                           &seq_cntr_c },

            16,  // iter_cnt

            16,  // read_max_op_size
            16,  // write_max_op_size
            16,  // push_l_max_op_size
            16,  // push_r_max_op_size
            16,  // pop_l_max_op_size
            16,  // pop_r_max_op_size
            16,  // insert_max_op_size
            16,  // erase_max_op_size

            16,  // cursor_step_l_max_op_size
            16,  // cursor_step_r_max_op_size
            16,  // cursor_advance_l_op_size
            16   // cursor_advance_r_op_size
        );

        ZETA_Core_DebugUtils_Logging_ImmLogCurPos();

        ZETA_Core_DebugUtils_Logging_ImmLogVar(seq_cntr_base.target_cntr);
        ZETA_Core_DebugUtils_Logging_ImmLogVar(seq_cntr_b.target_cntr);
        ZETA_Core_DebugUtils_Logging_ImmLogVar(seq_cntr_c.target_cntr);

        static_cast<
            zeta::core_test::staging_seg_vector_utils::StagingSegVector*>(
            seq_cntr_c.target_cntr)
            ->Collapse(
                *static_cast<zeta::core_test::staging_seg_vector_utils::
                                 StagingSegVector*>(seq_cntr_b.target_cntr),
                zeta::core::poly_seq_cntr::Cntr{ *static_cast<
                    zeta::core_test::debug_deque_utils::DebugDeque*>(
                    seq_cntr_base.target_cntr) });

        ZETA_Core_DebugUtils_Logging_ImmLogCurPos();

        zeta::core_test::seq_cntr_utils::Sanitize(&seq_cntr_b);
        zeta::core_test::seq_cntr_utils::Sanitize(&seq_cntr_c);

        ZETA_Core_DebugUtils_Logging_ImmLogCurPos();

        zeta::core_test::seq_cntr_utils::DoRandomOperations(
            std::vector<zeta::core::poly_seq_cntr::Cntr*>{ &seq_cntr_a,
                                                           &seq_cntr_c },

            16,  // iter_cnt

            16,  // read_max_op_size
            16,  // write_max_op_size
            16,  // push_l_max_op_size
            16,  // push_r_max_op_size
            16,  // pop_l_max_op_size
            16,  // pop_r_max_op_size
            16,  // insert_max_op_size
            16,  // erase_max_op_size

            16,  // cursor_step_l_max_op_size
            16,  // cursor_step_r_max_op_size
            16,  // cursor_advance_l_op_size
            16   // cursor_advance_r_op_size
        );

        zeta::core_test::seq_cntr_utils::Destroy(&seq_cntr_c);
    }

    zeta::core_test::seq_cntr_utils::Destroy(&seq_cntr_a);
    zeta::core_test::seq_cntr_utils::Destroy(&seq_cntr_b);

    zeta::core_test::seq_cntr_utils::Destroy(&seq_cntr_base);
}

#endif

#if 0

void test_staging_vector_write_back() {
    unsigned random_seed = time(nullptr);
    unsigned fixed_seed = 1735990806;

    unsigned seed = random_seed;
    // unsigned seed = fixed_seed;

    ZETA_Core_DebugUtils_Logging_ImmLogCurPos();

    ZETA_Core_DebugUtils_Logging_ImmLogVar(random_seed);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(fixed_seed);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(seed);

    zeta::core_test::SetRandomSeed(seed);

    zeta::core_test::InitCascadeAllocator();

    zeta::core::poly_seq_cntr::Cntr seq_cntr_base{
        debug_deque_utils::Create<zeta::core_test::PODValue>()
    };

    zeta::core::poly_seq_cntr::Cntr seq_cntr_a_origin{
        debug_deque_utils::Create<zeta::core_test::PODValue>()
    };

    zeta::core::poly_seq_cntr::Cntr seq_cntr_a{
        zeta::core_test::StagingVector_Create<zeta::core_test::PODValue>(
            seq_cntr_a_origin, sizeof(zeta::core_test::PODValue) * 3, 7)
    };

    zeta::core::poly_seq_cntr::Cntr seq_cntr_b{
        debug_deque_utils::Create<zeta::core_test::PODValue>()
    };

    size_t origin_size{ 1024 * 1024 };

    seq_cntr_utils::MirrorRandomInit<zeta::core_test::PODValue>(
        { seq_cntr_base }, origin_size);

    for (size_t _ = 0; _ < 16; ++_) {
        ZETA_Core_DebugUtils_Logging_ImmLogVar(_);

        zeta::core::SeqCntr_Assign(seq_cntr_a_origin, seq_cntr_base);

        zeta::core::SeqCntr_Assign(seq_cntr_b, seq_cntr_base);

        Zeta_Core_StagingVector_Reset(seq_cntr_a.context);

        seq_cntr_utils::DoRandomOperations<
            zeta::core_test::PODValue>({ seq_cntr_a, seq_cntr_b },

                                       256,  // iter_cnt

                                       16,  // read_max_op_size
                                       16,  // write_max_op_size
                                       16,  // push_l_max_op_size
                                       16,  // push_r_max_op_size
                                       16,  // pop_l_max_op_size
                                       16,  // pop_r_max_op_size
                                       16,  // insert_max_op_size
                                       16,  // erase_max_op_size

                                       16,  // cursor_step_l_max_op_size
                                       16,  // cursor_step_r_max_op_size
                                       16,  // cursor_advance_l_op_size
                                       16   // cursor_advance_r_op_size
        );

        Zeta_Core_StagingVector_WriteBack(
            seq_cntr_a.context, ZETA_StagingVector_WriteBackStrategy_LR,
            1,   // cost_coeff_read
            2,   // cost_coeff_write
            10,  // cost_coeff_insert
            10   // cost_coeff_erase
        );

        seq_cntr_utils::MirrorCompare<zeta::core_test::PODValue>(
            { seq_cntr_a_origin, seq_cntr_b });
    }

    seq_cntr_utils::Destroy(seq_cntr_base);

    seq_cntr_utils::Destroy(seq_cntr_a);
    seq_cntr_utils::Destroy(seq_cntr_b);

    seq_cntr_utils::Destroy(seq_cntr_a_origin);
}

#endif

constexpr void test_stacktrace() {
    auto trace = std::stacktrace::current();

    for (auto const& entry : trace) {
        std::cout << "entry.description(): " << entry.description() << "\n";
        std::cout << "entry.source_file(): " << entry.source_file() << "\n";
        std::cout << "entry.source_line(): " << entry.source_line() << "\n";
    }
}

int main() {
    printf("main start\n");

    ZETA_Core_DebugUtils_Logging_ImmLogCurPos();

    unsigned long long beg_time{ zeta::core_test::GetTime() };

    test_seq_cntr();
    // test_staging_seg_vector<true, true>();
    // test_staging_seg_vector_fuzzing<true>();
    // test_staging_seg_vector_copy_init<false>();
    // test_staging_vector_collapse();
    // test_macro();

    // test_stacktrace();

    unsigned long long end_time{ zeta::core_test::GetTime() };

    printf("ok\a\n");

    std::cout << "Time difference = " << end_time - beg_time << "[ms]\n";

    /*

    DD: 4073[ms]

    RadixDeque: 325[ms]

    RadixVector: 233[ms]

    */

    return 0;
}
