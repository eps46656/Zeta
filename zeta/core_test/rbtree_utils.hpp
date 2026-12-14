#pragma once

#include <limits>
#include <utility>
#include <zeta/core/rbtree.ipp>
#include <zeta/core_test/random.hpp>

namespace zeta::core_test::rbtree_utils {

constexpr size_t FixBlackHeightGetNodeCntMin(size_t black_height, bool) {
    using size_limits = std::numeric_limits<size_t>;

    constexpr size_t size_width{ size_limits::digits };
    constexpr size_t size_max{ size_limits::max() };

    if (size_width <= black_height) { return size_max; }

    size_t h{ black_height };

    return h < size_width ? (static_cast<size_t>(1) << h) - 1 : size_max;
}

constexpr size_t FixBlackHeightGetNodeCntMax(size_t black_height,
                                             bool red_root) {
    using size_limits = std::numeric_limits<size_t>;

    constexpr size_t size_width{ size_limits::digits };
    constexpr size_t size_max{ size_limits::max() };

    if (size_width <= black_height) { return size_max; }

    size_t h{ black_height * 2 + (red_root ? 0 : 1) };

    return h < size_width ? (static_cast<size_t>(1) << h) - 1 : size_max;
}

constexpr size_t FixNodeCntGetBlackHeightMin(size_t node_cnt, bool red_root) {
    using size_limits = std::numeric_limits<size_t>;

    constexpr size_t size_width{ size_limits::digits };

    size_t lb{ 0 };
    size_t rb{ size_width };

    while (lb < rb) {
        size_t mb{ (lb + rb) / 2 };

        if ((FixBlackHeightGetNodeCntMax)(mb, red_root) < node_cnt) {
            lb = mb + 1;
        } else {
            rb = mb;
        }
    }

    return lb;
}

constexpr size_t FixNodeCntGetBlackHeightMax(size_t node_cnt, bool red_root) {
    using size_limits = std::numeric_limits<size_t>;

    constexpr size_t size_width{ size_limits::digits };

    size_t lb{ 0 };
    size_t rb{ size_width };

    while (lb < rb) {
        size_t mb{ (lb + rb + 1) / 2 };

        if ((FixBlackHeightGetNodeCntMin)(mb, red_root) <= node_cnt) {
            lb = mb;
        } else {
            rb = mb - 1;
        }
    }

    return lb;
}

template <core::rbtree::IsNode Node, typename Iterator>
constexpr Node* CompositeNodes(random::RandomContext& random_context,
                               Iterator beg, Iterator end, size_t black_height,
                               size_t weight_case_2, size_t weight_case_3_l,
                               size_t weight_case_3_r, size_t weight_case_4) {
    using size_limits = std::numeric_limits<size_t>;

    constexpr size_t size_max{ size_limits::max() };

    using Diff = typename std::iterator_traits<Iterator>::difference_type;

    ZETA_Core_DebugUtils_Diag_PromiseAssert(beg <= end);

    size_t cnt{ static_cast<size_t>(end - beg) };

    if (black_height == static_cast<size_t>(-1)) {
        size_t black_height_min{ (FixNodeCntGetBlackHeightMin)(cnt, true) };
        size_t black_height_max{ (FixNodeCntGetBlackHeightMax)(cnt, true) };

        black_height = random::GenUniformRandomInt<size_t>(
            random_context, black_height_min, black_height_max);
    }

    size_t node_cnt_min{ (FixBlackHeightGetNodeCntMin)(black_height, true) };
    size_t node_cnt_max{ (FixBlackHeightGetNodeCntMax)(black_height, true) };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(node_cnt_min <= cnt);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(cnt <= node_cnt_max);

    if (cnt == 0) { return nullptr; }

    size_t sub_node_cnt_min{ (FixBlackHeightGetNodeCntMin)(black_height - 1,
                                                           true) };
    size_t sub_node_cnt_max{ (FixBlackHeightGetNodeCntMax)(black_height - 1,
                                                           true) };

    constexpr size_t case_2_idx{ 0 };
    constexpr size_t case_3_l_idx{ 1 };
    constexpr size_t case_3_r_idx{ 2 };
    constexpr size_t case_4_idx{ 3 };

    size_t calc_weight_case_2{ weight_case_2 };
    size_t calc_weight_case_3_l{ weight_case_3_l };
    size_t calc_weight_case_3_r{ weight_case_3_r };
    size_t calc_weight_case_4{ weight_case_4 };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(sub_node_cnt_min <= size_max / 16);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(sub_node_cnt_max <= size_max / 16);

    bool case_2_possible{ sub_node_cnt_min * 2 + 1 <= cnt &&
                          cnt <= sub_node_cnt_max * 2 + 1 };
    bool case_3_possible{ sub_node_cnt_min * 3 + 2 <= cnt &&
                          cnt <= sub_node_cnt_max * 3 + 2 };
    bool case_4_possible{ sub_node_cnt_min * 4 + 3 <= cnt &&
                          cnt <= sub_node_cnt_max * 4 + 3 };

    if (!case_2_possible) { calc_weight_case_2 = 0; }

    if (!case_3_possible) {
        calc_weight_case_3_l = 0;
        calc_weight_case_3_r = 0;
    }

    if (!case_4_possible) { calc_weight_case_4 = 0; }

    if (calc_weight_case_2 == 0 && calc_weight_case_3_l == 0 &&
        calc_weight_case_3_r == 0 && calc_weight_case_4 == 0) {
        calc_weight_case_2   = case_2_possible;
        calc_weight_case_3_l = case_3_possible;
        calc_weight_case_3_r = case_3_possible;
        calc_weight_case_4   = case_4_possible;
    }

    size_t case_idx{ random::WeightedChoose(random_context,
                                            {
                                                calc_weight_case_2,
                                                calc_weight_case_3_l,
                                                calc_weight_case_3_r,
                                                calc_weight_case_4,
                                            }) };

    size_t branch_num;

    switch (case_idx) {
    case case_2_idx: branch_num = 2; break;
    case case_3_l_idx: branch_num = 3; break;
    case case_3_r_idx: branch_num = 3; break;
    case case_4_idx: branch_num = 4; break;
    default: ZETA_Core_DebugUtils_Diag_Unreachable();
    }

    std::vector<std::pair<size_t, size_t>> sub_node_cnt_ranges;
    sub_node_cnt_ranges.resize(branch_num,
                               { sub_node_cnt_min, sub_node_cnt_max });

    std::vector<size_t> sub_node_cnts{ random::GenRandomPartition(
        random_context, sub_node_cnt_ranges, cnt - branch_num + 1) };

    std::vector<Iterator> mids;
    mids.resize(branch_num - 1);

    mids[0] = beg + static_cast<Diff>(sub_node_cnts[0]);

    for (size_t i{ 1 }; i < branch_num - 1; ++i) {
        mids[i] = mids[i - 1] + static_cast<Diff>(sub_node_cnts[i] + 1);
    }

    std::vector<Node*> sub_nodes;
    sub_nodes.resize(branch_num);

    for (size_t i{ 0 }; i < branch_num; ++i) {
        sub_nodes[i] =
            (CompositeNodes<Node>)(random_context,
                                   i == 0 ? beg : std::next(mids[i - 1]),
                                   i == branch_num - 1 ? end : mids[i],
                                   black_height - 1, weight_case_2,
                                   weight_case_3_l, weight_case_3_r,
                                   weight_case_4);
    }

    Node* n_ll{ nullptr };
    Node* n_l{ nullptr };
    Node* n_lr{ nullptr };
    Node* n_root{ nullptr };
    Node* n_rl{ nullptr };
    Node* n_r{ nullptr };
    Node* n_rr{ nullptr };

    switch (case_idx) {
    case case_2_idx: {
        n_l    = sub_nodes[0];
        n_root = *mids[0];
        n_r    = sub_nodes[1];
        break;
    }

    case case_3_l_idx: {
        n_ll   = sub_nodes[0];
        n_l    = *mids[0];
        n_lr   = sub_nodes[1];
        n_root = *mids[1];
        n_r    = sub_nodes[2];
        break;
    }

    case case_3_r_idx: {
        n_l    = sub_nodes[0];
        n_root = *mids[0];
        n_rl   = sub_nodes[1];
        n_r    = *mids[1];
        n_rr   = sub_nodes[2];
        break;
    }

    case case_4_idx: {
        n_ll   = sub_nodes[0];
        n_l    = *mids[0];
        n_lr   = sub_nodes[1];
        n_root = *mids[1];
        n_rl   = sub_nodes[2];
        n_r    = *mids[2];
        n_rr   = sub_nodes[3];
        break;
    }

    default: ZETA_Core_DebugUtils_Diag_Unreachable();
    }

    core::rbtree::SetColor(n_root, core::rbtree::black);

    core::bin_tree::SetP(n_root, static_cast<Node*>(nullptr));

    core::bin_tree::SetL(n_root, n_l);

    if (n_l != nullptr) {
        core::bin_tree::SetP(n_l, n_root);

        if (case_idx == case_3_l_idx || case_idx == case_4_idx) {
            core::rbtree::SetColor(n_l, core::rbtree::red);

            core::bin_tree::SetL(n_l, n_ll);
            if (n_ll != nullptr) { core::bin_tree::SetP(n_ll, n_l); }

            core::bin_tree::SetR(n_l, n_lr);
            if (n_lr != nullptr) { core::bin_tree::SetP(n_lr, n_l); }
        }
    }

    core::bin_tree::SetR(n_root, n_r);

    if (n_r != nullptr) {
        core::bin_tree::SetP(n_r, n_root);

        if (case_idx == case_3_r_idx || case_idx == case_4_idx) {
            core::rbtree::SetColor(n_r, core::rbtree::red);

            core::bin_tree::SetL(n_r, n_rl);
            if (n_rl != nullptr) { core::bin_tree::SetP(n_rl, n_r); }

            core::bin_tree::SetR(n_r, n_rr);
            if (n_rr != nullptr) { core::bin_tree::SetP(n_rr, n_r); }
        }
    }

    return n_root;
}

}  // namespace zeta::core_test::rbtree_utils
