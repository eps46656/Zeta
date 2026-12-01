#pragma once

#include <zeta/core/allocator.hpp>
#include <zeta/core/debug_utils/lifecycle_sanity.hpp>
#include <zeta/core/debug_utils/mem_recording.hpp>
#include <zeta/core/define.hpp>
#include <zeta/core/empty_allocator.hpp>
#include <zeta/core/integral.hpp>
#include <zeta/core/integral_utils.hpp>
#include <zeta/core/lifecycle.hpp>
#include <zeta/core/ptr_utils.hpp>
#include <zeta/core/seq_endpoint.hpp>
#include <zeta/core/utils.hpp>

ZETA_Core_ClangdPreambleBarrier;

namespace zeta::core::multi_level_table {

constexpr unsigned level_max{ 12 };

using BranchNum = unsigned short;

constexpr BranchNum branch_num_min{ 2 };
constexpr BranchNum branch_num_max{ integral::RangeMaxOf<BranchNum> / 2 };

template <integral::IsUnsignedIntegralType ActiveMap_>
struct NavNode {
    using ActiveMap = ActiveMap_;

    ZETA_Core_DebugStructPadding;

#if ZETA_Core_DebugEnable
    debug_utils::lifecycle_sanity::ObjHook obj_hook;
#endif

    ActiveMap active_map;
    void* ptrs[];

    constexpr NavNode(BranchNum branch_num);
};

template <integral::IsUnsignedIntegralType ActiveMap_,
          meta::IsNonConstObjectType Elem_>
struct DataNode {
    using ActiveMap = ActiveMap_;
    using Elem      = Elem_;

    static_assert(integral::IsUnsignedIntegralType<ActiveMap>);

    ZETA_Core_DebugStructPadding;

#if ZETA_Core_DebugEnable
    debug_utils::lifecycle_sanity::ObjHook obj_hook;
#endif

    ActiveMap active_map;

    alignas(Elem) unsigned char data[];

    constexpr DataNode(BranchNum branch_num);
};

enum struct Family : unsigned char {
    Ptr,
    Data,
};

template <Family family, integral::IsUnsignedIntegralType ActiveMap,
          meta::IsNonConstObjectType Elem,
          allocator::IsAllocatorLike NavNodeAllocatorLike,
          allocator::IsAllocatorLike DataNodeAllocatorLike>
struct TableStorage;

template <integral::IsUnsignedIntegralType ActiveMap_,
          allocator::IsAllocatorLike NavNodeAllocatorLike_>
struct TableStorage<Family::Ptr, ActiveMap_, void*, NavNodeAllocatorLike_,
                    empty_allocator::Allocator> {
    static constexpr Family family{ Family::Ptr };

    using ActiveMapType = ActiveMap_;

    using Elem = void*;

    using NavNodeAllocatorLike  = NavNodeAllocatorLike_;
    using DataNodeAllocatorLike = empty_allocator::Allocator;

#if ZETA_Core_DebugEnable
    debug_utils::lifecycle_sanity::ObjHook obj_hook;
#endif

    unsigned level;

    BranchNum const* branch_nums;

    size_t elem_cnt;

    void* root;

    NavNodeAllocatorLike nav_node_alctr_like;

    static constexpr DataNodeAllocatorLike data_node_alctr_like;
};

template <integral::IsUnsignedIntegralType ActiveMap_,
          meta::IsNonConstObjectType Elem_,
          allocator::IsAllocatorLike NavNodeAllocatorLike_,
          allocator::IsAllocatorLike DataNodeAllocatorLike_>
struct TableStorage<Family::Data, ActiveMap_, Elem_, NavNodeAllocatorLike_,
                    DataNodeAllocatorLike_> {
    static constexpr Family family{ Family::Data };

    using ActiveMapType = ActiveMap_;

    using Elem = Elem_;

    using NavNodeAllocatorLike  = NavNodeAllocatorLike_;
    using DataNodeAllocatorLike = DataNodeAllocatorLike_;

#if ZETA_Core_DebugEnable
    debug_utils::lifecycle_sanity::ObjHook obj_hook;
#endif

    unsigned level;

    BranchNum const* branch_nums;

    size_t elem_cnt;

    void* root;

    NavNodeAllocatorLike nav_node_alctr_like;

    DataNodeAllocatorLike data_node_alctr_like;
};

template <Family family_, integral::IsUnsignedIntegralType ActiveMap_,
          meta::IsNonConstObjectType Elem_,
          allocator::IsAllocatorLike NavNodeAllocatorLike_,
          allocator::IsAllocatorLike DataNodeAllocatorLike_>
struct Table
    : public TableStorage<family_, ActiveMap_, Elem_, NavNodeAllocatorLike_,
                          DataNodeAllocatorLike_> {
    using StorageBase =
        TableStorage<family_, ActiveMap_, Elem_, NavNodeAllocatorLike_,
                     DataNodeAllocatorLike_>;

    static constexpr Family family{ StorageBase::family };

    using ActiveMap = StorageBase::ActiveMapType;
    using Elem      = StorageBase::Elem;

    using NavNodeAllocatorLike  = StorageBase::NavNodeAllocatorLike;
    using DataNodeAllocatorLike = StorageBase::DataNodeAllocatorLike;

    template <typename NavNodeAllocatorConstructArg>
    constexpr Table(lifecycle::InternalConstructTag, unsigned level,
                    BranchNum const* branch_nums, size_t elem_cnt, void* root,
                    NavNodeAllocatorConstructArg&& nav_node_alctr_construct_arg)
        requires(family == Family::Ptr);

    template <typename NavNodeAllocatorConstructArg,
              typename DataNodeAllocatorConstructArg>
    constexpr Table(
        lifecycle::InternalConstructTag, unsigned level,
        BranchNum const* branch_nums, size_t elem_cnt, void* root,
        NavNodeAllocatorConstructArg&& nav_node_alctr_construct_arg,
        DataNodeAllocatorConstructArg&& data_node_alctr_construct_arg)
        requires(family == Family::Data);

    template <typename NavNodeAllocatorConstructArg>
    constexpr Table(unsigned level, BranchNum const* branch_nums,
                    NavNodeAllocatorConstructArg&& nav_node_alctr_construct_arg)
        requires(family == Family::Ptr);

    template <typename NavNodeAllocatorConstructArg,
              typename DataNodeAllocatorConstructArg>
    constexpr Table(
        unsigned level, BranchNum const* branch_nums,
        NavNodeAllocatorConstructArg&& nav_node_alctr_construct_arg,
        DataNodeAllocatorConstructArg&& data_node_alctr_construct_arg)
        requires(family == Family::Data);

    constexpr ~Table();

    constexpr void Disown(
        this meta::IsNonConstTypeWithoutReference auto&& self);

    constexpr size_t GetElemCnt(this Table const& self);

    constexpr size_t GetMaxElemCnt(this Table const& self);

    template <seq_endpoint::provider::IsProviderInstOrRef<BranchNum>
                  SrcBranchIdxesProvierForm>
    constexpr Elem* Access(
        this auto&& self,
        SrcBranchIdxesProvierForm&& src_branch_idxes_provider);

    template <seq_endpoint::acceptor::IsAcceptorInstOrRef<BranchNum>
                  DstBranchIdxesAcceptorInstOrRef>
    constexpr Elem* FindFirst(
        this auto&& self,
        DstBranchIdxesAcceptorInstOrRef&& dst_branch_idxes_acceptor);

    template <seq_endpoint::acceptor::IsAcceptorInstOrRef<BranchNum>
                  DstBranchIdxesAcceptorInstOrRef>
    constexpr Elem* FindLast(
        this auto&& self,
        DstBranchIdxesAcceptorInstOrRef&& dst_branch_idxes_acceptor);

    template <seq_endpoint::provider::IsProviderInstOrRef<BranchNum>
                  SrcBranchIdxesProviderInstOrRef,
              seq_endpoint::acceptor::IsAcceptorInstOrRef<BranchNum>
                  DstBranchIdxesAcceptorInstOrRef>
    constexpr Elem* FindPrevIncl(
        this auto&& self,
        SrcBranchIdxesProviderInstOrRef&& src_branch_idxes_provider,
        DstBranchIdxesAcceptorInstOrRef&& dst_branch_idxes_acceptor);

    template <seq_endpoint::provider::IsProviderInstOrRef<BranchNum>
                  SrcBranchIdxesProviderInstOrRef,
              seq_endpoint::acceptor::IsAcceptorInstOrRef<BranchNum>
                  DstBranchIdxesAcceptorInstOrRef>
    constexpr Elem* FindPrevExcl(
        this auto&& self,
        SrcBranchIdxesProviderInstOrRef&& src_branch_idxes_provider,
        DstBranchIdxesAcceptorInstOrRef&& dst_branch_idxes_acceptor);

    template <seq_endpoint::provider::IsProviderInstOrRef<BranchNum>
                  SrcBranchIdxesProviderInstOrRef,
              seq_endpoint::acceptor::IsAcceptorInstOrRef<BranchNum>
                  DstBranchIdxesAcceptorInstOrRef>
    constexpr Elem* FindNextIncl(
        this auto&& self,
        SrcBranchIdxesProviderInstOrRef&& src_branch_idxes_provider,
        DstBranchIdxesAcceptorInstOrRef&& dst_branch_idxes_acceptor);

    template <seq_endpoint::provider::IsProviderInstOrRef<BranchNum>
                  SrcBranchIdxesProviderInstOrRef,
              seq_endpoint::acceptor::IsAcceptorInstOrRef<BranchNum>
                  DstBranchIdxesAcceptorInstOrRef>
    constexpr Elem* FindNextExcl(
        this auto&& self,
        SrcBranchIdxesProviderInstOrRef&& src_branch_idxes_provider,
        DstBranchIdxesAcceptorInstOrRef&& dst_branch_idxes_acceptor);

    template <
        seq_endpoint::provider::IsProviderInstOrRef<BranchNum>
            SrcBranchIdxesProviderInstOrRef,
        seq_endpoint::provider::IsProviderInstOrRef<Elem> ElemProviderInstOrRef>
    constexpr pair::Pair<Elem*, bool> Insert(
        this meta::IsNonConstTypeWithoutReference auto&& self,
        SrcBranchIdxesProviderInstOrRef&& src_branch_idxes_provider,
        ElemProviderInstOrRef&& elem_provider);

    template <
        seq_endpoint::provider::IsProviderInstOrRef<BranchNum>
            SrcBranchIdxesProviderInstOrRef,
        seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> ElemAcceptorInstOrRef>
    constexpr bool Erase(
        this meta::IsNonConstTypeWithoutReference auto&& self,
        SrcBranchIdxesProviderInstOrRef&& src_branch_idxes_provider,
        ElemAcceptorInstOrRef&& elem_acceptor);

    template <seq_endpoint::acceptor::IsAcceptorInstOrRef<BranchNum>
                  ElemAcceptorInstOrRef>
    constexpr void EraseAll(
        this meta::IsNonConstTypeWithoutReference auto&& self,
        ElemAcceptorInstOrRef&& elem_acceptor);

#if ZETA_Core_DebugEnable
    constexpr void SanityCheck(
        this Table const& self,
        debug_utils::mem_recording::MemRecorder& nav_node_recorder)
        requires(family == Family::Ptr);
#endif

#if ZETA_Core_DebugEnable
    constexpr void SanityCheck(
        this Table const& self,
        debug_utils::mem_recording::MemRecorder& nav_node_recorder,
        debug_utils::mem_recording::MemRecorder& data_node_recorder)
        requires(family == Family::Data);
#endif
};

template <integral::IsUnsignedIntegralType ActiveMap,
          allocator::IsAllocatorLike NavNodeAllocatorLike>
using PtrTable = Table<Family::Ptr, ActiveMap, void*, NavNodeAllocatorLike,
                       empty_allocator::Allocator>;

template <integral::IsUnsignedIntegralType ActiveMap,
          meta::IsNonConstObjectType Elem,
          allocator::IsAllocatorLike NavNodeAllocatorLike,
          allocator::IsAllocatorLike DataNodeAllocatorLike>
using DataTable = Table<Family::Data, ActiveMap, Elem, NavNodeAllocatorLike,
                        DataNodeAllocatorLike>;

}  // namespace zeta::core::multi_level_table
