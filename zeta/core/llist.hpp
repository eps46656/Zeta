#pragma once

#include <zeta/core/meta.hpp>

namespace zeta::core::llist {

struct Tag {};

template <typename Node>
concept IsNode = requires(Node* n, Tag tag) {
    requires meta::IsObjectType<Node>;

    requires meta::IsSame<
        meta::RemoveConstVolatileReference<decltype(Node::IsConst(
            tag, meta::TypeWrapper<Node>{}))>,
        bool>;

    requires meta::IsSame<
        meta::RemoveConstVolatileReference<decltype(n->GetL(tag))>, Node*>;

    requires meta::IsSame<
        meta::RemoveConstVolatileReference<decltype(n->GetR(tag))>, Node*>;

    requires meta::Implies(
        !Node::IsConst(tag, meta::TypeWrapper<Node>{}),
        requires { n->SetL(tag, n); });

    requires meta::Implies(
        !Node::IsConst(tag, meta::TypeWrapper<Node>{}),
        requires { n->SetR(tag, n); });
};

template <IsNode Node>
constexpr bool IsConst();

template <IsNode Node>
constexpr Node* GetL(Node* n);

template <IsNode Node>
constexpr Node* GetR(Node* n);

template <IsNode Node>
constexpr void SetL(Node* n, Node* m);

template <IsNode Node>
constexpr void SetR(Node* n, Node* m);

template <IsNode Node>
constexpr size_t Count(Node* n);

template <IsNode Node>
constexpr void InsertL(Node* n, Node* m);

template <IsNode Node>
constexpr void InsertR(Node* n, Node* m);

template <IsNode Node>
constexpr void Extract(Node* n);

template <IsNode Node>
constexpr void InsertSegL(Node* n, Node* m_beg, Node* m_end);

template <IsNode Node>
constexpr void InsertSegR(Node* n, Node* m_beg, Node* m_end);

template <IsNode Node>
constexpr void ExtractSeg(Node* n_beg, Node* n_end);

}  // namespace zeta::core::llist
