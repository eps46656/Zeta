#pragma once

#include <zeta/core/poly_seq_cntr.hpp>
#include <zeta/core/poly_seq_endpoint.ipp>
#include <zeta/core/seq_cntr.ipp>
#include <zeta/core/seq_endpoint.ipp>

namespace zeta::core {

#pragma push_macro("TestCapability")
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define TestCapability(cap_flag, cap_name)        \
    (((cap_flag) &                                \
      (static_cast<seq_cntr::capability::Flag>(1) \
       << meta::EnumToUnderlying(seq_cntr::capability::Kind::cap_name))) != 0)

#pragma push_macro("CallMethod_")
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define CallMethod_(semantics_idx, method_ptr, cap_name, method, ...)          \
    {                                                                          \
        constexpr size_t semantics_idx{                                        \
            detail::get_semantics_idx_<decltype(self)>                         \
        };                                                                     \
                                                                               \
        ZETA_Core_DebugUtils_Diag_PromiseAssert(self.target_cntr != nullptr);  \
        ZETA_Core_DebugUtils_Diag_PromiseAssert(self.vtables[semantics_idx] != \
                                                nullptr);                      \
                                                                               \
        ZETA_Core_DebugUtils_Diag_PromiseAssert(                               \
            TestCapability(self.de_cap_flags[semantics_idx], cap_name));       \
                                                                               \
        auto method_ptr{ self.vtables[semantics_idx]->method };                \
                                                                               \
        ZETA_Core_DebugUtils_Diag_PromiseAssert(method_ptr != nullptr);        \
                                                                               \
        return method_ptr(self.target_cntr, __VA_ARGS__);                      \
    }                                                                          \
    static_assert(true);

#pragma push_macro("CallMethod")
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define CallMethod(cap_name, method, ...)                               \
    CallMethod_(ZETA_Core_TmpName, ZETA_Core_TmpName, cap_name, method, \
                __VA_ARGS__)

namespace poly_seq_cntr::detail {

template <typename T>
struct GetSemanticsIdx_;

template <typename T>
struct GetSemanticsIdx_<T&> {
    static constexpr size_t value{ Cntr<T>::SemanticsIdx::left };
};

template <typename T>
struct GetSemanticsIdx_<T const&> {
    static constexpr size_t value{ Cntr<T>::SemanticsIdx::const_left };
};

template <typename T>
struct GetSemanticsIdx_<T&&> {
    static constexpr size_t value{ Cntr<T>::SemanticsIdx::right };
};

template <typename T>
struct GetSemanticsIdx_<T const&&> {
    static constexpr size_t value{ Cntr<T>::SemanticsIdx::right_const };
};

template <typename Cntr>
constexpr size_t get_semantics_idx_ = GetSemanticsIdx_<Cntr>::value;

}  // namespace poly_seq_cntr::detail

template <meta::IsNonQualObjectType Elem>
constexpr poly_seq_cntr::Cntr<Elem>::Cntr()
    : max_elem_cnt{ 0 },
      de_cap_flags{ seq_cntr::capability::empty_cap_flag,
                    seq_cntr::capability::empty_cap_flag,
                    seq_cntr::capability::empty_cap_flag,
                    seq_cntr::capability::empty_cap_flag },
      dd_cap_flags{ seq_cntr::capability::empty_cap_flag,
                    seq_cntr::capability::empty_cap_flag,
                    seq_cntr::capability::empty_cap_flag,
                    seq_cntr::capability::empty_cap_flag },
      vtables{ nullptr, nullptr, nullptr, nullptr },
      target_cntr{ nullptr } {}

template <meta::IsNonQualObjectType Elem>
template <seq_cntr::IsSeqCntrInstOrRef TargetCntrInstOrRef>
constexpr poly_seq_cntr::Cntr<Elem>::Cntr(TargetCntrInstOrRef&& target_cntr) {
    this->Set(meta::Forward<TargetCntrInstOrRef>(target_cntr));
}

template <meta::IsNonQualObjectType Elem>
template <seq_cntr::IsSeqCntrInstOrRef TargetCntrInstOrRef>
constexpr void poly_seq_cntr::Cntr<Elem>::Set(this Cntr& self,
                                              TargetCntrInstOrRef&& target_cntr)
    requires meta::IsSame<
        Elem, meta::GetTypeWrapperType<
                  decltype(seq_cntr::GetElemType<
                           meta::RemoveConstReference<TargetCntrInstOrRef>>())>>
{
    self.max_elem_cnt = seq_cntr::GetMaxElemCnt(
        meta::Forward<TargetCntrInstOrRef>(target_cntr));

    using TargetCntrLeft       = TargetCntrInstOrRef&;
    using TargetCntrConstLeft  = TargetCntrInstOrRef const&;
    using TargetCntrRight      = TargetCntrInstOrRef&&;
    using TargetCntrConstRight = TargetCntrInstOrRef const&&;

#pragma push_macro("F")
#define F(field_name, type_name)                    \
    self.de_cap_flags[SemanticsIdx::field_name] =   \
        seq_cntr::GetStaticEnabledCapabilityFlag(   \
            meta::TypeWrapper<type_name>{}) |       \
        seq_cntr::GetDynamicEnabledCapabilityFlag(  \
            static_cast<type_name>(target_cntr));   \
                                                    \
    self.dd_cap_flags[SemanticsIdx::field_name] =   \
        seq_cntr::GetStaticDisabledCapabilityFlag(  \
            meta::TypeWrapper<type_name>{}) |       \
        seq_cntr::GetDynamicDisabledCapabilityFlag( \
            static_cast<type_name>(target_cntr));   \
                                                    \
    self.vtables[SemanticsIdx::field_name] =        \
        &seq_cntr::GetVTable<type_name>();          \
                                                    \
    static_assert(true)

    F(left, TargetCntrLeft);
    F(const_left, TargetCntrConstLeft);
    F(right, TargetCntrRight);
    F(right_const, TargetCntrConstRight);

#pragma pop_macro("F")

    self.target_cntr =
        const_cast<void*>(static_cast<void const*>(&target_cntr));
}

template <meta::IsNonQualObjectType Elem>
template <meta::IsAnySame<
    poly_seq_cntr::Cntr<Elem>&, poly_seq_cntr::Cntr<Elem> const&,
    poly_seq_cntr::Cntr<Elem>&&, poly_seq_cntr::Cntr<Elem> const&&>
              CntrRef>
constexpr seq_cntr::capability::Flag
poly_seq_cntr::Cntr<Elem>::GetStaticEnabledCapabilityFlag(
    seq_cntr::Tag, meta::TypeWrapper<CntrRef>) {
    return seq_cntr::capability::empty_cap_flag;
}

template <meta::IsNonQualObjectType Elem>
template <meta::IsAnySame<
    poly_seq_cntr::Cntr<Elem>&, poly_seq_cntr::Cntr<Elem> const&,
    poly_seq_cntr::Cntr<Elem>&&, poly_seq_cntr::Cntr<Elem> const&&>
              CntrRef>
constexpr seq_cntr::capability::Flag
poly_seq_cntr::Cntr<Elem>::GetStaticDisabledCapabilityFlag(
    seq_cntr::Tag, meta::TypeWrapper<CntrRef>) {
    return seq_cntr::capability::empty_cap_flag;
}

template <meta::IsNonQualObjectType Elem>
constexpr seq_cntr::capability::Flag
poly_seq_cntr::Cntr<Elem>::GetDynamicEnabledCapabilityFlag(this auto&& self,
                                                           seq_cntr::Tag) {
    return self.de_cap_flags[detail::get_semantics_idx_<decltype(self)>];
}

template <meta::IsNonQualObjectType Elem>
constexpr seq_cntr::capability::Flag
poly_seq_cntr::Cntr<Elem>::GetDynamicDisabledCapabilityFlag(this auto&& self,
                                                            seq_cntr::Tag) {
    return self.dd_cap_flags[detail::get_semantics_idx_<decltype(self)>];
}

template <meta::IsNonQualObjectType Elem>
constexpr meta::TypeWrapper<Elem> poly_seq_cntr::Cntr<Elem>::GetElemType(
    seq_cntr::Tag) {
    return {};
}

template <meta::IsNonQualObjectType Elem>
constexpr meta::TypeWrapper<seq_cntr::CursorLimit>
poly_seq_cntr::Cntr<Elem>::GetCursorType(seq_cntr::Tag) {
    return {};
}

template <meta::IsNonQualObjectType Elem>
constexpr void* poly_seq_cntr::Cntr<Elem>::GetReferedInstPtr(this auto&& self,
                                                             seq_cntr::Tag) {
    return self.target_cntr;
}

template <meta::IsNonQualObjectType Elem>
constexpr size_t poly_seq_cntr::Cntr<Elem>::GetElemCnt(this auto&& self,
                                                       seq_cntr::Tag) {
    CallMethod(GetElemCnt, get_elem_cnt);
}

template <meta::IsNonQualObjectType Elem>
constexpr size_t poly_seq_cntr::Cntr<Elem>::GetMaxElemCnt(this auto&& self,
                                                          seq_cntr::Tag) {
    CallMethod(GetMaxElemCnt, get_max_elem_cnt);
}

template <meta::IsNonQualObjectType Elem>
constexpr void poly_seq_cntr::Cntr<Elem>::GetLBCursor(
    this auto&& self, seq_cntr::Tag, seq_cntr::CursorLimit* dst_cursor) {
    CallMethod(GetLBCursor, get_lb_cursor, dst_cursor);
}

template <meta::IsNonQualObjectType Elem>
constexpr void poly_seq_cntr::Cntr<Elem>::GetRBCursor(
    this auto&& self, seq_cntr::Tag, seq_cntr::CursorLimit* dst_cursor) {
    CallMethod(GetRBCursor, get_rb_cursor, dst_cursor);
}

template <meta::IsNonQualObjectType Elem>
constexpr void poly_seq_cntr::Cntr<Elem>::PeekL(
    this auto&& self, seq_cntr::Tag, seq_cntr::CursorLimit* dst_cursor,
    resolving::Packet<Elem, Elem>* resolving_packet) {
    CallMethod(PeekL, peek_l, dst_cursor, resolving_packet);
}

template <meta::IsNonQualObjectType Elem>
constexpr void poly_seq_cntr::Cntr<Elem>::PeekR(
    this auto&& self, seq_cntr::Tag, seq_cntr::CursorLimit* dst_cursor,
    resolving::Packet<Elem, Elem>* resolving_packet) {
    CallMethod(PeekR, peek_r, dst_cursor, resolving_packet);
}

template <meta::IsNonQualObjectType Elem>
constexpr void poly_seq_cntr::Cntr<Elem>::Refer(
    this auto&& self, seq_cntr::Tag, size_t idx,
    seq_cntr::CursorLimit* dst_cursor,
    resolving::Packet<Elem, Elem>* resolving_packet) {
    CallMethod(Refer, refer, idx, dst_cursor, resolving_packet);
}

template <meta::IsNonQualObjectType Elem>
constexpr void poly_seq_cntr::Cntr<Elem>::Derefer(
    this auto&& self, seq_cntr::Tag, seq_cntr::CursorLimit* pos_cursor,
    resolving::Packet<Elem, Elem>* resolving_packet) {
    CallMethod(Derefer, derefer, pos_cursor, resolving_packet);
}

template <meta::IsNonQualObjectType Elem>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void poly_seq_cntr::Cntr<Elem>::Read(
    this auto&& self, seq_cntr::Tag, seq_cntr::CursorLimit* pos_cursor,
    size_t cnt, AcceptorInstOrRef&& acceptor,
    seq_cntr::CursorLimit* dst_cursor) {
    using RawAcceptor = meta::RemoveConstVolatileReference<AcceptorInstOrRef>;

    if constexpr (meta::IsSame<RawAcceptor,
                               seq_endpoint::acceptor::BasicAcceptor>) {
        CallMethod(Read, read.basic, pos_cursor, cnt, acceptor, dst_cursor);
    } else {
        CallMethod(Read, read.poly, pos_cursor, cnt, acceptor, dst_cursor);
    }
}

template <meta::IsNonQualObjectType Elem>
template <seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
constexpr void poly_seq_cntr::Cntr<Elem>::Write(
    this auto&& self, seq_cntr::Tag, seq_cntr::CursorLimit* pos_cursor,
    size_t cnt, ProviderInstOrRef&& provider,
    seq_cntr::CursorLimit* dst_cursor) {
    using RawProvider = meta::RemoveConstVolatileReference<ProviderInstOrRef>;

    if constexpr (meta::IsSame<RawProvider,
                               seq_endpoint::provider::BasicProvider>) {
        CallMethod(Write, write.basic, pos_cursor, cnt, provider, dst_cursor);
    } else {
        CallMethod(Write, write.poly, pos_cursor, cnt, provider, dst_cursor);
    }
}

template <meta::IsNonQualObjectType Elem>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void poly_seq_cntr::Cntr<Elem>::ReadWrite(
    this auto&& self, seq_cntr::Tag, seq_cntr::CursorLimit* pos_cursor,
    size_t cnt, AcceptorInstOrRef&& acceptor,
    seq_cntr::CursorLimit* dst_cursor) {
    CallMethod(ReadWrite, read_write.poly, pos_cursor, cnt, acceptor,
               dst_cursor);
}

template <meta::IsNonQualObjectType Elem>
template <seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
constexpr void poly_seq_cntr::Cntr<Elem>::PushL(
    this auto&& self, seq_cntr::Tag, size_t cnt, ProviderInstOrRef&& provider,
    seq_cntr::CursorLimit* dst_beg_cursor,
    seq_cntr::CursorLimit* dst_end_cursor) {
    using RawProvider = meta::RemoveConstVolatileReference<ProviderInstOrRef>;

    if constexpr (meta::IsSame<RawProvider,
                               seq_endpoint::provider::BasicProvider>) {
        CallMethod(PushL, push_l.basic, cnt, provider, dst_beg_cursor,
                   dst_end_cursor);
    } else {
        CallMethod(PushL, push_l.poly, cnt, provider, dst_beg_cursor,
                   dst_end_cursor);
    }
}

template <meta::IsNonQualObjectType Elem>
template <seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
constexpr void poly_seq_cntr::Cntr<Elem>::PushR(
    this auto&& self, seq_cntr::Tag, size_t cnt, ProviderInstOrRef&& provider,
    seq_cntr::CursorLimit* dst_beg_cursor,
    seq_cntr::CursorLimit* dst_end_cursor) {
    using RawProvider = meta::RemoveConstVolatileReference<ProviderInstOrRef>;

    if constexpr (meta::IsSame<RawProvider,
                               seq_endpoint::provider::BasicProvider>) {
        CallMethod(PushR, push_r.basic, cnt, provider, dst_beg_cursor,
                   dst_end_cursor);
    } else {
        CallMethod(PushR, push_r.poly, cnt, provider, dst_beg_cursor,
                   dst_end_cursor);
    }
}

template <meta::IsNonQualObjectType Elem>
template <seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
constexpr void poly_seq_cntr::Cntr<Elem>::Insert(
    this auto&& self, seq_cntr::Tag, seq_cntr::CursorLimit* pos_cursor,
    size_t cnt, ProviderInstOrRef&& provider,
    seq_cntr::CursorLimit* dst_cursor) {
    using RawProvider = meta::RemoveConstVolatileReference<ProviderInstOrRef>;

    if constexpr (meta::IsSame<RawProvider,
                               seq_endpoint::provider::BasicProvider>) {
        CallMethod(Insert, insert.basic, pos_cursor, cnt, provider, dst_cursor);
    } else {
        CallMethod(Insert, insert.poly, pos_cursor, cnt, provider, dst_cursor);
    }
}

template <meta::IsNonQualObjectType Elem>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void poly_seq_cntr::Cntr<Elem>::PopL(
    this auto&& self, seq_cntr::Tag, size_t cnt, AcceptorInstOrRef&& acceptor,
    seq_cntr::CursorLimit* dst_cursor) {
    using RawAcceptor = meta::RemoveConstVolatileReference<AcceptorInstOrRef>;

    if constexpr (meta::IsSame<RawAcceptor,
                               seq_endpoint::acceptor::BasicAcceptor>) {
        CallMethod(PopL, pop_l.basic, cnt, acceptor, dst_cursor);
    } else {
        CallMethod(PopL, pop_l.poly, cnt, acceptor, dst_cursor);
    }
}

template <meta::IsNonQualObjectType Elem>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void poly_seq_cntr::Cntr<Elem>::PopR(
    this auto&& self, seq_cntr::Tag, size_t cnt, AcceptorInstOrRef&& acceptor,
    seq_cntr::CursorLimit* dst_cursor) {
    using RawAcceptor = meta::RemoveConstVolatileReference<AcceptorInstOrRef>;

    if constexpr (meta::IsSame<RawAcceptor,
                               seq_endpoint::acceptor::BasicAcceptor>) {
        CallMethod(PopR, pop_r.basic, cnt, acceptor, dst_cursor);
    } else {
        CallMethod(PopR, pop_r.poly, cnt, acceptor, dst_cursor);
    }
}

template <meta::IsNonQualObjectType Elem>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void poly_seq_cntr::Cntr<Elem>::Erase(
    this auto&& self, seq_cntr::Tag, seq_cntr::CursorLimit* pos_cursor,
    size_t cnt, AcceptorInstOrRef&& acceptor) {
    using RawAcceptor = meta::RemoveConstVolatileReference<AcceptorInstOrRef>;

    if constexpr (meta::IsSame<RawAcceptor,
                               seq_endpoint::acceptor::BasicAcceptor>) {
        CallMethod(Erase, erase.basic, pos_cursor, cnt, acceptor);
    } else {
        CallMethod(Erase, erase.poly, pos_cursor, cnt, acceptor);
    }
}

template <meta::IsNonQualObjectType Elem>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void poly_seq_cntr::Cntr<Elem>::EraseAll(
    this auto&& self, seq_cntr::Tag, AcceptorInstOrRef&& acceptor) {
    using RawAcceptor = meta::RemoveConstVolatileReference<AcceptorInstOrRef>;

    if constexpr (meta::IsSame<RawAcceptor,
                               seq_endpoint::acceptor::BasicAcceptor>) {
        CallMethod(EraseAll, erase_all.basic, acceptor);
    } else {
        CallMethod(EraseAll, erase_all.poly, acceptor);
    }
}

template <meta::IsNonQualObjectType Elem>
constexpr void poly_seq_cntr::Cntr<Elem>::CopyCursor(
    this auto&& self, seq_cntr::Tag, seq_cntr::CursorLimit* src_cursor,
    seq_cntr::CursorLimit* dst_cursor) {
    CallMethod(CopyCursor, copy_cursor, src_cursor, dst_cursor);
}

template <meta::IsNonQualObjectType Elem>
constexpr bool poly_seq_cntr::Cntr<Elem>::AreEqualCursor(
    this auto&& self, seq_cntr::Tag, seq_cntr::CursorLimit* cursor_a,
    seq_cntr::CursorLimit* cursor_b) {
    CallMethod(AreEqualCursor, are_equal_cursor, cursor_a, cursor_b);
}

template <meta::IsNonQualObjectType Elem>
constexpr comparison::Ordering poly_seq_cntr::Cntr<Elem>::CompareCursor(
    this auto&& self, seq_cntr::Tag, seq_cntr::CursorLimit* cursor_a,
    seq_cntr::CursorLimit* cursor_b) {
    CallMethod(CompareCursor, compare_cursor, cursor_a, cursor_b);
}

template <meta::IsNonQualObjectType Elem>
constexpr size_t poly_seq_cntr::Cntr<Elem>::GetCursorDist(
    this auto&& self, seq_cntr::Tag, seq_cntr::CursorLimit* cursor_a,
    seq_cntr::CursorLimit* cursor_b) {
    CallMethod(GetCursorDist, get_cursor_dist, cursor_a, cursor_b);
}

template <meta::IsNonQualObjectType Elem>
constexpr size_t poly_seq_cntr::Cntr<Elem>::GetCursorIdx(
    this auto&& self, seq_cntr::Tag, seq_cntr::CursorLimit* cursor) {
    CallMethod(GetCursorIdx, get_cursor_idx, cursor);
}

template <meta::IsNonQualObjectType Elem>
constexpr void poly_seq_cntr::Cntr<Elem>::CursorStepL(
    this auto&& self, seq_cntr::Tag, seq_cntr::CursorLimit* cursor) {
    CallMethod(CursorStepL, cursor_step_l, cursor);
}

template <meta::IsNonQualObjectType Elem>
constexpr void poly_seq_cntr::Cntr<Elem>::CursorStepR(
    this auto&& self, seq_cntr::Tag, seq_cntr::CursorLimit* cursor) {
    CallMethod(CursorStepR, cursor_step_r, cursor);
}

template <meta::IsNonQualObjectType Elem>
constexpr void poly_seq_cntr::Cntr<Elem>::CursorAdvanceL(
    this auto&& self, seq_cntr::Tag, seq_cntr::CursorLimit* cursor,
    size_t step) {
    CallMethod(CursorAdvanceL, cursor_advance_l, cursor, step);
}

template <meta::IsNonQualObjectType Elem>
constexpr void poly_seq_cntr::Cntr<Elem>::CursorAdvanceR(
    this auto&& self, seq_cntr::Tag, seq_cntr::CursorLimit* cursor,
    size_t step) {
    CallMethod(CursorAdvanceR, cursor_advance_r, cursor, step);
}

#pragma pop_macro("CallMethod")
#pragma pop_macro("CallMethod_")

template <meta::IsNonQualObjectType Elem>
constexpr void poly_seq_cntr::Cntr<Elem>::Check(this Cntr const& self) {
    for (size_t semantics_idx{ 0 }; semantics_idx < 4; ++semantics_idx) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(self.vtables[semantics_idx] !=
                                                nullptr);
    }

    ZETA_Core_DebugUtils_Diag_PromiseAssert(self.target_cntr != nullptr);

#pragma push_macro("CheckMethod")
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define CheckMethod(capability, method)                                  \
    ZETA_Core_DebugUtils_Diag_PromiseAssert(                             \
        !TestCapability(self.de_cap_flags[semantics_idx], capability) || \
        self.vtables[semantics_idx]->method != nullptr);

    for (size_t semantics_idx{ 0 }; semantics_idx < 4; ++semantics_idx) {
        CheckMethod(GetElemCnt, get_elem_cnt);
        CheckMethod(GetMaxElemCnt, get_max_elem_cnt);

        CheckMethod(GetLBCursor, get_lb_cursor);
        CheckMethod(GetRBCursor, get_rb_cursor);
        CheckMethod(PeekL, peek_l);
        CheckMethod(PeekR, peek_r);
        CheckMethod(Refer, refer);
        CheckMethod(Derefer, derefer);

        CheckMethod(Read, read.basic);
        CheckMethod(Read, read.poly);

        CheckMethod(Write, write.basic);
        CheckMethod(Write, write.poly);

        CheckMethod(ReadWrite, read_write.poly);

        CheckMethod(PushL, push_l.basic);
        CheckMethod(PushL, push_l.poly);

        CheckMethod(PushR, push_r.basic);
        CheckMethod(PushR, push_r.poly);

        CheckMethod(Insert, insert.basic);
        CheckMethod(Insert, insert.poly);

        CheckMethod(PopL, pop_l.basic);
        CheckMethod(PopL, pop_l.poly);

        CheckMethod(PopR, pop_r.basic);
        CheckMethod(PopR, pop_r.poly);

        CheckMethod(Erase, erase.basic);
        CheckMethod(Erase, erase.poly);

        CheckMethod(EraseAll, erase_all.basic);
        CheckMethod(EraseAll, erase_all.poly);

        CheckMethod(CopyCursor, copy_cursor);
        CheckMethod(AreEqualCursor, are_equal_cursor);
        CheckMethod(CompareCursor, compare_cursor);
        CheckMethod(GetCursorDist, get_cursor_dist);
        CheckMethod(GetCursorIdx, get_cursor_idx);
        CheckMethod(CursorStepL, cursor_step_l);
        CheckMethod(CursorStepR, cursor_step_r);
        CheckMethod(CursorAdvanceL, cursor_advance_l);
        CheckMethod(CursorAdvanceR, cursor_advance_r);
    }

#pragma pop_macro("CheckMethod")
}

#pragma pop_macro("TestCapability")

}  // namespace zeta::core
