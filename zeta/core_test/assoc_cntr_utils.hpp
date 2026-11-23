#pragma once

#include <stddef.h>

#include <list>
#include <unordered_map>
#include <utility>
#include <vector>
#include <zeta/core/assoc_cntr.hpp>
#include <zeta/core/assoc_cntr.ipp>
#include <zeta/core/comparison.ipp>
#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/debug_utils/memory.ipp>
#include <zeta/core/define.hpp>
#include <zeta/core/hash.hpp>
// #include <zeta/core/poly_assoc_cntr.hpp>
#include <zeta/core_test/random.hpp>

namespace zeta::core_test::assoc_cntr_utils {

constexpr auto& GetSanitizeFuncs() {
    static std::unordered_map<void const*, void (*)(void const* ac)> instance;
    return instance;
}

constexpr void AddSanitizeFunc(void const* ac,
                               void (*Sanitize)(void const* ac)) {
    auto& map{ (GetSanitizeFuncs)() };

    auto iter{ map.insert({ ac, Sanitize }).first };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(iter->second == Sanitize);
}

constexpr void Sanitize(void const* ac) {
    if (ac == nullptr) { return; }

    auto& map{ (GetSanitizeFuncs)() };

    auto iter{ map.find(ac) };
    ZETA_Core_DebugUtils_Diag_PromiseAssert(iter != map.end());
    ZETA_Core_DebugUtils_Diag_PromiseAssert(iter->second != nullptr);

    iter->second(ac);
}

constexpr auto& GetDestroyFuncs() {
    static std::unordered_map<void*, void (*)(void* sc)> instance;
    return instance;
}

constexpr void AddDestroyFunc(void* ac, void (*Destroy)(void* ac)) {
    auto& map{ (GetDestroyFuncs)() };

    auto iter{ map.insert({ ac, Destroy }).first };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(iter->second == Destroy);
}

constexpr void Destroy(void* ac) {
    if (ac == nullptr) { return; }

    auto& map{ (GetDestroyFuncs)() };

    auto iter{ map.find(ac) };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(iter != map.end());
    ZETA_Core_DebugUtils_Diag_PromiseAssert(iter->second != nullptr);

    iter->second(ac);
}

template <typename AssocCntr, typename Key>
constexpr bool Find(AssocCntr& ac, Key const& key) {
    using Elem = core::meta::GetTypeWrapperType<
        decltype(core::assoc_cntr::GetElemType<AssocCntr>())>;

    auto resolving_packet{
        core::resolving::Packet<Elem, Elem>::MakeRefElseTransfer(
            core::lifecycle::ConstructingMemToObjView<Elem>{
                core::debug_utils::memory::Malloc<Elem>(sizeof(Elem)) })
    };

    bool found{ core::assoc_cntr::Find(ac, key, nullptr, &resolving_packet) };

    (Sanitize)(&ac);

    Elem const* elem;

    {
        resolving_packet.AssertResultIsResolved();

        if (resolving_packet.state.has_resolved_ref) {
            ZETA_Core_DebugUtils_Diag_PromiseAssert(
                resolving_packet.dst_ref.semantics ==
                    core::lifecycle::StorageSemantics::LeftObj ||
                resolving_packet.dst_ref.semantics ==
                    core::lifecycle::StorageSemantics::ConstLeftObj ||
                resolving_packet.dst_ref.semantics ==
                    core::lifecycle::StorageSemantics::RightObj ||
                resolving_packet.dst_ref.semantics ==
                    core::lifecycle::StorageSemantics::ConstRightObj);

            elem = resolving_packet.dst_ref.ptr;
        } else {
            elem = resolving_packet.dst_transfer.ptr;
        }
    }

    if (resolving_packet.dst_transfer.semantics !=
        core::lifecycle::StorageSemantics::ConstructingMemToObj) {
        core::lifecycle::InvokeDestructor(*resolving_packet.dst_transfer.ptr);
    }

    return found;
}

template <typename AssocCntr>
constexpr void Insert(
    AssocCntr& ac,
    core::meta::GetTypeWrapperType<
        decltype(core::assoc_cntr::GetElemType<
                 zeta::core::meta::RemoveQual<AssocCntr>>())> const& elem) {
    using Elem = core::meta::GetTypeWrapperType<
        decltype(core::assoc_cntr::GetElemType<
                 zeta::core::meta::RemoveQual<AssocCntr>>())>;

    using Cursor = core::meta::GetTypeWrapperType<
        decltype(core::assoc_cntr::GetCursorType<
                 zeta::core::meta::RemoveQual<AssocCntr>>())>;

    Cursor cursor;

    auto resolving_packet{
        core::resolving::Packet<Elem, Elem>::MakeRefElseTransfer(
            core::lifecycle::ConstructingMemToObjView<Elem>{
                core::debug_utils::memory::Malloc<Elem>(sizeof(Elem)) })
    };

    core::assoc_cntr::Insert(
        ac, elem,
        core::lin_seq_endpoint::provider::Provider<
            core::lifecycle::ConstLeftObjView<Elem>>{ &elem, sizeof(Elem), 1 },
        &cursor, &resolving_packet);

    (Sanitize)(&ac);

    Elem const* ins_elem;

    {
        resolving_packet.AssertResultIsResolved();

        if (resolving_packet.state.has_resolved_ref) {
            ZETA_Core_DebugUtils_Diag_PromiseAssert(
                resolving_packet.dst_ref.semantics ==
                    core::lifecycle::StorageSemantics::LeftObj ||
                resolving_packet.dst_ref.semantics ==
                    core::lifecycle::StorageSemantics::ConstLeftObj ||
                resolving_packet.dst_ref.semantics ==
                    core::lifecycle::StorageSemantics::RightObj ||
                resolving_packet.dst_ref.semantics ==
                    core::lifecycle::StorageSemantics::ConstRightObj);

            ins_elem = resolving_packet.dst_ref.ptr;
        } else {
            ins_elem = resolving_packet.dst_transfer.ptr;
        }
    }

    ZETA_Core_DebugUtils_Diag_PromiseAssert(elem == *ins_elem);
}

template <typename AssocCntr, typename Key>
constexpr bool Erase(AssocCntr& ac, Key const& key) {
    using Cursor = core::meta::GetTypeWrapperType<
        decltype(core::assoc_cntr::GetCursorType<AssocCntr>())>;

    size_t old_size{ core::assoc_cntr::GetElemCnt(ac) };

    Cursor cursor;

    bool found{ core::assoc_cntr::Find(ac, key, &cursor, nullptr) };

    (Sanitize)(&ac);

    if (!found) { return false; }

    ZETA_Core_DebugUtils_Diag_PromiseAssert(0 < old_size);

    core::assoc_cntr::Erase(ac, &cursor, 1,
                            core::seq_endpoint::acceptor::BasicAcceptor{});

    (Sanitize)(&ac);

    size_t new_size{ core::assoc_cntr::GetElemCnt(ac) };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(old_size - 1 == new_size);

    return true;
}

template <typename... AssocCntrs>
constexpr size_t SyncGetElemCnt(AssocCntrs const&... acs) {
    static_assert(0 < sizeof...(acs));

    size_t sizes[]{ (core::assoc_cntr::GetElemCnt(*acs))... };

    for (size_t size : sizes) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(sizes[0] == size);
    }

    return sizes[0];
}

template <typename... AssocCntrs, typename Key>
constexpr bool SyncFind(Key const& key, AssocCntrs const&... acs) {
    ZETA_Core_DebugUtils_Diag_LogCurPos();

    static_assert(0 < sizeof...(acs));

    bool founds[]{ (Find)(acs, key)... };

    for (bool found : founds) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(founds[0] == found);
    }

    return founds[0];
}

template <typename Elem, typename... AssocCntrs>
constexpr bool SyncInsert(Elem const& elem, AssocCntrs&... acs) {
    ZETA_Core_DebugUtils_Diag_LogCurPos();

    ((Insert)(acs, elem), ...);
    return true;
}

template <typename... AssocCntrs, typename Key>
constexpr bool SyncErase(Key const& key, AssocCntrs&... acs) {
    ZETA_Core_DebugUtils_Diag_LogCurPos();

    bool found{ (SyncFind)(key, acs...) };

    (
        [&]() {
            bool erase_found{ (Erase)(acs, key) };
            ZETA_Core_DebugUtils_Diag_PromiseAssert(erase_found == found);
        }(),
        ...);

    return found;
}

template <typename AssocCntrA, typename AssocCntrB>
constexpr void Contain(AssocCntrA const& a, AssocCntrB const& b) {
    using ElemA = core::meta::GetTypeWrapperType<
        decltype(core::assoc_cntr::GetElemType<
                 core::meta::RemoveQual<AssocCntrA>>())>;

    using ElemB = core::meta::GetTypeWrapperType<
        decltype(core::assoc_cntr::GetElemType<
                 core::meta::RemoveQual<AssocCntrB>>())>;

    using CursorA = core::meta::GetTypeWrapperType<
        decltype(core::assoc_cntr::GetCursorType<
                 core::meta::RemoveQual<AssocCntrA>>())>;

    CursorA a_iter;
    CursorA a_end;

    core::assoc_cntr::PeekL(a, &a_iter, nullptr);
    core::assoc_cntr::GetRBCursor(a, &a_end);

    size_t size{ 0 };

    auto resolving_packet_a{
        core::resolving::Packet<ElemA, ElemA>::MakeRefElseTransfer(
            core::lifecycle::ConstructingMemToObjView<ElemA>{
                core::debug_utils::memory::Malloc<ElemA>(sizeof(ElemA)) })
    };

    auto resolving_packet_b{
        core::resolving::Packet<ElemA, ElemA>::MakeRefElseTransfer(
            core::lifecycle::ConstructingMemToObjView<ElemB>{
                core::debug_utils::memory::Malloc<ElemB>(sizeof(ElemB)) })
    };

    while (!core::assoc_cntr::AreEqualCursor(a, &a_iter, &a_end)) {
        ++size;

        core::assoc_cntr::Derefer(a, &a_iter, &resolving_packet_a);

        ElemA const* elem_a;

        {
            resolving_packet_a.AssertResultIsResolved();

            if (resolving_packet_a.state.has_resolved_ref) {
                ZETA_Core_DebugUtils_Diag_PromiseAssert(
                    resolving_packet_a.dst_ref.semantics ==
                        core::lifecycle::StorageSemantics::LeftObj ||
                    resolving_packet_a.dst_ref.semantics ==
                        core::lifecycle::StorageSemantics::ConstLeftObj ||
                    resolving_packet_a.dst_ref.semantics ==
                        core::lifecycle::StorageSemantics::RightObj ||
                    resolving_packet_a.dst_ref.semantics ==
                        core::lifecycle::StorageSemantics::ConstRightObj);

                elem_a = resolving_packet_a.dst_ref.ptr;
            } else {
                elem_a = resolving_packet_a.dst_transfer.ptr;
            }
        }

        core::assoc_cntr::Find(b, *elem_a, nullptr, &resolving_packet_b);

        ElemB const* elem_b;

        {
            resolving_packet_b.AssertResultIsResolved();

            if (resolving_packet_b.state.has_resolved_ref) {
                ZETA_Core_DebugUtils_Diag_PromiseAssert(
                    resolving_packet_b.dst_ref.semantics ==
                        core::lifecycle::StorageSemantics::LeftObj ||
                    resolving_packet_b.dst_ref.semantics ==
                        core::lifecycle::StorageSemantics::ConstLeftObj ||
                    resolving_packet_b.dst_ref.semantics ==
                        core::lifecycle::StorageSemantics::RightObj ||
                    resolving_packet_b.dst_ref.semantics ==
                        core::lifecycle::StorageSemantics::ConstRightObj);

                elem_b = resolving_packet_b.dst_ref.ptr;
            } else {
                elem_b = resolving_packet_b.dst_transfer.ptr;
            }
        }

        ZETA_Core_DebugUtils_Diag_PromiseAssert(*elem_a == *elem_b);

        core::assoc_cntr::CursorStepR(a, &a_iter);

        resolving_packet_a.state.resolved              = false;
        resolving_packet_a.state.has_resolved_ref      = false;
        resolving_packet_a.state.has_resolved_transfer = false;
        resolving_packet_a.dst_ref.semantics =
            core::lifecycle::StorageSemantics::Null;
        resolving_packet_a.dst_ref.ptr = nullptr;

        resolving_packet_b.state.resolved              = false;
        resolving_packet_b.state.has_resolved_ref      = false;
        resolving_packet_b.state.has_resolved_transfer = false;
        resolving_packet_b.dst_ref.semantics =
            core::lifecycle::StorageSemantics::Null;
        resolving_packet_b.dst_ref.ptr = nullptr;
    }

    if (resolving_packet_a.dst_transfer.semantics !=
        core::lifecycle::StorageSemantics::ConstructingMemToObj) {
        core::lifecycle::InvokeDestructor(*resolving_packet_a.dst_transfer.ptr);
    }

    if (resolving_packet_b.dst_transfer.semantics !=
        core::lifecycle::StorageSemantics::ConstructingMemToObj) {
        core::lifecycle::InvokeDestructor(*resolving_packet_b.dst_transfer.ptr);
    }

    core::debug_utils::memory::Free(resolving_packet_a.dst_transfer.ptr);
    core::debug_utils::memory::Free(resolving_packet_b.dst_transfer.ptr);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(core::assoc_cntr::GetElemCnt(a) ==
                                            size);
}

constexpr void Equal() {}

template <typename AssocCntr0>
constexpr void Equal(AssocCntr0 const&) {}

template <typename AssocCntr0, typename AssocCntr1, typename... AssocCntrs>
constexpr void Equal(AssocCntr0 const& ac0, AssocCntr1 const& ac1,
                     AssocCntrs const&... acs) {
    (Contain)(ac0, ac1);
    (Contain)(ac1, ac0);

    (Equal)(ac1, acs...);
}

template <typename AssocCntr>
constexpr core::meta::GetTypeWrapperType<
    decltype(core::assoc_cntr::GetElemType<AssocCntr>())>
GetRandomElem(AssocCntr& ac) {
    using Elem = core::meta::GetTypeWrapperType<
        decltype(core::assoc_cntr::GetElemType<AssocCntr>())>;

    using Cursor = core::meta::GetTypeWrapperType<
        decltype(core::assoc_cntr::GetCursorType<AssocCntr>())>;

    size_t elem_cnt{ core::assoc_cntr::GetElemCnt(ac) };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(0 < elem_cnt);

    size_t rand_idx{ random::GenRandom<size_t>(0, elem_cnt - 1) };

    Cursor cursor;
    Cursor end;

    core::assoc_cntr::PeekL(ac, &cursor, nullptr);
    core::assoc_cntr::GetRBCursor(ac, &end);

    union {
        Elem elem;
    } ret;

    for (size_t i{ 0 }; i < elem_cnt; ++i) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            !core::assoc_cntr::AreEqualCursor(ac, &cursor, &end));

        if (i == rand_idx) {
            core::assoc_cntr::Derefer(
                ac, &cursor,
                core::resolving::Packet<Elem, Elem>::MakeRefElseTransfer(
                    core::lifecycle::ConstructingMemToObjView<Elem>{
                        &ret.elem }));
        }

        core::assoc_cntr::CursorStepR(ac, &cursor);
    }

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        core::assoc_cntr::AreEqualCursor(ac, &cursor, &end));

    return ret.elem;
}

constexpr void SyncRandomFind() {}

template <typename AssocCntr0, typename... AssocCntrs, typename Key>
constexpr void SyncRandomFind(AssocCntr0 ac0, AssocCntrs const&... acs,
                              core::meta::GetTypeWrapperType<Key>) {
    size_t elem_cnt{ (SyncGetElemCnt)(ac0, acs...) };

    bool use_elem{ elem_cnt == 0 ? false
                                 : core_test::random::GenUniformRandomInt<int>(
                                       0, 1) == 0 };

    if (use_elem) {
        auto elem{ (GetRandomElem)(ac0) };

        {
            bool found{ (Find)(ac0, elem) };
            ZETA_Core_DebugUtils_Diag_PromiseAssert(found);
        }

        (
            [&]() {
                bool found{ (Find)(acs, elem) };
                ZETA_Core_DebugUtils_Diag_PromiseAssert(found);
            }(),
            ...);
    } else {
        auto key{ random::GenRandom<Key>() };

        bool found0{ (Find)(ac0, key) };

        (
            [&]() {
                bool found{ (Find)(acs, key) };
                ZETA_Core_DebugUtils_Diag_PromiseAssert(found == found0);
            }(),
            ...);
    }
}

template <typename... AssocCntr, typename Elem>
constexpr bool SyncRandomInsert(AssocCntr&... acs,
                                core::meta::GetTypeWrapperType<Elem>) {
    return (SyncInsert)(acs..., random::GenRandom<Elem>());
}

}  // namespace zeta::core_test::assoc_cntr_utils
