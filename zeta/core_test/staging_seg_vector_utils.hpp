#pragma once

#include <cstdlib>
#include <zeta/core/allocator.hpp>
#include <zeta/core/debug_staging_deque.ipp>
#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/define.hpp>
#include <zeta/core/seg_vector.ipp>
#include <zeta/core/seq_cntr.hpp>
#include <zeta/core_test/rbtree_utils.hpp>
#include <zeta/core_test/seq_cntr_utils.hpp>
#include <zeta/core_test/seq_staging_utils.hpp>
#include <zeta/core_test/std_allocator.hpp>

namespace zeta::core_test::staging_seg_vector_utils {

template <core::seg_vector::StagingMode staging_mode,
          core::seq_cntr::IsSeqCntrInst HeteroOriginInst,
          core::seg_vector::MaterializationPolicy mat_policy,
          core::allocator::IsAllocatorLike SegAllocatorLike,
          core::allocator::IsAllocatorLike DataAllocatorLike>
constexpr void Destroy(void* ssv);

template <core::seg_vector::StagingMode staging_mode,
          core::seq_cntr::IsSeqCntrInst HeteroOriginInst,
          core::seg_vector::MaterializationPolicy mat_policy,
          core::allocator::IsAllocatorLike SegAllocatorLike,
          core::allocator::IsAllocatorLike DataAllocatorLike>
constexpr void SanityCheck(void const* ssv);

template <core::seg_vector::StagingMode staging_mode,
          core::seq_cntr::IsSeqCntrInst HeteroOriginInst,
          core::seg_vector::MaterializationPolicy mat_policy,
          core::allocator::IsAllocatorLike SegAllocatorLike,
          core::allocator::IsAllocatorLike DataAllocatorLike,
          typename... ConstructArgs>
constexpr auto* Create(ConstructArgs&&... construct_args) {
    auto* ssv{ new core::seg_vector::StagingSegVector<
        staging_mode, HeteroOriginInst, mat_policy, SegAllocatorLike,
        DataAllocatorLike>{
        core::meta::Forward<ConstructArgs>(construct_args)... } };

    seq_cntr_utils::AddSanityCheckFunc(
        ssv, SanityCheck<staging_mode, HeteroOriginInst, mat_policy,
                         SegAllocatorLike, DataAllocatorLike>);

    seq_cntr_utils::AddDestroyFunc(
        ssv, Destroy<staging_mode, HeteroOriginInst, mat_policy,
                     SegAllocatorLike, DataAllocatorLike>);

    return ssv;
}

template <core::seg_vector::StagingMode staging_mode,
          core::seq_cntr::IsSeqCntrInst HeteroOriginInst,
          core::seg_vector::MaterializationPolicy mat_policy,
          core::allocator::IsAllocatorLike SegAllocatorLike,
          core::allocator::IsAllocatorLike DataAllocatorLike>
constexpr void Destroy(void* sv_) {
    delete static_cast<core::seg_vector::StagingSegVector<
        staging_mode, HeteroOriginInst, mat_policy, SegAllocatorLike,
        DataAllocatorLike>*>(sv_);
}

template <core::seg_vector::StagingMode staging_mode,
          core::seq_cntr::IsSeqCntrInst HeteroOriginInst,
          core::seg_vector::MaterializationPolicy mat_policy,
          core::allocator::IsAllocatorLike SegAllocatorLike,
          core::allocator::IsAllocatorLike DataAllocatorLike>
constexpr void SanityCheck(void const* sv_) {
    auto* ssv{ static_cast<core::seg_vector::StagingSegVector<
        staging_mode, HeteroOriginInst, mat_policy, SegAllocatorLike,
        DataAllocatorLike> const*>(sv_) };

    if (ssv == nullptr) { return; }

    core::debug_utils::mem_recording::MemRecorder seg_mr;
    core::debug_utils::mem_recording::MemRecorder data_mr;

    ssv->SanityCheck(seg_mr, data_mr);

    seg_mr.InChargeOf(
        core::meta::GetInstRefFromLike(ssv->seg_alctr_like).mem_recorder);

    data_mr.InChargeOf(
        core::meta::GetInstRefFromLike(ssv->data_alctr_like).mem_recorder);
}

template <core::seg_vector::StagingMode staging_mode,
          core::seq_cntr::IsSeqCntrInst HeteroOriginInst,
          core::seg_vector::MaterializationPolicy mat_policy,
          core::allocator::IsAllocatorLike SegAllocatorLike,
          core::allocator::IsAllocatorLike DataAllocatorLike,
          typename... ConstructArgs>
constexpr core::seg_vector::StagingSegVector<staging_mode, HeteroOriginInst,
                                             mat_policy, SegAllocatorLike,
                                             DataAllocatorLike>*
FuzzingCreate(
    random::RandomContext& random_context,
    core::debug_staging_deque::Cntr<typename core::seg_vector::StagingSegVector<
        staging_mode, HeteroOriginInst, mat_policy, SegAllocatorLike,
        DataAllocatorLike>::Elem> const* dsd,
    ConstructArgs&&... construct_args) {
    auto* ssv{ (
        Create<staging_mode, HeteroOriginInst, mat_policy, SegAllocatorLike,
               DataAllocatorLike>)(core::meta::
                                       Forward<ConstructArgs>(
                                           construct_args)...) };

    using StagingSeg = core::meta::RemoveConstReference<decltype(*ssv)>;

    using Elem = typename StagingSeg::Elem;

    constexpr bool staging_en{ StagingSeg::staging_en };

    size_t seg_elem_slot_cnt{ ssv->seg_elem_slot_cnt };

    size_t data_size{ sizeof(Elem) * seg_elem_slot_cnt };

    auto& seg_alctr{ core::meta::GetInstRefFromLike(ssv->seg_alctr_like) };
    auto& data_alctr{ core::meta::GetInstRefFromLike(ssv->data_alctr_like) };

    auto* lb{ ssv->lb };
    auto* rb{ ssv->rb };

    {
        std::deque<core::seg_vector::Node<staging_en>*> nodes;

        for (auto* n{ lb }; (n = core::bin_tree::StepR(n)) != rb;) {
            nodes.push_back(n);
        }

        for (auto* n : nodes) {
            core::seg_vector::Seg<staging_en>* seg{
                core::seg_vector::detail::NToSeg_(n)
            };

            if (core::seg_vector::detail::GetNColor_(n) ==
                core::seg_vector::ref_color) {
                core::seg_vector::detail::DestroyRefSeg_(seg_alctr, seg);
            } else {
                core::seg_vector::detail::DestroyDatSeg_(seg_alctr, data_alctr,
                                                         seg);
            }
        }
    }

    std::vector<core::seq_staging::Seg> seq_staging_schema{
        dsd->GetCanonSeqStagingSchema()
    };

    std::deque<core::seg_vector::Node<staging_en>*> nodes;

    nodes.push_back(lb);

    size_t dsd_idx{ 0 };

    for (auto const& staging_seg : seq_staging_schema) {
        if (staging_seg.ref_beg == static_cast<size_t>(-1)) {
            for (size_t staging_schema_seg_idx{ 0 };
                 staging_schema_seg_idx < staging_seg.elem_cnt;) {
                size_t cur_cnt{ random::GenUniformRandomInt<size_t>(
                    random_context, 1,
                    std::min(seg_elem_slot_cnt,
                             staging_seg.elem_cnt - staging_schema_seg_idx)) };

                core::seg_vector::Seg<staging_en>* dat_seg{
                    core::seg_vector::detail::CreateDatSeg_(
                        seg_alctr, data_alctr,
                        core::meta::AutoValueWrapper<staging_en>{}, data_size)
                };

                dat_seg->dat.rot = random::GenUniformRandomInt<unsigned short>(
                    random_context, 0, seg_elem_slot_cnt - 1);

                dat_seg->dat.elem_cnt = static_cast<unsigned short>(cur_cnt);

                for (size_t seg_idx{ 0 }; seg_idx < cur_cnt;
                     ++seg_idx, ++dsd_idx) {
                    core::lifecycle::StorageTransfer(
                        core::lifecycle::ConstructingMemToObjView<Elem>{
                            core::circular_array::ReferElem(
                                static_cast<Elem*>(dat_seg->dat.data),
                                sizeof(Elem), seg_elem_slot_cnt,
                                dat_seg->dat.rot, seg_idx) },
                        core::lifecycle::StorageView<
                            core::lifecycle::StorageSemantics::ConstLeftObj,
                            Elem>{ (*dsd->deque)[dsd_idx].elem });
                }

                staging_schema_seg_idx += cur_cnt;

                nodes.push_back(&dat_seg->n);
            }
        } else {
            core::seg_vector::Seg<staging_en>* ref_beg{
                core::seg_vector::detail::CreateRefSeg_(
                    seg_alctr, zeta::core::meta::AutoValueWrapper<staging_en>{})
            };

            ref_beg->ref.beg      = staging_seg.ref_beg;
            ref_beg->ref.elem_cnt = staging_seg.elem_cnt;

            nodes.push_back(&ref_beg->n);

            dsd_idx += staging_seg.elem_cnt;
        }
    }

    nodes.push_back(rb);

    ssv->root =
        rbtree_utils::CompositeNodes<core::seg_vector::Node<staging_en>>(  //
            random_context,           // random_context
            nodes.begin(),            // beg
            nodes.end(),              // end
            static_cast<size_t>(-1),  // black_height
            1,                        // weight_case_2
            1,                        // weight_case_3_l
            1,                        // weight_case_3_r
            1                         // weight_case_4
        );

    lb->acc_size = 0;
    rb->acc_size = 0;

    core::bin_tree::AddDiffSize(lb, 1);
    core::bin_tree::AddDiffSize(rb, 1);

    for (size_t i{ 1 }; i < nodes.size() - 1; ++i) {
        core::seg_vector::Node<staging_en>* n{ nodes[i] };

        core::seg_vector::Seg<staging_en>* seg{
            core::seg_vector::detail::NToSeg_(n)
        };

        size_t seg_elem_cnt{ core::seg_vector::detail::GetNColor_(n) ==
                                     core::seg_vector::ref_color
                                 ? seg->ref.elem_cnt
                                 : seg->dat.elem_cnt };

        core::bin_tree::AddDiffSize(n, seg_elem_cnt);
    }

    (SanityCheck<staging_mode, HeteroOriginInst, mat_policy, SegAllocatorLike,
                 DataAllocatorLike>)(ssv);

    return ssv;
}

}  // namespace zeta::core_test::staging_seg_vector_utils
