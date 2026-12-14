#include <vector>
#include <zeta/core/basic_bin_tree_node.hpp>
#include <zeta/core/basic_bin_tree_node.ipp>
#include <zeta/core/bin_tree.ipp>
#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/define.hpp>
#include <zeta/core/integral.hpp>
#include <zeta/core/ptr_utils.ipp>
#include <zeta/core/rbtree.ipp>
#include <zeta/core/utils.ipp>
#include <zeta/core_test/random.hpp>
#include <zeta/core_test/rbtree_utils.hpp>

/*
using BinTreeNode = zeta::core::basic_bin_tree_node::Node<
    void*, true, true, false, true,
    zeta::core::basic_bin_tree_node::PrimaryColor::P>;
*/

template <typename BinTreeNode>
struct Node {
    BinTreeNode btn;
    size_t size;
};

/*
template <>
struct zeta::core::bin_tree::NodeTraits<BinTreeNode> {
    static constexpr bool IsConst() { return false; }

    static constexpr bool HasAccSize() { return true; }

    static constexpr BinTreeNode* GetP(BinTreeNode* n) {
        return static_cast<BinTreeNode*>(n->GetPPtr());
    }

    static constexpr BinTreeNode* GetL(BinTreeNode* n) {
        return static_cast<BinTreeNode*>(n->GetLPtr());
    }

    static constexpr BinTreeNode* GetR(BinTreeNode* n) {
        return static_cast<BinTreeNode*>(n->GetRPtr());
    }

    static constexpr void SetP(BinTreeNode* n, BinTreeNode* m) {
        n->SetPPtr(m);
    }

    static constexpr void SetL(BinTreeNode* n, BinTreeNode* m) {
        n->SetLPtr(m);
    }

    static constexpr void SetR(BinTreeNode* n, BinTreeNode* m) {
        n->SetRPtr(m);
    }

    static constexpr size_t GetNullAccSize() { return 0; }

    static constexpr size_t GetAccSize(BinTreeNode const* n) {
        return n->GetAccSize();
    }

    static constexpr void SetAccSize(BinTreeNode* n, size_t acc_size) {
        n->SetAccSize(acc_size);
    }
};
*/

/*
template <>
struct zeta::core::bin_tree::NodeTraits<BinTreeNode const> {
    static constexpr bool IsConst() { return true; }

    static constexpr bool HasAccSize() { return true; }

    static constexpr BinTreeNode const* GetP(BinTreeNode const* n) {
        return static_cast<BinTreeNode const*>(n->GetPPtr());
    }

    static constexpr BinTreeNode const* GetL(BinTreeNode const* n) {
        return static_cast<BinTreeNode const*>(n->GetLPtr());
    }

    static constexpr BinTreeNode const* GetR(BinTreeNode const* n) {
        return static_cast<BinTreeNode const*>(n->GetRPtr());
    }

    static constexpr size_t GetNullAccSize() { return 0; }

    static constexpr size_t GetAccSize(BinTreeNode const* n) {
        return n->GetAccSize();
    }
};

template <>
struct zeta::core::rbtree::NodeTraits<BinTreeNode const> {
    static unsigned GetColor(BinTreeNode const* n) { return n->GetPColor(); }
};

template <>
struct zeta::core::rbtree::NodeTraits<BinTreeNode> {
    static unsigned GetColor(BinTreeNode const* n) { return n->GetPColor(); }

    static void SetColor(BinTreeNode* n, unsigned color) {
        n->SetPColor(color);
    }
};
*/

template <typename BinTreeNode>
constexpr size_t GetTotalSize(std::vector<Node<BinTreeNode>*> const& nodes) {
    Node<BinTreeNode>* root{ nullptr };
    size_t total_size{ 0 };

    for (Node<BinTreeNode>* node : nodes) {
        if (zeta::core::bin_tree::GetP(&node->btn) == nullptr) {
            ZETA_Core_DebugUtils_Diag_PromiseAssert(root == nullptr);
            root = node;
        }

        total_size += node->size;
    }

    ZETA_Core_DebugUtils_Diag_PromiseAssert(root != nullptr);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        zeta::core::bin_tree::GetAccSize(&root->btn) == total_size);

    return total_size;
}

template <typename BinTreeNode>
constexpr void FlatNodes_(std::vector<Node<BinTreeNode>*>& dst,
                          Node<BinTreeNode>* n) {
    BinTreeNode* btnl{ zeta::core::bin_tree::GetL(&n->btn) };
    BinTreeNode* btnr{ zeta::core::bin_tree::GetR(&n->btn) };

    if (btnl != nullptr) {
        (FlatNodes_)(dst,
                     ZETA_Core_MemberToStruct(Node<BinTreeNode>, btn, btnl));
    }

    dst.push_back(n);

    if (btnr != nullptr) {
        (FlatNodes_)(dst,
                     ZETA_Core_MemberToStruct(Node<BinTreeNode>, btn, btnr));
    }
}

template <typename BinTreeNode>
constexpr std::vector<Node<BinTreeNode>*> FlatNodes(Node<BinTreeNode>* n) {
    std::vector<Node<BinTreeNode>*> ret;

    if (n != nullptr) { (FlatNodes_)(ret, n); }

    return ret;
}

template <typename BinTreeNode>
constexpr void Sanitize(std::vector<Node<BinTreeNode>*> const& nodes) {
    Node<BinTreeNode>* root{ nullptr };
    size_t total_size{ 0 };

    for (Node<BinTreeNode>* node : nodes) {
        if (zeta::core::bin_tree::GetP(&node->btn) == nullptr) {
            ZETA_Core_DebugUtils_Diag_PromiseAssert(root == nullptr);
            root = node;
        }

        total_size += node->size;
    }

    if (nodes.empty()) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(total_size == 0);
    } else {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(root != nullptr);

        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            zeta::core::bin_tree::GetAccSize(&root->btn) == total_size);
    }

    {
        std::vector<Node<BinTreeNode>*> flatten_nodes{ (FlatNodes)(root) };

        ZETA_Core_DebugUtils_Diag_LogVar(nodes.size());
        ZETA_Core_DebugUtils_Diag_LogVar(flatten_nodes.size());

        if (flatten_nodes != nodes) {
            size_t n{ std::min(flatten_nodes.size(), nodes.size()) };

            for (size_t i{ 0 }; i < n; ++i) {
                if (flatten_nodes[i] == nodes[i]) { continue; }

                ZETA_Core_DebugUtils_Diag_LogVar(i);
                ZETA_Core_DebugUtils_Diag_LogVar(flatten_nodes[i]);
                ZETA_Core_DebugUtils_Diag_LogVar(nodes[i]);
                ZETA_Core_DebugUtils_Diag_Unreachable();

                break;
            }
        }
    }

    zeta::core::debug_utils::mem_recording::MemRecorder mr;

    if (root != nullptr) { zeta::core::rbtree::SanityCheck(mr, &root->btn); }

    for (size_t i{ 0 }, cnt{ nodes.size() }; i < cnt; ++i) {
        Node<BinTreeNode>* node{ nodes[i] };

        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            node->size == zeta::core::bin_tree::GetSize(&node->btn));

        if (0 < i) {
            Node<BinTreeNode>* prv_node{ nodes[i - 1] };

            ZETA_Core_DebugUtils_Diag_PromiseAssert(
                zeta::core::bin_tree::StepR(&prv_node->btn) == &node->btn);

            ZETA_Core_DebugUtils_Diag_PromiseAssert(
                &prv_node->btn == zeta::core::bin_tree::StepL(&node->btn));
        }

        if (i == 0) {
            ZETA_Core_DebugUtils_Diag_PromiseAssert(
                nullptr == zeta::core::bin_tree::StepL(&node->btn));
        }

        if (i == cnt - 1) {
            ZETA_Core_DebugUtils_Diag_PromiseAssert(
                zeta::core::bin_tree::StepR(&node->btn) == nullptr);
        }
    }
}

template <typename BinTreeNode>
constexpr void AccessLR(std::vector<Node<BinTreeNode>*> const& nodes,
                        size_t idx) {
    Node<BinTreeNode> const* root{ nullptr };
    size_t total_size{ 0 };

    for (Node<BinTreeNode>* node : nodes) {
        if (zeta::core::bin_tree::GetP(&node->btn) == nullptr) {
            ZETA_Core_DebugUtils_Diag_PromiseAssert(root == nullptr);
            root = node;
        }

        total_size += node->size;
    }

    ZETA_Core_DebugUtils_Diag_PromiseAssert(root != nullptr);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        zeta::core::bin_tree::GetAccSize(&root->btn) == total_size);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(idx < total_size);

    auto [target_n_l,
          target_tail_idx_l]{ zeta::core::bin_tree::AccessL(&root->btn, idx) };

    auto [target_n_r, target_tail_idx_r]{ zeta::core::bin_tree::AccessR(
        &root->btn, total_size - 1 - idx) };

    size_t last_size;

    Node<BinTreeNode> const* target_node{ nullptr };

    for (Node<BinTreeNode>* node : nodes) {
        last_size = node->size;

        if (idx < last_size) {
            target_node = node;
            break;
        }

        idx -= last_size;
    }

    if (target_node == nullptr) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(target_n_l == nullptr);
        ZETA_Core_DebugUtils_Diag_PromiseAssert(target_n_r == nullptr);

        ZETA_Core_DebugUtils_Diag_PromiseAssert(target_tail_idx_l == idx);
        ZETA_Core_DebugUtils_Diag_PromiseAssert(target_tail_idx_r == idx);
    } else {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(&target_node->btn ==
                                                target_n_l);
        ZETA_Core_DebugUtils_Diag_PromiseAssert(&target_node->btn ==
                                                target_n_r);

        ZETA_Core_DebugUtils_Diag_PromiseAssert(target_tail_idx_l == idx);
        ZETA_Core_DebugUtils_Diag_PromiseAssert(target_tail_idx_r ==
                                                last_size - 1 - idx);
    }
}

template <typename BinTreeNode>
constexpr void Insert(std::vector<Node<BinTreeNode>*>& nodes, size_t idx,
                      size_t size) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(0 <= idx);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(idx <= nodes.size());

    Node<BinTreeNode>* new_node{ new Node<BinTreeNode>{
        .btn{ 0 },
        .size{ size },
    } };

    zeta::core::bin_tree::SetSize(&new_node->btn, size);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        zeta::core::bin_tree::GetSize(&new_node->btn) == size);

    BinTreeNode* root{ zeta::core::rbtree::Insert(
        0 < idx ? &nodes[idx - 1]->btn : nullptr,
        idx < nodes.size() ? &nodes[idx]->btn : nullptr, &new_node->btn) };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(root != nullptr);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(zeta::core::bin_tree::GetP(root) ==
                                            nullptr);

    nodes.insert(nodes.begin() + static_cast<long long>(idx), new_node);
}

template <typename BinTreeNode>
constexpr void Erase(std::vector<Node<BinTreeNode>*>& nodes, size_t idx) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(0 <= idx);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(idx < nodes.size());

    Node<BinTreeNode>* target_node{ nodes[idx] };

    BinTreeNode* root{ zeta::core::rbtree::Extract(&target_node->btn) };

    if (nodes.size() == 1) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(root == nullptr);
    } else {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(root != nullptr);
        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            zeta::core::bin_tree::GetP(root) == nullptr);
    }

    delete target_node;

    nodes.erase(nodes.begin() + static_cast<long long>(idx));
}

constexpr void main1() {
    unsigned seed{ static_cast<unsigned>(time(nullptr)) };

    ZETA_Core_DebugUtils_Logging_ImmLogVar(seed);

    zeta::core_test::random::RandomContext& random_context{
        zeta::core_test::random::default_random_context
    };

    using BinTreeNode = zeta::core::basic_bin_tree_node::Node<
        void*, true, true, false, true,
        zeta::core::basic_bin_tree_node::PrimaryColor::P>;

    std::vector<Node<BinTreeNode>*> nodes;

    for (int i{ 0 }; i < 1024; ++i) {
        (Insert)(nodes,
                 zeta::core_test::random::GenUniformRandomInt<size_t>(
                     random_context, 0, nodes.size()),
                 zeta::core_test::random::GenUniformRandomInt<size_t>(
                     random_context, 0, 16));

        (Sanitize)(nodes);
    }

    for (int _{ 0 }; _ < 16; ++_) {
        ZETA_Core_DebugUtils_Logging_ImmLogVar(_);

        for (int i{ 0 }, end{ zeta::core_test::random::GenUniformRandomInt<int>(
                             random_context, 1024, 1024 + 4096) };
             i < end; ++i) {
            (Insert)(nodes,
                     zeta::core_test::random::GenUniformRandomInt<size_t>(
                         random_context, 0, nodes.size()),
                     zeta::core_test::random::GenUniformRandomInt<size_t>(
                         random_context, 0, 16));

            (Sanitize)(nodes);
        }

        for (int i{ 0 },
             end{ static_cast<int>(
                 std::min(nodes.size(),
                          zeta::core_test::random::GenUniformRandomInt<size_t>(
                              random_context, 1024, 1024 + 4096))) };
             i < end; ++i) {
            (Erase)(nodes, zeta::core_test::random::GenUniformRandomInt<size_t>(
                               random_context, 0, nodes.size() - 1) %
                               nodes.size());

            (Sanitize)(nodes);
        }

        for (int i{ 0 }, end{ static_cast<int>(nodes.size()) * 2 }; i < end;
             ++i) {
            (AccessLR)(nodes,
                       zeta::core_test::random::GenUniformRandomInt<size_t>(
                           random_context, 0, (GetTotalSize)(nodes)-1));
        }
    }
}

constexpr void main2() {
    unsigned random_seed{ static_cast<unsigned>(time(nullptr)) };
    unsigned fixed_seed{ 1729615114 };

    unsigned seed{ random_seed };
    // unsigned seed{ fixed_seed };

    ZETA_Core_DebugUtils_Logging_ImmLogCurPos();

    ZETA_Core_DebugUtils_Logging_ImmLogVar(random_seed);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(fixed_seed);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(seed);

    zeta::core_test::random::RandomContext& random_context{
        zeta::core_test::random::default_random_context
    };

    random_context.SetSeed(seed);

    using BinTreeNode = zeta::core::basic_bin_tree_node::Node<
        void*,  // LinkType
        true,   // p_color_en
        false,  // l_color_en
        false,  // r_color_en
        true,   // acc_size_en
        zeta::core::basic_bin_tree_node::PrimaryColor::P>;

    std::vector<Node<BinTreeNode>*> nodes;

    auto reset{ [&](size_t case_2_weight, size_t case_3_l_weight,
                    size_t case_3_r_weight, size_t case_4_weight) {
        size_t cnt{ zeta::core_test::random::GenUniformRandomInt<size_t>(
            random_context, 0, 25) };

        while (nodes.size() < cnt) {
            nodes.push_back(new Node<BinTreeNode>{
                .btn{ 0 },
                .size{ zeta::core_test::random::GenUniformRandomInt<size_t>(
                    random_context, 0, 16) },
            });
        }

        while (cnt < nodes.size()) {
            delete nodes.back();
            nodes.pop_back();
        }

        std::vector<BinTreeNode*> btns;
        btns.resize(cnt);

        for (size_t i{ 0 }; i < cnt; ++i) {
            nodes[i]->btn.acc_size = 0;

            nodes[i]->size =
                zeta::core_test::random::GenUniformRandomInt<size_t>(
                    random_context, 0, 16);

            btns[i] = &nodes[i]->btn;
        }

        zeta::core_test::rbtree_utils::CompositeNodes<BinTreeNode>(
            random_context,
            btns.begin(),             // beg
            btns.end(),               // end
            static_cast<size_t>(-1),  // black_height
            case_2_weight,            // case_2_weight
            case_3_l_weight,          // case_3_l_weight
            case_3_r_weight,          // case_3_r_weight
            case_4_weight             // case_4_weight
        );

        for (size_t i{ 0 }; i < cnt; ++i) {
            zeta::core::bin_tree::AddDiffSize(&nodes[i]->btn, nodes[i]->size);
        }

        (Sanitize)(nodes);

        for (size_t i{ 0 }; i < cnt; ++i) {
            if (nodes[i]->size !=
                zeta::core::bin_tree::GetSize(&nodes[i]->btn)) {
                ZETA_Core_DebugUtils_Logging_ImmLogVar(i);

                ZETA_Core_DebugUtils_Logging_ImmLogVar(nodes[i]->size);
                ZETA_Core_DebugUtils_Logging_ImmLogVar(
                    zeta::core::bin_tree::GetSize(&nodes[i]->btn));

                ZETA_Core_DebugUtils_Diag_Unreachable();
            }
        }
    } };

    for (size_t _{ 0 }; _ < 1024 * 16; ++_) {
        ZETA_Core_DebugUtils_Logging_ImmLogVar(_);

        reset(  //
            1,  // case_2_weight
            1,  // case_3_l_weight
            1,  // case_3_r_weight
            1   // case_4_weight
        );

        reset(  //
            1,  // case_2_weight
            0,  // case_3_l_weight
            0,  // case_3_r_weight
            0   // case_4_weight
        );

        reset(  //
            1,  // case_2_weight
            1,  // case_3_l_weight
            0,  // case_3_r_weight
            0   // case_4_weight
        );

        reset(  //
            1,  // case_2_weight
            0,  // case_3_l_weight
            1,  // case_3_r_weight
            0   // case_4_weight
        );

        reset(  //
            1,  // case_2_weight
            0,  // case_3_l_weight
            0,  // case_3_r_weight
            1   // case_4_weight
        );

        ZETA_Core_DebugUtils_Logging_ImmLogMsg("OK");
    }
}

int main() {
    // main1();
    main2();

    std::cout << "ok\n";

    return 0;
}
