#pragma once

#include <cstdlib>
#include <zeta/core/assoc_cntr.hpp>
#include <zeta/core/debug_hash_table.hpp>
#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/debug_utils/revision.ipp>
#include <zeta/core/define.hpp>
#include <zeta/core/function_ref.ipp>
#include <zeta/core/integral.hpp>
#include <zeta/core/poly_comparison.ipp>
#include <zeta/core/utils.ipp>

ZETA_Core_ClangdPreambleBarrier;

#pragma push_macro("CntrTplParamList")
#define CntrTplParamList                                                  \
    meta::IsNonConstObjectType Elem, hash::IsHasherLike<Elem> HasherLike, \
        comparison::IsComparatorLike<Elem, Elem> ComparatorLike

#pragma push_macro("CntrTplArgList")
#define CntrTplArgList Elem, HasherLike, ComparatorLike

namespace zeta::core {

namespace debug_hash_table::detail {

template <CntrTplParamList>
void CheckCntr_(Cntr<CntrTplArgList> const&) {}

template <CntrTplParamList>
void CheckCursor_(Cntr<CntrTplArgList> const& self,
                  typename Cntr<CntrTplArgList>::Cursor const* cursor) {
    (CheckCntr_)(self);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(cursor != nullptr);

#if ZETA_Core_DebugEnable
    ZETA_Core_DebugUtils_Diag_PromiseAssert(self.stamp == cursor->stamp);
#endif

    if (cursor->is_lb) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(cursor->iter ==
                                                self.hash_table.begin());
    }
}

}  // namespace debug_hash_table::detail

template <meta::IsNonConstObjectType Elem, hash::IsHasherLike<Elem> HasherLike>
constexpr unsigned long long
debug_hash_table::HasherProxy<Elem, HasherLike>::operator()(
    ObjWrapper const& obj_wrapper) const {
    return obj_wrapper.ptr == this->op_key_ptr
               ? this->op_key_hash_code
               : hash::Hash(meta::GetInstRefFromLike(this->hasher_like),
                            *static_cast<Elem const*>(obj_wrapper.ptr), 0);
}

template <meta::IsNonConstObjectType Elem,
          comparison::IsComparatorLike<Elem, Elem> ComparatorLike>
constexpr bool debug_hash_table::EqProxy<Elem, ComparatorLike>::operator()(
    ObjWrapper const& a, ObjWrapper const& b) const {
    bool a_is_op_key{ a.ptr == this->op_key_ptr };
    bool b_is_op_key{ b.ptr == this->op_key_ptr };

    switch ((static_cast<unsigned>(b_is_op_key) << 1) +
            (static_cast<unsigned>(a_is_op_key) << 0)) {
    case 0b00:
        return comparison::Compare(meta::GetInstRefFromLike(this->cmptr_like),
                                   comparison::OpTags::Equal{},
                                   *static_cast<Elem const*>(a.ptr),
                                   *static_cast<Elem const*>(b.ptr));
    case 0b01: return this->op_key_eq_elem_func(*this, this->op_key_ptr, a.ptr);
    case 0b10: return this->op_key_eq_elem_func(*this, this->op_key_ptr, b.ptr);
    case 0b11: return true;
    default: ZETA_Core_DebugUtils_Diag_Unreachable();
    }
}

template <CntrTplParamList>
constexpr debug_hash_table::Cursor<CntrTplArgList>::Cursor(
    assoc_cntr::CursorLimit const& src_cursor) {
    *this = src_cursor;
}

template <CntrTplParamList>
constexpr debug_hash_table::Cursor<CntrTplArgList>::operator assoc_cntr::
    CursorLimit(this Cursor const& self) {
    assoc_cntr::CursorLimit dst_cursor;

    std::memcpy(&dst_cursor, &self, sizeof(Cursor));

    return dst_cursor;
}

template <CntrTplParamList>
constexpr debug_hash_table::Cursor<CntrTplArgList>&
debug_hash_table::Cursor<CntrTplArgList>::operator=(
    assoc_cntr::CursorLimit const& src_cursor) {
    std::memcpy(this, &src_cursor, sizeof(Cursor));
    return *this;
}

template <CntrTplParamList>
template <typename HasherLikeInitArg, typename ComparatorLikeInitArg>
constexpr debug_hash_table::Cntr<CntrTplArgList>::Cntr(
    HasherLikeInitArg&& hasher_like_init_arg,
    ComparatorLikeInitArg&& cmptr_like_init_arg)
    : hash_table{
          0,  // bucket_size
          HasherProxy<Elem, HasherLike>{
              .hasher_like{ ZETA_Core_Lifecycle_UnpackConstructArgs(
                  HasherLike, HasherLikeInitArg, hasher_like_init_arg) },
              .op_key_ptr{ nullptr },
              .op_key_hash_code{ 0 },
          },
          EqProxy<Elem, ComparatorLike>{
              .cmptr_like{ ZETA_Core_Lifecycle_UnpackConstructArgs(
                  ComparatorLike, ComparatorLikeInitArg, cmptr_like_init_arg) },
              .op_key_ptr{ nullptr },
              .op_key_eq_elem_func{ nullptr },
          },
      }
#if ZETA_Core_DebugEnable
      ,
      stamp{ debug_utils::revision::GetStamp() }
#endif
{
}

template <CntrTplParamList>
constexpr debug_hash_table::Cntr<CntrTplArgList>::~Cntr() {
    detail::CheckCntr_(*this);
}

template <CntrTplParamList>
constexpr meta::TypeWrapper<
    typename debug_hash_table::Cntr<CntrTplArgList>::Elem>
debug_hash_table::Cntr<CntrTplArgList>::GetElemType(assoc_cntr::Tag) {
    return {};
}

template <CntrTplParamList>
constexpr meta::TypeWrapper<
    typename debug_hash_table::Cntr<CntrTplArgList>::Cursor>
debug_hash_table::Cntr<CntrTplArgList>::GetCursorType(assoc_cntr::Tag) {
    return {};
}

template <CntrTplParamList>
template <meta::IsAnySame<debug_hash_table::Cntr<CntrTplArgList>&,
                          debug_hash_table::Cntr<CntrTplArgList>&&>
              TargetCntr>
constexpr assoc_cntr::capability::Flag
debug_hash_table::Cntr<CntrTplArgList>::GetStaticEnabledCapabilityFlag(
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
template <meta::IsAnySame<debug_hash_table::Cntr<CntrTplArgList> const&,
                          debug_hash_table::Cntr<CntrTplArgList> const&&>
              TargetCntr>
constexpr assoc_cntr::capability::Flag
debug_hash_table::Cntr<CntrTplArgList>::GetStaticEnabledCapabilityFlag(
    assoc_cntr::Tag, meta::TypeWrapper<TargetCntr>) {
    return (GetStaticEnabledCapabilityFlag)(assoc_cntr::Tag{},
                                            meta::TypeWrapper<Cntr&>{}) &
           assoc_cntr::capability::const_cap_flag;
}

template <CntrTplParamList>
template <meta::IsAnySame<debug_hash_table::Cntr<CntrTplArgList>&,
                          debug_hash_table::Cntr<CntrTplArgList>&&>
              TargetCntr>
constexpr assoc_cntr::capability::Flag
debug_hash_table::Cntr<CntrTplArgList>::GetStaticDisabledCapabilityFlag(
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
template <meta::IsAnySame<debug_hash_table::Cntr<CntrTplArgList> const&,
                          debug_hash_table::Cntr<CntrTplArgList> const&&>
              TargetCntr>
constexpr assoc_cntr::capability::Flag
debug_hash_table::Cntr<CntrTplArgList>::GetStaticDisabledCapabilityFlag(
    assoc_cntr::Tag, meta::TypeWrapper<TargetCntr>) {
    return (GetStaticDisabledCapabilityFlag)(assoc_cntr::Tag{},
                                             meta::TypeWrapper<Cntr&>{}) |
           assoc_cntr::capability::non_const_cap_flag;
}

template <CntrTplParamList>
constexpr assoc_cntr::capability::Flag
debug_hash_table::Cntr<CntrTplArgList>::GetDynamicEnabledCapabilityFlag(
    assoc_cntr::Tag) {
    return assoc_cntr::capability::empty_cap_flag;
}

template <CntrTplParamList>
constexpr assoc_cntr::capability::Flag
debug_hash_table::Cntr<CntrTplArgList>::GetDynamicDisabledCapabilityFlag(
    assoc_cntr::Tag) {
    return assoc_cntr::capability::empty_cap_flag;
}

template <CntrTplParamList>
constexpr void* debug_hash_table::Cntr<CntrTplArgList>::GetReferedInstPtr(
    this Cntr const& self, assoc_cntr::Tag) {
    detail::CheckCntr_(self);
    return const_cast<void*>(static_cast<void const*>(&self));
}

template <CntrTplParamList>
constexpr size_t debug_hash_table::Cntr<CntrTplArgList>::GetElemCnt(
    this Cntr const& self, assoc_cntr::Tag) {
    detail::CheckCntr_(self);

    auto& hash_table{ self.hash_table };

    return hash_table.size();
}

template <CntrTplParamList>
constexpr size_t debug_hash_table::Cntr<CntrTplArgList>::GetMaxElemCnt(
    assoc_cntr::Tag) {
    return ZETA_Core_max_capacity;
}

template <CntrTplParamList>
constexpr void debug_hash_table::Cntr<CntrTplArgList>::GetLBCursor(
    this Cntr const& self, assoc_cntr::Tag, Cursor* dst_cursor) {
    detail::CheckCntr_(self);

    auto& hash_table{ self.hash_table };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_cursor != nullptr);

    auto beg_iter{ hash_table.begin() };

    dst_cursor->iter  = beg_iter;
    dst_cursor->is_lb = true;

#if ZETA_Core_DebugEnable
    dst_cursor->stamp = self.stamp;
#endif
}

template <CntrTplParamList>
constexpr void debug_hash_table::Cntr<CntrTplArgList>::GetRBCursor(
    this Cntr const& self, assoc_cntr::Tag, Cursor* dst_cursor) {
    detail::CheckCntr_(self);

    auto& hash_table{ self.hash_table };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_cursor != nullptr);

    auto end_iter{ hash_table.end() };

    dst_cursor->iter  = end_iter;
    dst_cursor->is_lb = hash_table.empty();

#if ZETA_Core_DebugEnable
    dst_cursor->stamp = self.stamp;
#endif
}

template <CntrTplParamList>
constexpr void debug_hash_table::Cntr<CntrTplArgList>::PeekL(
    this auto&& self, assoc_cntr::Tag, Cursor* dst_cursor,
    resolving::Packet<Elem, Elem>* resolving_packet) {
    detail::CheckCntr_(self);

    auto& hash_table{ self.hash_table };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_cursor != nullptr ||
                                            resolving_packet != nullptr);

    if (resolving_packet != nullptr) {
        resolving_packet->AssertResultIsNotResolved();
    }

    auto pos_iter{ hash_table.begin() };

    if (dst_cursor != nullptr) {
        dst_cursor->iter  = pos_iter;
        dst_cursor->is_lb = false;

#if ZETA_Core_DebugEnable
        dst_cursor->stamp = self.stamp;
#endif
    }

    if (resolving_packet == nullptr) { return; }

    Elem* elem{ hash_table.empty() ? nullptr
                                   : const_cast<Elem*>(static_cast<Elem const*>(
                                         pos_iter->ptr)) };

    if (resolving_packet != nullptr) {
        if (elem == nullptr) {
            resolving_packet->state.resolved = true;
        } else {
            resolving_packet->ResolveFromView(
                lifecycle::ForwardStorageView<decltype(self), Elem>{ elem },
                meta::AutoValueWrapper<true>{}, meta::AutoValueWrapper<true>{});
        }
    }
}

template <CntrTplParamList>
constexpr void debug_hash_table::Cntr<CntrTplArgList>::PeekR(
    this auto&& self, assoc_cntr::Tag, Cursor* dst_cursor,
    resolving::Packet<Elem, Elem>* resolving_packet) {
    detail::CheckCntr_(self);

    auto& hash_table{ self.hash_table };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_cursor != nullptr ||
                                            resolving_packet != nullptr);

    if (resolving_packet != nullptr) {
        resolving_packet->AssertResultIsNotResolved();
    }

    auto pos_iter{ hash_table.end() };
    bool is_lb{ hash_table.empty() };
    if (!is_lb) { --pos_iter; }

    if (dst_cursor != nullptr) {
        dst_cursor->iter  = pos_iter;
        dst_cursor->is_lb = is_lb;

#if ZETA_Core_DebugEnable
        dst_cursor->stamp = self.stamp;
#endif
    }

    if (resolving_packet == nullptr) { return; }

    Elem* elem{ hash_table.empty() ? nullptr
                                   : const_cast<Elem*>(static_cast<Elem const*>(
                                         pos_iter->ptr)) };

    if (resolving_packet != nullptr) {
        if (elem == nullptr) {
            resolving_packet->state.resolved = true;
        } else {
            resolving_packet->ResolveFromView(
                lifecycle::ForwardStorageView<decltype(self), Elem>{ elem },
                meta::AutoValueWrapper<true>{}, meta::AutoValueWrapper<true>{});
        }
    }
}

template <CntrTplParamList>
constexpr void debug_hash_table::Cntr<CntrTplArgList>::Derefer(
    this auto&& self, assoc_cntr::Tag, Cursor const* pos_cursor,
    resolving::Packet<Elem, Elem>* resolving_packet) {
    detail::CheckCursor_(self, pos_cursor);

    auto& hash_table{ self.hash_table };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(resolving_packet != nullptr);

    resolving_packet->AssertResultIsNotResolved();

    auto* elem{ pos_cursor->is_lb || pos_cursor->iter == hash_table.end()
                    ? nullptr
                    : const_cast<Elem*>(
                          static_cast<Elem const*>(pos_cursor->iter->ptr)) };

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
constexpr bool debug_hash_table::Cntr<CntrTplArgList>::Find(
    this auto&& self, assoc_cntr::Tag, Key const& key, Cursor* dst_cursor,
    resolving::Packet<Elem, Elem>* resolving_packet) {
    auto& hash_table{ self.hash_table };

    if (resolving_packet != nullptr) {
        resolving_packet->AssertResultIsNotResolved();
    }

    auto const& hasher_proxy{ hash_table.hash_function() };
    auto const& eq_proxy{ hash_table.key_eq() };

    ObjWrapper op_key_wrapper{ &key };

    hasher_proxy.op_key_ptr = op_key_wrapper.ptr;
    hasher_proxy.op_key_hash_code =
        hash::Hash(meta::GetInstRefFromLike(hasher_proxy.hasher_like), key, 0);

    eq_proxy.op_key_ptr = op_key_wrapper.ptr;
    eq_proxy.op_key_eq_elem_func =
        [](EqProxy<Elem, ComparatorLike> const& eq_proxy,
           void const* op_key_ptr, void const* elem_ptr) -> bool {
        return comparison::Compare(eq_proxy.cmptr_like,
                                   comparison::OpTags::Equal{},
                                   *static_cast<Key const*>(op_key_ptr),
                                   *static_cast<Elem const*>(elem_ptr));
    };

    auto pos_iter{ hash_table.find(op_key_wrapper) };
    bool is_lb{ pos_iter == hash_table.end() };

    if (dst_cursor != nullptr) {
        dst_cursor->iter  = pos_iter;
        dst_cursor->is_lb = hash_table.empty();

#if ZETA_Core_DebugEnable
        dst_cursor->stamp = self.stamp;
#endif
    }

    Elem* elem{ is_lb || pos_iter == hash_table.end()
                    ? nullptr
                    : const_cast<Elem*>(
                          static_cast<Elem const*>(pos_iter->ptr)) };

    if (resolving_packet != nullptr) {
        if (elem == nullptr) {
            resolving_packet->state.resolved = true;
        } else {
            resolving_packet->ResolveFromView(
                lifecycle::ForwardStorageView<decltype(self), Elem>{ elem },
                meta::AutoValueWrapper<true>{}, meta::AutoValueWrapper<true>{});
        }
    }

    hasher_proxy.op_key_ptr       = nullptr;
    hasher_proxy.op_key_hash_code = 0;

    eq_proxy.op_key_ptr          = nullptr;
    eq_proxy.op_key_eq_elem_func = nullptr;

    return elem != nullptr;
}

template <CntrTplParamList>
template <seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
constexpr void debug_hash_table::Cntr<CntrTplArgList>::Write(
    this meta::IsNonConstTypeWithoutReference auto&& self, assoc_cntr::Tag,
    Cursor* pos_cursor, ProviderInstOrRef&& provider, Cursor* dst_cursor) {
    detail::CheckCursor_(self, pos_cursor);

    auto& hash_table{ self.hash_table };

#if ZETA_Core_DebugEnable
    self.stamp = debug_utils::revision::GetStamp();
#endif

    auto pos_iter{ pos_cursor->iter };
    auto end_iter{ hash_table.end() };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(!pos_cursor->is_lb);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(pos_iter != end_iter);

    seq_endpoint::provider::Transfer(
        provider,
        lifecycle::ForwardStorageView<decltype(self), Elem>{
            const_cast<Elem*>(static_cast<Elem const*>(pos_iter->ptr)) },
        sizeof(Elem), 1);

#if ZETA_Core_DebugEnable
    pos_cursor->stamp = self.stamp;
#endif

    if (dst_cursor != nullptr) {
        *dst_cursor = *pos_cursor;
        ++dst_cursor->iter;
    }
}

template <CntrTplParamList>
template <typename Key,
          seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
constexpr void debug_hash_table::Cntr<CntrTplArgList>::Insert(
    this meta::IsNonConstTypeWithoutReference auto&& self, assoc_cntr::Tag,
    Key const& key, ProviderInstOrRef&& provider, Cursor* dst_cursor,
    resolving::Packet<Elem, Elem>* resolving_packet) {
    detail::CheckCntr_(self);

    auto& hash_table{ self.hash_table };

    if (resolving_packet != nullptr) {
        resolving_packet->AssertResultIsNotResolved();
    }

    auto const& hasher_proxy{ hash_table.hash_function() };

#if ZETA_Core_DebugEnable
    self.stamp = debug_utils::revision::GetStamp();
#endif

    ObjWrapper op_key_wrapper{ &key };

    hasher_proxy.op_key_ptr = op_key_wrapper.ptr;
    hasher_proxy.op_key_hash_code =
        hash::Hash(meta::GetInstRefFromLike(hasher_proxy.hasher_like), key, 0);

    auto pos_iter{ hash_table.insert(op_key_wrapper) };

    if (dst_cursor != nullptr) {
        dst_cursor->iter  = pos_iter;
        dst_cursor->is_lb = false;

#if ZETA_Core_DebugEnable
        dst_cursor->stamp = self.stamp;
#endif
    }

    static_cast<void const*&>(pos_iter->ptr) = std::malloc(sizeof(Elem));

    auto* elem{ const_cast<Elem*>(static_cast<Elem const*>(pos_iter->ptr)) };

    seq_endpoint::provider::Transfer(
        provider, lifecycle::ConstructingMemToObjView<Elem>{ elem },
        sizeof(Elem), 1);

    if (resolving_packet != nullptr) {
        resolving_packet->ResolveFromView(
            lifecycle::ForwardStorageView<decltype(self), Elem>{ elem },
            meta::AutoValueWrapper<true>{}, meta::AutoValueWrapper<true>{});
    }
}

template <CntrTplParamList>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void debug_hash_table::Cntr<CntrTplArgList>::PopL(
    this meta::IsNonConstTypeWithoutReference auto&& self, assoc_cntr::Tag,
    size_t cnt, AcceptorInstOrRef&& acceptor, Cursor* dst_cursor) {
    detail::CheckCntr_(self);

    auto& hash_table{ self.hash_table };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(cnt <= hash_table.size());

#if ZETA_Core_DebugEnable
    self.stamp = debug_utils::revision::GetStamp();
#endif

    auto pos_iter{ hash_table.begin() };

    for (size_t i{ 0 }; i < cnt; ++i) {
        Elem* elem{ const_cast<Elem*>(
            static_cast<Elem const*>(pos_iter->ptr)) };

        pos_iter = hash_table.erase(pos_iter);

        seq_endpoint::acceptor::Transfer(
            acceptor, lifecycle::DestructingObjToMemView<Elem>{ elem },
            sizeof(Elem), 1);

        std::free(elem);
    }

    if (dst_cursor != nullptr) {
        self.PeekL(assoc_cntr::Tag{}, dst_cursor, nullptr);
    }
}

template <CntrTplParamList>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void debug_hash_table::Cntr<CntrTplArgList>::PopR(
    this meta::IsNonConstTypeWithoutReference auto&& self, assoc_cntr::Tag,
    size_t cnt, AcceptorInstOrRef&& acceptor, Cursor* dst_cursor) {
    detail::CheckCntr_(self);

    auto& hash_table{ self.hash_table };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(cnt <= hash_table.size());

#if ZETA_Core_DebugEnable
    self.stamp = debug_utils::revision::GetStamp();
#endif

    for (size_t i{ 0 }; i < cnt; ++i) {
        auto pos_iter{ hash_table.end() };
        --pos_iter;

        Elem* elem{ const_cast<Elem*>(
            static_cast<Elem const*>(pos_iter->ptr)) };

        hash_table.erase(pos_iter);

        seq_endpoint::acceptor::Transfer(
            acceptor, lifecycle::DestructingObjToMemView<Elem>{ elem },
            sizeof(Elem), 1);

        std::free(elem);
    }

    if (dst_cursor != nullptr) {
        self.GetRBCursor(assoc_cntr::Tag{}, dst_cursor);
    }
}

template <CntrTplParamList>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void debug_hash_table::Cntr<CntrTplArgList>::Erase(
    this meta::IsNonConstTypeWithoutReference auto&& self, assoc_cntr::Tag,
    Cursor* pos_cursor, size_t cnt, AcceptorInstOrRef&& acceptor) {
    detail::CheckCursor_(self, pos_cursor);

    auto& hash_table{ self.hash_table };

#if ZETA_Core_DebugEnable
    self.stamp = debug_utils::revision::GetStamp();
#endif

    auto pos_iter{ pos_cursor->iter };
    auto end_iter{ hash_table.end() };

    for (; 0 < cnt; --cnt) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(pos_iter != end_iter);

        Elem* elem{ const_cast<Elem*>(
            static_cast<Elem const*>(pos_iter->ptr)) };

        pos_iter = hash_table.erase(pos_iter);

        seq_endpoint::acceptor::Transfer(
            acceptor, lifecycle::DestructingObjToMemView<Elem>{ elem },
            sizeof(Elem), 1);

        std::free(elem);
    }

    pos_cursor->iter  = pos_iter;
    pos_cursor->is_lb = hash_table.empty();

#if ZETA_Core_DebugEnable
    pos_cursor->stamp = self.stamp;
#endif
}

template <CntrTplParamList>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void debug_hash_table::Cntr<CntrTplArgList>::EraseAll(
    this meta::IsNonConstTypeWithoutReference auto&& self, assoc_cntr::Tag,
    AcceptorInstOrRef&& acceptor) {
    detail::CheckCntr_(self);

    auto& hash_table{ self.hash_table };

    for (auto iter{ hash_table.begin() }, end{ hash_table.end() };
         iter != end;) {
        seq_endpoint::acceptor::Transfer(
            acceptor,
            lifecycle::StorageView<lifecycle::StorageSemantics::RightObj, Elem>{
                &*iter },
            sizeof(Elem), 1);

        iter = hash_table.erase(iter);
    }
}

template <CntrTplParamList>
constexpr void debug_hash_table::Cntr<CntrTplArgList>::CopyCursor(
    this Cntr const& self, assoc_cntr::Tag, Cursor const* src_cursor,
    Cursor* dst_cursor) {
    detail::CheckCursor_(self, src_cursor);

    *dst_cursor = *src_cursor;
}

template <CntrTplParamList>
constexpr bool debug_hash_table::Cntr<CntrTplArgList>::AreEqualCursor(
    this Cntr const& self, assoc_cntr::Tag, Cursor const* cursor_a,
    Cursor const* cursor_b) {
    detail::CheckCntr_(self);

    detail::CheckCursor_(self, cursor_a);
    detail::CheckCursor_(self, cursor_b);

    return *cursor_a == *cursor_b;
}

template <CntrTplParamList>
constexpr void debug_hash_table::Cntr<CntrTplArgList>::CursorStepL(
    this Cntr const& self, assoc_cntr::Tag, Cursor* cursor) {
    detail::CheckCursor_(self, cursor);

    auto beg_iter{ self.hash_table.begin() };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(!cursor->is_lb);

    if (cursor->iter == beg_iter) {
        cursor->is_lb = false;
    } else {
        --cursor->iter;
    }
}

template <CntrTplParamList>
constexpr void debug_hash_table::Cntr<CntrTplArgList>::CursorStepR(
    this Cntr const& self, assoc_cntr::Tag, Cursor* cursor) {
    detail::CheckCursor_(self, cursor);

    auto end_iter{ self.hash_table.end() };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(cursor->iter != end_iter);

    ++cursor->iter;
}

template <CntrTplParamList>
constexpr void debug_hash_table::Cntr<CntrTplArgList>::CursorAdvanceL(
    this Cntr const& self, assoc_cntr::Tag, Cursor* cursor, size_t step) {
    for (; 0 < step; --step) { self.CursorStepL(assoc_cntr::Tag{}, cursor); }
}

template <CntrTplParamList>
constexpr void debug_hash_table::Cntr<CntrTplArgList>::CursorAdvanceR(
    this Cntr const& self, assoc_cntr::Tag, Cursor* cursor, size_t step) {
    for (; 0 < step; --step) { self.CursorStepR(assoc_cntr::Tag{}, cursor); }
}

}  // namespace zeta::core

#pragma pop_macro("CntrTplParamList")
#pragma pop_macro("CntrTplArgList")
