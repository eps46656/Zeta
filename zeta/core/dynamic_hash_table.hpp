#pragma once

#include <zeta/core/assoc_cntr.hpp>
#include <zeta/core/basic_llist_node.hpp>
#include <zeta/core/debug_utils/revision.hpp>
#include <zeta/core/define.hpp>
#include <zeta/core/generic_hash_table.hpp>
#include <zeta/core/lifecycle.hpp>

namespace zeta::core::dynamic_hash_table {

using LListNode = basic_llist_node::Node<void*, false, false>;

template <meta::IsNonConstObjectType Elem_>
struct Node {
    using Elem = Elem_;

#if ZETA_Core_DebugEnable
    debug_utils::lifecycle_sanity::ObjHook obj_hook;
#endif

    LListNode lln;

    generic_hash_table::Node ghtn;

    union {
        Elem elem;
    };

#if ZETA_Core_DebugEnable
    constexpr Node();
#endif

    constexpr ~Node();
};

template <meta::IsNonConstObjectType Elem_,
          hash::IsHasherLike<Elem_> HasherLike_>
struct HasherWrapper {
    using Elem       = Elem_;
    using HasherLike = HasherLike_;

    HasherLike hasher;

    template <typename Key>
    constexpr unsigned long long Hash(this HasherWrapper const& self, hash::Tag,
                                      Key const& key, unsigned long long salt);
};

template <meta::IsNonConstObjectType Elem_,
          comparison::IsComparatorLike<Elem_, Elem_> ComparatorLike_>
struct ComparatorWrapper {
    using Elem           = Elem_;
    using ComparatorLike = ComparatorLike_;

    ComparatorLike cmptr;

    template <comparison::IsOpTag OpTag, typename A, typename B>
    constexpr auto Compare(this ComparatorWrapper const& self, comparison::Tag,
                           OpTag op, A const& a, B const& b);
};

struct Cursor {
    LListNode* lln;

#if ZETA_Core_DebugEnable
    debug_utils::revision::Stamp stamp;
#endif

    constexpr bool operator==(Cursor const&) const = default;
    constexpr bool operator!=(Cursor const&) const = default;
};

template <meta::IsNonConstObjectType Elem_,
          hash::IsHasherLike<Elem_> HasherLike_,
          comparison::IsComparatorLike<Elem_, Elem_> ComparatorLike_,
          typename SaltRandomEngineLike_,
          allocator::IsAllocatorLike NodeAllocatorLike_,
          allocator::IsAllocatorLike TableNodeAllocatorLike_>
struct Cntr {
    using Elem                   = Elem_;
    using HasherLike             = HasherLike_;
    using ComparatorLike         = ComparatorLike_;
    using SaltRandomEngineLike   = SaltRandomEngineLike_;
    using NodeAllocatorLike      = NodeAllocatorLike_;
    using TableNodeAllocatorLike = TableNodeAllocatorLike_;

    using GHT =
        generic_hash_table::Cntr<HasherWrapper<Elem, HasherLike>,
                                 ComparatorWrapper<Elem, ComparatorLike>,
                                 SaltRandomEngineLike, TableNodeAllocatorLike>;

    GHT ght;

    LListNode* lln_head;

    NodeAllocatorLike node_alctr_like;

#if ZETA_Core_DebugEnable
    debug_utils::revision::Stamp stamp;
#endif

    template <typename ElemHasherLikeConstructArg,
              typename ElemComparatorLikeConstructArg,
              typename SaltRandomEngineLikeConstructArg,
              typename TableNodeAllocatorLikeConstructArg,
              typename NodeAllocatorLikeConstructArg>
    constexpr Cntr(
        generic_hash_table::RehashingConfig const& rehashing_config,
        ElemHasherLikeConstructArg&& elem_hasher_construct_arg,
        ElemComparatorLikeConstructArg&& elem_cmptr_construct_arg,
        SaltRandomEngineLikeConstructArg&& salt_random_engine_construct_arg,
        TableNodeAllocatorLikeConstructArg&& table_node_alctr_construct_arg,
        NodeAllocatorLikeConstructArg&& node_alctr_construct_arg);

    constexpr ~Cntr();

    static constexpr meta::TypeWrapper<Elem> GetElemType(assoc_cntr::Tag);

    static constexpr meta::TypeWrapper<Cursor> GetCursorType(assoc_cntr::Tag);

    template <meta::IsAnySame<Cntr&, Cntr&&> TargetCntr>
    static constexpr assoc_cntr::capability::Flag
        GetStaticEnabledCapabilityFlag(assoc_cntr::Tag,
                                       meta::TypeWrapper<TargetCntr>);

    template <meta::IsAnySame<Cntr const&, Cntr const&&> TargetCntr>
    static constexpr assoc_cntr::capability::Flag
        GetStaticEnabledCapabilityFlag(assoc_cntr::Tag,
                                       meta::TypeWrapper<TargetCntr>);

    template <meta::IsAnySame<Cntr&, Cntr&&> TargetCntr>
    static constexpr assoc_cntr::capability::Flag
        GetStaticDisabledCapabilityFlag(assoc_cntr::Tag,
                                        meta::TypeWrapper<TargetCntr>);

    template <meta::IsAnySame<Cntr const&, Cntr const&&> TargetCntr>
    static constexpr assoc_cntr::capability::Flag
        GetStaticDisabledCapabilityFlag(assoc_cntr::Tag,
                                        meta::TypeWrapper<TargetCntr>);

    static constexpr assoc_cntr::capability::Flag
        GetDynamicEnabledCapabilityFlag(assoc_cntr::Tag);

    static constexpr assoc_cntr::capability::Flag
        GetDynamicDisabledCapabilityFlag(assoc_cntr::Tag);

    constexpr void* GetReferedInstPtr(this Cntr const& self, assoc_cntr::Tag);

    constexpr size_t GetElemCnt(this Cntr const& self, assoc_cntr::Tag);

    constexpr size_t GetMaxElemCnt(this Cntr const& self, assoc_cntr::Tag);

    constexpr void GetLBCursor(this Cntr const& self, assoc_cntr::Tag,
                               Cursor* dst_cursor);

    constexpr void GetRBCursor(this Cntr const& self, assoc_cntr::Tag,
                               Cursor* dst_cursor);

    constexpr void PeekL(this auto&& self, assoc_cntr::Tag, Cursor* dst_cursor,
                         resolving::Packet<Elem, Elem>* resolving_packet);

    constexpr void PeekR(this auto&& self, assoc_cntr::Tag, Cursor* dst_cursor,
                         resolving::Packet<Elem, Elem>* resolving_packet);

    constexpr void Derefer(this auto&& self, assoc_cntr::Tag,
                           Cursor const* pos_cursor,
                           resolving::Packet<Elem, Elem>* resolving_packet);

    template <typename Key>
    constexpr bool Find(this auto&& self, assoc_cntr::Tag, Key const& key,
                        Cursor* dst_cursor,
                        resolving::Packet<Elem, Elem>* resolving_packet);

    template <
        seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
    constexpr void Write(this meta::IsNonConstTypeWithoutReference auto&& self,
                         assoc_cntr::Tag, Cursor* pos_cursor,
                         ProviderInstOrRef&& provider, Cursor* dst_cursor);

    template <typename Key, seq_endpoint::provider::IsProviderInstOrRef<Elem>
                                ProviderInstOrRef>
    constexpr void Insert(this meta::IsNonConstTypeWithoutReference auto&& self,
                          assoc_cntr::Tag, Key const& key,
                          ProviderInstOrRef&& provider, Cursor* dst_cursor,
                          resolving::Packet<Elem, Elem>* resolving_packet);

    template <
        seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
    constexpr void PopL(this meta::IsNonConstTypeWithoutReference auto&& self,
                        assoc_cntr::Tag, size_t cnt,
                        AcceptorInstOrRef&& acceptor, Cursor* dst_cursor);

    template <
        seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
    constexpr void PopR(this meta::IsNonConstTypeWithoutReference auto&& self,
                        assoc_cntr::Tag, size_t cnt,
                        AcceptorInstOrRef&& acceptor, Cursor* dst_cursor);

    template <
        seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
    constexpr void Erase(this meta::IsNonConstTypeWithoutReference auto&& self,
                         assoc_cntr::Tag, Cursor* pos_cursor, size_t cnt,
                         AcceptorInstOrRef&& acceptor);

    template <
        seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
    constexpr void EraseAll(
        this meta::IsNonConstTypeWithoutReference auto&& self, assoc_cntr::Tag,
        AcceptorInstOrRef&& acceptor);

    constexpr void CopyCursor(this Cntr const& self, assoc_cntr::Tag,
                              Cursor* src_cursor, Cursor* dst_cursor);

    constexpr bool AreEqualCursor(this Cntr const& self, assoc_cntr::Tag,
                                  Cursor const* cursor_a,
                                  Cursor const* cursor_b);

    constexpr void CursorStepL(this Cntr const& self, assoc_cntr::Tag,
                               Cursor* cursor);

    constexpr void CursorStepR(this Cntr const& self, assoc_cntr::Tag,
                               Cursor* cursor);

    constexpr void CursorAdvanceL(this Cntr const& self, assoc_cntr::Tag,
                                  Cursor* cursor, size_t step);

    constexpr void CursorAdvanceR(this Cntr const& self, assoc_cntr::Tag,
                                  Cursor* cursor, size_t step);

    constexpr auto GetEffFactor(this Cntr const& self, assoc_cntr::Tag);

    constexpr void SanityCheck(
        this Cntr const& self,
        debug_utils::mem_recording::MemRecorder& scanned_ght_node_recorder,
        debug_utils::mem_recording::MemRecorder& scanned_elem_node_recorder);
};

}  // namespace zeta::core::dynamic_hash_table
