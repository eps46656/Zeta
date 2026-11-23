#pragma once

#include <zeta/core/assoc_cntr.hpp>
#include <zeta/core/comparison.ipp>
#include <zeta/core/debug_hash_table.hpp>
#include <zeta/core/debug_hash_table.ipp>
#include <zeta/core/function_ref.hpp>
#include <zeta/core/hash.ipp>
#include <zeta/core/lifecycle.ipp>
#include <zeta/core/poly_assoc_cntr.hpp>
#include <zeta/core/poly_assoc_cntr.ipp>
#include <zeta/core/poly_hash.ipp>
#include <zeta/core_test/assoc_cntr_utils.hpp>

namespace zeta::core_test::debug_hash_table_utils {

template <core::meta::IsNonQualObjectType Elem>
using DebugHashTable =
    core::debug_hash_table::Cntr<Elem, core::hash::UniversalBasicHasher,
                                 core::comparison::UniversalBasicComparator>;

template <core::meta::IsNonQualObjectType Elem>
struct DebugHashTablePack {
    core::hash::BasicHasher<Elem> elem_hasher;
    core::comparison::BasicComparator<Elem, Elem> elem_cmptr;

    DebugHashTable<Elem> debug_ht;

    constexpr DebugHashTablePack()
        : debug_ht{ ZETA_Core_Lifecycle_PackConstructArgs(
                        elem_hasher, core::meta::TypeWrapper<Elem>{}),
                    ZETA_Core_Lifecycle_PackConstructArgs(
                        elem_cmptr, core::meta::TypeWrapper<Elem>{},
                        core::meta::TypeWrapper<Elem>{}) } {}
};

template <core::meta::IsNonQualObjectType Elem>
constexpr DebugHashTable<Elem>* Create();

constexpr void Sanitize(void const*);

template <core::meta::IsNonQualObjectType Elem>
constexpr void Destroy(void* dht);

constexpr void Func(DebugHashTable<int>& x,
                    DebugHashTable<int>::Cursor* cursor_ptr) {
    x.Write(core::assoc_cntr::Tag{}, cursor_ptr,
            core::seq_endpoint::provider::BasicProvider{}, cursor_ptr);

    // x.CompareCursor(core::assoc_cntr::Tag{}, cursor_ptr, cursor_ptr);

    x.PopL(core::assoc_cntr::Tag{}, 3,
           core::seq_endpoint::acceptor::BasicAcceptor{}, cursor_ptr);
}

static_assert(zeta::core::assoc_cntr::IsAssocCntr<DebugHashTable<int>>);

template <core::meta::IsNonQualObjectType Elem>
constexpr DebugHashTable<Elem>* Create() {
    DebugHashTablePack<Elem>* pack{ new DebugHashTablePack<Elem>{} };

    static_assert(
        zeta::core::assoc_cntr::IsAssocCntr<decltype(pack->debug_ht)>);

    assoc_cntr_utils::AddSanitizeFunc(&pack->debug_ht, Sanitize);

    assoc_cntr_utils::AddDestroyFunc(&pack->debug_ht, Destroy<Elem>);

    return &pack->debug_ht;
}

constexpr void Sanitize(void const*) {}

template <core::meta::IsNonQualObjectType Elem>
constexpr void Destroy(void* dht_) {
    DebugHashTable<Elem>* dht{ static_cast<DebugHashTable<Elem>*>(dht_) };

    DebugHashTablePack<Elem>* pack{ ZETA_Core_MemberToStruct(
        DebugHashTablePack<Elem>, debug_ht, dht) };

    delete pack;
}

}  // namespace zeta::core_test::debug_hash_table_utils
