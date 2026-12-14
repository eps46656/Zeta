#pragma once

#include <zeta/core/allocator.ipp>
#include <zeta/core/assoc_cntr.hpp>
#include <zeta/core/basic_llist_node.ipp>
#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/debug_utils/revision.ipp>
#include <zeta/core/define.hpp>
#include <zeta/core/dynamic_hash_table.hpp>
#include <zeta/core/generic_hash_table.hpp>
#include <zeta/core/generic_hash_table.ipp>
#include <zeta/core/integral.hpp>
#include <zeta/core/integral_math.ipp>
#include <zeta/core/lifecycle.hpp>
#include <zeta/core/llist.ipp>
#include <zeta/core/mem_recorder.hpp>
#include <zeta/core/meta.hpp>
#include <zeta/core/ptr_utils.ipp>
#include <zeta/core/seq_endpoint.ipp>
#include <zeta/core/utils.ipp>

ZETA_Core_ClangdPreambleBarrier;

#pragma push_macro("CntrTplParamList")
#define CntrTplParamList                                                  \
    meta::IsNonConstObjectType Elem, hash::IsHasherLike<Elem> HasherLike, \
        comparison::IsComparatorLike<Elem, Elem> ComparatorLike,          \
        typename SaltRandomEngineLike,                                    \
        allocator::IsAllocatorLike NodeAllocatorLike,                     \
        allocator::IsAllocatorLike TableNodeAllocatorLike

#pragma push_macro("CntrTplArgList")
#define CntrTplArgList                                                         \
    Elem, HasherLike, ComparatorLike, SaltRandomEngineLike, NodeAllocatorLike, \
        TableNodeAllocatorLike

namespace zeta::core {

template <meta::IsNonConstObjectType Elem, hash::IsHasherLike<Elem> HasherLike>
template <typename Key>
constexpr unsigned long long
dynamic_hash_table::HasherWrapper<Elem, HasherLike>::Hash(
    this HasherWrapper const& self, hash::Tag, Key const& key,
    unsigned long long salt) {
    return hash::Hash(
        meta::GetInstRefFromLike(self.hasher),
        [&key]() {
            if constexpr (meta::IsSame<
                              meta::RemoveConstVolatileReference<
                                  meta::RemovePointer<
                                      meta::RemoveConstVolatileReference<Key>>>,
                              generic_hash_table::Node>) {
                return ZETA_Core_MemberToStruct(Node<Elem>, ghtn, key)->elem;
            } else {
                return key;
            }
        }(),
        salt);
}

template <meta::IsNonConstObjectType Elem,
          comparison::IsComparatorLike<Elem, Elem> ComparatorLike>
template <comparison::IsOpTag OpTag, typename A, typename B>
constexpr auto
dynamic_hash_table::ComparatorWrapper<Elem, ComparatorLike>::Compare(
    this ComparatorWrapper const& self, comparison::Tag, OpTag op, A const& a,
    B const& b) {
    return comparison::Compare(
        meta::GetInstRefFromLike(self.cmptr), op,
        [&a]() {
            if constexpr (meta::IsSame<
                              meta::RemoveConstVolatileReference<
                                  meta::RemovePointer<
                                      meta::RemoveConstVolatileReference<A>>>,
                              generic_hash_table::Node>) {
                return ZETA_Core_MemberToStruct(Node<Elem>, ghtn, a)->elem;
            } else {
                return a;
            }
        }(),
        [&b]() {
            if constexpr (meta::IsSame<
                              meta::RemoveConstVolatileReference<
                                  meta::RemovePointer<
                                      meta::RemoveConstVolatileReference<B>>>,
                              generic_hash_table::Node>) {
                return ZETA_Core_MemberToStruct(Node<Elem>, ghtn, b)->elem;
            } else {
                return b;
            }
        }());
}

#if ZETA_Core_DebugEnable

template <meta::IsNonConstObjectType Elem>
constexpr dynamic_hash_table::Node<Elem>::Node()
    : obj_hook{
          this,
          sizeof(Node),
          {
              ZETA_Core_DebugUtils_LifecycleSanity_ObjHook_DeclareMember(lln),
              ZETA_Core_DebugUtils_LifecycleSanity_ObjHook_DeclareMember(ghtn),
          },
      } {}

#endif

template <meta::IsNonConstObjectType Elem>
constexpr dynamic_hash_table::Node<Elem>::~Node() {}

namespace dynamic_hash_table::detail {

template <CntrTplParamList>
void CheckCntr_(Cntr<CntrTplArgList> const&) {}

template <CntrTplParamList>
void CheckCursor_(Cntr<CntrTplArgList> const& self, Cursor const* cursor) {
    (CheckCntr_)(self);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(cursor != nullptr);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(cursor->stamp == self.stamp);

    if (self.lln_head != cursor->lln) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(self.ght.Contain(
            &ZETA_Core_MemberToStruct(Node<Elem>, lln, cursor->lln)->ghtn));
    }
}

}  // namespace dynamic_hash_table::detail

template <CntrTplParamList>
template <typename ElemHasherLikeConstructArg,
          typename ElemComparatorLikeConstructArg,
          typename SaltRandomEngineLikeConstructArg,
          typename TableNodeAllocatorLikeConstructArg,
          typename NodeAllocatorLikeConstructArg>
constexpr dynamic_hash_table::Cntr<CntrTplArgList>::Cntr(
    generic_hash_table::RehashingConfig const& rehashing_config,
    ElemHasherLikeConstructArg&& elem_hasher_construct_arg,
    ElemComparatorLikeConstructArg&& elem_cmptr_construct_arg,
    SaltRandomEngineLikeConstructArg&& salt_random_engine_construct_arg,
    TableNodeAllocatorLikeConstructArg&& table_node_alctr_construct_arg,
    NodeAllocatorLikeConstructArg&& node_alctr_construct_arg)
    : ght{
          rehashing_config,
          meta::Forward<ElemHasherLikeConstructArg>(elem_hasher_construct_arg),
          meta::Forward<ElemComparatorLikeConstructArg>(
              elem_cmptr_construct_arg),
          meta::Forward<SaltRandomEngineLikeConstructArg>(
              salt_random_engine_construct_arg),
          meta::Forward<TableNodeAllocatorLikeConstructArg>(
              table_node_alctr_construct_arg),
      },
      node_alctr_like{ ZETA_Core_Lifecycle_UnpackConstructArgs(
          NodeAllocatorLike, NodeAllocatorLikeConstructArg,
          node_alctr_construct_arg) }
#if ZETA_Core_DebugEnable
      ,
      stamp{ debug_utils::revision::GetStamp() }
#endif
{
    this->lln_head =
        new (allocator::SafeAllocate(this->node_alctr_like, alignof(LListNode),
                                     sizeof(LListNode))) LListNode{};
}

template <CntrTplParamList>
constexpr dynamic_hash_table::Cntr<CntrTplArgList>::~Cntr() {
    detail::CheckCntr_(*this);

    this->EraseAll(assoc_cntr::Tag{}, seq_endpoint::acceptor::BasicAcceptor{});

    lifecycle::InvokeDestructor(*this->lln_head);

    allocator::Deallocate(this->node_alctr_like, this->lln_head);
}

template <CntrTplParamList>
constexpr meta::TypeWrapper<
    typename dynamic_hash_table::Cntr<CntrTplArgList>::Elem>
dynamic_hash_table::Cntr<CntrTplArgList>::GetElemType(assoc_cntr::Tag) {
    return {};
}

template <CntrTplParamList>
constexpr meta::TypeWrapper<typename dynamic_hash_table::Cursor>
dynamic_hash_table::Cntr<CntrTplArgList>::GetCursorType(assoc_cntr::Tag) {
    return {};
}

template <CntrTplParamList>
template <meta::IsAnySame<dynamic_hash_table::Cntr<CntrTplArgList>&,
                          dynamic_hash_table::Cntr<CntrTplArgList>&&>
              TargetCntr>
constexpr assoc_cntr::capability::Flag
dynamic_hash_table::Cntr<CntrTplArgList>::GetStaticEnabledCapabilityFlag(
    assoc_cntr::Tag, meta::TypeWrapper<TargetCntr>) {
    return assoc_cntr::capability::FlagBuilder{
        .GetElemCnt{ true },
        .GetMaxElemCnt{ true },

        .GetLBCursor{ true },
        .GetRBCursor{ true },

        .PeekL{ true },
        .PeekR{ true },

        .Derefer{ true },

        .Find{ true },

        .Write{ true },

        .Insert{ true },

        .PopL{ true },
        .PopR{ true },
        .Erase{ true },
        .EraseAll{ true },

        .CopyCursor{ true },

        .AreEqualCursor{ true },
        .CompareCursor{ false },
        .GetCursorDist{ false },
        .GetCursorIdx{ false },

        .CursorStepL{ true },
        .CursorStepR{ true },

        .CursorAdvanceL{ true },
        .CursorAdvanceR{ true },
    }();
}

template <CntrTplParamList>
template <meta::IsAnySame<dynamic_hash_table::Cntr<CntrTplArgList> const&,
                          dynamic_hash_table::Cntr<CntrTplArgList> const&&>
              TargetCntr>
constexpr assoc_cntr::capability::Flag
dynamic_hash_table::Cntr<CntrTplArgList>::GetStaticEnabledCapabilityFlag(
    assoc_cntr::Tag, meta::TypeWrapper<TargetCntr>) {
    return (GetStaticEnabledCapabilityFlag)(assoc_cntr::Tag{},
                                            meta::TypeWrapper<Cntr&>{}) &
           assoc_cntr::capability::const_cap_flag;
}

template <CntrTplParamList>
template <meta::IsAnySame<dynamic_hash_table::Cntr<CntrTplArgList>&,
                          dynamic_hash_table::Cntr<CntrTplArgList>&&>
              TargetCntr>
constexpr assoc_cntr::capability::Flag
dynamic_hash_table::Cntr<CntrTplArgList>::GetStaticDisabledCapabilityFlag(
    assoc_cntr::Tag, meta::TypeWrapper<TargetCntr>) {
    return assoc_cntr::capability::FlagBuilder{
        .GetElemCnt{ false },
        .GetMaxElemCnt{ false },

        .GetLBCursor{ false },
        .GetRBCursor{ false },

        .PeekL{ false },
        .PeekR{ false },

        .Derefer{ false },

        .Find{ false },

        .Write{ false },

        .Insert{ false },

        .PopL{ false },
        .PopR{ false },
        .Erase{ false },
        .EraseAll{ false },

        .CopyCursor{ false },

        .AreEqualCursor{ false },
        .CompareCursor{ true },
        .GetCursorDist{ true },
        .GetCursorIdx{ true },

        .CursorStepL{ false },
        .CursorStepR{ false },

        .CursorAdvanceL{ false },
        .CursorAdvanceR{ false },
    }();
}

template <CntrTplParamList>
template <meta::IsAnySame<dynamic_hash_table::Cntr<CntrTplArgList> const&,
                          dynamic_hash_table::Cntr<CntrTplArgList> const&&>
              TargetCntr>
constexpr assoc_cntr::capability::Flag
dynamic_hash_table::Cntr<CntrTplArgList>::GetStaticDisabledCapabilityFlag(
    assoc_cntr::Tag, meta::TypeWrapper<TargetCntr>) {
    return (GetStaticDisabledCapabilityFlag)(assoc_cntr::Tag{},
                                             meta::TypeWrapper<Cntr&>{}) |
           assoc_cntr::capability::non_const_cap_flag;
}

template <CntrTplParamList>
constexpr assoc_cntr::capability::Flag
dynamic_hash_table::Cntr<CntrTplArgList>::GetDynamicEnabledCapabilityFlag(
    assoc_cntr::Tag) {
    return assoc_cntr::capability::empty_cap_flag;
}

template <CntrTplParamList>
constexpr assoc_cntr::capability::Flag
dynamic_hash_table::Cntr<CntrTplArgList>::GetDynamicDisabledCapabilityFlag(
    assoc_cntr::Tag) {
    return assoc_cntr::capability::empty_cap_flag;
}

template <CntrTplParamList>
constexpr void* dynamic_hash_table::Cntr<CntrTplArgList>::GetReferedInstPtr(
    this Cntr const& self, assoc_cntr::Tag) {
    detail::CheckCntr_(self);
    return const_cast<void*>(static_cast<void const*>(&self.ght));
}

template <CntrTplParamList>
constexpr size_t dynamic_hash_table::Cntr<CntrTplArgList>::GetElemCnt(
    this Cntr const& self, assoc_cntr::Tag) {
    detail::CheckCntr_(self);

    return self.ght.GetNodeCnt();
}

template <CntrTplParamList>
constexpr size_t dynamic_hash_table::Cntr<CntrTplArgList>::GetMaxElemCnt(
    this Cntr const& self, assoc_cntr::Tag) {
    detail::CheckCntr_(self);

    return ZETA_Core_max_capacity;
}

template <CntrTplParamList>
constexpr void dynamic_hash_table::Cntr<CntrTplArgList>::GetLBCursor(
    this Cntr const& self, assoc_cntr::Tag, Cursor* dst_cursor) {
    detail::CheckCntr_(self);

    if (dst_cursor == nullptr) { return; }

    dst_cursor->lln = self.lln_head;

#if ZETA_Core_DebugEnable
    dst_cursor->stamp = self.stamp;
#endif
}

template <CntrTplParamList>
constexpr void dynamic_hash_table::Cntr<CntrTplArgList>::GetRBCursor(
    this Cntr const& self, assoc_cntr::Tag, Cursor* dst_cursor) {
    detail::CheckCntr_(self);

    if (dst_cursor == nullptr) { return; }

    dst_cursor->lln = self.lln_head;

#if ZETA_Core_DebugEnable
    dst_cursor->stamp = self.stamp;
#endif
}

template <CntrTplParamList>
constexpr void dynamic_hash_table::Cntr<CntrTplArgList>::PeekL(
    this auto&& self, assoc_cntr::Tag, Cursor* dst_cursor,
    resolving::Packet<Elem, Elem>* resolving_packet) {
    detail::CheckCntr_(self);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_cursor != nullptr ||
                                            resolving_packet != nullptr);

    if (resolving_packet != nullptr) {
        resolving_packet->AssertResultIsNotResolved();
    }

    Cursor cursor{
        .lln{ llist::GetR(self.lln_head) },

#if ZETA_Core_DebugEnable
        .stamp{ self.stamp },
#endif
    };

    if (dst_cursor != nullptr) { *dst_cursor = cursor; }

    if (resolving_packet == nullptr) { return; }

    Elem* elem{
        self.lln_head == cursor.lln
            ? nullptr
            : &ZETA_Core_MemberToStruct(Node<Elem>, lln, cursor.lln)->elem
    };

    if (elem == nullptr) {
        resolving_packet->state.resolved = true;
    } else {
        resolving_packet->ResolveFromView(
            lifecycle::ForwardStorageView<decltype(self), Elem>{ elem },
            meta::AutoValueWrapper<true>{}, meta::AutoValueWrapper<true>{});
    }
}

template <CntrTplParamList>
constexpr void dynamic_hash_table::Cntr<CntrTplArgList>::PeekR(
    this auto&& self, assoc_cntr::Tag, Cursor* dst_cursor,
    resolving::Packet<Elem, Elem>* resolving_packet) {
    detail::CheckCntr_(self);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_cursor != nullptr ||
                                            resolving_packet != nullptr);

    if (resolving_packet != nullptr) {
        resolving_packet->AssertResultIsNotResolved();
    }

    Cursor cursor{
        .lln{ llist::GetL(self.lln_head) },

#if ZETA_Core_DebugEnable
        .stamp{ self.stamp },
#endif
    };

    if (dst_cursor != nullptr) { *dst_cursor = cursor; }

    if (resolving_packet == nullptr) { return; }

    Elem* elem{
        self.lln_head == cursor.lln
            ? nullptr
            : &ZETA_Core_MemberToStruct(Node<Elem>, lln, cursor.lln)->elem
    };

    if (elem == nullptr) {
        resolving_packet->state.resolved = true;
    } else {
        resolving_packet->ResolveFromView(
            lifecycle::ForwardStorageView<decltype(self), Elem>{ elem },
            meta::AutoValueWrapper<true>{}, meta::AutoValueWrapper<true>{});
    }
}

template <CntrTplParamList>
constexpr void dynamic_hash_table::Cntr<CntrTplArgList>::Derefer(
    this auto&& self, assoc_cntr::Tag, Cursor const* pos_cursor,
    resolving::Packet<Elem, Elem>* resolving_packet) {
    detail::CheckCursor_(self, pos_cursor);

    LListNode* ll_head_n{ self.lln_head };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(resolving_packet != nullptr);

    resolving_packet->AssertResultIsNotResolved();

    Elem* elem{
        ll_head_n == pos_cursor->lln
            ? nullptr
            : &ZETA_Core_MemberToStruct(Node<Elem>, lln, pos_cursor->lln)->elem
    };

    if (elem == nullptr) {
        resolving_packet->state.resolved = true;
    } else {
        resolving_packet->ResolveFromView(
            lifecycle::ForwardStorageView<decltype(self), Elem>{ elem },
            meta::AutoValueWrapper<true>{}, meta::AutoValueWrapper<true>{});
    }
}

template <CntrTplParamList>
template <typename Key>
constexpr bool dynamic_hash_table::Cntr<CntrTplArgList>::Find(
    this auto&& self, assoc_cntr::Tag, Key const& key, Cursor* dst_cursor,
    resolving::Packet<Elem, Elem>* resolving_packet) {
    detail::CheckCntr_(self);

    if (resolving_packet != nullptr) {
        resolving_packet->AssertResultIsNotResolved();
    }

    generic_hash_table::Node* ghtn{ self.ght.Find(key) };

    if (ghtn == nullptr) {
        if (resolving_packet != nullptr) {
            resolving_packet->state.resolved = true;
        }

        if (dst_cursor != nullptr) {
            dst_cursor->lln = self.lln_head;

#if ZETA_Core_DebugEnable
            dst_cursor->stamp = self.stamp;
#endif
        }

        return false;
    }

    Node<Elem>* node{ ZETA_Core_MemberToStruct(Node<Elem>, ghtn, ghtn) };

    if (dst_cursor != nullptr) {
        dst_cursor->lln = &node->lln;

#if ZETA_Core_DebugEnable
        dst_cursor->stamp = self.stamp;
#endif
    }

    if (resolving_packet != nullptr) {
        resolving_packet->ResolveFromView(
            lifecycle::ForwardStorageView<decltype(self), Elem>{ &node->elem },
            meta::AutoValueWrapper<true>{}, meta::AutoValueWrapper<true>{});
    }

    return true;
}

template <CntrTplParamList>
template <seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
constexpr void dynamic_hash_table::Cntr<CntrTplArgList>::Write(
    this meta::IsNonConstTypeWithoutReference auto&& self, assoc_cntr::Tag,
    Cursor* pos_cursor, ProviderInstOrRef&& provider, Cursor* dst_cursor) {
    detail::CheckCursor_(self, pos_cursor);

    auto& node_alctr{ meta::GetInstRefFromLike(self.node_alctr_like) };

    Node<Elem*> ll_head_n{ self.lln_head };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(pos_cursor->lln != ll_head_n);

#if ZETA_Core_DebugEnable
    self.stamp = debug_utils::revision::GetStamp();
#endif

    Node<Elem>* node{ ZETA_Core_MemberToStruct(Node<Elem>, lln,
                                               pos_cursor->lln) };

    seq_endpoint::provider::Transfer(
        provider, lifecycle::ConstructingMemToObjView<Elem>{ &node->elem },
        sizeof(Elem), 1);

#if ZETA_Core_DebugEnable
    pos_cursor->stamp = self.stamp;
#endif

    if (dst_cursor != nullptr) {
        dst_cursor->lln = llist::GetR(pos_cursor->lln);

#if ZETA_Core_DebugEnable
        dst_cursor->stamp = self.stamp;
#endif
    }
}

template <CntrTplParamList>
template <typename Key,
          seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
constexpr void dynamic_hash_table::Cntr<CntrTplArgList>::Insert(
    this meta::IsNonConstTypeWithoutReference auto&& self, assoc_cntr::Tag,
    Key const& key, ProviderInstOrRef&& provider, Cursor* dst_cursor,
    resolving::Packet<Elem, Elem>* resolving_packet) {
    detail::CheckCntr_(self);

    auto& node_alctr{ meta::GetInstRefFromLike(self.node_alctr_like) };

#if ZETA_Core_DebugEnable
    self.stamp = debug_utils::revision::GetStamp();
#endif

    Node<Elem>* node{ new (allocator::SafeAllocate(
        node_alctr, alignof(Node<Elem>), sizeof(Node<Elem>))) Node<Elem>{} };

    self.ght.Insert(key, &node->ghtn);

    llist::InsertL(self.lln_head, &node->lln);

    seq_endpoint::provider::Transfer(
        provider, lifecycle::ConstructingMemToObjView<Elem>{ &node->elem },
        sizeof(Elem), 1);

    if (dst_cursor != nullptr) {
        dst_cursor->lln = &node->lln;

#if ZETA_Core_DebugEnable
        dst_cursor->stamp = self.stamp;
#endif
    }

    resolving_packet->ResolveFromView(
        lifecycle::ForwardStorageView<decltype(self), Elem>{ &node->elem },
        meta::AutoValueWrapper<true>{}, meta::AutoValueWrapper<true>{});
}

template <CntrTplParamList>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void dynamic_hash_table::Cntr<CntrTplArgList>::PopL(
    this meta::IsNonConstTypeWithoutReference auto&& self, assoc_cntr::Tag,
    size_t cnt, AcceptorInstOrRef&& acceptor, Cursor* dst_cursor) {
    detail::CheckCntr_(self);

    LListNode* lln_head{ self.lln_head };

    auto& node_alctr{ meta::GetInstRefFromLike(self.node_alctr_like) };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(cnt <= self.GetElemCnt());

#if ZETA_Core_DebugEnable
    self.stamp = debug_utils::revision::GetStamp();
#endif

    for (; 0 < cnt; --cnt) {
        LListNode* lln{ llist::GetR(lln_head) };

        Node<Elem>* node{ ZETA_Core_MemberToStruct(Node<Elem>, lln, lln) };

        llist::Extract(lln);

        self.ght.Extract(&node->ghtn);

        seq_endpoint::acceptor::Transfer(
            acceptor, lifecycle::DestructingObjToMemView<Elem>{ &node->elem },
            sizeof(Elem), 1);

        lifecycle::InvokeDestructor(*node);

        allocator::Deallocate(node_alctr, node);
    }

    if (dst_cursor != nullptr) {
        dst_cursor->lln = llist::GetR(lln_head);

#if ZETA_Core_DebugEnable
        dst_cursor->stamp = self.stamp;
#endif
    }
}

template <CntrTplParamList>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void dynamic_hash_table::Cntr<CntrTplArgList>::PopR(
    this meta::IsNonConstTypeWithoutReference auto&& self, assoc_cntr::Tag,
    size_t cnt, AcceptorInstOrRef&& acceptor, Cursor* dst_cursor) {
    detail::CheckCntr_(self);

    LListNode* lln_head{ self.lln_head };

    auto& node_alctr{ meta::GetInstRefFromLike(self.node_alctr_like) };

    size_t elem_cnt{ self.GetElemCnt() };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(cnt <= elem_cnt);

#if ZETA_Core_DebugEnable
    self.stamp = debug_utils::revision::GetStamp();
#endif

    LListNode* lln{ lln_head };

    size_t l_dist{ elem_cnt - cnt };
    size_t r_dist{ cnt };

    if (l_dist < r_dist) {
        for (; 0 < l_dist; --l_dist) { lln = llist::GetR(lln); }
    } else {
        for (; 0 < r_dist; --r_dist) { lln = llist::GetL(lln); }
    }

    for (; 0 < cnt; --cnt) {
        LListNode* nxt_lln{ llist::GetR(lln) };

        Node<Elem>* node{ ZETA_Core_MemberToStruct(Node<Elem>, lln, lln) };

        llist::Extract(lln);

        self.ght.Extract(&node->ghtn);

        seq_endpoint::acceptor::Transfer(
            acceptor, lifecycle::DestructingObjToMemView<Elem>{ &node->elem },
            sizeof(Elem), 1);

        lifecycle::InvokeDestructor(*node);

        allocator::Deallocate(node_alctr, node);

        lln = nxt_lln;
    }

    if (dst_cursor != nullptr) {
        dst_cursor->lln = lln_head;

#if ZETA_Core_DebugEnable
        dst_cursor->stamp = self.stamp;
#endif
    }
}

template <CntrTplParamList>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void dynamic_hash_table::Cntr<CntrTplArgList>::Erase(
    this meta::IsNonConstTypeWithoutReference auto&& self, assoc_cntr::Tag,
    Cursor* pos_cursor, size_t cnt, AcceptorInstOrRef&& acceptor) {
    detail::CheckCursor_(self, pos_cursor);

    LListNode* lln_head{ self.lln_head };

    auto& node_alctr{ meta::GetInstRefFromLike(self.node_alctr_like) };

    for (; 0 < cnt; --cnt) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(pos_cursor->lln != lln_head);

        LListNode* lln{ pos_cursor->lln };

        pos_cursor->lln = llist::GetR(lln);

        Node<Elem>* node{ ZETA_Core_MemberToStruct(Node<Elem>, lln, lln) };

        llist::Extract(&node->lln);

        self.ght.Extract(&node->ghtn);

        seq_endpoint::acceptor::Transfer(
            acceptor, lifecycle::DestructingObjToMemView<Elem>{ &node->elem },
            sizeof(Elem), 1);

        lifecycle::InvokeDestructor(*node);

        allocator::Deallocate(node_alctr, node);
    }
}

template <CntrTplParamList>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void dynamic_hash_table::Cntr<CntrTplArgList>::EraseAll(
    this meta::IsNonConstTypeWithoutReference auto&& self, assoc_cntr::Tag,
    AcceptorInstOrRef&& acceptor) {
    auto& node_alctr{ meta::GetInstRefFromLike(self.node_alctr_like) };

    for (;;) {
        LListNode* nxt_lln{ llist::GetR(self.lln_head) };

        if (nxt_lln == self.lln_head) { break; }

        Node<Elem>* nxt_node{ ZETA_Core_MemberToStruct(Node<Elem>, lln,
                                                       nxt_lln) };

        llist::Extract(nxt_lln);

        self.ght.Extract(&nxt_node->ghtn);

        seq_endpoint::acceptor::Transfer(
            acceptor,
            lifecycle::DestructingObjToMemView<Elem>{ &nxt_node->elem },
            sizeof(Elem), 1);

        lifecycle::InvokeDestructor(*nxt_node);

        allocator::Deallocate(node_alctr, nxt_node);
    }
}

template <CntrTplParamList>
constexpr void dynamic_hash_table::Cntr<CntrTplArgList>::CopyCursor(
    this Cntr const& self, assoc_cntr::Tag, Cursor* src_cursor,
    Cursor* dst_cursor) {
    detail::CheckCursor_(self, src_cursor);

    *dst_cursor = *src_cursor;
}

template <CntrTplParamList>
constexpr bool dynamic_hash_table::Cntr<CntrTplArgList>::AreEqualCursor(
    this Cntr const& self, assoc_cntr::Tag, Cursor const* cursor_a,
    Cursor const* cursor_b) {
    detail::CheckCursor_(self, cursor_a);
    detail::CheckCursor_(self, cursor_b);

    return cursor_a->lln == cursor_b->lln;
}

template <CntrTplParamList>
constexpr void dynamic_hash_table::Cntr<CntrTplArgList>::CursorStepL(
    this Cntr const& self, assoc_cntr::Tag, Cursor* cursor) {
    detail::CheckCursor_(self, cursor);

    cursor->lln = llist::GetL(cursor->lln);
}

template <CntrTplParamList>
constexpr void dynamic_hash_table::Cntr<CntrTplArgList>::CursorStepR(
    this Cntr const& self, assoc_cntr::Tag, Cursor* cursor) {
    detail::CheckCursor_(self, cursor);

    cursor->lln = llist::GetR(cursor->lln);
}

template <CntrTplParamList>
constexpr void dynamic_hash_table::Cntr<CntrTplArgList>::CursorAdvanceL(
    this Cntr const& self, assoc_cntr::Tag, Cursor* cursor, size_t step) {
    detail::CheckCursor_(self, cursor);

    for (; 0 < step; --step) { cursor->lln = llist::GetL(cursor->lln); }
}

template <CntrTplParamList>
constexpr void dynamic_hash_table::Cntr<CntrTplArgList>::CursorAdvanceR(
    this Cntr const& self, assoc_cntr::Tag, Cursor* cursor, size_t step) {
    detail::CheckCursor_(self, cursor);

    for (; 0 < step; --step) { cursor->lln = llist::GetR(cursor->lln); }
}

template <CntrTplParamList>
constexpr auto dynamic_hash_table::Cntr<CntrTplArgList>::GetEffFactor(
    this Cntr const& self, assoc_cntr::Tag) {
    detail::CheckCntr_(self);

    return self.ght.GetEffFactor(self.ght);
}

template <CntrTplParamList>
constexpr void dynamic_hash_table::Cntr<CntrTplArgList>::SanityCheck(
    this Cntr const& self, debug_utils::mem_recording::MemRecorder& table_mr,
    debug_utils::mem_recording::MemRecorder& node_mr) {
    detail::CheckCntr_(self);

    debug_utils::mem_recording::MemRecorder ghtn_mr;

    self.ght.SanityCheck(table_mr, ghtn_mr);

    debug_utils::mem_recording::MemRecorder re_ghtn_mr;

    node_mr.Add(self.lln_head, sizeof(LListNode));

    for (LListNode* lln{ self.lln_head };;) {
        lln = llist::GetR(lln);

        if (lln == self.lln_head) { break; }

        Node<Elem>* node{ ZETA_Core_MemberToStruct(Node<Elem>, lln, lln) };

        re_ghtn_mr.Add(&node->ghtn, sizeof(generic_hash_table::Node));
        node_mr.Add(node, sizeof(Node<Elem>));
    }

    re_ghtn_mr.InChargeOf(ghtn_mr);
    ghtn_mr.InChargeOf(re_ghtn_mr);
}

}  // namespace zeta::core

#pragma pop_macro("CntrTplArgList")
#pragma pop_macro("CntrTplParamList")
