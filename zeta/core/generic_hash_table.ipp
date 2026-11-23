#pragma once

#include <zeta/core/allocator.ipp>
#include <zeta/core/array.hpp>
#include <zeta/core/basic_bin_tree_node.ipp>
#include <zeta/core/bin_tree.ipp>
#include <zeta/core/comparison.ipp>
#include <zeta/core/comparison_utils.ipp>
#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/debug_utils/lifecycle_sanity.ipp>
#include <zeta/core/define.hpp>
#include <zeta/core/fixed_point.ipp>
#include <zeta/core/generic_hash_table.hpp>
#include <zeta/core/hash.hpp>
#include <zeta/core/integral_math.ipp>
#include <zeta/core/lin_seq_endpoint.ipp>
#include <zeta/core/mem_recorder.hpp>
#include <zeta/core/meta.hpp>
#include <zeta/core/multi_level_ptr_table.hpp>
#include <zeta/core/multi_level_ptr_table.ipp>
#include <zeta/core/pair.hpp>
#include <zeta/core/percent_prime_table.hpp>
#include <zeta/core/ptr_utils.ipp>
#include <zeta/core/random.ipp>
#include <zeta/core/rbtree.hpp>
#include <zeta/core/rbtree.ipp>
#include <zeta/core/utils.ipp>

ZETA_Core_ClangdPreambleBarrier;

#pragma push_macro("CntrTplParamList")
#define CntrTplParamList                                               \
    hash::IsHasherLike<generic_hash_table::Node const*> HasherLike,    \
        comparison::IsComparatorLike<generic_hash_table::Node const*,  \
                                     generic_hash_table::Node const*>  \
            ComparatorLike, random::IsEngineLike SaltRandomEngineLike, \
        allocator::IsAllocatorLike TableNodeAllocatorLike

#pragma push_macro("CntrTplArgList")
#define CntrTplArgList \
    HasherLike, ComparatorLike, SaltRandomEngineLike, TableNodeAllocatorLike

namespace zeta::core {

#if ZETA_Core_DebugEnable
constexpr generic_hash_table::Node::Node()
    : obj_hook{
          this,
          sizeof(*this),
          {
              ZETA_Core_DebugUtils_LifecycleSanity_ObjHook_FieldMember(tn),
          },
      } {}
#endif

namespace generic_hash_table::detail {

constexpr size_t GetBucketIdx_  // NOLINT(misc-use-internal-linkage)
    (unsigned long long hash_code, size_t bucket_size) {
    return integral_utils::SimpleMix(hash_code) % bucket_size;
}

constexpr void BucketIdxToBranchIdxes_  // NOLINT(misc-use-internal-linkage)
    (unsigned level, size_t bucket_idx,
     multi_level_ptr_table::BranchNum* branch_idxes) {
    for (unsigned level_i{ 0 }; level_i < level; ++level_i) {
        branch_idxes[level_i] = bucket_idx % generic_hash_table::branch_num;
        bucket_idx /= generic_hash_table::branch_num;
    }
}

constexpr size_t BranchIdxesToBucketIdx_  // NOLINT(misc-use-internal-linkage)
    (unsigned level, multi_level_ptr_table::BranchNum const* branch_idxes) {
    size_t bucket_idx{ 0 };

    for (unsigned level_i{ 0 }; level_i < level; ++level_i) {
        bucket_idx = bucket_idx * branch_num + branch_idxes[level_i];
    }

    return bucket_idx;
}

constexpr size_t FindPrvBucketSize_  // NOLINT(misc-use-internal-linkage)
    (size_t bucket_size) {
    bucket_size = comparison_utils::BasicMax(bucket_size, min_bucket_size);

    size_t len{ percent_prime_table::table_length };

    if (bucket_size < percent_prime_table::table[0]) { return min_bucket_size; }

    size_t lb{ 0 };
    size_t rb{ len - 1 };

    while (lb < rb) {
        size_t mb{ (lb + rb + 1) / 2 };

        if (percent_prime_table::table[mb] <= bucket_size) {
            lb = mb;
        } else {
            rb = mb - 1;
        }
    }

    return comparison_utils::BasicMax(min_bucket_size,
                                      percent_prime_table::table[lb]);
}

constexpr size_t FindNxtBucketSize_  // NOLINT(misc-use-internal-linkage)
    (size_t bucket_size) {
    bucket_size = comparison_utils::BasicMin(bucket_size, max_bucket_size);

    size_t len{ percent_prime_table::table_length };

    if (percent_prime_table::table[len - 1] < bucket_size) {
        return max_bucket_size;
    }

    size_t lb{ 0 };
    size_t rb{ len - 1 };

    while (lb < rb) {
        size_t mb{ (lb + rb) / 2 };

        if (bucket_size <= percent_prime_table::table[mb]) {
            rb = mb;
        } else {
            lb = mb + 1;
        }
    }

    return comparison_utils::BasicMin(percent_prime_table::table[lb],
                                      max_bucket_size);
}

template <typename Hasher, typename Comparator,
          allocator::IsAllocatorLike TableNodeAllocatorLike, typename Key>
constexpr Node* FindInTable_(
    Hasher const& hasher, Comparator const& cmptr, unsigned long long salt,
    multi_level_ptr_table::Cntr<ActiveMap, TableNodeAllocatorLike>& table,
    size_t bucket_size, Key const& key)
    requires requires {
        requires hash::IsHasher<Hasher, Node const*>;
        requires hash::IsHasher<Hasher, Key>;

        requires comparison::IsComparator<Comparator, Node const*, Node const*>;
        requires comparison::IsComparator<Comparator, Key, Node const*>;
    }
{
    unsigned long long key_hash_code{ hash::Hash(hasher, key, salt) };

    TreeNode* target_tn{ nullptr };

    multi_level_ptr_table::BranchNum branch_idxes[max_level];

    (BucketIdxToBranchIdxes_)(
        table.level, (GetBucketIdx_)(key_hash_code, bucket_size), branch_idxes);

    void** tmp{ static_cast<void**>(table.Access(
        lin_seq_endpoint::provider::Provider<
            lifecycle::ConstLeftObjView<multi_level_ptr_table::BranchNum>>{
            .data{ branch_idxes + (table.level - 1) },
            .elem_stride{ -static_cast<ptrdiff_t>(
                sizeof(multi_level_ptr_table::BranchNum)) },
            .elem_cnt{ table.level },
        })) };

    for (TreeNode* tn{
             ({ tmp == nullptr ? nullptr : static_cast<TreeNode*>(*tmp); }) };
         tn != nullptr;) {
        unsigned long long node_hash_code{
            ZETA_Core_MemberToStruct(Node, tn, tn)->hash_code
        };

        if (key_hash_code < node_hash_code) {
            tn = bin_tree::GetL(tn);
            continue;
        }

        if (node_hash_code < key_hash_code) {
            tn = bin_tree::GetR(tn);
            continue;
        }

        comparison::Ordering cmp{ comparison::Compare(
            cmptr, comparison::OpTags::Order{}, key,
            ZETA_Core_MemberToStruct(Node, tn, tn)) };

        if (cmp == comparison::Ordering::Greater) {
            tn = bin_tree::GetR(tn);
            continue;
        }

        if (cmp == comparison::Ordering::Equal) { target_tn = tn; }
        tn = bin_tree::GetL(tn);
    }

    return target_tn == nullptr ? nullptr
                                : ZETA_Core_MemberToStruct(Node, tn, target_tn);
}

template <typename Hasher, typename Comparator,
          allocator::IsAllocatorLike TableNodeAllocatorLike, typename Key>
constexpr void InsertToTable_(
    Hasher const& hasher, Comparator const& cmptr, unsigned long long salt,
    multi_level_ptr_table::Cntr<ActiveMap, TableNodeAllocatorLike>& table,
    size_t bucket_size, Key const& key, Node* n)
    requires requires {
        requires hash::IsHasher<Hasher, Node const*>;
        requires hash::IsHasher<Hasher, Key>;

        requires comparison::IsComparator<Comparator, Node const*, Node const*>;
        requires comparison::IsComparator<Comparator, Key, Node const*>;
    }
{
    unsigned long long key_hash_code{ hash::Hash(hasher, key, salt) };

    n->hash_code = key_hash_code;

    auto p{ ({
        multi_level_ptr_table::BranchNum branch_idxes[max_level];

        detail::BucketIdxToBranchIdxes_(
            table.level, (GetBucketIdx_)(key_hash_code, bucket_size),
            branch_idxes);

        table.Insert(
            lin_seq_endpoint::provider::Provider<
                lifecycle::ConstLeftObjView<multi_level_ptr_table::BranchNum>>{
                .data        = branch_idxes + (table.level - 1),
                .elem_stride = -static_cast<ptrdiff_t>(
                    sizeof(multi_level_ptr_table::BranchNum)),
                .elem_cnt = table.level,
            });
    }) };

    void** root_entry{ static_cast<void**>(p.first) };

    if (p.second) {
        *root_entry = &n->tn;
        return;
    }

    TreeNode* tn{ static_cast<TreeNode*>(*root_entry) };

    TreeNode* le_tn{ nullptr };
    TreeNode* gt_tn{ nullptr };

    while (tn != nullptr) {
        unsigned long long cur_hash_code{
            ZETA_Core_MemberToStruct(Node, tn, tn)->hash_code
        };

        if (key_hash_code < cur_hash_code) {
            gt_tn = tn;
            tn    = bin_tree::GetL(tn);
            continue;
        }

        if (cur_hash_code < key_hash_code) {
            le_tn = tn;
            tn    = bin_tree::GetR(tn);
            continue;
        }

        comparison::Ordering cmp{ comparison::Compare(
            cmptr, comparison::OpTags::Order{}, key,
            ZETA_Core_MemberToStruct(Node, tn, tn)) };

        if (cmp == comparison::Ordering::Less) {
            gt_tn = tn;
            tn    = bin_tree::GetL(tn);
        } else {
            le_tn = tn;
            tn    = bin_tree::GetR(tn);
        }
    }

    *root_entry = rbtree::Insert(le_tn, gt_tn, &n->tn);
}

template <typename Hasher, allocator::IsAllocatorLike TableNodeAllocatorLike>
constexpr bool TryExtractFromTable_  // NOLINT(misc-use-internal-linkage)
    (Hasher const& hasher, unsigned long long salt,
     multi_level_ptr_table::Cntr<ActiveMap, TableNodeAllocatorLike>& table,
     size_t bucket_size, TreeNode* n_root, Node* n)
    requires hash::IsHasher<Hasher, Node const*>
{
    if (bucket_size == 0) { return false; }

    multi_level_ptr_table::BranchNum branch_idxes[max_level];

    detail::BucketIdxToBranchIdxes_(
        table.level,
        detail::GetBucketIdx_(hash::Hash(hasher, n, salt), bucket_size),
        branch_idxes);

    void** root_entry{ ({
        static_cast<void**>(table.Access(
            lin_seq_endpoint::provider::Provider<
                lifecycle::ConstLeftObjView<multi_level_ptr_table::BranchNum>>{
                .data        = branch_idxes + (table.level - 1),
                .elem_stride = -static_cast<ptrdiff_t>(
                    sizeof(multi_level_ptr_table::BranchNum)),
                .elem_cnt = table.level,
            }));
    }) };

    if (root_entry == nullptr || *root_entry != n_root) { return false; }

    void* new_root{ rbtree::Extract(&n->tn) };

    if (new_root == nullptr) {
        table.Erase(
            lin_seq_endpoint::provider::Provider<
                lifecycle::ConstLeftObjView<multi_level_ptr_table::BranchNum>>{
                .data        = branch_idxes + (table.level - 1),
                .elem_stride = -static_cast<ptrdiff_t>(
                    sizeof(multi_level_ptr_table::BranchNum)),
                .elem_cnt = table.level,
            });
    } else {
        *root_entry = new_root;
    }

    return true;
}

template <CntrTplParamList>
constexpr void TryRunPending_(
    Cntr<CntrTplArgList> const& self_,
    multi_level_ptr_table::Cntr<
        ActiveMap, typename Cntr<CntrTplArgList>::TableNodeAllocator&>&
        cur_table,
    multi_level_ptr_table::Cntr<
        ActiveMap, typename Cntr<CntrTplArgList>::TableNodeAllocator&>&
        nxt_table,
    size_t quota) {
    auto& self{ const_cast<Cntr<CntrTplArgList>&>(self_) };

    size_t cur_bucket_size{ self.cur_bucket_size };
    size_t nxt_bucket_size{ self.nxt_bucket_size };

    if (nxt_bucket_size == 0) {
        self.cur_table_node_cnt = cur_table.elem_cnt;
        self.cur_table_root     = cur_table.root;

        auto center_capacity{ fixed_point::FromIntegral(cur_bucket_size) *
                              self.rehashing_config.center_load_ratio };

        auto lb_capacity{
            (center_capacity / self.rehashing_config.drift_ratio).Floor()
        };

        auto rb_capacity{
            (center_capacity * self.rehashing_config.drift_ratio).Ceil()
        };

        size_t nxt_bucket_size{ cur_bucket_size };

        if (cur_table.elem_cnt < lb_capacity) {
            nxt_bucket_size = (FindPrvBucketSize_)(static_cast<size_t>(
                (fixed_point::FromIntegral(cur_bucket_size) /
                 self.rehashing_config.drift_ratio)
                    .Floor()));
        } else if (rb_capacity < cur_table.elem_cnt) {
            nxt_bucket_size = (FindNxtBucketSize_)(static_cast<size_t>(
                (fixed_point::FromIntegral(cur_bucket_size) *
                 self.rehashing_config.drift_ratio)
                    .Ceil()));
        }

        if (cur_bucket_size != nxt_bucket_size) {
            self.nxt_bucket_size = nxt_bucket_size;
            self.nxt_salt        = random::GetRandomInt(
                meta::GetInstRefFromLike(self.salt_random_engine_like),
                meta::TypeWrapper<unsigned long long>{});
        }

        return;
    }

    multi_level_ptr_table::BranchNum branch_idxes[max_level];

    void** root_entry{ nullptr };

    for (; 0 < quota && 0 < cur_table.elem_cnt; --quota) {
        if (root_entry == nullptr) {
            root_entry = static_cast<void**>(cur_table.FindFirst(
                lin_seq_endpoint::acceptor::Acceptor<
                    lifecycle::LeftObjView<multi_level_ptr_table::BranchNum>>{
                    .data{ branch_idxes + (cur_table.level - 1) },
                    .elem_stride{ -static_cast<ptrdiff_t>(
                        sizeof(multi_level_ptr_table::BranchNum)) },
                    .elem_cnt{ cur_table.level },
                }));
        }

        Node* trans_n{ ZETA_Core_MemberToStruct(Node, tn, *root_entry) };

        void* new_root{ rbtree::Extract(&trans_n->tn) };

        *root_entry = new_root;

        if (new_root == nullptr) {
            cur_table.Erase(lin_seq_endpoint::provider::Provider<
                            lifecycle::ConstLeftObjView<
                                multi_level_ptr_table::BranchNum>>{
                .data        = branch_idxes + (cur_table.level - 1),
                .elem_stride = -static_cast<ptrdiff_t>(
                    sizeof(multi_level_ptr_table::BranchNum)),
                .elem_cnt = cur_table.level,
            });
            root_entry = nullptr;
        }

        (InsertToTable_)(meta::GetInstRefFromLike(self.hasher_like),
                         meta::GetInstRefFromLike(self.cmptr_like),
                         self.nxt_salt, nxt_table, self.nxt_bucket_size,
                         trans_n, trans_n);
    }

    if (0 < cur_table.elem_cnt) {
        self.cur_table_node_cnt = cur_table.elem_cnt;
        self.cur_table_root     = cur_table.root;

        self.nxt_table_node_cnt = nxt_table.elem_cnt;
        self.nxt_table_root     = nxt_table.root;

        return;
    }

    if (nxt_table.elem_cnt == 0) {
        self.cur_salt = random::GetRandomInt(
            meta::GetInstRefFromLike(self.salt_random_engine_like),
            meta::TypeWrapper<unsigned long long>{});
        self.cur_table_node_cnt = 0;
        self.cur_bucket_size    = min_bucket_size;
        self.cur_table_root     = nullptr;
    } else {
        self.cur_salt           = self.nxt_salt;
        self.cur_table_node_cnt = nxt_table.elem_cnt;
        self.cur_bucket_size    = nxt_bucket_size;
        self.cur_table_root     = nxt_table.root;
    }

    self.nxt_table_node_cnt = 0;
    self.nxt_bucket_size    = 0;
    self.nxt_table_root     = nullptr;
}

constexpr void CheckRehasingConfig_(RehashingConfig const& rehashing_config) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(min_center_load_ratio <=
                                            rehashing_config.center_load_ratio);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        rehashing_config.center_load_ratio <= max_center_load_ratio);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(min_drift_ratio <=
                                            rehashing_config.drift_ratio);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(rehashing_config.drift_ratio <=
                                            max_drift_ratio);
}

template <CntrTplParamList>
constexpr void CheckCntr_(Cntr<CntrTplArgList> const& self) {
    size_t cur_bucket_size{ self.cur_bucket_size };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(cur_bucket_size != 0);
}

}  // namespace generic_hash_table::detail

template <CntrTplParamList>
template <typename NodeHashLikeConstructArg, typename ComparatorConstructArg,
          typename TableNodeAllocatorConstructArg,
          typename SaltRandomEngineConstructArg>
constexpr generic_hash_table::Cntr<CntrTplArgList>::Cntr(
    RehashingConfig const& rehashing_config,
    NodeHashLikeConstructArg&& hasher_construct_arg,
    ComparatorConstructArg&& cmptr_construct_arg,
    SaltRandomEngineConstructArg&& salt_random_engine_construct_arg,
    TableNodeAllocatorConstructArg&& table_node_alctr_construct_arg)
    : hasher_like{ ZETA_Core_Lifecycle_UnpackConstructArgs(
          HasherLike, NodeHashLikeConstructArg, hasher_construct_arg) },
      cmptr_like{ ZETA_Core_Lifecycle_UnpackConstructArgs(
          ComparatorLike, ComparatorConstructArg, cmptr_construct_arg) },
      salt_random_engine_like{ ZETA_Core_Lifecycle_UnpackConstructArgs(
          SaltRandomEngineLike, SaltRandomEngineConstructArg,
          salt_random_engine_construct_arg) },
      table_node_alctr_like{ ZETA_Core_Lifecycle_UnpackConstructArgs(
          TableNodeAllocatorLike, TableNodeAllocatorConstructArg,
          table_node_alctr_construct_arg) } {
    detail::CheckRehasingConfig_(rehashing_config);

    this->rehashing_config = rehashing_config;

    this->cur_salt = random::GetRandomInt(
        meta::GetInstRefFromLike(this->salt_random_engine_like),
        meta::TypeWrapper<unsigned long long>{});

    this->cur_table_root = nullptr;
    this->nxt_table_root = nullptr;

    this->cur_table_node_cnt = 0;
    this->nxt_table_node_cnt = 0;

    this->cur_bucket_size = min_bucket_size;
    this->nxt_bucket_size = 0;

    this->node_cnt = 0;
}

template <CntrTplParamList>
constexpr generic_hash_table::Cntr<CntrTplArgList>::~Cntr() {
    this->ExtractAll();
}

template <CntrTplParamList>
constexpr size_t generic_hash_table::Cntr<CntrTplArgList>::GetNodeCnt(
    this Cntr const& self) {
    detail::CheckCntr_(self);

    return self.node_cnt;
}

template <CntrTplParamList>
constexpr bool generic_hash_table::Cntr<CntrTplArgList>::Contain(
    this Cntr const& self, Node const* n) {
    detail::CheckCntr_(self);

    if (n == nullptr) { return false; }

    size_t cur_bucket_size{ self.cur_bucket_size };
    size_t nxt_bucket_size{ self.nxt_bucket_size };

    auto& table_node_alctr{ const_cast<meta::RemoveConstReference<
        meta::GetInstTypeFromLike<TableNodeAllocatorLike>>&>(
        meta::GetInstRefFromLike(self.table_node_alctr_like)) };

    multi_level_ptr_table::Cntr<ActiveMap, decltype(table_node_alctr)>
        cur_table{
            lifecycle::InternalConstructTag{},  //
            static_cast<unsigned>(
                integral_math::CeilLog(cur_bucket_size, branch_num)),  // level
            branch_nums.elems,        // branch_nums
            self.cur_table_node_cnt,  // elem_cnt
            self.cur_table_root,      // root
            table_node_alctr,         // nav_node_alctr_construct_arg
        };

    multi_level_ptr_table::Cntr<ActiveMap, decltype(table_node_alctr)>
        nxt_table{
            lifecycle::InternalConstructTag{},  //
            nxt_bucket_size == 0 ? 0
                                 : static_cast<unsigned>(integral_math::CeilLog(
                                       nxt_bucket_size, branch_num)),  // level
            branch_nums.elems,        // branch_nums
            self.nxt_table_node_cnt,  // elem_cnt
            self.nxt_table_root,      // root
            table_node_alctr,         // nav_node_alctr_construct_arg
        };

    TreeNode const* root{ bin_tree::GetMostP(&n->tn).first };

    void** root_entry{ ({
        multi_level_ptr_table::BranchNum branch_idxes[max_level];

        detail::BucketIdxToBranchIdxes_(
            cur_table.level,
            detail::GetBucketIdx_(n->hash_code, cur_bucket_size), branch_idxes);

        static_cast<void**>(cur_table.Access(
            lin_seq_endpoint::provider::Provider<
                lifecycle::ConstLeftObjView<multi_level_ptr_table::BranchNum>>{
                .data{ branch_idxes + (cur_table.level - 1) },
                .elem_stride{ -static_cast<ptrdiff_t>(
                    sizeof(multi_level_ptr_table::BranchNum)) },
                .elem_cnt{ cur_table.level },
            }));
    }) };

    bool ret{ root_entry != nullptr && *root_entry == root };

    if (!ret && 0 < nxt_bucket_size) {
        root_entry = ({
            multi_level_ptr_table::BranchNum branch_idxes[max_level];

            detail::BucketIdxToBranchIdxes_(
                nxt_table.level,
                detail::GetBucketIdx_(n->hash_code, nxt_bucket_size),
                branch_idxes);

            static_cast<void**>(
                nxt_table.Access(lin_seq_endpoint::provider::Provider<
                                 lifecycle::ConstLeftObjView<
                                     multi_level_ptr_table::BranchNum>>{
                    .data{ branch_idxes + (nxt_table.level - 1) },
                    .elem_stride{ -static_cast<ptrdiff_t>(
                        sizeof(multi_level_ptr_table::BranchNum)) },
                    .elem_cnt{ nxt_table.level },
                }));
        });

        ret = root_entry != nullptr && *root_entry == root;
    }

    cur_table.Disown();
    nxt_table.Disown();

    return ret;
}

template <CntrTplParamList>
template <typename Key>
constexpr generic_hash_table::Node*
generic_hash_table::Cntr<CntrTplArgList>::Find(this Cntr const& self,
                                               Key const& key)
    requires requires {
        requires hash::IsHasherLike<HasherLike, Key>;
        requires comparison::IsComparatorLike<ComparatorLike, Key, Node const*>;
    }
{
    detail::CheckCntr_(self);

    size_t cur_bucket_size{ self.cur_bucket_size };
    size_t nxt_bucket_size{ self.nxt_bucket_size };

    auto const& hasher{ meta::GetInstRefFromLike(self.hasher_like) };

    auto const& cmptr{ meta::GetInstRefFromLike(self.cmptr_like) };

    auto& table_node_alctr{ const_cast<meta::RemoveConstReference<
        meta::GetInstTypeFromLike<TableNodeAllocatorLike>>&>(
        meta::GetInstRefFromLike(self.table_node_alctr_like)) };

    if (cur_bucket_size == 0) { return nullptr; }

    if (0 < nxt_bucket_size) {
        multi_level_ptr_table::Cntr<ActiveMap, decltype(table_node_alctr)>
            nxt_table{
                lifecycle::InternalConstructTag{},  //
                static_cast<unsigned>(
                    integral_math::CeilLog(nxt_bucket_size, branch_num)),
                branch_nums.elems,        // branch_nums
                self.nxt_table_node_cnt,  // elem_cnt
                self.nxt_table_root,      // root
                table_node_alctr,         // nav_node_alctr_construct_arg
            };

        Node* ret{ detail::FindInTable_(hasher, cmptr, self.nxt_salt, nxt_table,
                                        nxt_bucket_size, key) };

        nxt_table.Disown();

        if (ret != nullptr) { return ret; }
    }

    multi_level_ptr_table::Cntr<ActiveMap, decltype(table_node_alctr)>
        cur_table{
            lifecycle::InternalConstructTag{},  //
            static_cast<unsigned>(
                integral_math::CeilLog(cur_bucket_size, branch_num)),
            branch_nums.elems,        // branch_nums
            self.cur_table_node_cnt,  // elem_cnt
            self.cur_table_root,      // root
            table_node_alctr,         // nav_node_alctr_construct_arg
        };

    Node* ret{ detail::FindInTable_(hasher, cmptr, self.cur_salt, cur_table,
                                    cur_bucket_size, key) };

    cur_table.Disown();

    return ret;
}

template <CntrTplParamList>
template <typename Key>
constexpr void generic_hash_table::Cntr<CntrTplArgList>::Insert(this Cntr& self,
                                                                Key const& key,
                                                                Node* n) {
    detail::CheckCntr_(self);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(n != nullptr);

    size_t cur_bucket_size{ self.cur_bucket_size };
    size_t nxt_bucket_size{ self.nxt_bucket_size };

    auto const& hasher{ meta::GetInstRefFromLike(self.hasher_like) };

    auto const& cmptr{ meta::GetInstRefFromLike(self.cmptr_like) };

    auto& table_node_alctr{ meta::GetInstRefFromLike(
        self.table_node_alctr_like) };

    multi_level_ptr_table::Cntr<ActiveMap, decltype(table_node_alctr)>
        cur_table{
            lifecycle::InternalConstructTag{},  //
            static_cast<unsigned>(
                integral_math::CeilLog(cur_bucket_size, branch_num)),  // level
            branch_nums.elems,        // branch_nums
            self.cur_table_node_cnt,  // elem_cnt
            self.cur_table_root,      // root
            table_node_alctr,         // nav_node_alctr_construct_arg
        };

    multi_level_ptr_table::Cntr<ActiveMap, decltype(table_node_alctr)>
        nxt_table{
            lifecycle::InternalConstructTag{},  //
            nxt_bucket_size == 0 ? 0
                                 : static_cast<unsigned>(integral_math::CeilLog(
                                       nxt_bucket_size, branch_num)),
            branch_nums.elems,        // branch_nums
            self.nxt_table_node_cnt,  // elem_cnt
            self.nxt_table_root,      // root
            table_node_alctr,         // nav_node_alctr_construct_arg
        };

    if (0 < nxt_bucket_size) {
        detail::InsertToTable_(hasher, cmptr, self.nxt_salt, nxt_table,
                               nxt_bucket_size, key, n);
    } else {
        detail::InsertToTable_(hasher, cmptr, self.cur_salt, cur_table,
                               cur_bucket_size, key, n);
    }

    ++self.node_cnt;

    detail::TryRunPending_(self, cur_table, nxt_table, 4);

    cur_table.Disown();
    nxt_table.Disown();
}

template <CntrTplParamList>
constexpr void generic_hash_table::Cntr<CntrTplArgList>::Extract(
    this Cntr& self, Node* n) {
    detail::CheckCntr_(self);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(n != nullptr);

    size_t cur_bucket_size{ self.cur_bucket_size };
    size_t nxt_bucket_size{ self.nxt_bucket_size };

    auto const& hasher{ meta::GetInstRefFromLike(self.hasher_like) };

    auto& table_node_alctr{ meta::GetInstRefFromLike(
        self.table_node_alctr_like) };

    multi_level_ptr_table::Cntr<ActiveMap, decltype(table_node_alctr)>
        cur_table{
            lifecycle::InternalConstructTag{},  //
            static_cast<unsigned>(
                integral_math::CeilLog(cur_bucket_size, branch_num)),  // level
            branch_nums.elems,        // branch_nums
            self.cur_table_node_cnt,  // elem_cnt
            self.cur_table_root,      // root
            table_node_alctr,         // nav_node_alctr_construct_arg
        };

    multi_level_ptr_table::Cntr<ActiveMap, decltype(table_node_alctr)>
        nxt_table{
            lifecycle::InternalConstructTag{},  //
            nxt_bucket_size == 0 ? 0
                                 : static_cast<unsigned>(integral_math::CeilLog(
                                       nxt_bucket_size, branch_num)),
            branch_nums.elems,        // branch_nums
            self.nxt_table_node_cnt,  // elem_cnt
            self.nxt_table_root,      // root
            table_node_alctr,         // nav_node_alctr_construct_arg
        };

    TreeNode* n_root{ bin_tree::GetMostP(&n->tn).first };

    if (!detail::TryExtractFromTable_(hasher, self.cur_salt, cur_table,
                                      cur_bucket_size, n_root, n) &&
        !detail::TryExtractFromTable_(hasher, self.nxt_salt, nxt_table,
                                      nxt_bucket_size, n_root, n)) {
        ZETA_Core_DebugUtils_Diag_Unreachable();
    }

    --self.node_cnt;

    detail::TryRunPending_(self, cur_table, nxt_table, 4);

    cur_table.Disown();
    nxt_table.Disown();
}

template <CntrTplParamList>
constexpr generic_hash_table::Node*
generic_hash_table::Cntr<CntrTplArgList>::ExtractAny(this Cntr& self) {
    detail::CheckCntr_(self);

    if (self.node_cnt == 0) { return nullptr; }

    size_t cur_bucket_size{ self.cur_bucket_size };
    size_t nxt_bucket_size{ self.nxt_bucket_size };

    auto& table_node_alctr{ meta::GetInstRefFromLike(
        self.table_node_alctr_like) };

    multi_level_ptr_table::Cntr<ActiveMap, decltype(table_node_alctr)>
        cur_table{
            lifecycle::InternalConstructTag{},  //
            static_cast<unsigned>(
                integral_math::CeilLog(cur_bucket_size, branch_num)),  // level
            branch_nums.elems,        // branch_nums
            self.cur_table_node_cnt,  // elem_cnt
            self.cur_table_root,      // root
            table_node_alctr,         // nav_node_alctr_construct_arg
        };

    multi_level_ptr_table::Cntr<ActiveMap, decltype(table_node_alctr)>
        nxt_table{
            lifecycle::InternalConstructTag{},  //
            nxt_bucket_size == 0 ? 0
                                 : static_cast<unsigned>(integral_math::CeilLog(
                                       nxt_bucket_size, branch_num)),
            branch_nums.elems,        // branch_nums
            self.nxt_table_node_cnt,  // elem_cnt
            self.nxt_table_root,      // root
            table_node_alctr,         // nav_node_alctr_construct_arg
        };

    multi_level_ptr_table::BranchNum branch_idxes[max_level];

    void** root_entry{ static_cast<void**>(cur_table.FindFirst(
        lin_seq_endpoint::acceptor::Acceptor<
            lifecycle::LeftObjView<multi_level_ptr_table::BranchNum>>{
            .data        = branch_idxes + (cur_table.level - 1),
            .elem_stride = -static_cast<ptrdiff_t>(
                sizeof(multi_level_ptr_table::BranchNum)),
            .elem_cnt = cur_table.level,
        })) };

    Node* n{ ZETA_Core_MemberToStruct(Node, tn, *root_entry) };

    void* new_root{ rbtree::Extract(&n->tn) };

    *root_entry = new_root;

    if (new_root == nullptr) {
        cur_table.Erase(
            lin_seq_endpoint::provider::Provider<
                lifecycle::ConstLeftObjView<multi_level_ptr_table::BranchNum>>{
                .data        = branch_idxes + (cur_table.level - 1),
                .elem_stride = -static_cast<ptrdiff_t>(
                    sizeof(multi_level_ptr_table::BranchNum)),
                .elem_cnt = cur_table.level,
            });
    }

    --self.node_cnt;

    detail::TryRunPending_(self, cur_table, nxt_table, 4);

    cur_table.Disown();
    nxt_table.Disown();

    return n;
}

template <CntrTplParamList>
constexpr void generic_hash_table::Cntr<CntrTplArgList>::ExtractAll(
    this Cntr& self) {
    detail::CheckCntr_(self);

    size_t cur_bucket_size{ self.cur_bucket_size };
    size_t nxt_bucket_size{ self.nxt_bucket_size };

    auto& table_node_alctr{ meta::GetInstRefFromLike(
        self.table_node_alctr_like) };

    multi_level_ptr_table::Cntr<ActiveMap, decltype(table_node_alctr)>
        cur_table{
            lifecycle::InternalConstructTag{},  //
            static_cast<unsigned>(
                integral_math::CeilLog(cur_bucket_size, branch_num)),  // level
            branch_nums.elems,        // branch_nums
            self.cur_table_node_cnt,  // elem_cnt
            self.cur_table_root,      // root
            table_node_alctr,         // nav_node_alctr_construct_arg
        };

    multi_level_ptr_table::Cntr<ActiveMap, decltype(table_node_alctr)>
        nxt_table{
            lifecycle::InternalConstructTag{},  //
            nxt_bucket_size == 0 ? 0
                                 : static_cast<unsigned>(integral_math::CeilLog(
                                       nxt_bucket_size, branch_num)),
            branch_nums.elems,        // branch_nums
            self.nxt_table_node_cnt,  // elem_cnt
            self.nxt_table_root,      // root
            table_node_alctr,         // nav_node_alctr_construct_arg
        };

    cur_table.Disown();
    nxt_table.Disown();

    self.cur_salt = random::GetRandomInt(
        meta::GetInstRefFromLike(self.salt_random_engine_like),
        meta::TypeWrapper<unsigned long long>{});

    self.cur_table_root = nullptr;
    self.nxt_table_root = nullptr;

    self.cur_table_node_cnt = 0;
    self.nxt_table_node_cnt = 0;

    self.cur_bucket_size = min_bucket_size;

    self.node_cnt = 0;
}

template <CntrTplParamList>
constexpr bool generic_hash_table::Cntr<CntrTplArgList>::RunPending(
    this Cntr& self, size_t quota) {
    detail::CheckCntr_(self);

    size_t cur_bucket_size{ self.cur_bucket_size };
    size_t nxt_bucket_size{ self.nxt_bucket_size };

    if (nxt_bucket_size == 0) { return false; }

    auto& table_node_alctr{ meta::GetInstRefFromLike(
        self.table_node_alctr_like) };

    multi_level_ptr_table::Cntr<ActiveMap, decltype(table_node_alctr)>
        cur_table{
            lifecycle::InternalConstructTag{},  //
            static_cast<unsigned>(
                integral_math::CeilLog(cur_bucket_size, branch_num)),  // level
            branch_nums.elems,        // branch_nums
            self.cur_table_node_cnt,  // elem_cnt
            self.cur_table_root,      // root
            table_node_alctr,         // nav_node_alctr_construct_arg
        };

    multi_level_ptr_table::Cntr<ActiveMap, decltype(table_node_alctr)>
        nxt_table{
            lifecycle::InternalConstructTag{},  //
            nxt_bucket_size == 0 ? 0
                                 : static_cast<unsigned>(integral_math::CeilLog(
                                       nxt_bucket_size, branch_num)),
            branch_nums.elems,        // branch_nums
            self.nxt_table_node_cnt,  // elem_cnt
            self.nxt_table_root,      // root
            table_node_alctr,         // nav_node_alctr_construct_arg
        };

    detail::TryRunPending_(self, cur_table, nxt_table,
                           comparison_utils::BasicMax(4ULL, quota));

    cur_table.Disown();
    nxt_table.Disown();

    return 0 < nxt_bucket_size;
}

namespace generic_hash_table::detail {

constexpr pair::Pair<unsigned long long, unsigned long long>
GetNodeCntAndDepthSum_(TreeNode* root) {
    constexpr size_t buffer_capacity{ rbtree::max_height + 8 };

    struct {
        size_t depth;
        TreeNode* n;
    } buffer[buffer_capacity];

    size_t buffer_i{ 0 };

    buffer[buffer_i++] = {
        .depth = 1,
        .n     = root,
    };

    size_t n_cnt{ 0 };
    unsigned long long depth_sum{ 0 };

    while (0 < buffer_i) {
        auto [depth, tn]{ buffer[--buffer_i] };

        ++n_cnt;
        depth_sum += depth;

        TreeNode* tnl{ bin_tree::GetL(tn) };
        TreeNode* tnr{ bin_tree::GetR(tn) };

        if (tnl != nullptr) {
            ZETA_Core_DebugUtils_Diag_PromiseAssert(buffer_i < buffer_capacity);

            buffer[buffer_i++] = {
                .depth = depth + 1,
                .n     = tnl,
            };
        }

        if (tnr != nullptr) {
            ZETA_Core_DebugUtils_Diag_PromiseAssert(buffer_i < buffer_capacity);

            buffer[buffer_i++] = {
                .depth = depth + 1,
                .n     = tnr,
            };
        }
    }

    return { n_cnt, depth_sum };
}

}  // namespace generic_hash_table::detail

template <CntrTplParamList>
constexpr auto generic_hash_table::Cntr<CntrTplArgList>::GetEffFactor(
    this Cntr const& self) {
    detail::CheckCntr_(self);

    if (self.node_cnt == 0) { return 0; }

    size_t cur_bucket_size{ self.cur_bucket_size };
    size_t nxt_bucket_size{ self.nxt_bucket_size };

    auto& table_node_alctr{ const_cast<meta::RemoveConstReference<
        meta::GetInstTypeFromLike<TableNodeAllocatorLike>>&>(
        meta::GetInstRefFromLike(self.table_node_alctr_like)) };

    multi_level_ptr_table::Cntr<ActiveMap, decltype(table_node_alctr)>
        cur_table{
            lifecycle::InternalConstructTag{},  //
            static_cast<unsigned>(
                integral_math::CeilLog(cur_bucket_size, branch_num)),  // level
            branch_nums.elems,        // branch_nums
            self.cur_table_node_cnt,  // elem_cnt
            self.cur_table_root,      // root
            table_node_alctr,         // nav_node_alctr_construct_arg
        };

    multi_level_ptr_table::Cntr<ActiveMap, decltype(table_node_alctr)>
        nxt_table{
            lifecycle::InternalConstructTag{},  //
            nxt_bucket_size == 0 ? 0
                                 : static_cast<unsigned>(integral_math::CeilLog(
                                       nxt_bucket_size, branch_num)),
            branch_nums.elems,        // branch_nums
            self.nxt_table_node_cnt,  // elem_cnt
            self.nxt_table_root,      // root
            table_node_alctr,         // nav_node_alctr_construct_arg
        };

    unsigned long long n_cnt{ 0 };
    unsigned long long depth_sum{ 0 };

    multi_level_ptr_table::BranchNum branch_idxes[max_level];

    {
        void** root_entry{ static_cast<void**>(cur_table.FindFirst(
            lin_seq_endpoint::acceptor::Acceptor<
                lifecycle::LeftObjView<multi_level_ptr_table::BranchNum>>{
                .data        = branch_idxes + (cur_table.level - 1),
                .elem_stride = -static_cast<ptrdiff_t>(
                    sizeof(multi_level_ptr_table::BranchNum)),
                .elem_cnt = cur_table.level,
            })) };

        while (root_entry != nullptr) {
            auto [cur_n_cnt, cur_depth_sum]{ detail::GetNodeCntAndDepthSum_(
                static_cast<TreeNode*>(*root_entry)) };

            n_cnt += cur_n_cnt;
            depth_sum += cur_depth_sum;

            root_entry = static_cast<void**>(cur_table.FindNextExcl(
                lin_seq_endpoint::provider::Provider<
                    lifecycle::ConstLeftObjView<
                        multi_level_ptr_table::BranchNum>>{
                    .data        = branch_idxes + (cur_table.level - 1),
                    .elem_stride = -static_cast<ptrdiff_t>(
                        sizeof(multi_level_ptr_table::BranchNum)),
                    .elem_cnt = cur_table.level,
                },
                lin_seq_endpoint::acceptor::Acceptor<
                    lifecycle::LeftObjView<multi_level_ptr_table::BranchNum>>{
                    .data        = branch_idxes + (cur_table.level - 1),
                    .elem_stride = -static_cast<ptrdiff_t>(
                        sizeof(multi_level_ptr_table::BranchNum)),
                    .elem_cnt = cur_table.level,
                }));
        }
    }

    if (0 < nxt_bucket_size) {
        void** root_entry{ static_cast<void**>(nxt_table.FindFirst(
            lin_seq_endpoint::acceptor::Acceptor<
                lifecycle::LeftObjView<multi_level_ptr_table::BranchNum>>{
                .data        = branch_idxes + (cur_table.level - 1),
                .elem_stride = -static_cast<ptrdiff_t>(
                    sizeof(multi_level_ptr_table::BranchNum)),
                .elem_cnt = cur_table.level,
            })) };

        while (root_entry != nullptr) {
            auto [cur_n_cnt, cur_depth_sum]{ detail::GetNodeCntAndDepthSum_(
                static_cast<TreeNode*>(*root_entry)) };

            n_cnt += cur_n_cnt;
            depth_sum += cur_depth_sum;

            root_entry = static_cast<void**>(nxt_table.FindNextExcl(
                lin_seq_endpoint::provider::Provider<
                    lifecycle::ConstLeftObjView<
                        multi_level_ptr_table::BranchNum>>{
                    .data        = branch_idxes + (cur_table.level - 1),
                    .elem_stride = -static_cast<ptrdiff_t>(
                        sizeof(multi_level_ptr_table::BranchNum)),
                    .elem_cnt = cur_table.level,
                },
                lin_seq_endpoint::acceptor::Acceptor<
                    lifecycle::LeftObjView<multi_level_ptr_table::BranchNum>>{
                    .data        = branch_idxes + (cur_table.level - 1),
                    .elem_stride = -static_cast<ptrdiff_t>(
                        sizeof(multi_level_ptr_table::BranchNum)),
                    .elem_cnt = cur_table.level,
                }));
        }
    }

    cur_table.Disown();
    nxt_table.Disown();

    return fixed_point::FromFraction(depth_sum, n_cnt);
}

namespace generic_hash_table::detail {

struct SanitizeTreeRet_ {
    size_t cnt;
    TreeNode* most_l_tn;
    TreeNode* most_r_tn;
};

template <CntrTplParamList>
constexpr SanitizeTreeRet_
    SanityCheckTree_  // NOLINT(misc-use-internal-linkage)
    (Cntr<CntrTplArgList> const& self,
     debug_utils::mem_recording::MemRecorder& node_recorder,
     unsigned long long salt, size_t bucket_size, size_t bucket_idx,
     TreeNode* tn) {
    if (tn == nullptr) { return { 0, nullptr, nullptr }; }
    Node* n{ ZETA_Core_MemberToStruct(Node, tn, tn) };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        (GetBucketIdx_)(hash::Hash(meta::GetInstRefFromLike(self.hasher_like),
                                   n, salt),
                        bucket_size) == bucket_idx);

    node_recorder.Add(n, sizeof(Node));

    TreeNode* tnl{ bin_tree::GetL(&n->tn) };
    TreeNode* tnr{ bin_tree::GetR(&n->tn) };

    SanitizeTreeRet_ l_ret{ (SanityCheckTree_)(self, node_recorder, salt,
                                               bucket_size, bucket_idx, tnl) };

    SanitizeTreeRet_ r_ret{ (SanityCheckTree_)(self, node_recorder, salt,
                                               bucket_size, bucket_idx, tnr) };

    SanitizeTreeRet_ ret{
        .cnt       = l_ret.cnt + 1 + r_ret.cnt,
        .most_l_tn = tn,
        .most_r_tn = tn,
    };

    if (tnl != nullptr) {
        Node* l_ret_most_r_n{ ZETA_Core_MemberToStruct(Node, tn,
                                                       l_ret.most_r_tn) };

        ZETA_Core_DebugUtils_Diag_PromiseAssert(l_ret_most_r_n->hash_code <=
                                                n->hash_code);

        if (l_ret_most_r_n->hash_code == n->hash_code) {
            ZETA_Core_DebugUtils_Diag_PromiseAssert(comparison::Compare(
                meta::GetInstRefFromLike(self.cmptr_like),
                comparison::OpTags::LessEqual{}, l_ret_most_r_n, n));
        }

        ret.most_l_tn = l_ret.most_l_tn;
    }

    if (tnr != nullptr) {
        Node* r_ret_most_l_n{ ZETA_Core_MemberToStruct(Node, tn,
                                                       r_ret.most_l_tn) };

        ZETA_Core_DebugUtils_Diag_PromiseAssert(n->hash_code <=
                                                r_ret_most_l_n->hash_code);

        if (n->hash_code == r_ret_most_l_n->hash_code) {
            ZETA_Core_DebugUtils_Diag_PromiseAssert(comparison::Compare(
                meta::GetInstRefFromLike(self.cmptr_like),
                comparison::OpTags::LessEqual{}, n, r_ret_most_l_n));
        }

        ret.most_r_tn = r_ret.most_r_tn;
    }

    return ret;
}

}  // namespace generic_hash_table::detail

template <CntrTplParamList>
constexpr void generic_hash_table::Cntr<CntrTplArgList>::SanityCheck(
    this Cntr const& self,
    debug_utils::mem_recording::MemRecorder& table_node_mr,
    debug_utils::mem_recording::MemRecorder& node_mr) {
    detail::CheckCntr_(self);

    size_t cur_bucket_size{ self.cur_bucket_size };
    size_t nxt_bucket_size{ self.nxt_bucket_size };

    auto& table_node_alctr{ const_cast<meta::RemoveConstReference<
        meta::GetInstTypeFromLike<TableNodeAllocatorLike>>&>(
        meta::GetInstRefFromLike(self.table_node_alctr_like)) };

    multi_level_ptr_table::Cntr<ActiveMap, decltype(table_node_alctr)>
        cur_table{
            lifecycle::InternalConstructTag{},  //
            static_cast<unsigned>(
                integral_math::CeilLog(cur_bucket_size, branch_num)),  // level
            branch_nums.elems,        // branch_nums
            self.cur_table_node_cnt,  // elem_cnt
            self.cur_table_root,      // root
            table_node_alctr,         // nav_node_alctr_construct_arg
        };

    multi_level_ptr_table::Cntr<ActiveMap, decltype(table_node_alctr)>
        nxt_table{
            lifecycle::InternalConstructTag{},  //
            nxt_bucket_size == 0 ? 0
                                 : static_cast<unsigned>(integral_math::CeilLog(
                                       nxt_bucket_size, branch_num)),
            branch_nums.elems,        // branch_nums
            self.nxt_table_node_cnt,  // elem_cnt
            self.nxt_table_root,      // root
            table_node_alctr,         // nav_node_alctr_construct_arg
        };

    cur_table.SanityCheck(table_node_mr);

    if (0 < nxt_bucket_size) { nxt_table.SanityCheck(table_node_mr); }

    size_t total_size{ 0 };

    multi_level_ptr_table::BranchNum branch_idxes[max_level];

    {
        void** root_entry{ static_cast<void**>(cur_table.FindFirst(
            lin_seq_endpoint::acceptor::Acceptor<
                lifecycle::LeftObjView<multi_level_ptr_table::BranchNum>>{
                .data        = branch_idxes + (cur_table.level - 1),
                .elem_stride = -static_cast<ptrdiff_t>(
                    sizeof(multi_level_ptr_table::BranchNum)),
                .elem_cnt = cur_table.level,
            })) };

        while (root_entry != nullptr) {
            total_size += bin_tree::Count(static_cast<TreeNode*>(*root_entry));

            detail::SanityCheckTree_(
                self, node_mr, self.cur_salt, cur_bucket_size,
                detail::BranchIdxesToBucketIdx_(cur_table.level, branch_idxes),
                static_cast<TreeNode*>(*root_entry));

            root_entry = static_cast<void**>(cur_table.FindNextExcl(
                lin_seq_endpoint::provider::Provider<
                    lifecycle::ConstLeftObjView<
                        multi_level_ptr_table::BranchNum>>{
                    .data        = branch_idxes + (cur_table.level - 1),
                    .elem_stride = -static_cast<ptrdiff_t>(
                        sizeof(multi_level_ptr_table::BranchNum)),
                    .elem_cnt = cur_table.level,
                },
                lin_seq_endpoint::acceptor::Acceptor<
                    lifecycle::LeftObjView<multi_level_ptr_table::BranchNum>>{
                    .data        = branch_idxes + (cur_table.level - 1),
                    .elem_stride = -static_cast<ptrdiff_t>(
                        sizeof(multi_level_ptr_table::BranchNum)),
                    .elem_cnt = cur_table.level,
                }));
        }
    }

    if (0 < nxt_bucket_size) {
        void** root_entry{ static_cast<void**>(nxt_table.FindFirst(
            lin_seq_endpoint::acceptor::Acceptor<
                lifecycle::LeftObjView<multi_level_ptr_table::BranchNum>>{
                .data        = branch_idxes + (cur_table.level - 1),
                .elem_stride = -static_cast<ptrdiff_t>(
                    sizeof(multi_level_ptr_table::BranchNum)),
                .elem_cnt = cur_table.level,
            })) };

        while (root_entry != nullptr) {
            total_size += bin_tree::Count(static_cast<TreeNode*>(*root_entry));

            detail::SanityCheckTree_(
                self, node_mr, self.nxt_salt, nxt_bucket_size,
                detail::BranchIdxesToBucketIdx_(nxt_table.level, branch_idxes),
                static_cast<TreeNode*>(*root_entry));

            root_entry = static_cast<void**>(nxt_table.FindNextExcl(
                lin_seq_endpoint::provider::Provider<
                    lifecycle::ConstLeftObjView<
                        multi_level_ptr_table::BranchNum>>{
                    .data        = branch_idxes + (cur_table.level - 1),
                    .elem_stride = -static_cast<ptrdiff_t>(
                        sizeof(multi_level_ptr_table::BranchNum)),
                    .elem_cnt = cur_table.level,
                },
                lin_seq_endpoint::acceptor::Acceptor<
                    lifecycle::LeftObjView<multi_level_ptr_table::BranchNum>>{
                    .data        = branch_idxes + (cur_table.level - 1),
                    .elem_stride = -static_cast<ptrdiff_t>(
                        sizeof(multi_level_ptr_table::BranchNum)),
                    .elem_cnt = cur_table.level,
                }));
        }
    }

    ZETA_Core_DebugUtils_Diag_PromiseAssert(self.node_cnt == total_size);

    cur_table.Disown();
    nxt_table.Disown();
}

}  // namespace zeta::core

#pragma pop_macro("CntrTplArgList")
#pragma pop_macro("CntrTplParamList")
