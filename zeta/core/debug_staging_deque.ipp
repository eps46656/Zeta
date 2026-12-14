#pragma once

#include <deque>
#include <zeta/core/comparison.hpp>
#include <zeta/core/debug_staging_deque.hpp>
#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/debug_utils/memory.ipp>
#include <zeta/core/debug_utils/revision.ipp>
#include <zeta/core/define.hpp>
#include <zeta/core/integral.hpp>
#include <zeta/core/meta.hpp>
#include <zeta/core/seq_cntr.hpp>
#include <zeta/core/seq_cntr.ipp>
#include <zeta/core/seq_cntr_utils.ipp>
#include <zeta/core/utils.hpp>

namespace zeta::core {

namespace debug_staging_deque::detail {

template <meta::IsNonConstObjectType Elem>
constexpr void CheckCntr_  // NOLINT(misc-use-internal-linkage)
    (Cntr<Elem> const& self) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(self.deque != nullptr);
}

template <meta::IsNonConstObjectType Elem>
constexpr void CheckCursor_  // NOLINT(misc-use-internal-linkage)
    (Cntr<Elem> const& self, Cursor const* cursor) {
    (CheckCntr_)(self);

    auto* deque{ self.deque };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        seq_cntr::op_check::CanRefer(cursor->idx, 1, deque->size()));
}

}  // namespace debug_staging_deque::detail

constexpr debug_staging_deque::Cursor::Cursor(
    seq_cntr::CursorLimit const& src_cursor) {
    *this = src_cursor;
}

constexpr debug_staging_deque::Cursor::operator seq_cntr::CursorLimit(
    this Cursor const& self) {
    seq_cntr::CursorLimit dst_cursor;

    std::memcpy(&dst_cursor, &self, sizeof(Cursor));

    return dst_cursor;
}

constexpr debug_staging_deque::Cursor& debug_staging_deque::Cursor::operator=(
    seq_cntr::CursorLimit const& src_cursor) {
    std::memcpy(this, &src_cursor, sizeof(Cursor));
    return *this;
}

template <meta::IsNonConstObjectType Elem>
constexpr debug_staging_deque::Cntr<Elem>::Cntr()
    : deque{ new std::deque<ElemWrapper<Elem>>{} }
#if ZETA_Core_DebugEnable
      ,
      stamp{ debug_utils::revision::GetStamp() }
#endif
{
}

template <meta::IsNonConstObjectType Elem>
constexpr debug_staging_deque::Cntr<Elem>::~Cntr() {
    delete this->deque;
}

template <meta::IsNonConstObjectType Elem>
constexpr meta::TypeWrapper<Elem> debug_staging_deque::Cntr<Elem>::GetElemType(
    seq_cntr::Tag) {
    return {};
}

template <meta::IsNonConstObjectType Elem>
constexpr meta::TypeWrapper<debug_staging_deque::Cursor>
debug_staging_deque::Cntr<Elem>::GetCursorType(seq_cntr::Tag) {
    return {};
}

template <meta::IsNonConstObjectType Elem>
template <meta::IsAnySame<debug_staging_deque::Cntr<Elem>&,
                          debug_staging_deque::Cntr<Elem>&&>
              TargetCntr>
constexpr seq_cntr::capability::Flag
debug_staging_deque::Cntr<Elem>::GetStaticEnabledCapabilityFlag(
    seq_cntr::Tag, meta::TypeWrapper<TargetCntr>) {
    return seq_cntr::capability::FlagBuilder{
        .GetElemCnt{ true },
        .GetMaxElemCnt{ true },

        .GetLBCursor{ true },
        .GetRBCursor{ true },

        .PeekL{ true },
        .PeekR{ true },

        .Refer{ true },
        .Derefer{ true },

        .Read{ true },
        .Write{ true },
        .ReadWrite{ true },

        .PushL{ true },
        .PushR{ true },
        .Insert{ true },

        .PopL{ true },
        .PopR{ true },
        .Erase{ true },
        .EraseAll{ true },

        .CopyCursor{ true },

        .AreEqualCursor{ true },
        .CompareCursor{ true },
        .GetCursorDist{ true },
        .GetCursorIdx{ true },

        .CursorStepL{ true },
        .CursorStepR{ true },

        .CursorAdvanceL{ true },
        .CursorAdvanceR{ true },
    }();
}

template <meta::IsNonConstObjectType Elem>
template <meta::IsAnySame<debug_staging_deque::Cntr<Elem> const&,
                          debug_staging_deque::Cntr<Elem> const&&>
              TargetCntr>
constexpr seq_cntr::capability::Flag
debug_staging_deque::Cntr<Elem>::GetStaticEnabledCapabilityFlag(
    seq_cntr::Tag, meta::TypeWrapper<TargetCntr>) {
    return (GetStaticEnabledCapabilityFlag)(seq_cntr::Tag{},
                                            meta::TypeWrapper<Cntr&>{}) &
           seq_cntr::capability::const_cap_flag;
}

template <meta::IsNonConstObjectType Elem>
template <meta::IsAnySame<debug_staging_deque::Cntr<Elem>&,
                          debug_staging_deque::Cntr<Elem>&&>
              TargetCntr>
constexpr seq_cntr::capability::Flag
debug_staging_deque::Cntr<Elem>::GetStaticDisabledCapabilityFlag(
    seq_cntr::Tag, meta::TypeWrapper<TargetCntr>) {
    return seq_cntr::capability::empty_cap_flag;
}

template <meta::IsNonConstObjectType Elem>
template <meta::IsAnySame<debug_staging_deque::Cntr<Elem> const&,
                          debug_staging_deque::Cntr<Elem> const&&>
              TargetCntr>
constexpr seq_cntr::capability::Flag
debug_staging_deque::Cntr<Elem>::GetStaticDisabledCapabilityFlag(
    seq_cntr::Tag, meta::TypeWrapper<TargetCntr>) {
    return seq_cntr::capability::non_const_cap_flag;
}

template <meta::IsNonConstObjectType Elem>
constexpr seq_cntr::capability::Flag
debug_staging_deque::Cntr<Elem>::GetDynamicEnabledCapabilityFlag(
    seq_cntr::Tag) {
    return seq_cntr::capability::empty_cap_flag;
}

template <meta::IsNonConstObjectType Elem>
constexpr seq_cntr::capability::Flag
debug_staging_deque::Cntr<Elem>::GetDynamicDisabledCapabilityFlag(
    seq_cntr::Tag) {
    return seq_cntr::capability::empty_cap_flag;
}

template <meta::IsNonConstObjectType Elem>
constexpr void* debug_staging_deque::Cntr<Elem>::GetReferedInstPtr(
    this Cntr const& self, seq_cntr::Tag) {
    return const_cast<void*>(static_cast<void const*>(&self));
}

template <meta::IsNonConstObjectType Elem>
constexpr size_t debug_staging_deque::Cntr<Elem>::GetElemCnt(
    this Cntr const& self, seq_cntr::Tag) {
    detail::CheckCntr_(self);

    return self.deque->size();
}

template <meta::IsNonConstObjectType Elem>
constexpr size_t debug_staging_deque::Cntr<Elem>::GetMaxElemCnt(
    this Cntr const& self, seq_cntr::Tag) {
    detail::CheckCntr_(self);

    return self.deque->max_size();
}

template <meta::IsNonConstObjectType Elem>
constexpr void debug_staging_deque::Cntr<Elem>::GetLBCursor(
    this Cntr const& self, seq_cntr::Tag, Cursor* dst_cursor) {
    detail::CheckCntr_(self);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_cursor != nullptr);

    dst_cursor->idx = static_cast<size_t>(-1);

#if ZETA_Core_DebugEnable
    dst_cursor->stamp = self.stamp;
#endif
}

template <meta::IsNonConstObjectType Elem>
constexpr void debug_staging_deque::Cntr<Elem>::GetRBCursor(
    this Cntr const& self, seq_cntr::Tag, Cursor* dst_cursor) {
    detail::CheckCntr_(self);

    auto* deque{ self.deque };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_cursor != nullptr);

    dst_cursor->idx = deque->size();

#if ZETA_Core_DebugEnable
    dst_cursor->stamp = self.stamp;
#endif
}

template <meta::IsNonConstObjectType Elem>
constexpr void debug_staging_deque::Cntr<Elem>::PeekL(
    this auto&& self, seq_cntr::Tag, Cursor* dst_cursor,
    resolving::Packet<Elem, Elem>* resolving_packet) {
    detail::CheckCntr_(self);

    auto* deque{ self.deque };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_cursor != nullptr ||
                                            resolving_packet != nullptr);

    if (resolving_packet != nullptr) {
        resolving_packet->AssertResultIsNotResolved();
    }

    if (dst_cursor != nullptr) {
        dst_cursor->idx = 0;

#if ZETA_Core_DebugEnable
        dst_cursor->stamp = self.stamp;
#endif
    }

    if (resolving_packet == nullptr) { return; }

    Elem* elem{ deque->empty() ? nullptr : deque->front().elem };

    if (elem == nullptr) {
        resolving_packet->state.resolved = true;
    } else {
        resolving_packet->ResolveFromView(
            lifecycle::ForwardStorageView<decltype(self), Elem>{ elem },
            meta::AutoValueWrapper<true>{}, meta::AutoValueWrapper<true>{});
    }
}

template <meta::IsNonConstObjectType Elem>
constexpr void debug_staging_deque::Cntr<Elem>::PeekR(
    this auto&& self, seq_cntr::Tag, Cursor* dst_cursor,
    resolving::Packet<Elem, Elem>* resolving_packet) {
    detail::CheckCntr_(self);

    auto* deque{ self.deque };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_cursor != nullptr ||
                                            resolving_packet != nullptr);

    if (resolving_packet != nullptr) {
        resolving_packet->AssertResultIsNotResolved();
    }

    if (dst_cursor != nullptr) {
        dst_cursor->idx = deque->size() - 1;

#if ZETA_Core_DebugEnable
        dst_cursor->stamp = self.stamp;
#endif
    }

    if (resolving_packet == nullptr) { return; }

    Elem* elem{ deque->empty() ? nullptr : deque->back().elem };

    if (elem == nullptr) {
        resolving_packet->state.resolved = true;
    } else {
        resolving_packet->ResolveFromView(
            lifecycle::ForwardStorageView<decltype(self), Elem>{ elem },
            meta::AutoValueWrapper<true>{}, meta::AutoValueWrapper<true>{});
    }
}

template <meta::IsNonConstObjectType Elem>
constexpr void debug_staging_deque::Cntr<Elem>::Refer(
    this auto&& self, seq_cntr::Tag, size_t idx, Cursor* dst_cursor,
    resolving::Packet<Elem, Elem>* resolving_packet) {
    detail::CheckCntr_(self);

    auto* deque{ self.deque };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        seq_cntr::op_check::CanRefer(idx, 1, deque->size()));

    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_cursor != nullptr ||
                                            resolving_packet != nullptr);

    if (resolving_packet != nullptr) {
        resolving_packet->AssertResultIsNotResolved();
    }

    if (dst_cursor != nullptr) {
        dst_cursor->idx = idx;

#if ZETA_Core_DebugEnable
        dst_cursor->stamp = self.stamp;
#endif
    }

    if (resolving_packet == nullptr) { return; }

    if (!seq_cntr::op_check::CanDerefer(idx, 1, deque->size())) {
        resolving_packet->state.resolved = true;
        return;
    }

    ElemWrapper<Elem>& elem_wrapper{ (*deque)[idx] };

    if (elem_wrapper.ref_idx != static_cast<size_t>(-1)) {
        resolving_packet->ResolveFromView(
            lifecycle::ForwardStorageView<decltype(self), Elem>{
                elem_wrapper.elem },
            meta::AutoValueWrapper<true>{}, meta::AutoValueWrapper<true>{});
    } else {
        resolving_packet->state.resolved = true;
    }
}

template <meta::IsNonConstObjectType Elem>
constexpr void debug_staging_deque::Cntr<Elem>::Derefer(
    this auto&& self, seq_cntr::Tag, Cursor const* pos_cursor,
    resolving::Packet<Elem, Elem>* resolving_packet) {
    detail::CheckCursor_(self, pos_cursor);

    auto* deque{ self.deque };

    size_t idx{ pos_cursor->idx };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        seq_cntr::op_check::CanRefer(idx, 1, deque->size()));

    ZETA_Core_DebugUtils_Diag_PromiseAssert(resolving_packet != nullptr);

    resolving_packet->AssertResultIsNotResolved();

    ElemWrapper<Elem>& elem_wrapper{ (*deque)[idx] };

    if (elem_wrapper.ref_idx == static_cast<size_t>(-1)) {
        resolving_packet->ResolveFromView(
            lifecycle::ForwardStorageView<decltype(self), Elem>{
                elem_wrapper.elem },
            meta::AutoValueWrapper<true>{}, meta::AutoValueWrapper<true>{});
    } else {
        resolving_packet->state.resolved = true;
    }
}

template <meta::IsNonConstObjectType Elem>
constexpr void debug_staging_deque::Cntr<Elem>::SetRefIdx(
    this auto&& self, seq_cntr::Tag, Cursor const* pos_cursor, size_t cnt,
    size_t ref_idx) {
    detail::CheckCursor_(self, pos_cursor);

    auto* deque{ self.deque };

    size_t idx{ pos_cursor->idx };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        seq_cntr::op_check::CanRefer(idx, cnt, deque->size()));

    if (ref_idx != static_cast<size_t>(-1)) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(seq_cntr::op_check::CanRefer(
            ref_idx, cnt, seq_cntr::max_max_elem_cnt));
    }

    for (; 0 < cnt; ++idx, --cnt) {
        ElemWrapper<Elem>& elem_wrapper{ (*deque)[idx] };

        elem_wrapper.ref_idx = ref_idx;

        if (ref_idx != static_cast<size_t>(-1)) { ++ref_idx; }
    }
}

namespace debug_staging_deque::detail {

enum struct ReadWriteOp_ : unsigned char {
    Read,
    Write,
    ReadWrite,
};

template <lifecycle::StorageSemantics cntr_semantics,
          meta::IsNonConstObjectType Elem, ReadWriteOp_ op,
          typename EndpointForm>
constexpr void ReadWrite_  // NOLINT(misc-use-internal-linkage)
    (lifecycle::StorageView<cntr_semantics, Cntr<Elem>> self_view,
     meta::ValueWrapper<ReadWriteOp_, op>, Cursor const* pos_cursor, size_t cnt,
     EndpointForm&& endpoint, Cursor* dst_cursor)
    requires requires {
        requires(cntr_semantics == lifecycle::StorageSemantics::LeftObj ||
                 cntr_semantics == lifecycle::StorageSemantics::ConstLeftObj ||
                 cntr_semantics == lifecycle::StorageSemantics::RightObj ||
                 cntr_semantics == lifecycle::StorageSemantics::ConstRightObj);

        requires(op == ReadWriteOp_::Read || op == ReadWriteOp_::Write ||
                 op == ReadWriteOp_::ReadWrite);

        requires meta::Implies(
            op == ReadWriteOp_::Read,
            seq_endpoint::acceptor::IsAcceptorInstOrRef<EndpointForm, Elem>);

        requires meta::Implies(
            op == ReadWriteOp_::Write,
            seq_endpoint::provider::IsProviderInstOrRef<EndpointForm, Elem>);

        requires meta::Implies(
            op == ReadWriteOp_::ReadWrite,
            seq_endpoint::acceptor::IsAcceptorInstOrRef<EndpointForm, Elem>);
    }
{
    ZETA_Core_DebugUtils_Diag_PromiseAssert(self_view.ptr != nullptr);

    auto& self{ *self_view.ptr };

    detail::CheckCursor_(self, pos_cursor);

    auto* deque{ self.deque };

    size_t beg{ pos_cursor->idx };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        seq_cntr::op_check::CanDerefer(beg, cnt, deque->size()));

    for (size_t idx{ beg }, end{ beg + cnt }; idx < end; ++idx) {
        ElemWrapper<Elem>& elem_wrapper{ (*deque)[idx] };

        lifecycle::StorageView<cntr_semantics, Elem> elem_view{
            elem_wrapper.elem
        };

        if constexpr (op == ReadWriteOp_::Read) {
            seq_endpoint::acceptor::Transfer(endpoint, elem_view, sizeof(Elem),
                                             1);
        } else if constexpr (op == ReadWriteOp_::Write) {
            seq_endpoint::provider::Transfer(endpoint, elem_view, sizeof(Elem),
                                             1);
            elem_wrapper.ref_idx = static_cast<size_t>(-1);
        } else if constexpr (op == ReadWriteOp_::ReadWrite) {
            seq_endpoint::acceptor::Transfer(endpoint, elem_view, sizeof(Elem),
                                             1);
            elem_wrapper.ref_idx = static_cast<size_t>(-1);
        } else {
            static_assert(false);
        }
    }

    if constexpr ((op == ReadWriteOp_::Write ||
                   op == ReadWriteOp_::ReadWrite) &&
                  (cntr_semantics == lifecycle::StorageSemantics::LeftObj ||
                   cntr_semantics == lifecycle::StorageSemantics::RightObj)) {
#if ZETA_Core_DebugEnable
        self.stamp        = debug_utils::revision::GetStamp();
        pos_cursor->stamp = self.stamp;
#endif
    }

    if (dst_cursor != nullptr) {
        dst_cursor->idx = beg + cnt;

#if ZETA_Core_DebugEnable
        dst_cursor->stamp = self.stamp;
#endif
    }
}

}  // namespace debug_staging_deque::detail

template <meta::IsNonConstObjectType Elem>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void debug_staging_deque::Cntr<Elem>::Read(
    this auto&& self, seq_cntr::Tag, Cursor const* pos_cursor, size_t cnt,
    AcceptorInstOrRef&& acceptor, Cursor* dst_cursor) {
    detail::ReadWrite_(
        lifecycle::MakeStorageView(meta::Forward<decltype(self)>(self)),
        meta::AutoValueWrapper<detail::ReadWriteOp_::Read>{}, pos_cursor, cnt,
        acceptor, dst_cursor);
}

template <meta::IsNonConstObjectType Elem>
template <seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
constexpr void debug_staging_deque::Cntr<Elem>::Write(
    this meta::IsNonConstTypeWithoutReference auto&& self, seq_cntr::Tag,
    Cursor const* pos_cursor, size_t cnt, ProviderInstOrRef&& provider,
    Cursor* dst_cursor) {
    detail::ReadWrite_(
        lifecycle::MakeStorageView(meta::Forward<decltype(self)>(self)),
        meta::AutoValueWrapper<detail::ReadWriteOp_::Write>{}, pos_cursor, cnt,
        provider, dst_cursor);
}

template <meta::IsNonConstObjectType Elem>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void debug_staging_deque::Cntr<Elem>::ReadWrite(
    this meta::IsNonConstTypeWithoutReference auto&& self, seq_cntr::Tag,
    Cursor const* pos_cursor, size_t cnt, AcceptorInstOrRef&& acceptor,
    Cursor* dst_cursor) {
    detail::ReadWrite_(
        lifecycle::MakeStorageView(meta::Forward<decltype(self)>(self)),
        meta::AutoValueWrapper<detail::ReadWriteOp_::ReadWrite>{}, pos_cursor,
        cnt, acceptor, dst_cursor);
}

template <meta::IsNonConstObjectType Elem>
template <seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
constexpr void debug_staging_deque::Cntr<Elem>::PushL(
    this meta::IsNonConstTypeWithoutReference auto&& self, seq_cntr::Tag,
    size_t cnt, ProviderInstOrRef&& provider, Cursor* dst_beg_cursor,
    Cursor* dst_end_cursor) {
    detail::CheckCntr_(self);

    auto* deque{ self.deque };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_beg_cursor == nullptr ||
                                            dst_end_cursor == nullptr ||
                                            dst_beg_cursor != dst_end_cursor);

    deque->insert(deque->begin(), cnt, { nullptr, static_cast<size_t>(-1) });

    for (size_t idx{ 0 }; idx < cnt; ++idx) {
        Elem* elem{ debug_utils::memory::Malloc<Elem>(sizeof(Elem)) };

        seq_endpoint::provider::Transfer(
            provider, lifecycle::ConstructingMemToObjView{ elem },
            static_cast<ptrdiff_t>(sizeof(Elem)), 1);

        ElemWrapper<Elem>& elem_wrapper{ (*deque)[idx] };

        elem_wrapper.ref_idx = static_cast<size_t>(-1);
        elem_wrapper.elem    = elem;
    }

    if (dst_beg_cursor != nullptr) {
        dst_beg_cursor->idx = 0;

#if ZETA_Core_DebugEnable
        dst_beg_cursor->stamp = self.stamp;
#endif
    }

    if (dst_end_cursor != nullptr) {
        dst_end_cursor->idx = cnt;

#if ZETA_Core_DebugEnable
        dst_end_cursor->stamp = self.stamp;
#endif
    }
}

template <meta::IsNonConstObjectType Elem>
template <seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
constexpr void debug_staging_deque::Cntr<Elem>::PushRefL(
    this meta::IsNonConstTypeWithoutReference auto&& self, seq_cntr::Tag,
    size_t cnt, ProviderInstOrRef&& provider, size_t ref_idx,
    Cursor* dst_beg_cursor, Cursor* dst_end_cursor) {
    detail::CheckCntr_(self);

    auto* deque{ self.deque };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_beg_cursor == nullptr ||
                                            dst_end_cursor == nullptr ||
                                            dst_beg_cursor != dst_end_cursor);

    deque->insert(deque->begin(), cnt, { nullptr, static_cast<size_t>(-1) });

    for (size_t idx{ 0 }; idx < cnt; ++idx, ++ref_idx) {
        Elem* elem{ debug_utils::memory::Malloc<Elem>(sizeof(Elem)) };

        seq_endpoint::provider::Transfer(
            provider, lifecycle::ConstructingMemToObjView{ elem },
            static_cast<ptrdiff_t>(sizeof(Elem)), 1);

        ElemWrapper<Elem>& elem_wrapper{ (*deque)[idx] };

        elem_wrapper.ref_idx = ref_idx;
        elem_wrapper.elem    = elem;
    }

    if (dst_beg_cursor != nullptr) {
        dst_beg_cursor->idx = 0;

#if ZETA_Core_DebugEnable
        dst_beg_cursor->stamp = self.stamp;
#endif
    }

    if (dst_end_cursor != nullptr) {
        dst_end_cursor->idx = cnt;

#if ZETA_Core_DebugEnable
        dst_end_cursor->stamp = self.stamp;
#endif
    }
}

template <meta::IsNonConstObjectType Elem>
template <seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
constexpr void debug_staging_deque::Cntr<Elem>::PushR(
    this meta::IsNonConstTypeWithoutReference auto&& self, seq_cntr::Tag,
    size_t cnt, ProviderInstOrRef&& provider, Cursor* dst_beg_cursor,
    Cursor* dst_end_cursor) {
    detail::CheckCntr_(self);

    auto* deque{ self.deque };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_beg_cursor == nullptr ||
                                            dst_end_cursor == nullptr ||
                                            dst_beg_cursor != dst_end_cursor);

    size_t old_elem_cnt{ deque->size() };

    deque->insert(deque->end(), cnt, { nullptr, static_cast<size_t>(-1) });

    for (size_t idx{ old_elem_cnt }; idx < deque->size(); ++idx) {
        Elem* elem{ debug_utils::memory::Malloc<Elem>(sizeof(Elem)) };

        seq_endpoint::provider::Transfer(
            provider, lifecycle::ConstructingMemToObjView{ elem },
            static_cast<ptrdiff_t>(sizeof(Elem)), 1);

        ElemWrapper<Elem>& elem_wrapper{ (*deque)[idx] };

        elem_wrapper.ref_idx = static_cast<size_t>(-1);
        elem_wrapper.elem    = elem;
    }

    if (dst_beg_cursor != nullptr) {
        dst_beg_cursor->idx = old_elem_cnt;

#if ZETA_Core_DebugEnable
        dst_beg_cursor->stamp = self.stamp;
#endif
    }

    if (dst_end_cursor != nullptr) {
        dst_end_cursor->idx = old_elem_cnt + cnt;

#if ZETA_Core_DebugEnable
        dst_end_cursor->stamp = self.stamp;
#endif
    }
}

template <meta::IsNonConstObjectType Elem>
template <seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
constexpr void debug_staging_deque::Cntr<Elem>::PushRefR(
    this meta::IsNonConstTypeWithoutReference auto&& self, seq_cntr::Tag,
    size_t cnt, ProviderInstOrRef&& provider, size_t ref_idx,
    Cursor* dst_beg_cursor, Cursor* dst_end_cursor) {
    detail::CheckCntr_(self);

    auto* deque{ self.deque };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_beg_cursor == nullptr ||
                                            dst_end_cursor == nullptr ||
                                            dst_beg_cursor != dst_end_cursor);

    size_t old_elem_cnt{ deque->size() };

    deque->insert(deque->end(), cnt, { nullptr, static_cast<size_t>(-1) });

    for (size_t idx{ old_elem_cnt }; idx < deque->size(); ++idx, ++ref_idx) {
        Elem* elem{ debug_utils::memory::Malloc<Elem>(sizeof(Elem)) };

        seq_endpoint::provider::Transfer(
            provider, lifecycle::ConstructingMemToObjView{ elem },
            static_cast<ptrdiff_t>(sizeof(Elem)), 1);

        ElemWrapper<Elem>& elem_wrapper{ (*deque)[idx] };

        elem_wrapper.ref_idx = ref_idx;
        elem_wrapper.elem    = elem;
    }

    if (dst_beg_cursor != nullptr) {
        dst_beg_cursor->idx = old_elem_cnt;

#if ZETA_Core_DebugEnable
        dst_beg_cursor->stamp = self.stamp;
#endif
    }

    if (dst_end_cursor != nullptr) {
        dst_end_cursor->idx = old_elem_cnt + cnt;

#if ZETA_Core_DebugEnable
        dst_end_cursor->stamp = self.stamp;
#endif
    }
}

template <meta::IsNonConstObjectType Elem>
template <seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
constexpr void debug_staging_deque::Cntr<Elem>::Insert(
    this meta::IsNonConstTypeWithoutReference auto&& self, seq_cntr::Tag,
    Cursor* pos_cursor, size_t cnt, ProviderInstOrRef&& provider,
    Cursor* dst_cursor) {
    detail::CheckCursor_(self, pos_cursor);

    auto* deque{ self.deque };

    size_t idx{ pos_cursor->idx };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(seq_cntr::op_check::CanInsert(
        idx, cnt, deque->size(), deque->max_size()));

#if ZETA_Core_DebugEnable
    self.stamp = debug_utils::revision::GetStamp();
#endif

    deque->insert(deque->begin() + static_cast<long long>(idx), cnt,
                  { nullptr, static_cast<size_t>(-1) });

    for (size_t i{ 0 }; i < cnt; ++i) {
        Elem* elem{ debug_utils::memory::Malloc<Elem>(sizeof(Elem)) };

        seq_endpoint::provider::Transfer(
            provider, lifecycle::ConstructingMemToObjView{ elem },
            static_cast<ptrdiff_t>(sizeof(Elem)), 1);

        ElemWrapper<Elem>& elem_wrapper{ (*deque)[idx + i] };

        elem_wrapper.ref_idx = static_cast<size_t>(-1);
        elem_wrapper.elem    = elem;
    }

#if ZETA_Core_DebugEnable
    pos_cursor->stamp = self.stamp;
#endif

    if (dst_cursor != nullptr) {
        dst_cursor->idx = idx + cnt;

#if ZETA_Core_DebugEnable
        dst_cursor->stamp = self.stamp;
#endif
    }
}

template <meta::IsNonConstObjectType Elem>
template <seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
constexpr void debug_staging_deque::Cntr<Elem>::InsertRef(
    this meta::IsNonConstTypeWithoutReference auto&& self, seq_cntr::Tag,
    Cursor* pos_cursor, size_t cnt, ProviderInstOrRef&& provider,
    size_t ref_idx, Cursor* dst_cursor) {
    detail::CheckCursor_(self, pos_cursor);

    auto* deque{ self.deque };

    size_t idx{ pos_cursor->idx };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(seq_cntr::op_check::CanInsert(
        idx, cnt, deque->size(), deque->max_size()));

#if ZETA_Core_DebugEnable
    self.stamp = debug_utils::revision::GetStamp();
#endif

    deque->insert(deque->begin() + static_cast<long long>(idx), cnt,
                  { nullptr, static_cast<size_t>(-1) });

    for (size_t i{ 0 }; i < cnt; ++i, ++ref_idx) {
        Elem* elem{ debug_utils::memory::Malloc<Elem>(sizeof(Elem)) };

        seq_endpoint::provider::Transfer(
            provider, lifecycle::ConstructingMemToObjView{ elem },
            static_cast<ptrdiff_t>(sizeof(Elem)), 1);

        ElemWrapper<Elem>& elem_wrapper{ (*deque)[idx + i] };

        elem_wrapper.ref_idx = ref_idx;
        elem_wrapper.elem    = elem;
    }

#if ZETA_Core_DebugEnable
    pos_cursor->stamp = self.stamp;
#endif

    if (dst_cursor != nullptr) {
        dst_cursor->idx = idx + cnt;

#if ZETA_Core_DebugEnable
        dst_cursor->stamp = self.stamp;
#endif
    }
}

template <meta::IsNonConstObjectType Elem>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void debug_staging_deque::Cntr<Elem>::PopL(
    this meta::IsNonConstTypeWithoutReference auto&& self, seq_cntr::Tag,
    size_t cnt, AcceptorInstOrRef&& acceptor, Cursor* dst_cursor) {
    detail::CheckCntr_(self);

    auto* deque{ self.deque };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        seq_cntr::op_check::CanPopL(cnt, deque->size()));

#if ZETA_Core_DebugEnable
    self.stamp = debug_utils::revision::GetStamp();
#endif

    while (0 < cnt--) {
        Elem* elem{ deque->front().elem };

        seq_endpoint::acceptor::Transfer(
            acceptor, lifecycle::DestructingObjToMemView{ elem },
            static_cast<ptrdiff_t>(sizeof(Elem)), 1);

        debug_utils::memory::Free(elem);

        deque->pop_front();
    }

    if (dst_cursor != nullptr) {
        dst_cursor->idx = 0;

#if ZETA_Core_DebugEnable
        dst_cursor->stamp = self.stamp;
#endif
    }
}

template <meta::IsNonConstObjectType Elem>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void debug_staging_deque::Cntr<Elem>::PopR(
    this meta::IsNonConstTypeWithoutReference auto&& self, seq_cntr::Tag,
    size_t cnt, AcceptorInstOrRef&& acceptor, Cursor* dst_cursor) {
    detail::CheckCntr_(self);

    auto* deque{ self.deque };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        seq_cntr::op_check::CanPopR(cnt, deque->size()));

#if ZETA_Core_DebugEnable
    self.stamp = debug_utils::revision::GetStamp();
#endif

    for (size_t i{ deque->size() - cnt }; i < deque->size(); ++i) {
        ElemWrapper<Elem>& elem_wrapper{ (*deque)[i] };

        seq_endpoint::acceptor::Transfer(
            acceptor, lifecycle::DestructingObjToMemView{ elem_wrapper.elem },
            static_cast<ptrdiff_t>(sizeof(Elem)), 1);

        debug_utils::memory::Free(elem_wrapper.elem);
    }

    deque->erase(deque->end() - static_cast<long long>(cnt), deque->end());

    if (dst_cursor != nullptr) {
        dst_cursor->idx = deque->size();

#if ZETA_Core_DebugEnable
        dst_cursor->stamp = self.stamp;
#endif
    }
}

template <meta::IsNonConstObjectType Elem>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void debug_staging_deque::Cntr<Elem>::Erase(
    this meta::IsNonConstTypeWithoutReference auto&& self, seq_cntr::Tag,
    Cursor* pos_cursor, size_t cnt, AcceptorInstOrRef&& acceptor) {
    detail::CheckCursor_(self, pos_cursor);

    auto* deque{ self.deque };

    size_t beg{ pos_cursor->idx };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        seq_cntr::op_check::CanErase(beg, cnt, deque->size()));

#if ZETA_Core_DebugEnable
    self.stamp = debug_utils::revision::GetStamp();
#endif

    size_t end{ beg + cnt };

    for (size_t idx{ beg }; idx < end; ++idx) {
        ElemWrapper<Elem>& elem_wrapper{ (*deque)[idx] };

        seq_endpoint::acceptor::Transfer(
            acceptor, lifecycle::DestructingObjToMemView{ elem_wrapper.elem },
            static_cast<ptrdiff_t>(sizeof(Elem)), 1);

        debug_utils::memory::Free(elem_wrapper.elem);
    }

    deque->erase(deque->begin() + static_cast<long long>(beg),
                 deque->begin() + static_cast<long long>(end));

#if ZETA_Core_DebugEnable
    pos_cursor->stamp = self.stamp;
#endif
}

template <meta::IsNonConstObjectType Elem>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void debug_staging_deque::Cntr<Elem>::EraseAll(
    this meta::IsNonConstTypeWithoutReference auto&& self, seq_cntr::Tag,
    AcceptorInstOrRef&& acceptor) {
    detail::CheckCntr_(self);

    auto* deque{ self.deque };

#if ZETA_Core_DebugEnable
    self.stamp = debug_utils::revision::GetStamp();
#endif

    for (Elem* elem : *deque) {
        seq_endpoint::acceptor::Transfer(
            acceptor, lifecycle::DestructingObjToMemView{ elem },
            static_cast<ptrdiff_t>(sizeof(Elem)), 1);

        debug_utils::memory::Free(elem);
    }

    deque->clear();
}

template <meta::IsNonConstObjectType Elem>
constexpr void debug_staging_deque::Cntr<Elem>::CopyCursor(
    this Cntr const& self, seq_cntr::Tag, Cursor const* src_cursor,
    Cursor* dst_cursor) {
    detail::CheckCursor_(self, src_cursor);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_cursor != nullptr);

    dst_cursor->idx = src_cursor->idx;

#if ZETA_Core_DebugEnable
    dst_cursor->stamp = self.stamp;
#endif
}

template <meta::IsNonConstObjectType Elem>
constexpr bool debug_staging_deque::Cntr<Elem>::AreEqualCursor(
    this Cntr const& self, seq_cntr::Tag, Cursor const* cursor_a,
    Cursor const* cursor_b) {
    return self.GetCursorIdx(seq_cntr::Tag{}, cursor_a) ==
           self.GetCursorIdx(seq_cntr::Tag{}, cursor_b);
}

template <meta::IsNonConstObjectType Elem>
constexpr comparison::Ordering debug_staging_deque::Cntr<Elem>::CompareCursor(
    this Cntr const& self, seq_cntr::Tag, Cursor const* cursor_a,
    Cursor const* cursor_b) {
    return comparison::BasicCompare(
        comparison::OpTags::Order{},
        self.GetCursorIdx(seq_cntr::Tag{}, cursor_a) + 1,
        self.GetCursorIdx(seq_cntr::Tag{}, cursor_b) + 1);
}

template <meta::IsNonConstObjectType Elem>
constexpr size_t debug_staging_deque::Cntr<Elem>::GetCursorDist(
    this Cntr const& self, seq_cntr::Tag, Cursor const* cursor_a,
    Cursor const* cursor_b) {
    return self.GetCursorIdx(seq_cntr::Tag{}, cursor_b) -
           self.GetCursorIdx(seq_cntr::Tag{}, cursor_a);
}

template <meta::IsNonConstObjectType Elem>
constexpr size_t debug_staging_deque::Cntr<Elem>::GetCursorIdx(
    this Cntr const& self, seq_cntr::Tag, Cursor const* cursor) {
    detail::CheckCntr_(self);

    return cursor->idx;
}

template <meta::IsNonConstObjectType Elem>
constexpr void debug_staging_deque::Cntr<Elem>::CursorStepL(
    this Cntr const& self, seq_cntr::Tag, Cursor* cursor) {
    self.CursorAdvanceL(seq_cntr::Tag{}, cursor, 1);
}

template <meta::IsNonConstObjectType Elem>
constexpr void debug_staging_deque::Cntr<Elem>::CursorStepR(
    this Cntr const& self, seq_cntr::Tag, Cursor* cursor) {
    self.CursorAdvanceR(seq_cntr::Tag{}, cursor, 1);
}

template <meta::IsNonConstObjectType Elem>
constexpr void debug_staging_deque::Cntr<Elem>::CursorAdvanceL(
    this Cntr const& self, seq_cntr::Tag, Cursor* cursor, size_t step) {
    detail::CheckCntr_(self);

    detail::CheckCursor_(self, cursor);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(step <= cursor->idx + 1);

    cursor->idx -= step;
}

template <meta::IsNonConstObjectType Elem>
constexpr void debug_staging_deque::Cntr<Elem>::CursorAdvanceR(
    this Cntr const& self, seq_cntr::Tag, Cursor* cursor, size_t step) {
    detail::CheckCntr_(self);

    auto* deque{ self.deque };

    detail::CheckCursor_(self, cursor);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(step <=
                                            deque->size() - cursor->idx);

    cursor->idx += step;
}

template <meta::IsNonConstObjectType Elem>
constexpr std::vector<seq_staging::Seg>
debug_staging_deque::Cntr<Elem>::GetCanonSeqStagingSchema(
    this Cntr const& self) {
    detail::CheckCntr_(self);

    auto* deque{ self.deque };

    seq_staging::SchemaBuilder seq_staging_schema_builder{
        true,  // ignore_empty_seg
        true,  // try_merge_dat_seg
        true,  // try_merge_ref_seg
    };

    for (auto iter{ deque->begin() }, end{ deque->end() }; iter != end;
         ++iter) {
        ElemWrapper<Elem>& elem_wrapper{ *iter };

        seq_staging_schema_builder.Append({
            .ref_beg{ elem_wrapper.ref_idx },
            .elem_cnt{ 1 },
        });
    }

    return seq_staging_schema_builder.schema;
}

}  // namespace zeta::core
