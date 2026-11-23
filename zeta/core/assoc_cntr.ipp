#pragma once

#include <zeta/core/assoc_cntr.hpp>
#include <zeta/core/hash.ipp>
#include <zeta/core/meta.hpp>

namespace zeta::core {

#pragma push_macro("TestCapability")
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define TestCapability(cap_flag, cap_name)                                     \
    (((cap_flag) & (static_cast<capability::Flag>(1)                           \
                    << meta::EnumToUnderlying(capability::Kind::cap_name))) != \
     0)

#pragma push_macro("ElemOf")
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define ElemOf(CntrForm)                                              \
    zeta::core::meta::GetTypeWrapperType<                             \
        decltype(zeta::core::meta::RemoveQual<CntrForm>::GetElemType( \
            zeta::core::assoc_cntr::Tag{}))>

#pragma push_macro("CursorOf")
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define CursorOf(CntrForm)                                              \
    zeta::core::meta::GetTypeWrapperType<                               \
        decltype(zeta::core::meta::RemoveQual<CntrForm>::GetCursorType( \
            zeta::core::assoc_cntr::Tag{}))>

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

template <assoc_cntr::IsAssocCntrForm CntrForm>
constexpr void assoc_cntr::CheckCapabilityFlags(CntrForm&& cntr) {
    using CntrQual = CntrForm&&;

    constexpr capability::Flag se_cap_flag{ (
        GetStaticEnabledCapabilityFlag)(meta::TypeWrapper<CntrQual>{}) };

    constexpr capability::Flag sd_cap_flag{ (
        GetStaticDisabledCapabilityFlag)(meta::TypeWrapper<CntrQual>{}) };

    capability::Flag de_cap_flag{ (
        GetDynamicEnabledCapabilityFlag)(static_cast<CntrQual>(cntr)) };

    capability::Flag dd_cap_flag{ (
        GetDynamicDisabledCapabilityFlag)(static_cast<CntrQual>(cntr)) };

    static_assert(
        quad_cap_sys::CheckFlags(capability::config, se_cap_flag, sd_cap_flag));

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        quad_cap_sys::CheckQuadFlags(capability::config, se_cap_flag,
                                     sd_cap_flag, de_cap_flag, dd_cap_flag));
}

template <assoc_cntr::IsAssocCntr Cntr>
constexpr meta::TypeWrapper<ElemOf(Cntr)> assoc_cntr::GetElemType() {
    return meta::RemoveConstVolatileReference<Cntr>::GetElemType(Tag{});
}

template <assoc_cntr::IsAssocCntr Cntr>
constexpr meta::TypeWrapper<CursorOf(Cntr)> assoc_cntr::GetCursorType() {
    return meta::RemoveConstVolatileReference<Cntr>::GetCursorType(Tag{});
}

template <assoc_cntr::IsAssocCntrQual CntrQual>
constexpr assoc_cntr::capability::Flag
assoc_cntr::GetStaticEnabledCapabilityFlag(meta::TypeWrapper<CntrQual>) {
    return meta::RemoveQual<CntrQual>::GetStaticEnabledCapabilityFlag(
        Tag{}, meta::TypeWrapper<CntrQual>{});
}

template <assoc_cntr::IsAssocCntrQual CntrQual>
constexpr assoc_cntr::capability::Flag
assoc_cntr::GetStaticDisabledCapabilityFlag(meta::TypeWrapper<CntrQual>) {
    return meta::RemoveQual<CntrQual>::GetStaticDisabledCapabilityFlag(
        Tag{}, meta::TypeWrapper<CntrQual>{});
}

template <assoc_cntr::IsAssocCntrForm CntrForm>
constexpr assoc_cntr::capability::Flag
assoc_cntr::GetDynamicEnabledCapabilityFlag(CntrForm&& cntr) {
    return cntr.GetDynamicEnabledCapabilityFlag(Tag{});
}

template <assoc_cntr::IsAssocCntrForm CntrForm>
constexpr assoc_cntr::capability::Flag
assoc_cntr::GetDynamicDisabledCapabilityFlag(CntrForm&& cntr) {
    return cntr.GetDynamicDisabledCapabilityFlag(Tag{});
}

template <assoc_cntr::IsAssocCntrForm CntrForm>
constexpr void* assoc_cntr::GetReferedInstPtr(CntrForm&& cntr) {
    return cntr.GetReferedInstPtr(Tag{});
}

template <assoc_cntr::IsAssocCntrForm CntrForm>
constexpr size_t assoc_cntr::GetElemCnt(CntrForm&& cntr) {
    CallMethod(CntrForm&&, GetElemCnt, GetElemCnt);
}

template <assoc_cntr::IsAssocCntrForm CntrForm>
constexpr size_t assoc_cntr::GetMaxElemCnt(CntrForm&& cntr) {
    CallMethod(CntrForm&&, GetMaxElemCnt, GetMaxElemCnt);
}

template <assoc_cntr::IsAssocCntrForm CntrForm>
constexpr decltype(auto) assoc_cntr::GetLBCursor(CntrForm&& cntr,
                                                 CursorOf(CntrForm&&) *
                                                     dst_cursor) {
    CallMethod(CntrForm&&, GetLBCursor, GetLBCursor, dst_cursor);
}

template <assoc_cntr::IsAssocCntrForm CntrForm>
constexpr decltype(auto) assoc_cntr::GetRBCursor(CntrForm&& cntr,
                                                 CursorOf(CntrForm&&) *
                                                     dst_cursor) {
    CallMethod(CntrForm&&, GetRBCursor, GetRBCursor, dst_cursor);
}

template <assoc_cntr::IsAssocCntrForm CntrForm>
constexpr decltype(auto) assoc_cntr::PeekL(
    CntrForm&& cntr, CursorOf(CntrForm&&) * dst_cursor,
    resolving::Packet<ElemOf(CntrForm&&), ElemOf(CntrForm&&)>*
        resolving_packet) {
    CallMethod(CntrForm&&, PeekL, PeekL, dst_cursor, resolving_packet);
}

template <assoc_cntr::IsAssocCntrForm CntrForm>
constexpr decltype(auto) assoc_cntr::PeekR(
    CntrForm&& cntr, CursorOf(CntrForm&&) * dst_cursor,
    resolving::Packet<ElemOf(CntrForm&&), ElemOf(CntrForm&&)>*
        resolving_packet) {
    CallMethod(CntrForm&&, PeekR, PeekR, dst_cursor, resolving_packet);
}

template <assoc_cntr::IsAssocCntrForm CntrForm>
constexpr decltype(auto) assoc_cntr::Derefer(
    CntrForm&& cntr, CursorOf(CntrForm&&) * pos_cursor,
    resolving::Packet<ElemOf(CntrForm&&), ElemOf(CntrForm&&)>*
        resolving_packet_ptr) {
    CallMethod(CntrForm&&, Derefer, Derefer, pos_cursor, resolving_packet_ptr);
}

template <assoc_cntr::IsAssocCntrForm CntrForm, typename Key>
constexpr decltype(auto) assoc_cntr::Find(
    CntrForm&& cntr, Key const& key, CursorOf(CntrForm&&) * dst_cursor,
    resolving::Packet<ElemOf(CntrForm&&), ElemOf(CntrForm&&)>*
        resolving_packet_ptr) {
    CallMethod(CntrForm&&, Find, Find, key, dst_cursor, resolving_packet_ptr);
}

template <assoc_cntr::IsAssocCntrForm CntrForm,
          seq_endpoint::provider::IsProvider<ElemOf(CntrForm&&)> Provider>
constexpr decltype(auto) assoc_cntr::Write(CntrForm&& cntr,
                                           CursorOf(CntrForm) * pos_cursor,
                                           Provider&& provider,
                                           CursorOf(CntrForm) * dst_cursor) {
    CallMethod(CntrForm&&, Insert, Insert, pos_cursor, provider, dst_cursor);
}

template <assoc_cntr::IsAssocCntrForm CntrForm, typename Key,
          seq_endpoint::provider::IsProvider<ElemOf(CntrForm&&)> Provider>
constexpr decltype(auto) assoc_cntr::Insert(
    CntrForm&& cntr, Key const& key, Provider&& provider,
    CursorOf(CntrForm) * dst_cursor,
    resolving::Packet<ElemOf(CntrForm&&), ElemOf(CntrForm&&)>*
        resolving_packet_ptr) {
    CallMethod(CntrForm&&, Insert, Insert, key, provider, dst_cursor,
               resolving_packet_ptr);
}

template <assoc_cntr::IsAssocCntrForm CntrForm,
          seq_endpoint::acceptor::IsAcceptorInstOrRef<ElemOf(CntrForm)>
              AcceptorInstOrRef>
constexpr decltype(auto) assoc_cntr::PopL(CntrForm&& cntr, size_t cnt,
                                          AcceptorInstOrRef&& acceptor,
                                          CursorOf(CntrForm) * dst_cursor) {
    CallMethod(CntrForm&&, PopL, PopL, cnt, acceptor, dst_cursor);
}

template <assoc_cntr::IsAssocCntrForm CntrForm,
          seq_endpoint::acceptor::IsAcceptorInstOrRef<ElemOf(CntrForm)>
              AcceptorInstOrRef>
constexpr decltype(auto) assoc_cntr::PopR(CntrForm&& cntr, size_t cnt,
                                          AcceptorInstOrRef&& acceptor,
                                          CursorOf(CntrForm) * dst_cursor) {
    CallMethod(CntrForm&&, PopR, PopR, cnt, acceptor, dst_cursor);
}

template <assoc_cntr::IsAssocCntrForm CntrForm,
          seq_endpoint::acceptor::IsAcceptorInstOrRef<ElemOf(CntrForm)>
              AcceptorInstOrRef>
constexpr decltype(auto) assoc_cntr::Erase(CntrForm&& cntr,
                                           CursorOf(CntrForm) * pos_cursor,
                                           size_t cnt,
                                           AcceptorInstOrRef&& acceptor) {
    CallMethod(CntrForm&&, Erase, Erase, pos_cursor, cnt, acceptor);
}

template <assoc_cntr::IsAssocCntrForm CntrForm>
constexpr decltype(auto) assoc_cntr::EraseAll(CntrForm&& cntr) {
    CallMethod(CntrForm&&, EraseAll, EraseAll);
}

template <assoc_cntr::IsAssocCntrForm CntrForm>
constexpr decltype(auto) assoc_cntr::CopyCursor(CntrForm&& cntr,
                                                CursorOf(CntrForm) * src_cursor,
                                                CursorOf(CntrForm) *
                                                    dst_cursor) {
    CallMethod(CntrForm&&, CopyCursor, CopyCursor, src_cursor, dst_cursor);
}

template <assoc_cntr::IsAssocCntrForm CntrForm>
constexpr bool assoc_cntr::AreEqualCursor(CntrForm&& cntr,
                                          CursorOf(CntrForm) * cursor_a,
                                          CursorOf(CntrForm) * cursor_b) {
    CallMethod(CntrForm&&, AreEqualCursor, AreEqualCursor, cursor_a, cursor_b);
}

template <assoc_cntr::IsAssocCntrForm CntrForm>
constexpr comparison::Ordering assoc_cntr::CompareCursor(
    CntrForm&& cntr, CursorOf(CntrForm) * cursor_a,
    CursorOf(CntrForm) * cursor_b) {
    CallMethod(CntrForm&&, CompareCursor, CompareCursor, cursor_a, cursor_b);
}

template <assoc_cntr::IsAssocCntrForm CntrForm>
constexpr size_t assoc_cntr::GetCursorDist(CntrForm&& cntr,
                                           CursorOf(CntrForm) * cursor_a,
                                           CursorOf(CntrForm) * cursor_b) {
    CallMethod(CntrForm&&, GetCursorDist, GetCursorDist, cursor_a, cursor_b);
}

template <assoc_cntr::IsAssocCntrForm CntrForm>
constexpr size_t assoc_cntr::GetCursorIdx(CntrForm&& cntr,
                                          CursorOf(CntrForm) * cursor) {
    CallMethod(CntrForm&&, GetCursorIdx, GetCursorIdx, cursor);
}

template <assoc_cntr::IsAssocCntrForm CntrForm>
constexpr decltype(auto) assoc_cntr::CursorStepL(CntrForm&& cntr,
                                                 CursorOf(CntrForm) * cursor) {
    CallMethod(CntrForm&&, CursorStepL, CursorStepL, cursor);
}

template <assoc_cntr::IsAssocCntrForm CntrForm>
constexpr decltype(auto) assoc_cntr::CursorStepR(CntrForm&& cntr,
                                                 CursorOf(CntrForm) * cursor) {
    CallMethod(CntrForm&&, CursorStepR, CursorStepR, cursor);
}

template <assoc_cntr::IsAssocCntrForm CntrForm>
constexpr decltype(auto) assoc_cntr::CursorAdvanceL(CntrForm&& cntr,
                                                    CursorOf(CntrForm) * cursor,
                                                    size_t step) {
    CallMethod(CntrForm&&, CursorAdvanceL, CursorAdvanceL, cursor, step);
}

template <assoc_cntr::IsAssocCntrForm CntrForm>
constexpr decltype(auto) assoc_cntr::CursorAdvanceR(CntrForm&& cntr,
                                                    CursorOf(CntrForm) * cursor,
                                                    size_t step) {
    CallMethod(CntrForm&&, CursorAdvanceR, CursorAdvanceR, cursor, step);
}

#pragma pop_macro("CallMethod")

namespace assoc_cntr::detail {

template <assoc_cntr::IsAssocCntrQual CntrQual>
constexpr VTable<ElemOf(CntrQual)> BuildVTable_() {
#pragma push_macro("cntr_ref")
#define cntr_ref \
    static_cast<CntrQual>(*static_cast<meta::RemoveQual<CntrQual>*>(cntr))

#pragma push_macro("LoadRealCursor")
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define LoadRealCursor(cursor_name, allow_null)                          \
    if constexpr (!allow_null) {                                         \
        ZETA_Core_DebugUtils_Diag_PromiseAssert(cursor_name != nullptr); \
    }                                                                    \
                                                                         \
    alignas(CursorOf(CntrQual)) unsigned char                            \
        real_##cursor_name##_storage[sizeof(CursorOf(CntrQual))];        \
                                                                         \
    CursorOf(CntrQual) * real_##cursor_name;                             \
                                                                         \
    if constexpr (!allow_null) {                                         \
        real_##cursor_name = reinterpret_cast<CursorOf(CntrQual)*>(      \
            new (real_##cursor_name##_storage)                           \
                CursorOf(CntrQual){ meta::Move(*cursor_name) });         \
    } else if (cursor_name == nullptr) {                                 \
        real_##cursor_name = nullptr;                                    \
    } else {                                                             \
        real_##cursor_name = reinterpret_cast<CursorOf(CntrQual)*>(      \
            new (real_##cursor_name##_storage)                           \
                CursorOf(CntrQual){ meta::Move(*cursor_name) });         \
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
#define LoadTwoRealCursor_PosDst(cursor_name_a, cursor_name_b)          \
    ZETA_Core_DebugUtils_Diag_PromiseAssert(cursor_name_a != nullptr);  \
                                                                        \
    CursorOf(CntrQual)                                                  \
        real_##cursor_name_a##_storage{ meta::Move(*cursor_name_a) };   \
    alignas(CursorOf(CntrQual)) unsigned char                           \
        real_##cursor_name_b##_storage[sizeof(CursorOf(CntrQual))];     \
                                                                        \
    CursorOf(CntrQual) * real_##cursor_name_a;                          \
    CursorOf(CntrQual) * real_##cursor_name_b;                          \
                                                                        \
    real_##cursor_name_a = &real_##cursor_name_a##_storage;             \
                                                                        \
    if (cursor_name_b == nullptr) {                                     \
        real_##cursor_name_b = nullptr;                                 \
    } else if (cursor_name_a == cursor_name_b) {                        \
        real_##cursor_name_b = real_##cursor_name_a;                    \
    } else {                                                            \
        real_##cursor_name_b = reinterpret_cast<CursorOf(CntrQual)*>(   \
            new (real_##cursor_name_b##_storage) CursorOf(CntrQual){}); \
    }                                                                   \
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
    CursorOf(CntrQual)                                                 \
        real_##cursor_name_a##_storage{ meta::Move(*cursor_name_a) };  \
    alignas(CursorOf(CntrQual)) unsigned char                          \
        real_##cursor_name_b##_storage[sizeof(CursorOf(CntrQual))];    \
                                                                       \
    CursorOf(CntrQual) * real_##cursor_name_a;                         \
    CursorOf(CntrQual) * real_##cursor_name_b;                         \
                                                                       \
    real_##cursor_name_a = &real_##cursor_name_a##_storage;            \
                                                                       \
    if (cursor_name_a == cursor_name_b) {                              \
        real_##cursor_name_b = real_##cursor_name_a;                   \
    } else {                                                           \
        real_##cursor_name_b = reinterpret_cast<CursorOf(CntrQual)*>(  \
            new (real_##cursor_name_b##_storage)                       \
                CursorOf(CntrQual){ meta::Move(*cursor_name_b) });     \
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
        GetStaticDisabledCapabilityFlag)(meta::TypeWrapper<CntrQual>{}) };

    using Elem = ElemOf(CntrQual);

    VTable<Elem> table;

    for (auto& custom_tag : table.custom_tags) { custom_tag = 0; }

    table.get_elem_cnt = F(  //
        GetElemCnt, [](void* cntr) { return (GetElemCnt)(cntr_ref); });

    table.get_max_elem_cnt = F(  //
        GetMaxElemCnt, [](void* cntr) { return (GetMaxElemCnt)(cntr_ref); });

    table.get_lb_cursor = F(  //
        GetLBCursor, [](void* cntr, void* dst_cursor) {
            (GetLBCursor)(cntr_ref, dst_cursor);
        });

    table.get_rb_cursor = F(  //
        GetRBCursor, [](void* cntr, void* dst_cursor) {
            (GetRBCursor)(cntr_ref, dst_cursor);
        });

    table.peek_l = F(  //
        PeekL, [](void* cntr, assoc_cntr::CursorLimit* dst_cursor,
                  resolving::Packet<Elem, Elem>* resolving_packet) {
            LoadRealCursor(dst_cursor, true);

            (PeekL)(cntr_ref, real_dst_cursor, resolving_packet);

            StoreRealCursor(dst_cursor, true);
        });

    table.peek_r = F(  //
        PeekR, [](void* cntr, assoc_cntr::CursorLimit* dst_cursor,
                  resolving::Packet<Elem, Elem>* resolving_packet) {
            LoadRealCursor(dst_cursor, true);

            (PeekR)(cntr_ref, real_dst_cursor, resolving_packet);

            StoreRealCursor(dst_cursor, true);
        });

    table.derefer = F(  //
        Derefer, [](void* cntr, assoc_cntr::CursorLimit* pos_cursor,
                    resolving::Packet<Elem, Elem>* resolving_packet) {
            LoadRealCursor(pos_cursor, false);

            (Derefer)(cntr_ref, real_pos_cursor, resolving_packet);

            StoreRealCursor(pos_cursor, false);
        });

    table.find = F(  //
        Find,
        [](void* cntr, WrappedKey const& wrapped_key, CursorLimit* dst_cursor,
           resolving::Packet<Elem, Elem>* resolving_packet) {
            LoadRealCursor(dst_cursor, true);

            bool found{ (Find)(cntr_ref, wrapped_key, real_dst_cursor,
                               resolving_packet) };

            StoreRealCursor(dst_cursor, true);

            return found;
        });

    table.insert.basic = F(  //
        Insert,
        [](void* cntr, WrappedKey const& wrapped_key,
           seq_endpoint::provider::BasicProvider provider,
           CursorLimit* dst_cursor,
           resolving::Packet<Elem, Elem>* resolving_packet) {
            LoadRealCursor(dst_cursor, true);

            (Insert)(cntr_ref, wrapped_key, provider, real_dst_cursor,
                     resolving_packet);

            StoreRealCursor(dst_cursor, true);
        }),

    table.insert.poly = F(  //
        Insert,
        [](void* cntr, WrappedKey const& wrapped_key,
           poly_seq_endpoint::provider::Provider<Elem> provider,
           CursorLimit* dst_cursor,
           resolving::Packet<Elem, Elem>* resolving_packet) {
            LoadRealCursor(dst_cursor, true);

            (Insert)(cntr_ref, wrapped_key, provider, real_dst_cursor,
                     resolving_packet);

            StoreRealCursor(dst_cursor, true);
        }),

    table.pop_l.basic = F(  //
        PopL,
        [](void* cntr, size_t cnt,
           seq_endpoint::acceptor::BasicAcceptor acceptor,
           CursorLimit* dst_cursor) {
            LoadRealCursor(dst_cursor, true);

            (PopL)(cntr_ref, cnt, acceptor, real_dst_cursor);

            StoreRealCursor(dst_cursor, true);
        }),

    table.pop_l.poly = F(  //
        PopL,
        [](void* cntr, size_t cnt,
           poly_seq_endpoint::acceptor::Acceptor<Elem> acceptor,
           CursorLimit* dst_cursor) {
            LoadRealCursor(dst_cursor, true);

            (PopL)(cntr_ref, cnt, acceptor, real_dst_cursor);

            StoreRealCursor(dst_cursor, true);
        }),

    table.pop_r.basic = F(  //
        PopR,
        [](void* cntr, size_t cnt,
           seq_endpoint::acceptor::BasicAcceptor acceptor,
           CursorLimit* dst_cursor) {
            LoadRealCursor(dst_cursor, true);

            (PopR)(cntr_ref, cnt, acceptor, real_dst_cursor);

            StoreRealCursor(dst_cursor, true);
        }),

    table.pop_r.poly = F(  //
        PopR,
        [](void* cntr, size_t cnt,
           poly_seq_endpoint::acceptor::Acceptor<Elem> acceptor,
           CursorLimit* dst_cursor) {
            LoadRealCursor(dst_cursor, true);

            (PopR)(cntr_ref, cnt, acceptor, real_dst_cursor);

            StoreRealCursor(dst_cursor, true);
        }),

    table.erase.basic = F(  //
        Erase,
        [](void* cntr, CursorLimit* pos_cursor,
           seq_endpoint::acceptor::BasicAcceptor acceptor) {
            LoadRealCursor(pos_cursor, false);

            (Erase)(cntr_ref, real_pos_cursor, acceptor);

            StoreRealCursor(pos_cursor, false);
        }),

    table.erase.poly = F(  //
        Erase,
        [](void* cntr, CursorLimit* pos_cursor,
           poly_seq_endpoint::acceptor::Acceptor<Elem> acceptor) {
            LoadRealCursor(pos_cursor, false);

            (Erase)(cntr_ref, real_pos_cursor, acceptor);

            StoreRealCursor(pos_cursor, false);
        }),

    table.erase_all.basic = F(  //
        EraseAll,
        [](void* cntr, seq_endpoint::acceptor::BasicAcceptor acceptor) {
            (EraseAll)(cntr_ref, acceptor);
        });

    table.erase_all.poly = F(  //
        EraseAll,
        [](void* cntr, poly_seq_endpoint::acceptor::Acceptor<Elem> acceptor) {
            (EraseAll)(cntr_ref, acceptor);
        });

    table.copy_cursor = F(  //
        CopyCursor,
        [](void* cntr, CursorLimit* src_cursor, CursorLimit* dst_cursor) {
            LoadTwoRealCursor_AB(src_cursor, dst_cursor);

            (CopyCursor)(cntr_ref, real_src_cursor, real_dst_cursor);

            StoreTwoRealCursor_AB(src_cursor, dst_cursor);
        });

    table.are_equal_cursor = F(  //
        AreEqualCursor,
        [](void* cntr, CursorLimit* cursor_a, CursorLimit* cursor_b) {
            LoadTwoRealCursor_AB(cursor_a, cursor_b);

            bool result{ (AreEqualCursor)(cntr_ref, real_cursor_a,
                                          real_cursor_b) };

            StoreTwoRealCursor_AB(cursor_a, cursor_b);

            return result;
        });

    table.compare_cursor = F(  //
        CompareCursor,
        [](void* cntr, CursorLimit* cursor_a, CursorLimit* cursor_b) {
            LoadTwoRealCursor_AB(cursor_a, cursor_b);

            comparison::Ordering result{ (
                CompareCursor)(cntr_ref, real_cursor_a, real_cursor_b) };

            StoreTwoRealCursor_AB(cursor_a, cursor_b);

            return result;
        });

    table.get_cursor_dist = F(  //
        GetCursorDist,
        [](void* cntr, CursorLimit* cursor_a, CursorLimit* cursor_b) {
            LoadTwoRealCursor_AB(cursor_a, cursor_b);

            size_t result{ (GetCursorDist)(cntr_ref, real_cursor_a,
                                           real_cursor_b) };

            StoreTwoRealCursor_AB(cursor_a, cursor_b);

            return result;
        });

    table.get_cursor_idx = F(  //
        GetCursorIdx, [](void* cntr, CursorLimit* cursor) {
            LoadRealCursor(cursor, false);

            size_t result{ (GetCursorIdx)(cntr_ref, real_cursor) };

            StoreRealCursor(cursor, false);

            return result;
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

template <IsAssocCntr Cntr>
inline constexpr VTable<ElemOf(Cntr)> vtable_{ (BuildVTable_<Cntr>)() };

}  // namespace assoc_cntr::detail

template <assoc_cntr::IsAssocCntrQual CntrQual>
constexpr assoc_cntr::VTable<ElemOf(CntrQual)> const& assoc_cntr::GetVTable() {
    return detail::vtable_<CntrQual>;
}

#pragma pop_macro("TestCapability")

}  // namespace zeta::core
