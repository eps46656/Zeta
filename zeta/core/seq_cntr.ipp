/**
@file zeta/core/seq_cntr.ipp
*/

#pragma once

#include <zeta/core/comparison_utils.ipp>
#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/define.hpp>
#include <zeta/core/function_ref.ipp>
#include <zeta/core/integral.hpp>
#include <zeta/core/lifecycle.ipp>
#include <zeta/core/lin_seq_endpoint.ipp>
#include <zeta/core/meta.hpp>
#include <zeta/core/quad_cap_sys.ipp>
#include <zeta/core/seq_cntr.hpp>
#include <zeta/core/utils.ipp>

namespace zeta::core {

#pragma push_macro("TestCapability")
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define TestCapability(cap_flag, cap_name)                                     \
    (((cap_flag) & (static_cast<capability::Flag>(1)                           \
                    << meta::EnumToUnderlying(capability::Kind::cap_name))) != \
     0)

#pragma push_macro("ElemOf")
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define ElemOf(CntrInstOrRef)                            \
    zeta::core::meta::GetTypeWrapperType<                \
        decltype(zeta::core::meta::RemoveConstReference< \
                 CntrInstOrRef>::GetElemType(zeta::core::seq_cntr::Tag{}))>

#pragma push_macro("CursorOf")
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define CursorOf(CntrInstOrRef)                          \
    zeta::core::meta::GetTypeWrapperType<                \
        decltype(zeta::core::meta::RemoveConstReference< \
                 CntrInstOrRef>::GetCursorType(zeta::core::seq_cntr::Tag{}))>

#pragma push_macro("CallMethod")
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define CallMethod(cntr_type, cap_name, method_name, ...)                      \
    (CheckCapabilityFlags)(meta::Forward<cntr_type>(cntr));                    \
                                                                               \
    if constexpr (!TestCapability(                                             \
                      (GetStaticEnabledCapabilityFlag)(meta::TypeWrapper<      \
                                                       cntr_type>{}),          \
                      cap_name)) {                                             \
        static_assert(!TestCapability(                                         \
            (GetStaticDisabledCapabilityFlag)(meta::TypeWrapper<cntr_type>{}), \
            cap_name));                                                        \
                                                                               \
        ZETA_Core_DebugUtils_Diag_PromiseAssert(TestCapability(                \
            (GetDynamicEnabledCapabilityFlag)(meta::Forward<cntr_type>(cntr)), \
            cap_name));                                                        \
    }                                                                          \
                                                                               \
    return meta::Forward<cntr_type>(cntr).method_name(Tag{}, __VA_ARGS__);     \
                                                                               \
    static_assert(true)

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef>
constexpr void seq_cntr::CheckCapabilityFlags(CntrInstOrRef&& cntr) {
    using CntrRef = CntrInstOrRef&&;

    constexpr capability::Flag se_cap_flag{ (
        GetStaticEnabledCapabilityFlag)(meta::TypeWrapper<CntrRef>{}) };

    constexpr capability::Flag sd_cap_flag{ (
        GetStaticDisabledCapabilityFlag)(meta::TypeWrapper<CntrRef>{}) };

    capability::Flag de_cap_flag{ (
        GetDynamicEnabledCapabilityFlag)(static_cast<CntrRef>(cntr)) };

    capability::Flag dd_cap_flag{ (
        GetDynamicDisabledCapabilityFlag)(static_cast<CntrRef>(cntr)) };

    static_assert(
        quad_cap_sys::CheckFlags(capability::config, se_cap_flag, sd_cap_flag));

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        quad_cap_sys::CheckQuadFlags(capability::config, se_cap_flag,
                                     sd_cap_flag, de_cap_flag, dd_cap_flag));
}

template <seq_cntr::IsSeqCntr Cntr>
constexpr meta::TypeWrapper<ElemOf(Cntr)> seq_cntr::GetElemType() {
    return meta::RemoveConstVolatileReference<Cntr>::GetElemType(Tag{});
}

template <seq_cntr::IsSeqCntr Cntr>
constexpr meta::TypeWrapper<CursorOf(Cntr)> seq_cntr::GetCursorType() {
    return meta::RemoveConstVolatileReference<Cntr>::GetCursorType(Tag{});
}

template <seq_cntr::IsSeqCntrRef CntrRef>
constexpr seq_cntr::capability::Flag seq_cntr::GetStaticEnabledCapabilityFlag(
    meta::TypeWrapper<CntrRef>) {
    return meta::RemoveConstReference<CntrRef>::GetStaticEnabledCapabilityFlag(
        Tag{}, meta::TypeWrapper<CntrRef>{});
}

template <seq_cntr::IsSeqCntrRef CntrRef>
constexpr seq_cntr::capability::Flag seq_cntr::GetStaticDisabledCapabilityFlag(
    meta::TypeWrapper<CntrRef>) {
    return meta::RemoveConstReference<CntrRef>::GetStaticDisabledCapabilityFlag(
        Tag{}, meta::TypeWrapper<CntrRef>{});
}

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef>
constexpr seq_cntr::capability::Flag seq_cntr::GetDynamicEnabledCapabilityFlag(
    CntrInstOrRef&& cntr) {
    return cntr.GetDynamicEnabledCapabilityFlag(Tag{});
}

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef>
constexpr seq_cntr::capability::Flag seq_cntr::GetDynamicDisabledCapabilityFlag(
    CntrInstOrRef&& cntr) {
    return cntr.GetDynamicDisabledCapabilityFlag(Tag{});
}

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef>
constexpr void* seq_cntr::GetReferedInstPtr(CntrInstOrRef&& cntr) {
    return cntr.GetReferedInstPtr(Tag{});
}

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef>
constexpr size_t seq_cntr::GetElemCnt(CntrInstOrRef&& cntr) {
    CallMethod(CntrInstOrRef&&, GetElemCnt, GetElemCnt);
}

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef>
constexpr size_t seq_cntr::GetMaxElemCnt(CntrInstOrRef&& cntr) {
    CallMethod(CntrInstOrRef&&, GetMaxElemCnt, GetMaxElemCnt);
}

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef>
constexpr decltype(auto) seq_cntr::GetLBCursor(CntrInstOrRef&& cntr,
                                               CursorOf(CntrInstOrRef&&) *
                                                   dst_cursor) {
    CallMethod(CntrInstOrRef&&, GetLBCursor, GetLBCursor, dst_cursor);
}

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef>
constexpr decltype(auto) seq_cntr::GetRBCursor(CntrInstOrRef&& cntr,
                                               CursorOf(CntrInstOrRef&&) *
                                                   dst_cursor) {
    CallMethod(CntrInstOrRef&&, GetRBCursor, GetRBCursor, dst_cursor);
}

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef>
constexpr decltype(auto) seq_cntr::PeekL(
    CntrInstOrRef&& cntr, CursorOf(CntrInstOrRef&&) * dst_cursor,
    resolving::Packet<ElemOf(CntrInstOrRef&&), ElemOf(CntrInstOrRef&&)>*
        resolving_packet) {
    CallMethod(CntrInstOrRef&&, PeekL, PeekL, dst_cursor, resolving_packet);
}

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef>
constexpr decltype(auto) seq_cntr::PeekR(
    CntrInstOrRef&& cntr, CursorOf(CntrInstOrRef&&) * dst_cursor,
    resolving::Packet<ElemOf(CntrInstOrRef&&), ElemOf(CntrInstOrRef&&)>*
        resolving_packet) {
    CallMethod(CntrInstOrRef&&, PeekR, PeekR, dst_cursor, resolving_packet);
}

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef>
constexpr decltype(auto) seq_cntr::Refer(
    CntrInstOrRef&& cntr, size_t idx, CursorOf(CntrInstOrRef&&) * dst_cursor,
    resolving::Packet<ElemOf(CntrInstOrRef&&), ElemOf(CntrInstOrRef&&)>*
        resolving_packet) {
    CallMethod(CntrInstOrRef&&, Refer, Refer, idx, dst_cursor,
               resolving_packet);
}

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef>
constexpr decltype(auto) seq_cntr::Derefer(
    CntrInstOrRef&& cntr, CursorOf(CntrInstOrRef&&) * pos_cursor,
    resolving::Packet<ElemOf(CntrInstOrRef&&), ElemOf(CntrInstOrRef&&)>*
        resolving_packet) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(pos_cursor != nullptr);

    CallMethod(CntrInstOrRef&&, Derefer, Derefer, pos_cursor, resolving_packet);
}

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef,
          seq_endpoint::acceptor::IsAcceptorInstOrRef<ElemOf(CntrInstOrRef&&)>
              AcceptorInstOrRef>
constexpr decltype(auto) seq_cntr::Read(
    CntrInstOrRef&& cntr, CursorOf(CntrInstOrRef&&) * pos_cursor, size_t cnt,
    AcceptorInstOrRef&&
        acceptor,  // NOLINT(cppcoreguidelines-missing-std-forward)
    CursorOf(CntrInstOrRef&&) * dst_cursor) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(pos_cursor != nullptr);

    CallMethod(CntrInstOrRef&&, Read, Read, pos_cursor, cnt, acceptor,
               dst_cursor);
}

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef,
          seq_endpoint::provider::IsProviderInstOrRef<ElemOf(CntrInstOrRef&&)>
              ProviderInstOrRef>
constexpr decltype(auto) seq_cntr::Write(
    CntrInstOrRef&& cntr, CursorOf(CntrInstOrRef&&) * pos_cursor, size_t cnt,
    ProviderInstOrRef&&
        provider,  // NOLINT(cppcoreguidelines-missing-std-forward)
    CursorOf(CntrInstOrRef&&) * dst_cursor) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(pos_cursor != nullptr);

    CallMethod(CntrInstOrRef&&, Write, Write, pos_cursor, cnt, provider,
               dst_cursor);
}

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef,
          seq_endpoint::acceptor::IsAcceptorInstOrRef<ElemOf(CntrInstOrRef&&)>
              AcceptorInstOrRef>
constexpr decltype(auto) seq_cntr::ReadWrite(
    CntrInstOrRef&& cntr, CursorOf(CntrInstOrRef&&) * pos_cursor, size_t cnt,
    AcceptorInstOrRef&&
        acceptor,  // NOLINT(cppcoreguidelines-missing-std-forward)
    CursorOf(CntrInstOrRef&&) * dst_cursor) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(pos_cursor != nullptr);

    CallMethod(CntrInstOrRef&&, ReadWrite, ReadWrite, pos_cursor, cnt, acceptor,
               dst_cursor);
}

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef,
          seq_endpoint::provider::IsProviderInstOrRef<ElemOf(CntrInstOrRef&&)>
              ProviderInstOrRef>
constexpr decltype(auto) seq_cntr::PushL(
    CntrInstOrRef&& cntr, size_t cnt,
    ProviderInstOrRef&&
        provider,  // NOLINT(cppcoreguidelines-missing-std-forward)
    CursorOf(CntrInstOrRef&&) * dst_beg_cursor,
    CursorOf(CntrInstOrRef&&) * dst_end_cursor) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_beg_cursor == nullptr ||
                                            dst_end_cursor == nullptr ||
                                            dst_beg_cursor != dst_end_cursor);

    CallMethod(CntrInstOrRef&&, PushL, PushL, cnt, provider, dst_beg_cursor,
               dst_end_cursor);
}

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef,
          seq_endpoint::provider::IsProviderInstOrRef<ElemOf(CntrInstOrRef&&)>
              ProviderInstOrRef>
constexpr decltype(auto) seq_cntr::PushR(
    CntrInstOrRef&& cntr, size_t cnt,
    ProviderInstOrRef&&
        provider,  // NOLINT(cppcoreguidelines-missing-std-forward)
    CursorOf(CntrInstOrRef&&) * dst_beg_cursor,
    CursorOf(CntrInstOrRef&&) * dst_end_cursor) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_beg_cursor == nullptr ||
                                            dst_end_cursor == nullptr ||
                                            dst_beg_cursor != dst_end_cursor);

    CallMethod(CntrInstOrRef&&, PushR, PushR, cnt, provider, dst_beg_cursor,
               dst_end_cursor);
}

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef,
          seq_endpoint::provider::IsProviderInstOrRef<ElemOf(CntrInstOrRef&&)>
              ProviderInstOrRef>
constexpr decltype(auto) seq_cntr::Insert(
    CntrInstOrRef&& cntr, CursorOf(CntrInstOrRef&&) * pos_cursor, size_t cnt,
    ProviderInstOrRef&&
        provider,  // NOLINT(cppcoreguidelines-missing-std-forward)
    CursorOf(CntrInstOrRef&&) * dst_cursor) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(pos_cursor != nullptr);

    CallMethod(CntrInstOrRef&&, Insert, Insert, pos_cursor, cnt, provider,
               dst_cursor);
}

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef,
          seq_endpoint::acceptor::IsAcceptorInstOrRef<ElemOf(CntrInstOrRef&&)>
              AcceptorInstOrRef>
constexpr decltype(auto) seq_cntr::PopL(
    CntrInstOrRef&& cntr, size_t cnt,
    AcceptorInstOrRef&&
        acceptor,  // NOLINT(cppcoreguidelines-missing-std-forward)
    CursorOf(CntrInstOrRef&&) * dst_cursor) {
    CallMethod(CntrInstOrRef&&, PopL, PopL, cnt, acceptor, dst_cursor);
}

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef,
          seq_endpoint::acceptor::IsAcceptorInstOrRef<ElemOf(CntrInstOrRef&&)>
              AcceptorInstOrRef>
constexpr decltype(auto) seq_cntr::PopR(
    CntrInstOrRef&& cntr, size_t cnt,
    AcceptorInstOrRef&&
        acceptor,  // NOLINT(cppcoreguidelines-missing-std-forward)
    CursorOf(CntrInstOrRef&&) * dst_cursor) {
    CallMethod(CntrInstOrRef&&, PopR, PopR, cnt, acceptor, dst_cursor);
}

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef,
          seq_endpoint::acceptor::IsAcceptorInstOrRef<ElemOf(CntrInstOrRef&&)>
              AcceptorInstOrRef>
constexpr decltype(auto) seq_cntr::Erase(
    CntrInstOrRef&& cntr, CursorOf(CntrInstOrRef&&) * pos_cursor, size_t cnt,
    AcceptorInstOrRef&&
        acceptor  // NOLINT(cppcoreguidelines-missing-std-forward)
) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(pos_cursor != nullptr);

    CallMethod(CntrInstOrRef&&, Erase, Erase, pos_cursor, cnt, acceptor);
}

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef,
          seq_endpoint::acceptor::IsAcceptorInstOrRef<ElemOf(CntrInstOrRef&&)>
              AcceptorInstOrRef>
constexpr decltype(auto) seq_cntr::EraseAll(CntrInstOrRef&& cntr,
                                            AcceptorInstOrRef&& acceptor) {
    CallMethod(CntrInstOrRef&&, EraseAll, EraseAll, acceptor);
}

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef>
constexpr decltype(auto) seq_cntr::CopyCursor(
    CntrInstOrRef&& cntr, CursorOf(CntrInstOrRef&&) * src_cursor,
    CursorOf(CntrInstOrRef&&) * dst_cursor) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(src_cursor != nullptr);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_cursor != nullptr);

    CallMethod(CntrInstOrRef&&, CopyCursor, CopyCursor, src_cursor, dst_cursor);
}

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef>
constexpr bool seq_cntr::AreEqualCursor(CntrInstOrRef&& cntr,
                                        CursorOf(CntrInstOrRef&&) * cursor_a,
                                        CursorOf(CntrInstOrRef&&) * cursor_b) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(cursor_a != nullptr);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(cursor_b != nullptr);

    CallMethod(CntrInstOrRef&&, AreEqualCursor, AreEqualCursor, cursor_a,
               cursor_b);
}

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef>
constexpr comparison::Ordering seq_cntr::CompareCursor(
    CntrInstOrRef&& cntr, CursorOf(CntrInstOrRef&&) * cursor_a,
    CursorOf(CntrInstOrRef&&) * cursor_b) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(cursor_a != nullptr);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(cursor_b != nullptr);

    CallMethod(CntrInstOrRef&&, CompareCursor, CompareCursor, cursor_a,
               cursor_b);
}

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef>
constexpr size_t seq_cntr::GetCursorDist(CntrInstOrRef&& cntr,
                                         CursorOf(CntrInstOrRef&&) * cursor_a,
                                         CursorOf(CntrInstOrRef&&) * cursor_b) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(cursor_a != nullptr);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(cursor_b != nullptr);

    CallMethod(CntrInstOrRef&&, GetCursorDist, GetCursorDist, cursor_a,
               cursor_b);
}

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef>
constexpr size_t seq_cntr::GetCursorIdx(CntrInstOrRef&& cntr,
                                        CursorOf(CntrInstOrRef&&) * cursor) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(cursor != nullptr);

    CallMethod(CntrInstOrRef&&, GetCursorIdx, GetCursorIdx, cursor);
}

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef>
constexpr decltype(auto) seq_cntr::CursorStepL(CntrInstOrRef&& cntr,
                                               CursorOf(CntrInstOrRef&&) *
                                                   cursor) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(cursor != nullptr);

    CallMethod(CntrInstOrRef&&, CursorStepL, CursorStepL, cursor);
}

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef>
constexpr decltype(auto) seq_cntr::CursorStepR(CntrInstOrRef&& cntr,
                                               CursorOf(CntrInstOrRef&&) *
                                                   cursor) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(cursor != nullptr);

    CallMethod(CntrInstOrRef&&, CursorStepR, CursorStepR, cursor);
}

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef>
constexpr decltype(auto) seq_cntr::CursorAdvanceL(
    CntrInstOrRef&& cntr, CursorOf(CntrInstOrRef&&) * cursor, size_t step) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(cursor != nullptr);

    CallMethod(CntrInstOrRef&&, CursorAdvanceL, CursorAdvanceL, cursor, step);
}

template <seq_cntr::IsSeqCntrInstOrRef CntrInstOrRef>
constexpr decltype(auto) seq_cntr::CursorAdvanceR(
    CntrInstOrRef&& cntr, CursorOf(CntrInstOrRef&&) * cursor, size_t step) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(cursor != nullptr);

    CallMethod(CntrInstOrRef&&, CursorAdvanceR, CursorAdvanceR, cursor, step);
}

#pragma pop_macro("CallMethod")

namespace seq_cntr::detail {

template <IsSeqCntrRef CntrRef>
constexpr VTable<ElemOf(CntrRef)> BuildVTable_() {
#pragma push_macro("cntr_ref")
#define cntr_ref \
    static_cast<CntrRef>(*static_cast<meta::RemoveQual<CntrRef>*>(cntr))

#pragma push_macro("LoadRealCursor")
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define LoadRealCursor(cursor_name, allow_null)                          \
    if constexpr (!allow_null) {                                         \
        ZETA_Core_DebugUtils_Diag_PromiseAssert(cursor_name != nullptr); \
    }                                                                    \
                                                                         \
    alignas(CursorOf(CntrRef)) unsigned char                             \
        real_##cursor_name##_storage[sizeof(CursorOf(CntrRef))];         \
                                                                         \
    CursorOf(CntrRef) * real_##cursor_name;                              \
                                                                         \
    if constexpr (!allow_null) {                                         \
        real_##cursor_name = reinterpret_cast<CursorOf(CntrRef)*>(       \
            new (real_##cursor_name##_storage)                           \
                CursorOf(CntrRef){ meta::Move(*cursor_name) });          \
    } else if (cursor_name == nullptr) {                                 \
        real_##cursor_name = nullptr;                                    \
    } else {                                                             \
        real_##cursor_name = reinterpret_cast<CursorOf(CntrRef)*>(       \
            new (real_##cursor_name##_storage)                           \
                CursorOf(CntrRef){ meta::Move(*cursor_name) });          \
    }                                                                    \
    static_assert(true)

#pragma push_macro("StoreRealCursor")
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define StoreRealCursor(cursor_name, allow_null)          \
    if (!allow_null || cursor_name != nullptr) {          \
        *cursor_name = meta::Move(*real_##cursor_name);   \
                                                          \
        lifecycle::InvokeDestructor(*real_##cursor_name); \
    }                                                     \
    static_assert(true)

#pragma push_macro("LoadTwoRealCursor_PosDst")
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define LoadTwoRealCursor_PosDst(cursor_name_a, cursor_name_b)         \
    ZETA_Core_DebugUtils_Diag_PromiseAssert(cursor_name_a != nullptr); \
                                                                       \
    CursorOf(CntrRef)                                                  \
        real_##cursor_name_a##_storage{ meta::Move(*cursor_name_a) };  \
    alignas(CursorOf(CntrRef)) unsigned char                           \
        real_##cursor_name_b##_storage[sizeof(CursorOf(CntrRef))];     \
                                                                       \
    CursorOf(CntrRef) * real_##cursor_name_a;                          \
    CursorOf(CntrRef) * real_##cursor_name_b;                          \
                                                                       \
    real_##cursor_name_a = &real_##cursor_name_a##_storage;            \
                                                                       \
    if (cursor_name_b == nullptr) {                                    \
        real_##cursor_name_b = nullptr;                                \
    } else if (cursor_name_a == cursor_name_b) {                       \
        real_##cursor_name_b = real_##cursor_name_a;                   \
    } else {                                                           \
        real_##cursor_name_b = reinterpret_cast<CursorOf(CntrRef)*>(   \
            new (real_##cursor_name_b##_storage) CursorOf(CntrRef){}); \
    }                                                                  \
    static_assert(true)

#pragma push_macro("StoreTwoRealCursor_PosDst")
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define StoreTwoRealCursor_PosDst(cursor_name_a, cursor_name_b)       \
    if (cursor_name_b != nullptr && cursor_name_a != cursor_name_b) { \
        *cursor_name_b = meta::Move(*real_##cursor_name_b);           \
                                                                      \
        lifecycle::InvokeDestructor(*real_##cursor_name_b);           \
    }                                                                 \
                                                                      \
    *cursor_name_a = meta::Move(*real_##cursor_name_a);               \
    static_assert(true)

#pragma push_macro("LoadTwoRealCursor_AB")
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define LoadTwoRealCursor_AB(cursor_name_a, cursor_name_b)             \
    ZETA_Core_DebugUtils_Diag_PromiseAssert(cursor_name_a != nullptr); \
    ZETA_Core_DebugUtils_Diag_PromiseAssert(cursor_name_b != nullptr); \
                                                                       \
    CursorOf(CntrRef)                                                  \
        real_##cursor_name_a##_storage{ meta::Move(*cursor_name_a) };  \
    alignas(CursorOf(CntrRef)) unsigned char                           \
        real_##cursor_name_b##_storage[sizeof(CursorOf(CntrRef))];     \
                                                                       \
    CursorOf(CntrRef) * real_##cursor_name_a;                          \
    CursorOf(CntrRef) * real_##cursor_name_b;                          \
                                                                       \
    real_##cursor_name_a = &real_##cursor_name_a##_storage;            \
                                                                       \
    if (cursor_name_a == cursor_name_b) {                              \
        real_##cursor_name_b = real_##cursor_name_a;                   \
    } else {                                                           \
        real_##cursor_name_b = reinterpret_cast<CursorOf(CntrRef)*>(   \
            new (real_##cursor_name_b##_storage)                       \
                CursorOf(CntrRef){ meta::Move(*cursor_name_b) });      \
    }                                                                  \
    static_assert(true)

#pragma push_macro("StoreTwoRealCursor_AB")
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define StoreTwoRealCursor_AB(cursor_name_a, cursor_name_b) \
    if (cursor_name_a != cursor_name_b) {                   \
        *cursor_name_b = meta::Move(*real_##cursor_name_b); \
                                                            \
        lifecycle::InvokeDestructor(*real_##cursor_name_b); \
    }                                                       \
                                                            \
    *cursor_name_a = meta::Move(*real_##cursor_name_a);     \
    static_assert(true)

#pragma push_macro("F")
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define F(cap, method)                                    \
    []() constexpr {                                      \
        if constexpr (TestCapability(sd_cap_flag, cap)) { \
            return nullptr;                               \
        } else {                                          \
            return method;                                \
        }                                                 \
    }()

    constexpr capability::Flag sd_cap_flag{ (
        GetStaticDisabledCapabilityFlag)(meta::TypeWrapper<CntrRef>{}) };

    using Elem = ElemOf(CntrRef);

    VTable<Elem> table;

    for (auto& custom_tag : table.custom_tags) { custom_tag = 0; }

    table.get_elem_cnt = F(  //
        GetElemCnt, [](void* cntr) { return (GetElemCnt)(cntr_ref); });

    table.get_max_elem_cnt = F(  //
        GetMaxElemCnt, [](void* cntr) { return (GetMaxElemCnt)(cntr_ref); });

    table.get_lb_cursor = F(  //
        GetLBCursor, [](void* cntr, CursorLimit* dst_cursor) {
            LoadRealCursor(dst_cursor, true);

            (GetLBCursor)(cntr_ref, real_dst_cursor);

            StoreRealCursor(dst_cursor, true);
        });

    table.get_rb_cursor = F(  //
        GetRBCursor, [](void* cntr, CursorLimit* dst_cursor) {
            LoadRealCursor(dst_cursor, true);

            (GetRBCursor)(cntr_ref, real_dst_cursor);

            StoreRealCursor(dst_cursor, true);
        });

    table.peek_l = F(  //
        PeekL, [](void* cntr, CursorLimit* dst_cursor,
                  resolving::Packet<Elem, Elem>* resolving_packet) {
            LoadRealCursor(dst_cursor, true);

            (PeekL)(cntr_ref, real_dst_cursor, resolving_packet);

            StoreRealCursor(dst_cursor, true);
        });

    table.peek_r = F(  //
        PeekR, [](void* cntr, CursorLimit* dst_cursor,
                  resolving::Packet<Elem, Elem>* resolving_packet) {
            LoadRealCursor(dst_cursor, true);

            (PeekR)(cntr_ref, real_dst_cursor, resolving_packet);

            StoreRealCursor(dst_cursor, true);
        });

    table.refer = F(  //
        Refer, [](void* cntr, size_t idx, CursorLimit* dst_cursor,
                  resolving::Packet<Elem, Elem>* resolving_packet) {
            LoadRealCursor(dst_cursor, true);

            (Refer)(cntr_ref, idx, real_dst_cursor, resolving_packet);

            StoreRealCursor(dst_cursor, true);
        });

    table.derefer = F(  //
        Derefer, [](void* cntr, CursorLimit* pos_cursor,
                    resolving::Packet<Elem, Elem>* resolving_packet) {
            LoadRealCursor(pos_cursor, false);

            (Derefer)(cntr_ref, real_pos_cursor, resolving_packet);

            StoreRealCursor(pos_cursor, false);
        });

    table.read.basic =
        F(Read, [](void* cntr, CursorLimit* pos_cursor, size_t cnt,
                   seq_endpoint::acceptor::BasicAcceptor acceptor,
                   CursorLimit* dst_cursor) {
            LoadTwoRealCursor_PosDst(pos_cursor, dst_cursor);

            (Read)(cntr_ref, real_pos_cursor, cnt, acceptor, real_dst_cursor);

            StoreTwoRealCursor_PosDst(pos_cursor, dst_cursor);
        });

    table.read.poly = F(  //
        Read, [](void* cntr, CursorLimit* pos_cursor, size_t cnt,
                 poly_seq_endpoint::acceptor::Acceptor<Elem> acceptor,
                 CursorLimit* dst_cursor) {
            LoadTwoRealCursor_PosDst(pos_cursor, dst_cursor);

            (Read)(cntr_ref, real_pos_cursor, cnt, acceptor, real_dst_cursor);

            StoreTwoRealCursor_PosDst(pos_cursor, dst_cursor);
        });

    table.write.basic = F(  //
        Write, [](void* cntr, CursorLimit* pos_cursor, size_t cnt,
                  seq_endpoint::provider::BasicProvider provider,
                  CursorLimit* dst_cursor) {
            LoadTwoRealCursor_PosDst(pos_cursor, dst_cursor);

            (Write)(cntr_ref, real_pos_cursor, cnt, provider, real_dst_cursor);

            StoreTwoRealCursor_PosDst(pos_cursor, dst_cursor);
        });

    table.write.poly = F(  //
        Write, [](void* cntr, CursorLimit* pos_cursor, size_t cnt,
                  poly_seq_endpoint::provider::Provider<Elem> provider,
                  CursorLimit* dst_cursor) {
            LoadTwoRealCursor_PosDst(pos_cursor, dst_cursor);

            (Write)(cntr_ref, real_pos_cursor, cnt, provider, real_dst_cursor);

            StoreTwoRealCursor_PosDst(pos_cursor, dst_cursor);
        });

    table.read_write.poly = F(  //
        ReadWrite, [](void* cntr, CursorLimit* pos_cursor, size_t cnt,
                      poly_seq_endpoint::acceptor::Acceptor<Elem> acceptor,
                      CursorLimit* dst_cursor) {
            LoadTwoRealCursor_PosDst(pos_cursor, dst_cursor);

            (ReadWrite)(cntr_ref, real_pos_cursor, cnt, acceptor,
                        real_dst_cursor);

            StoreTwoRealCursor_PosDst(pos_cursor, dst_cursor);
        });

    table.push_l.basic = F(  //
        PushL, [](void* cntr, size_t cnt,
                  seq_endpoint::provider::BasicProvider provider,
                  CursorLimit* dst_beg_cursor, CursorLimit* dst_end_cursor) {
            ZETA_Core_DebugUtils_Diag_PromiseAssert(
                dst_beg_cursor == nullptr || dst_end_cursor == nullptr ||
                dst_beg_cursor != dst_end_cursor);

            LoadRealCursor(dst_beg_cursor, true);
            LoadRealCursor(dst_end_cursor, true);

            (PushL)(cntr_ref, cnt, provider, real_dst_beg_cursor,
                    real_dst_end_cursor);

            StoreRealCursor(dst_end_cursor, true);
            StoreRealCursor(dst_beg_cursor, true);
        });

    table.push_l.poly = F(  //
        PushL, [](void* cntr, size_t cnt,
                  poly_seq_endpoint::provider::Provider<Elem> provider,
                  CursorLimit* dst_beg_cursor, CursorLimit* dst_end_cursor) {
            ZETA_Core_DebugUtils_Diag_PromiseAssert(
                dst_beg_cursor == nullptr || dst_end_cursor == nullptr ||
                dst_beg_cursor != dst_end_cursor);

            LoadRealCursor(dst_beg_cursor, true);
            LoadRealCursor(dst_end_cursor, true);

            (PushL)(cntr_ref, cnt, provider, real_dst_beg_cursor,
                    real_dst_end_cursor);

            StoreRealCursor(dst_end_cursor, true);
            StoreRealCursor(dst_beg_cursor, true);
        });

    table.push_r.basic = F(  //
        PushR, [](void* cntr, size_t cnt,
                  seq_endpoint::provider::BasicProvider provider,
                  CursorLimit* dst_beg_cursor, CursorLimit* dst_end_cursor) {
            ZETA_Core_DebugUtils_Diag_PromiseAssert(
                dst_beg_cursor == nullptr || dst_end_cursor == nullptr ||
                dst_beg_cursor != dst_end_cursor);

            LoadRealCursor(dst_beg_cursor, true);
            LoadRealCursor(dst_end_cursor, true);

            (PushR)(cntr_ref, cnt, provider, real_dst_beg_cursor,
                    real_dst_end_cursor);

            StoreRealCursor(dst_end_cursor, true);
            StoreRealCursor(dst_beg_cursor, true);
        });

    table.push_r.poly = F(  //
        PushR, [](void* cntr, size_t cnt,
                  poly_seq_endpoint::provider::Provider<Elem> provider,
                  CursorLimit* dst_beg_cursor, CursorLimit* dst_end_cursor) {
            ZETA_Core_DebugUtils_Diag_PromiseAssert(
                dst_beg_cursor == nullptr || dst_end_cursor == nullptr ||
                dst_beg_cursor != dst_end_cursor);

            LoadRealCursor(dst_beg_cursor, true);
            LoadRealCursor(dst_end_cursor, true);

            (PushR)(cntr_ref, cnt, provider, real_dst_beg_cursor,
                    real_dst_end_cursor);

            StoreRealCursor(dst_end_cursor, true);
            StoreRealCursor(dst_beg_cursor, true);
        });

    table.insert.basic = F(  //
        Insert, [](void* cntr, CursorLimit* pos_cursor, size_t cnt,
                   seq_endpoint::provider::BasicProvider provider,
                   CursorLimit* dst_cursor) {
            LoadTwoRealCursor_PosDst(pos_cursor, dst_cursor);

            (Insert)(cntr_ref, real_pos_cursor, cnt, provider, real_dst_cursor);

            StoreTwoRealCursor_PosDst(pos_cursor, dst_cursor);
        });

    table.insert.poly = F(  //
        Insert, [](void* cntr, CursorLimit* pos_cursor, size_t cnt,
                   poly_seq_endpoint::provider::Provider<Elem> provider,
                   CursorLimit* dst_cursor) {
            LoadTwoRealCursor_PosDst(pos_cursor, dst_cursor);

            (Insert)(cntr_ref, real_pos_cursor, cnt, provider, real_dst_cursor);

            StoreTwoRealCursor_PosDst(pos_cursor, dst_cursor);
        });

    table.pop_l.basic = F(  //
        PopL, [](void* cntr, size_t cnt,
                 seq_endpoint::acceptor::BasicAcceptor acceptor,
                 CursorLimit* dst_cursor) {
            LoadRealCursor(dst_cursor, true);

            (PopL)(cntr_ref, cnt, acceptor, real_dst_cursor);

            StoreRealCursor(dst_cursor, true);
        });

    table.pop_l.poly = F(  //
        PopL, [](void* cntr, size_t cnt,
                 poly_seq_endpoint::acceptor::Acceptor<Elem> acceptor,
                 CursorLimit* dst_cursor) {
            LoadRealCursor(dst_cursor, true);

            (PopL)(cntr_ref, cnt, acceptor, real_dst_cursor);

            StoreRealCursor(dst_cursor, true);
        });

    table.pop_r.basic = F(  //
        PopR, [](void* cntr, size_t cnt,
                 seq_endpoint::acceptor::BasicAcceptor acceptor,
                 CursorLimit* dst_cursor) {
            LoadRealCursor(dst_cursor, true);

            (PopR)(cntr_ref, cnt, acceptor, real_dst_cursor);

            StoreRealCursor(dst_cursor, true);
        });

    table.pop_r.poly = F(  //
        PopR, [](void* cntr, size_t cnt,
                 poly_seq_endpoint::acceptor::Acceptor<Elem> acceptor,
                 CursorLimit* dst_cursor) {
            LoadRealCursor(dst_cursor, true);

            (PopR)(cntr_ref, cnt, acceptor, real_dst_cursor);

            StoreRealCursor(dst_cursor, true);
        });

    table.erase.basic = F(  //
        Erase, [](void* cntr, CursorLimit* pos_cursor, size_t cnt,
                  seq_endpoint::acceptor::BasicAcceptor acceptor) {
            ZETA_Core_DebugUtils_Diag_PromiseAssert(pos_cursor != nullptr);

            LoadRealCursor(pos_cursor, false);

            (Erase)(cntr_ref, real_pos_cursor, cnt, acceptor);

            StoreRealCursor(pos_cursor, false);
        });

    table.erase.poly = F(  //
        Erase, [](void* cntr, CursorLimit* pos_cursor, size_t cnt,
                  poly_seq_endpoint::acceptor::Acceptor<Elem> acceptor) {
            ZETA_Core_DebugUtils_Diag_PromiseAssert(pos_cursor != nullptr);

            LoadRealCursor(pos_cursor, false);

            (Erase)(cntr_ref, real_pos_cursor, cnt, acceptor);

            StoreRealCursor(pos_cursor, false);
        });

    table.erase_all.basic =
        F(EraseAll,
          [](void* cntr, seq_endpoint::acceptor::BasicAcceptor acceptor) {
              (EraseAll)(cntr_ref, acceptor);
          });

    table.erase_all.poly =
        F(EraseAll,
          [](void* cntr, poly_seq_endpoint::acceptor::Acceptor<Elem> acceptor) {
              (EraseAll)(cntr_ref, acceptor);
          });

    table.copy_cursor = F(  //
        CopyCursor,
        [](void* cntr, CursorLimit* src_cursor, CursorLimit* dst_cursor) {
            ZETA_Core_DebugUtils_Diag_PromiseAssert(src_cursor != nullptr);
            ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_cursor != nullptr);

            ZETA_Core_DebugUtils_Diag_PromiseAssert(src_cursor != dst_cursor);

            CursorOf(CntrRef) real_src_cursor{ *src_cursor };
            CursorOf(CntrRef) real_dst_cursor;

            (CopyCursor)(cntr_ref, &real_src_cursor, &real_dst_cursor);

            *src_cursor = meta::Move(real_src_cursor);
            *dst_cursor = meta::Move(real_dst_cursor);
        });

    table.are_equal_cursor = F(  //
        AreEqualCursor,
        [](void* cntr, CursorLimit* cursor_a, CursorLimit* cursor_b) {
            LoadTwoRealCursor_AB(cursor_a, cursor_b);

            decltype(auto) ret{ (AreEqualCursor)(cntr_ref, real_cursor_a,
                                                 real_cursor_b) };

            StoreTwoRealCursor_AB(cursor_a, cursor_b);

            return ret;
        });

    table.compare_cursor = F(  //
        CompareCursor,
        [](void* cntr, CursorLimit* cursor_a, CursorLimit* cursor_b) {
            LoadTwoRealCursor_AB(cursor_a, cursor_b);

            decltype(auto) ret{ (CompareCursor)(cntr_ref, real_cursor_a,
                                                real_cursor_b) };

            StoreTwoRealCursor_AB(cursor_a, cursor_b);

            return ret;
        });

    table.get_cursor_dist = F(  //
        GetCursorDist,
        [](void* cntr, CursorLimit* cursor_a, CursorLimit* cursor_b) {
            LoadTwoRealCursor_AB(cursor_a, cursor_b);

            decltype(auto) ret{ (GetCursorDist)(cntr_ref, real_cursor_a,
                                                real_cursor_b) };

            StoreTwoRealCursor_AB(cursor_a, cursor_b);

            return ret;
        });

    table.get_cursor_idx = F(  //
        GetCursorIdx, [](void* cntr, CursorLimit* cursor) {
            LoadRealCursor(cursor, false);

            decltype(auto) ret{ (GetCursorIdx)(cntr_ref, real_cursor) };

            StoreRealCursor(cursor, false);

            return ret;
        });

    table.cursor_step_l = F(  //
        CursorStepL, [](void* cntr, CursorLimit* cursor) {
            LoadRealCursor(cursor, false);

            (CursorStepL)(cntr_ref, real_cursor);

            StoreRealCursor(cursor, false);
        });

    table.cursor_step_r = F(  //
        CursorStepR, [](void* cntr, CursorLimit* cursor) {
            LoadRealCursor(cursor, false);

            (CursorStepR)(cntr_ref, real_cursor);

            StoreRealCursor(cursor, false);
        });

    table.cursor_advance_l = F(  //
        CursorAdvanceL, [](void* cntr, CursorLimit* cursor, size_t step) {
            LoadRealCursor(cursor, false);

            (CursorAdvanceL)(cntr_ref, real_cursor, step);

            StoreRealCursor(cursor, false);
        });

    table.cursor_advance_r = F(  //
        CursorAdvanceR, [](void* cntr, CursorLimit* cursor, size_t step) {
            LoadRealCursor(cursor, false);

            (CursorAdvanceR)(cntr_ref, real_cursor, step);

            StoreRealCursor(cursor, false);
        });

    for (auto& custom_method : table.custom_methods) {
        custom_method = nullptr;
    }

#pragma pop_macro("F")
#pragma pop_macro("StoreTwoRealCursor_AB")
#pragma pop_macro("LoadTwoRealCursor_AB")
#pragma pop_macro("StoreTwoRealCursor_PosDst")
#pragma pop_macro("LoadTwoRealCursor_PosDst")
#pragma pop_macro("StoreRealCursor")
#pragma pop_macro("LoadRealCursor")
#pragma pop_macro("cntr_ref")

    return table;
}

template <IsSeqCntrRef CntrRef>
inline constexpr VTable<ElemOf(CntrRef)> vtable_{ (BuildVTable_<CntrRef>)() };

}  // namespace seq_cntr::detail

template <seq_cntr::IsSeqCntrRef CntrRef>
constexpr seq_cntr::VTable<ElemOf(CntrRef)> const& seq_cntr::GetVTable() {
    return detail::vtable_<CntrRef>;
}

constexpr bool seq_cntr::op_check::CanRefer(size_t idx, size_t cnt,
                                            size_t elem_cnt) {
    return elem_cnt <= max_max_elem_cnt && idx + 1 < elem_cnt + 2 &&
           cnt <= elem_cnt - idx + 1;
}

constexpr bool seq_cntr::op_check::CanDerefer(size_t idx, size_t cnt,
                                              size_t elem_cnt) {
    return elem_cnt <= max_max_elem_cnt && idx <= elem_cnt &&
           cnt <= elem_cnt - idx;
}

constexpr bool seq_cntr::op_check::CanPushL(size_t cnt, size_t elem_cnt,
                                            size_t max_elem_cnt) {
    return elem_cnt <= max_elem_cnt && max_elem_cnt <= max_max_elem_cnt &&
           cnt <= max_elem_cnt - elem_cnt;
}

constexpr bool seq_cntr::op_check::CanPushR(size_t cnt, size_t elem_cnt,
                                            size_t max_elem_cnt) {
    return elem_cnt <= max_elem_cnt && max_elem_cnt <= max_max_elem_cnt &&
           cnt <= max_elem_cnt - elem_cnt;
}

constexpr bool seq_cntr::op_check::CanInsert(size_t idx, size_t cnt,
                                             size_t elem_cnt,
                                             size_t max_elem_cnt) {
    return elem_cnt <= max_elem_cnt && max_elem_cnt <= max_max_elem_cnt &&
           idx <= elem_cnt && elem_cnt <= max_elem_cnt &&
           cnt <= max_elem_cnt - elem_cnt;
}

constexpr bool seq_cntr::op_check::CanPopL(size_t cnt, size_t elem_cnt) {
    return cnt <= elem_cnt;
}

constexpr bool seq_cntr::op_check::CanPopR(size_t cnt, size_t elem_cnt) {
    return cnt <= elem_cnt;
}

constexpr bool seq_cntr::op_check::CanErase(size_t idx, size_t cnt,
                                            size_t elem_cnt) {
    return (CanDerefer)(idx, cnt, elem_cnt);
}

constexpr bool seq_cntr::op_check::CanStepL(size_t idx, size_t elem_cnt) {
    return (CanAdvanceL)(idx, 1, elem_cnt);
}

constexpr bool seq_cntr::op_check::CanStepR(size_t idx, size_t elem_cnt) {
    return (CanAdvanceR)(idx, 1, elem_cnt);
}

constexpr bool seq_cntr::op_check::CanAdvanceL(size_t idx, size_t step,
                                               size_t elem_cnt) {
    return elem_cnt <= max_max_elem_cnt && idx + 1 < elem_cnt + 2 &&
           step <= idx + 1;
}

constexpr bool seq_cntr::op_check::CanAdvanceR(size_t idx, size_t step,
                                               size_t elem_cnt) {
    return elem_cnt <= max_max_elem_cnt && idx + 1 < elem_cnt + 2 &&
           step <= elem_cnt - idx;
}

#pragma pop_macro("ElemOf")
#pragma pop_macro("CursorOf")
#pragma pop_macro("TestCapability")

}  // namespace zeta::core
