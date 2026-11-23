#pragma once

#include <zeta/core/comparison.hpp>
#include <zeta/core/comparison.ipp>
#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/empty_seq_cntr.hpp>
#include <zeta/core/meta.hpp>
#include <zeta/core/seq_cntr.hpp>
#include <zeta/core/utils.hpp>

namespace zeta::core {

namespace empty_seq_cntr::detail {

constexpr void CheckCursor_  // NOLINT(misc-use-internal-linkage)
    (Cursor const* cursor) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        cursor->idx == static_cast<size_t>(-1) || cursor->idx == 0);
}

}  // namespace empty_seq_cntr::detail

constexpr empty_seq_cntr::Cursor::Cursor(seq_cntr::CursorLimit const&) {}

constexpr empty_seq_cntr::Cursor::operator seq_cntr::CursorLimit(
    this Cursor const& self) {
    seq_cntr::CursorLimit dst_cursor;

    std::memcpy(&dst_cursor, &self, sizeof(Cursor));

    return dst_cursor;
}

constexpr empty_seq_cntr::Cursor& empty_seq_cntr::Cursor::operator=(
    seq_cntr::CursorLimit const& src_cursor) {
    std::memcpy(this, &src_cursor, sizeof(Cursor));
    return *this;
}

template <meta::IsNonConstObjectType Elem>
constexpr meta::TypeWrapper<Elem> empty_seq_cntr::Cntr<Elem>::GetElemType(
    seq_cntr::Tag) {
    return {};
}

template <meta::IsNonConstObjectType Elem>
constexpr meta::TypeWrapper<empty_seq_cntr::Cursor>
empty_seq_cntr::Cntr<Elem>::GetCursorType(seq_cntr::Tag) {
    return {};
}

template <meta::IsNonConstObjectType Elem>
template <
    meta::IsAnySame<empty_seq_cntr::Cntr<Elem>&, empty_seq_cntr::Cntr<Elem>&&>
        TargetCntr>
constexpr seq_cntr::capability::Flag
empty_seq_cntr::Cntr<Elem>::GetStaticEnabledCapabilityFlag(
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

        .PushL{ false },
        .PushR{ false },
        .Insert{ true },

        .PopL{ false },
        .PopR{ false },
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
template <meta::IsAnySame<empty_seq_cntr::Cntr<Elem> const&,
                          empty_seq_cntr::Cntr<Elem> const&&>
              TargetCntr>
constexpr seq_cntr::capability::Flag
empty_seq_cntr::Cntr<Elem>::GetStaticEnabledCapabilityFlag(
    seq_cntr::Tag, meta::TypeWrapper<TargetCntr>) {
    return (GetStaticEnabledCapabilityFlag)(seq_cntr::Tag{},
                                            meta::TypeWrapper<Cntr&>{}) &
           seq_cntr::capability::const_cap_flag;
}

template <meta::IsNonConstObjectType Elem>
template <
    meta::IsAnySame<empty_seq_cntr::Cntr<Elem>&, empty_seq_cntr::Cntr<Elem>&&>
        TargetCntr>
constexpr seq_cntr::capability::Flag
empty_seq_cntr::Cntr<Elem>::GetStaticDisabledCapabilityFlag(
    seq_cntr::Tag, meta::TypeWrapper<TargetCntr>) {
    return seq_cntr::capability::FlagBuilder{
        .GetElemCnt{ false },
        .GetMaxElemCnt{ false },

        .GetLBCursor{ false },
        .GetRBCursor{ false },

        .PeekL{ false },
        .PeekR{ false },

        .Refer{ false },
        .Derefer{ false },

        .Read{ false },
        .Write{ false },
        .ReadWrite{ false },

        .PushL{ true },
        .PushR{ true },
        .Insert{ false },

        .PopL{ true },
        .PopR{ true },
        .Erase{ false },
        .EraseAll{ false },

        .CopyCursor{ false },

        .AreEqualCursor{ false },
        .CompareCursor{ false },
        .GetCursorDist{ false },
        .GetCursorIdx{ false },

        .CursorStepL{ false },
        .CursorStepR{ false },

        .CursorAdvanceL{ false },
        .CursorAdvanceR{ false },
    }();
}

template <meta::IsNonConstObjectType Elem>
template <meta::IsAnySame<empty_seq_cntr::Cntr<Elem> const&,
                          empty_seq_cntr::Cntr<Elem> const&&>
              TargetCntr>
constexpr seq_cntr::capability::Flag
empty_seq_cntr::Cntr<Elem>::GetStaticDisabledCapabilityFlag(
    seq_cntr::Tag, meta::TypeWrapper<TargetCntr>) {
    return seq_cntr::capability::non_const_cap_flag;
}

template <meta::IsNonConstObjectType Elem>
constexpr seq_cntr::capability::Flag
empty_seq_cntr::Cntr<Elem>::GetDynamicEnabledCapabilityFlag(seq_cntr::Tag) {
    return seq_cntr::capability::empty_cap_flag;
}

template <meta::IsNonConstObjectType Elem>
constexpr seq_cntr::capability::Flag
empty_seq_cntr::Cntr<Elem>::GetDynamicDisabledCapabilityFlag(seq_cntr::Tag) {
    return seq_cntr::capability::empty_cap_flag;
}

template <meta::IsNonConstObjectType Elem>
constexpr void* empty_seq_cntr::Cntr<Elem>::GetReferedInstPtr(
    this Cntr const& self, seq_cntr::Tag) {
    return const_cast<void*>(static_cast<void const*>(&self));
}

template <meta::IsNonConstObjectType Elem>
constexpr size_t empty_seq_cntr::Cntr<Elem>::GetElemCnt(seq_cntr::Tag) {
    return 0;
}

template <meta::IsNonConstObjectType Elem>
constexpr size_t empty_seq_cntr::Cntr<Elem>::GetMaxElemCnt(seq_cntr::Tag) {
    return 0;
}

template <meta::IsNonConstObjectType Elem>
constexpr void empty_seq_cntr::Cntr<Elem>::GetLBCursor(seq_cntr::Tag,
                                                       Cursor* dst_cursor) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_cursor != nullptr);

    dst_cursor->idx = static_cast<size_t>(-1);
}

template <meta::IsNonConstObjectType Elem>
constexpr void empty_seq_cntr::Cntr<Elem>::GetRBCursor(seq_cntr::Tag,
                                                       Cursor* dst_cursor) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_cursor != nullptr);

    dst_cursor->idx = 0;
}

template <meta::IsNonConstObjectType Elem>
constexpr void empty_seq_cntr::Cntr<Elem>::PeekL(
    seq_cntr::Tag, Cursor* dst_cursor,
    resolving::Packet<Elem, Elem>* resolving_packet) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_cursor != nullptr ||
                                            resolving_packet != nullptr);

    if (dst_cursor != nullptr) { dst_cursor->idx = 0; }

    if (resolving_packet != nullptr) {
        resolving_packet->AssertResultIsNotResolved();
        resolving_packet->state.resolved = true;
    }
}

template <meta::IsNonConstObjectType Elem>
constexpr void empty_seq_cntr::Cntr<Elem>::PeekR(
    seq_cntr::Tag, Cursor* dst_cursor,
    resolving::Packet<Elem, Elem>* resolving_packet) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_cursor != nullptr ||
                                            resolving_packet != nullptr);
    if (dst_cursor != nullptr) { dst_cursor->idx = static_cast<size_t>(-1); }

    if (resolving_packet != nullptr) {
        resolving_packet->AssertResultIsNotResolved();
        resolving_packet->state.resolved = true;
    }
}

template <meta::IsNonConstObjectType Elem>
constexpr void empty_seq_cntr::Cntr<Elem>::Refer(
    seq_cntr::Tag, size_t idx, Cursor* dst_cursor,
    resolving::Packet<Elem, Elem>* resolving_packet) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        seq_cntr::op_check::CanRefer(idx, 1, 0));

    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_cursor != nullptr ||
                                            resolving_packet != nullptr);

    if (dst_cursor != nullptr) { dst_cursor->idx = idx; }

    if (resolving_packet != nullptr) {
        resolving_packet->AssertResultIsNotResolved();
        resolving_packet->state.resolved = true;
    }
}

template <meta::IsNonConstObjectType Elem>
constexpr void empty_seq_cntr::Cntr<Elem>::Derefer(
    seq_cntr::Tag, Cursor const* pos_cursor,
    resolving::Packet<Elem, Elem>* resolving_packet) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(pos_cursor != nullptr);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(resolving_packet != nullptr);

    detail::CheckCursor_(pos_cursor);

    size_t idx{ pos_cursor->idx };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        seq_cntr::op_check::CanDerefer(idx, 1, 0));

    resolving_packet->AssertResultIsNotResolved();
    resolving_packet->state.resolved = true;
}

template <meta::IsNonConstObjectType Elem>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void empty_seq_cntr::Cntr<Elem>::Read(seq_cntr::Tag,
                                                Cursor const* pos_cursor,
                                                size_t cnt, AcceptorInstOrRef&&,
                                                Cursor*) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(pos_cursor != nullptr);

    size_t idx{ pos_cursor->idx };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        seq_cntr::op_check::CanDerefer(idx, cnt, 0));
}

template <meta::IsNonConstObjectType Elem>
template <seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
constexpr void empty_seq_cntr::Cntr<Elem>::Write(seq_cntr::Tag,
                                                 Cursor const* pos_cursor,
                                                 size_t cnt,
                                                 ProviderInstOrRef&&, Cursor*) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(pos_cursor != nullptr);

    size_t idx{ pos_cursor->idx };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        seq_cntr::op_check::CanDerefer(idx, cnt, 0));
}

template <meta::IsNonConstObjectType Elem>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void empty_seq_cntr::Cntr<Elem>::ReadWrite(seq_cntr::Tag,
                                                     Cursor const* pos_cursor,
                                                     size_t cnt,
                                                     AcceptorInstOrRef&&,
                                                     Cursor*) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(pos_cursor != nullptr);

    size_t idx{ pos_cursor->idx };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        seq_cntr::op_check::CanDerefer(idx, cnt, 0));
}

template <meta::IsNonConstObjectType Elem>
template <seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
constexpr void empty_seq_cntr::Cntr<Elem>::Insert(seq_cntr::Tag,
                                                  Cursor* pos_cursor,
                                                  size_t cnt,
                                                  ProviderInstOrRef&&,
                                                  Cursor*) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(pos_cursor != nullptr);

    size_t idx{ pos_cursor->idx };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        seq_cntr::op_check::CanInsert(idx, cnt, 0, 0));
}

template <meta::IsNonConstObjectType Elem>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void empty_seq_cntr::Cntr<Elem>::Erase(seq_cntr::Tag,
                                                 Cursor* pos_cursor, size_t cnt,
                                                 AcceptorInstOrRef&&) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(pos_cursor != nullptr);

    size_t idx{ pos_cursor->idx };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        seq_cntr::op_check::CanErase(idx, cnt, 0));
}

template <meta::IsNonConstObjectType Elem>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void empty_seq_cntr::Cntr<Elem>::EraseAll(seq_cntr::Tag,
                                                    AcceptorInstOrRef&&) {}

template <meta::IsNonConstObjectType Elem>
constexpr void empty_seq_cntr::Cntr<Elem>::CopyCursor(seq_cntr::Tag,
                                                      Cursor const* src_cursor,
                                                      Cursor* dst_cursor) {
    detail::CheckCursor_(src_cursor);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_cursor != nullptr);

    dst_cursor->idx = src_cursor->idx;
}

template <meta::IsNonConstObjectType Elem>
constexpr bool empty_seq_cntr::Cntr<Elem>::AreEqualCursor(
    seq_cntr::Tag, Cursor const* cursor_a, Cursor const* cursor_b) {
    detail::CheckCursor_(cursor_a);
    detail::CheckCursor_(cursor_b);

    return cursor_a->idx == cursor_b->idx;
}

template <meta::IsNonConstObjectType Elem>
constexpr comparison::Ordering empty_seq_cntr::Cntr<Elem>::CompareCursor(
    seq_cntr::Tag, Cursor const* cursor_a, Cursor const* cursor_b) {
    detail::CheckCursor_(cursor_a);
    detail::CheckCursor_(cursor_b);

    return comparison::BasicCompare(comparison::OpTags::Order{},
                                    cursor_a->idx + 1, cursor_b->idx + 1);
}

template <meta::IsNonConstObjectType Elem>
constexpr size_t empty_seq_cntr::Cntr<Elem>::GetCursorDist(
    seq_cntr::Tag, Cursor const* cursor_a, Cursor const* cursor_b) {
    detail::CheckCursor_(cursor_a);
    detail::CheckCursor_(cursor_b);

    return cursor_b->idx - cursor_a->idx;
}

template <meta::IsNonConstObjectType Elem>
constexpr size_t empty_seq_cntr::Cntr<Elem>::GetCursorIdx(
    seq_cntr::Tag, Cursor const* cursor) {
    detail::CheckCursor_(cursor);

    return cursor->idx;
}

template <meta::IsNonConstObjectType Elem>
constexpr void empty_seq_cntr::Cntr<Elem>::CursorStepL(seq_cntr::Tag,
                                                       Cursor* cursor) {
    (CursorAdvanceL)(seq_cntr::Tag{}, cursor, 1);
}

template <meta::IsNonConstObjectType Elem>
constexpr void empty_seq_cntr::Cntr<Elem>::CursorStepR(seq_cntr::Tag,
                                                       Cursor* cursor) {
    (CursorAdvanceR)(seq_cntr::Tag{}, cursor, 1);
}

template <meta::IsNonConstObjectType Elem>
constexpr void empty_seq_cntr::Cntr<Elem>::CursorAdvanceL(seq_cntr::Tag,
                                                          Cursor* cursor,
                                                          size_t step) {
    detail::CheckCursor_(cursor);

    size_t idx{ cursor->idx };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        seq_cntr::op_check::CanAdvanceL(idx, step, 0));

    cursor->idx -= step;
}

template <meta::IsNonConstObjectType Elem>
constexpr void empty_seq_cntr::Cntr<Elem>::CursorAdvanceR(seq_cntr::Tag,
                                                          Cursor* cursor,
                                                          size_t step) {
    detail::CheckCursor_(cursor);

    size_t idx{ cursor->idx };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        seq_cntr::op_check::CanAdvanceR(idx, step, 0));

    cursor->idx += step;
}

}  // namespace zeta::core
