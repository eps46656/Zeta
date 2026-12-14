#pragma once

#include <deque>
#include <zeta/core/debug_utils/revision.hpp>
#include <zeta/core/define.hpp>
#include <zeta/core/integral.hpp>
#include <zeta/core/seq_cntr.hpp>
#include <zeta/core/seq_staging.hpp>

namespace zeta::core::debug_staging_deque {

struct Cursor {
    size_t idx;

#if ZETA_Core_DebugEnable
    mutable debug_utils::revision::Stamp stamp;
#endif

    constexpr Cursor() = default;

    constexpr Cursor(seq_cntr::CursorLimit const& src_cursor);

    constexpr operator seq_cntr::CursorLimit(this Cursor const& self);

    constexpr Cursor& operator=(Cursor const& src_cursor) = default;

    constexpr Cursor& operator=(seq_cntr::CursorLimit const& src_cursor);
};

template <meta::IsNonConstObjectType Elem_>
struct ElemWrapper {
    using Elem = Elem_;

    Elem* elem;
    size_t ref_idx;
};

template <meta::IsNonConstObjectType Elem_>
struct Cntr {
    using Elem = Elem_;

    std::deque<ElemWrapper<Elem>>* deque;

#if ZETA_Core_DebugEnable
    debug_utils::revision::Stamp stamp;
#endif

    constexpr Cntr();

    constexpr ~Cntr();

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

    constexpr size_t GetElemCnt(this Cntr const& self, seq_cntr::Tag);

    constexpr size_t GetMaxElemCnt(this Cntr const& self, seq_cntr::Tag);

    constexpr void GetLBCursor(this Cntr const& self, seq_cntr::Tag,
                               Cursor* dst_cursor);

    constexpr void GetRBCursor(this Cntr const& self, seq_cntr::Tag,
                               Cursor* dst_cursor);

    constexpr void PeekL(this auto&& self, seq_cntr::Tag, Cursor* dst_cursor,
                         resolving::Packet<Elem, Elem>* resolving_packet);

    constexpr void PeekR(this auto&& self, seq_cntr::Tag, Cursor* dst_cursor,
                         resolving::Packet<Elem, Elem>* resolving_packet);

    constexpr void Refer(this auto&& self, seq_cntr::Tag, size_t idx,
                         Cursor* dst_cursor,
                         resolving::Packet<Elem, Elem>* resolving_packet);

    constexpr void Derefer(this auto&& self, seq_cntr::Tag,
                           Cursor const* pos_cursor,
                           resolving::Packet<Elem, Elem>* resolving_packet);

    constexpr void SetRefIdx(this auto&& self, seq_cntr::Tag,
                             Cursor const* pos_cursor, size_t cnt,
                             size_t ref_idx);

    template <
        seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
    constexpr void Read(this auto&& self, seq_cntr::Tag,
                        Cursor const* pos_cursor, size_t cnt,
                        AcceptorInstOrRef&& acceptor, Cursor* dst_cursor);

    template <
        seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
    constexpr void Write(this meta::IsNonConstTypeWithoutReference auto&& self,
                         seq_cntr::Tag, Cursor const* pos_cursor, size_t cnt,
                         ProviderInstOrRef&& provider, Cursor* dst_cursor);

    template <
        seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
    constexpr void ReadWrite(
        this meta::IsNonConstTypeWithoutReference auto&& self, seq_cntr::Tag,
        Cursor const* pos_cursor, size_t cnt, AcceptorInstOrRef&& acceptor,
        Cursor* dst_cursor);

    template <
        seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
    constexpr void PushL(this meta::IsNonConstTypeWithoutReference auto&& self,
                         seq_cntr::Tag, size_t cnt,
                         ProviderInstOrRef&& provider, Cursor* dst_beg_cursor,
                         Cursor* dst_end_cursor);

    template <
        seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
    constexpr void PushRefL(
        this meta::IsNonConstTypeWithoutReference auto&& self, seq_cntr::Tag,
        size_t cnt, ProviderInstOrRef&& provider, size_t ref_idx,
        Cursor* dst_beg_cursor, Cursor* dst_end_cursor);

    template <
        seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
    constexpr void PushR(this meta::IsNonConstTypeWithoutReference auto&& self,
                         seq_cntr::Tag, size_t cnt,
                         ProviderInstOrRef&& provider, Cursor* dst_beg_cursor,
                         Cursor* dst_end_cursor);

    template <
        seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
    constexpr void PushRefR(
        this meta::IsNonConstTypeWithoutReference auto&& self, seq_cntr::Tag,
        size_t cnt, ProviderInstOrRef&& provider, size_t ref_idx,
        Cursor* dst_beg_cursor, Cursor* dst_end_cursor);

    template <
        seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
    constexpr void Insert(this meta::IsNonConstTypeWithoutReference auto&& self,
                          seq_cntr::Tag, Cursor* pos_cursor, size_t cnt,
                          ProviderInstOrRef&& provider, Cursor* dst_cursor);

    template <
        seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
    constexpr void InsertRef(
        this meta::IsNonConstTypeWithoutReference auto&& self, seq_cntr::Tag,
        Cursor* pos_cursor, size_t cnt, ProviderInstOrRef&& provider,
        size_t ref_idx, Cursor* dst_cursor);

    template <
        seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
    constexpr void PopL(this meta::IsNonConstTypeWithoutReference auto&& self,
                        seq_cntr::Tag, size_t cnt, AcceptorInstOrRef&& acceptor,
                        Cursor* dst_cursor);

    template <
        seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
    constexpr void PopR(this meta::IsNonConstTypeWithoutReference auto&& self,
                        seq_cntr::Tag, size_t cnt, AcceptorInstOrRef&& acceptor,
                        Cursor* dst_cursor);

    template <
        seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
    constexpr void Erase(this meta::IsNonConstTypeWithoutReference auto&& self,
                         seq_cntr::Tag, Cursor* pos_cursor, size_t cnt,
                         AcceptorInstOrRef&& acceptor);

    template <
        seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
    constexpr void EraseAll(
        this meta::IsNonConstTypeWithoutReference auto&& self, seq_cntr::Tag,
        AcceptorInstOrRef&& acceptor);

    constexpr void CopyCursor(this Cntr const& self, seq_cntr::Tag,
                              Cursor const* src_cursor, Cursor* dst_cursor);

    constexpr bool AreEqualCursor(this Cntr const& self, seq_cntr::Tag,
                                  Cursor const* cursor_a,
                                  Cursor const* cursor_b);

    constexpr comparison::Ordering CompareCursor(this Cntr const& self,
                                                 seq_cntr::Tag,
                                                 Cursor const* cursor_a,
                                                 Cursor const* cursor_b);

    constexpr size_t GetCursorDist(this Cntr const& self, seq_cntr::Tag,
                                   Cursor const* cursor_a,
                                   Cursor const* cursor_b);

    constexpr size_t GetCursorIdx(this Cntr const& self, seq_cntr::Tag,
                                  Cursor const* cursor);

    constexpr void CursorStepL(this Cntr const& self, seq_cntr::Tag,
                               Cursor* cursor);

    constexpr void CursorStepR(this Cntr const& self, seq_cntr::Tag,
                               Cursor* cursor);

    constexpr void CursorAdvanceL(this Cntr const& self, seq_cntr::Tag,
                                  Cursor* cursor, size_t step);

    constexpr void CursorAdvanceR(this Cntr const& self, seq_cntr::Tag,
                                  Cursor* cursor, size_t step);

    constexpr std::vector<seq_staging::Seg> GetCanonSeqStagingSchema(
        this Cntr const& self);
};

}  // namespace zeta::core::debug_staging_deque
