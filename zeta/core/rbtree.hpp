#pragma once

#include <zeta/core/bin_tree.hpp>
#include <zeta/core/debug_utils/mem_recording.hpp>
#include <zeta/core/define.hpp>
#include <zeta/core/integral.hpp>

namespace zeta::core::rbtree {

constexpr unsigned black{ 1 };
constexpr unsigned red{ 2 };

constexpr size_t max_height{ integral::WidthOf<size_t> * 2 };

struct Tag {};

template <typename Node>
concept IsNode = requires(Node* n, Tag tag, unsigned color) {
    requires bin_tree::IsNode<Node>;

    requires meta::IsSame<
        meta::RemoveConstVolatileReference<decltype(n->GetColor(tag))>,
        unsigned>;

    requires meta::Implies(
        !bin_tree::IsConst<Node>(), requires { n->SetColor(tag, color); });
};

template <IsNode Node>
constexpr unsigned GetColor(Node* n);

template <IsNode Node>
constexpr void SetColor(Node* n, unsigned color);

template <IsNode Node, bin_tree::Direction dir>
constexpr Node* Insert(Node* pos, meta::ValueWrapper<bin_tree::Direction, dir>,
                       Node* n)
    requires(dir == bin_tree::Direction::L || dir == bin_tree::Direction::R);

template <IsNode Node>
constexpr Node* InsertL(Node* pos, Node* n);

template <IsNode Node>
constexpr Node* InsertR(Node* pos, Node* n);

template <IsNode Node>
constexpr Node* Insert(Node* pos_l, Node* pos_r, Node* n);

template <IsNode Node>
constexpr Node* Extract(Node* pos);

template <IsNode Node>
constexpr void SanityCheck(debug_utils::mem_recording::MemRecorder& dst_mr,
                           Node* root);

}  // namespace zeta::core::rbtree
