#pragma once

#include <zeta/core/poly_seq_endpoint.hpp>
#include <zeta/core/seq_cntr.hpp>
#include <zeta/core/type_identity.hpp>

namespace zeta::core::poly_seq_cntr {

template <meta::IsNonQualObjectType Elem>
struct Cntr {
    struct SemanticsIdx {
        static constexpr size_t left{ 0 };
        static constexpr size_t const_left{ 1 };
        static constexpr size_t right{ 2 };
        static constexpr size_t right_const{ 3 };
    };

    size_t max_elem_cnt;

    seq_cntr::capability::Flag de_cap_flags[4];
    seq_cntr::capability::Flag dd_cap_flags[4];
    seq_cntr::VTable<Elem> const* vtables[4];

    void* target_cntr;

    constexpr Cntr();

    constexpr Cntr(Cntr&) = default;

    constexpr Cntr(Cntr const&) = default;

    constexpr Cntr(Cntr&&) = default;

    template <seq_cntr::IsSeqCntrInstOrRef TargetCntrInstOrRef>
    constexpr Cntr(TargetCntrInstOrRef&& target_cntr);

    constexpr Cntr& operator=(Cntr const&) = default;

    template <seq_cntr::IsSeqCntrInstOrRef TargetCntrInstOrRef>
    constexpr void Set(this Cntr& self, TargetCntrInstOrRef&& target_cntr)
        requires meta::IsSame<
            Elem, meta::GetTypeWrapperType<
                      decltype(seq_cntr::GetElemType<meta::RemoveConstReference<
                                   TargetCntrInstOrRef>>())>>;

    template <meta::IsAnySame<Cntr&, Cntr const&, Cntr&&, Cntr const&&> CntrRef>
    static constexpr seq_cntr::capability::Flag GetStaticEnabledCapabilityFlag(
        seq_cntr::Tag, meta::TypeWrapper<CntrRef>);

    template <meta::IsAnySame<Cntr&, Cntr const&, Cntr&&, Cntr const&&> CntrRef>
    static constexpr seq_cntr::capability::Flag GetStaticDisabledCapabilityFlag(
        seq_cntr::Tag, meta::TypeWrapper<CntrRef>);

    constexpr seq_cntr::capability::Flag GetDynamicEnabledCapabilityFlag(
        this auto&& self, seq_cntr::Tag);

    constexpr seq_cntr::capability::Flag GetDynamicDisabledCapabilityFlag(
        this auto&& self, seq_cntr::Tag);

    static constexpr meta::TypeWrapper<Elem> GetElemType(seq_cntr::Tag);

    static constexpr meta::TypeWrapper<seq_cntr::CursorLimit> GetCursorType(
        seq_cntr::Tag);

    constexpr void* GetReferedInstPtr(this auto&& self, seq_cntr::Tag);

    constexpr size_t GetElemCnt(this auto&& self, seq_cntr::Tag);

    constexpr size_t GetMaxElemCnt(this auto&& self, seq_cntr::Tag);

    constexpr void GetLBCursor(this auto&& self, seq_cntr::Tag,
                               seq_cntr::CursorLimit* dst_cursor);

    constexpr void GetRBCursor(this auto&& self, seq_cntr::Tag,
                               seq_cntr::CursorLimit* dst_cursor);

    constexpr void PeekL(this auto&& self, seq_cntr::Tag,
                         seq_cntr::CursorLimit* dst_cursor,
                         resolving::Packet<Elem, Elem>* resolving_packet);

    constexpr void PeekR(this auto&& self, seq_cntr::Tag,
                         seq_cntr::CursorLimit* dst_cursor,
                         resolving::Packet<Elem, Elem>* resolving_packet);

    constexpr void Refer(this auto&& self, seq_cntr::Tag, size_t idx,
                         seq_cntr::CursorLimit* dst_cursor,
                         resolving::Packet<Elem, Elem>* resolving_packet);

    constexpr void Derefer(this auto&& self, seq_cntr::Tag,
                           seq_cntr::CursorLimit* pos_cursor,
                           resolving::Packet<Elem, Elem>* resolving_packet);

    template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> Acceptor>
    constexpr void Read(this auto&& self, seq_cntr::Tag,
                        seq_cntr::CursorLimit* pos_cursor, size_t cnt,
                        Acceptor&& acceptor, seq_cntr::CursorLimit* dst_cursor);

    template <
        seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
    constexpr void Write(this auto&& self, seq_cntr::Tag,
                         seq_cntr::CursorLimit* pos_cursor, size_t cnt,
                         ProviderInstOrRef&& provider,
                         seq_cntr::CursorLimit* dst_cursor);

    template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> Acceptor>
    constexpr void ReadWrite(this auto&& self, seq_cntr::Tag,
                             seq_cntr::CursorLimit* pos_cursor, size_t cnt,
                             Acceptor&& acceptor,
                             seq_cntr::CursorLimit* dst_cursor);

    template <
        seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
    constexpr void PushL(this auto&& self, seq_cntr::Tag, size_t cnt,
                         ProviderInstOrRef&& provider,
                         seq_cntr::CursorLimit* dst_beg_cursor,
                         seq_cntr::CursorLimit* dst_end_cursor);

    template <
        seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
    constexpr void PushR(this auto&& self, seq_cntr::Tag, size_t cnt,
                         ProviderInstOrRef&& provider,
                         seq_cntr::CursorLimit* dst_beg_cursor,
                         seq_cntr::CursorLimit* dst_end_cursor);

    template <
        seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
    constexpr void Insert(this auto&& self, seq_cntr::Tag,
                          seq_cntr::CursorLimit* pos_cursor, size_t cnt,
                          ProviderInstOrRef&& provider,
                          seq_cntr::CursorLimit* dst_cursor);

    template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> Acceptor>
    constexpr void PopL(this auto&& self, seq_cntr::Tag, size_t cnt,
                        Acceptor&& acceptor, seq_cntr::CursorLimit* dst_cursor);

    template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> Acceptor>
    constexpr void PopR(this auto&& self, seq_cntr::Tag, size_t cnt,
                        Acceptor&& acceptor, seq_cntr::CursorLimit* dst_cursor);

    template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> Acceptor>
    constexpr void Erase(this auto&& self, seq_cntr::Tag,
                         seq_cntr::CursorLimit* pos_cursor, size_t cnt,
                         Acceptor&& acceptor);

    template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> Acceptor>
    constexpr void EraseAll(this auto&& self, seq_cntr::Tag,
                            Acceptor&& acceptor);

    constexpr void CopyCursor(this auto&& self, seq_cntr::Tag,
                              seq_cntr::CursorLimit* src_cursor,
                              seq_cntr::CursorLimit* dst_cursor);

    constexpr bool AreEqualCursor(this auto&& self, seq_cntr::Tag,
                                  seq_cntr::CursorLimit* cursor_a,
                                  seq_cntr::CursorLimit* cursor_b);

    constexpr comparison::Ordering CompareCursor(
        this auto&& self, seq_cntr::Tag, seq_cntr::CursorLimit* cursor_a,
        seq_cntr::CursorLimit* cursor_b);

    constexpr size_t GetCursorDist(this auto&& self, seq_cntr::Tag,
                                   seq_cntr::CursorLimit* cursor_a,
                                   seq_cntr::CursorLimit* cursor_b);

    constexpr size_t GetCursorIdx(this auto&& self, seq_cntr::Tag,
                                  seq_cntr::CursorLimit* cursor);

    constexpr void CursorStepL(this auto&& self, seq_cntr::Tag,
                               seq_cntr::CursorLimit* cursor);

    constexpr void CursorStepR(this auto&& self, seq_cntr::Tag,
                               seq_cntr::CursorLimit* cursor);

    constexpr void CursorAdvanceL(this auto&& self, seq_cntr::Tag,
                                  seq_cntr::CursorLimit* cursor, size_t step);

    constexpr void CursorAdvanceR(this auto&& self, seq_cntr::Tag,
                                  seq_cntr::CursorLimit* cursor, size_t step);

    constexpr void Check(this Cntr const& self);
};

}  // namespace zeta::core::poly_seq_cntr
