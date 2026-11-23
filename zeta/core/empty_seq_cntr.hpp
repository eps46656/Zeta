#pragma once

#include <zeta/core/seq_cntr.hpp>

namespace zeta::core::empty_seq_cntr {

enum struct CursorPos : unsigned char {
    LBCursor,
    RBCursor,
};

struct Cursor {
    size_t idx;

    constexpr Cursor() = default;

    constexpr Cursor(seq_cntr::CursorLimit const& src_cursor);

    constexpr operator seq_cntr::CursorLimit(this Cursor const& self);

    constexpr Cursor& operator=(Cursor const& src_cursor) = default;

    constexpr Cursor& operator=(seq_cntr::CursorLimit const& src_cursor);
};

template <meta::IsNonConstObjectType Elem_>
struct Cntr {
    using Elem = Elem_;

    static constexpr meta::TypeWrapper<Elem> GetElemType(seq_cntr::Tag);

    static constexpr meta::TypeWrapper<Cursor> GetCursorType(seq_cntr::Tag);

    template <meta::IsAnySame<Cntr&, Cntr&&> TargetCntr>
    static constexpr seq_cntr::capability::Flag GetStaticEnabledCapabilityFlag(
        seq_cntr::Tag, meta::TypeWrapper<TargetCntr>);

    template <meta::IsAnySame<Cntr const&, Cntr const&&> TargetCntr>
    static constexpr seq_cntr::capability::Flag GetStaticEnabledCapabilityFlag(
        seq_cntr::Tag, meta::TypeWrapper<TargetCntr>);

    template <meta::IsAnySame<Cntr&, Cntr&&> TargetCntr>
    static constexpr seq_cntr::capability::Flag GetStaticDisabledCapabilityFlag(
        seq_cntr::Tag, meta::TypeWrapper<TargetCntr>);

    template <meta::IsAnySame<Cntr const&, Cntr const&&> TargetCntr>
    static constexpr seq_cntr::capability::Flag GetStaticDisabledCapabilityFlag(
        seq_cntr::Tag, meta::TypeWrapper<TargetCntr>);

    static constexpr seq_cntr::capability::Flag GetDynamicEnabledCapabilityFlag(
        seq_cntr::Tag);

    static constexpr seq_cntr::capability::Flag
        GetDynamicDisabledCapabilityFlag(seq_cntr::Tag);

    constexpr void* GetReferedInstPtr(this Cntr const& self, seq_cntr::Tag);

    static constexpr size_t GetElemCnt(seq_cntr::Tag);

    static constexpr size_t GetMaxElemCnt(seq_cntr::Tag);

    static constexpr void GetLBCursor(seq_cntr::Tag, Cursor* dst_cursor);

    static constexpr void GetRBCursor(seq_cntr::Tag, Cursor* dst_cursor);

    static constexpr void PeekL(
        seq_cntr::Tag, Cursor* dst_cursor,
        resolving::Packet<Elem, Elem>* resolving_packet);

    static constexpr void PeekR(
        seq_cntr::Tag, Cursor* dst_cursor,
        resolving::Packet<Elem, Elem>* resolving_packet);

    static constexpr void Refer(
        seq_cntr::Tag, size_t idx, Cursor* dst_cursor,
        resolving::Packet<Elem, Elem>* resolving_packet);

    static constexpr void Derefer(
        seq_cntr::Tag, Cursor const* pos_cursor,
        resolving::Packet<Elem, Elem>* resolving_packet);

    template <
        seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
    static constexpr void Read(seq_cntr::Tag, Cursor const* pos_cursor,
                               size_t cnt, AcceptorInstOrRef&& acceptor,
                               Cursor* dst_cursor);

    template <
        seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
    static constexpr void Write(seq_cntr::Tag, Cursor const* pos_cursor,
                                size_t cnt, ProviderInstOrRef&& provider,
                                Cursor* dst_cursor);

    template <
        seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
    static constexpr void ReadWrite(seq_cntr::Tag, Cursor const* pos_cursor,
                                    size_t cnt, AcceptorInstOrRef&& acceptor,
                                    Cursor* dst_cursor);

    template <
        seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
    static constexpr void Insert(seq_cntr::Tag, Cursor* pos_cursor, size_t cnt,
                                 ProviderInstOrRef&& provider,
                                 Cursor* dst_cursor);

    template <
        seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
    static constexpr void Erase(seq_cntr::Tag, Cursor* pos_cursor, size_t cnt,
                                AcceptorInstOrRef&& acceptor);

    template <
        seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
    static constexpr void EraseAll(seq_cntr::Tag, AcceptorInstOrRef&& acceptor);

    static constexpr void CopyCursor(seq_cntr::Tag, Cursor const* src_cursor,
                                     Cursor* dst_cursor);

    static constexpr bool AreEqualCursor(seq_cntr::Tag, Cursor const* cursor_a,
                                         Cursor const* cursor_b);

    static constexpr comparison::Ordering CompareCursor(seq_cntr::Tag,
                                                        Cursor const* cursor_a,
                                                        Cursor const* cursor_b);

    static constexpr size_t GetCursorDist(seq_cntr::Tag, Cursor const* cursor_a,
                                          Cursor const* cursor_b);

    static constexpr size_t GetCursorIdx(seq_cntr::Tag, Cursor const* cursor);

    static constexpr void CursorStepL(seq_cntr::Tag, Cursor* cursor);

    static constexpr void CursorStepR(seq_cntr::Tag, Cursor* cursor);

    static constexpr void CursorAdvanceL(seq_cntr::Tag, Cursor* cursor,
                                         size_t step);

    static constexpr void CursorAdvanceR(seq_cntr::Tag, Cursor* cursor,
                                         size_t step);
};

}  // namespace zeta::core::empty_seq_cntr
