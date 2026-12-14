#pragma once

#include <array>
#include <set>
#include <unordered_map>
#include <zeta/core/debug_utils/identity_graph.hpp>
#include <zeta/core/type_identity.hpp>

namespace zeta::core::debug_utils::lifecycle_sanity {

struct RegionKey {
    identity_graph::Id const id;

    void const* const beg;
    size_t const size;
};

enum struct RegionLifeState : unsigned char {
    Mem = 0,
    Obj = 1,
};

struct RegionInfo;

struct RegionCompare {
    using is_transparent = void;

    constexpr bool operator()(RegionKey const& lhs, RegionKey const& rhs) const;

    constexpr bool operator()(RegionInfo const* lhs,
                              RegionInfo const* rhs) const;
};

struct RegionInfo {
    static constexpr size_t ancestor_rank_max{ 3 };

    identity_graph::Id const id;

    void const* const beg;
    size_t const size;

    RegionLifeState const life_state;

    unsigned long long token;

    unsigned depth;

    std::array<RegionInfo const*, ancestor_rank_max + 1> const ancestors;

    std::set<RegionInfo const*, RegionCompare> children;

    constexpr operator RegionKey(this RegionInfo const& self);
};

static constexpr identity_graph::Id auto_gen_obj_id{ 1 };
static_assert(auto_gen_obj_id < identity_graph::min_id);

enum class RegionRelation {
    Disjoint    = 0,
    Containing  = 1,
    Overlapping = 2,
};

struct LifecycleServer {
    using RegionTable         = std::set<RegionInfo, RegionCompare>;
    using RegionTableIterator = RegionTable::iterator;

    RegionTable region_table_;

    std::unordered_map<RegionInfo const*, RegionTableIterator>
        region_ptr_to_region_table_iter_;

    std::unordered_map<identity_graph::Id, RegionTableIterator,
                       identity_graph::IdHasher>
        region_id_to_region_table_iter_;

    constexpr RegionTableIterator FindRegion_(this LifecycleServer const& self,
                                              void const* beg, size_t size);

    constexpr RegionInfo const* FindRegion(this LifecycleServer const& self,
                                           identity_graph::Id region_id);

    constexpr RegionInfo const* FindRegion(this LifecycleServer const& self,
                                           void const* beg, size_t size);

    constexpr RegionInfo const* FindRegion(this LifecycleServer const& self,
                                           void const* beg, size_t size,
                                           unsigned long long token);

    template <bool allow_overlapping>
    constexpr std::pair<RegionRelation, RegionInfo const*>
    FindContainingRegion_(this LifecycleServer const& self, void const* beg,
                          size_t size);

    constexpr RegionInfo const* FindContainingRegion(
        this LifecycleServer const& self, void const* beg, size_t size);

    constexpr std::pair<RegionRelation, RegionInfo const*>
    FindValidContainingRegion(this LifecycleServer const& self, void const* beg,
                              size_t size);

    constexpr RegionInfo const* InsertRegion_(this LifecycleServer& self,
                                              void const* beg, size_t size,
                                              RegionLifeState life_state,
                                              unsigned long long token,
                                              RegionInfo const* parent);

    constexpr RegionInfo const* DeclareMem(this LifecycleServer& self,
                                           void const* beg, size_t size,
                                           unsigned long long token);

    constexpr RegionInfo const* ConstructObj(
        this LifecycleServer& self, void const* beg, size_t size,
        std::vector<std::pair<void const*, size_t>> const& sub_mem_regions,
        unsigned long long token);

    constexpr void RemoveRegion_(this LifecycleServer& self,
                                 RegionTableIterator iter,
                                 unsigned long long token);

    constexpr void UndeclareMem(this LifecycleServer& self, void const* beg,
                                size_t size, unsigned long long token);

    constexpr void UndeclareMem(this LifecycleServer& self,
                                identity_graph::Id mem_id,
                                unsigned long long token);

    constexpr void DestructObj(this LifecycleServer& self,
                               identity_graph::Id obj_id,
                               unsigned long long token);
};

inline LifecycleServer region_server;

struct ObjHook {
    char content;

    constexpr ObjHook(
        void const* beg, size_t size,
        std::vector<std::pair<void const*, size_t>> const& sub_mem_regions,
        unsigned long long token);

    constexpr ~ObjHook();

    constexpr ObjHook& operator=(this ObjHook& self,
                                 ObjHook const& other_obj_hook) = delete;

    constexpr void AssertIsConstructed(this ObjHook const& self);

    constexpr void AssertIsNotConstructed(this ObjHook const& self);
};

#define ZETA_Core_DebugUtils_LifecycleSanity_ObjHook_DeclareMember( \
    member_name)                                                    \
    [this] -> std::pair<void const*, size_t> {                      \
        ZETA_Core_Unused(this);                                     \
                                                                    \
        if constexpr (zeta::core::meta::IsReferenceType<            \
                          decltype(this->member_name)>) {           \
            return { nullptr, 0 };                                  \
        } else {                                                    \
            return { __builtin_addressof(this->member_name),        \
                     sizeof(this->member_name) };                   \
        }                                                           \
    }()

}  // namespace zeta::core::debug_utils::lifecycle_sanity
