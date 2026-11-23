#pragma once

#include <vcruntime_new.h>

#include <cstdlib>
#include <map>
#include <vector>
#include <zeta/core/assoc_cntr.hpp>
#include <zeta/core/comparison.ipp>
#include <zeta/core/define.hpp>
#include <zeta/core/dynamic_hash_table.hpp>
#include <zeta/core/dynamic_hash_table.ipp>
#include <zeta/core/fixed_point.ipp>
#include <zeta/core/function_ref.hpp>
#include <zeta/core/generic_hash_table.hpp>
#include <zeta/core/hash.ipp>
#include <zeta/core/lcg_random_engine.hpp>
#include <zeta/core/lcg_random_engine.ipp>
#include <zeta/core/lifecycle.hpp>
#include <zeta/core/mem_recorder.hpp>
#include <zeta/core/multi_level_ptr_table.ipp>
#include <zeta/core/poly_assoc_cntr.hpp>
#include <zeta/core/poly_assoc_cntr.ipp>
#include <zeta/core/poly_comparison.ipp>
#include <zeta/core_test/assoc_cntr_utils.hpp>
#include <zeta/core_test/std_allocator.hpp>

namespace zeta::core_test::dynamic_hash_table_utils {

template <core::meta::IsNonQualObjectType Elem>
using DynamicHashTable = core::dynamic_hash_table::Cntr<
    Elem, core::hash::UniversalBasicHasher,
    core::comparison::UniversalBasicComparator, core::lcg_random_engine::rand48,
    std_allocator::Allocator, std_allocator::Allocator>;

template <core::meta::IsNonQualObjectType Elem>
struct DynamicHashTablePack {
    DynamicHashTable<Elem> dht;

    constexpr DynamicHashTablePack()
        : dht{
              {
                  .move_quota_per_op = 8,
                  .center_load_ratio = 4,
                  .drift_ratio =
                      zeta::core::generic_hash_table::UFP::FromFraction(
                          3U, 2U),  // 1.5
              },
              // rehashing_config

              ZETA_Core_Lifecycle_PackConstructArgs(  //
                  core::hash::BasicHasher<Elem>{},    //
                  core::meta::TypeWrapper<Elem>{}     //
                  ),
              // elem_hash_construct_arg

              ZETA_Core_Lifecycle_PackConstructArgs(                //
                  core::comparison::BasicComparator<Elem, Elem>{},  //
                  core::meta::TypeWrapper<Elem>{},                  //
                  core::meta::TypeWrapper<Elem>{}                   //
                  ),
              // elem_cmptr_construct_argd

              ZETA_Core_Lifecycle_PackConstructArgs(),
              // salt_random_engine_construct_arg

              ZETA_Core_Lifecycle_PackConstructArgs(),
              // table_node_alctr_construct_arg
              ZETA_Core_Lifecycle_PackConstructArgs(),  // node_alctr_construct_arg
          } {};
};

template <core::meta::IsNonQualObjectType Elem>
constexpr DynamicHashTable<Elem>* Create();

template <core::meta::IsNonQualObjectType Elem>
constexpr void Sanitize(void const* dht);

template <core::meta::IsNonQualObjectType Elem>
constexpr void Destroy(void* dht);

constexpr void F(core::poly_assoc_cntr::Cntr<int>& cntr,
                 core::assoc_cntr::WrappedKey& wrapped_key_ptr,
                 core::assoc_cntr::CursorLimit* cursor_ptr,
                 core::resolving::Packet<int, int>* resolving_packet_ptr) {
    cntr.Find(core::assoc_cntr::Tag{}, wrapped_key_ptr, cursor_ptr,
              resolving_packet_ptr);

    cntr.Write(core::assoc_cntr::Tag{}, cursor_ptr,
               core::seq_endpoint::provider::BasicProvider{}, cursor_ptr);
}

template <core::meta::IsNonQualObjectType Elem>
constexpr DynamicHashTable<Elem>* Create() {
    DynamicHashTablePack<Elem>* pack{ new DynamicHashTablePack<Elem>{} };

    assoc_cntr_utils::AddSanitizeFunc(&pack->dht, Sanitize<Elem>);

    assoc_cntr_utils::AddDestroyFunc(&pack->dht, Destroy<Elem>);

    return &pack->dht;
}

template <core::meta::IsNonQualObjectType Elem>
constexpr void Sanitize(void const* dht_) {
    auto const* dht{ static_cast<DynamicHashTable<Elem> const*>(dht_) };

#if ZETA_Core_DebugEnable
    DynamicHashTablePack<Elem>* pack{ ZETA_Core_MemberToStruct(
        DynamicHashTablePack<Elem>, dht, dht) };

    core::debug_utils::mem_recording::MemRecorder table_mr;
    core::debug_utils::mem_recording::MemRecorder node_mr;

    pack->dht.SanityCheck(table_mr, node_mr);

    table_mr.InChargeOf(
        core::meta::GetInstRefFromLike(pack->dht.ght.table_node_alctr_like)
            .mem_recorder);
    node_mr.InChargeOf(
        core::meta::GetInstRefFromLike(pack->dht.node_alctr_like).mem_recorder);
#endif
}

template <core::meta::IsNonQualObjectType Elem>
constexpr void Destroy(void* dht_) {
    auto* dht{ static_cast<DynamicHashTable<Elem>*>(dht_) };

    DynamicHashTablePack<Elem>* pack{ ZETA_Core_MemberToStruct(
        DynamicHashTablePack<Elem>, dht, dht) };

    delete pack;
}

}  // namespace zeta::core_test::dynamic_hash_table_utils
