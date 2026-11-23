#pragma once

#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/define.hpp>
#include <zeta/core/llist.hpp>

namespace zeta::core {

template <llist::IsNode Node>
constexpr bool llist::IsConst() {
    return Node::IsConst(Tag{}, meta::TypeWrapper<Node>{});
}

template <llist::IsNode Node>
constexpr Node* llist::GetL(Node* n) {
    return n->GetL(Tag{});
}

template <llist::IsNode Node>
constexpr Node* llist::GetR(Node* n) {
    return n->GetR(Tag{});
}

template <llist::IsNode Node>
constexpr void llist::SetL(Node* n, Node* m) {
    static_assert(!(IsConst<Node>)());
    n->SetL(Tag{}, m);
}

template <llist::IsNode Node>
constexpr void llist::SetR(Node* n, Node* m) {
    static_assert(!(IsConst<Node>)());
    n->SetR(Tag{}, m);
}

template <llist::IsNode Node>
constexpr size_t llist::Count(Node* n) {
    if (n == nullptr) { return 0; }

    size_t ret{ 1 };

    for (Node* m{ n }; (m = (GetR)(n)) != n;) { ++ret; }

    return ret;
}

template <llist::IsNode Node>
constexpr void llist::InsertL(Node* n, Node* m) {
    static_assert(!(IsConst<Node>)());

    ZETA_Core_DebugUtils_Diag_PromiseAssert(n != nullptr);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(m != nullptr);

    ZETA_Core_DebugUtils_Diag_PromiseAssert((GetL)(m) == m);
    ZETA_Core_DebugUtils_Diag_PromiseAssert((GetR)(m) == m);

    Node* nl{ (GetL)(n) };
    Node* nr{ n };

    (SetR)(nl, m);
    (SetL)(m, nl);

    (SetR)(m, nr);
    (SetL)(nr, m);
}

template <llist::IsNode Node>
constexpr void llist::InsertR(Node* n, Node* m) {
    static_assert(!(IsConst<Node>)());

    ZETA_Core_DebugUtils_Diag_PromiseAssert(n != nullptr);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(m != nullptr);

    ZETA_Core_DebugUtils_Diag_PromiseAssert((GetL)(m) == m);
    ZETA_Core_DebugUtils_Diag_PromiseAssert((GetR)(m) == m);

    Node* nl{ n };
    Node* nr{ (GetR)(n) };

    (SetR)(nl, m);
    (SetL)(m, nl);

    (SetR)(m, nr);
    (SetL)(nr, m);
}

template <llist::IsNode Node>
constexpr void llist::Extract(Node* n) {
    static_assert(!(IsConst<Node>)());

    ZETA_Core_DebugUtils_Diag_PromiseAssert(n != nullptr);

    Node* nl{ (GetL)(n) };
    Node* nr{ (GetR)(n) };

    (SetR)(nl, nr);
    (SetL)(nr, nl);

    (SetR)(n, n);
    (SetL)(n, n);
}

template <llist::IsNode Node>
constexpr void llist::InsertSegL(Node* n, Node* m_beg, Node* m_end) {
    static_assert(!(IsConst<Node>)());

    ZETA_Core_DebugUtils_Diag_PromiseAssert(n != nullptr);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(m_beg != nullptr);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(m_end != nullptr);

    Node* nl{ (GetL)(n) };
    Node* nr{ n };

    Node* m_beg_l{ (GetL)(m_beg) };
    Node* m_end_r{ (GetR)(m_end) };

    (SetR)(m_beg_l, m_end_r);
    (SetL)(m_end_r, m_beg_l);

    (SetR)(nl, m_beg);
    (SetL)(m_beg, nl);

    (SetR)(m_end, nr);
    (SetL)(nr, m_end);
}

template <llist::IsNode Node>
constexpr void llist::InsertSegR(Node* n, Node* m_beg, Node* m_end) {
    static_assert(!(IsConst<Node>)());

    ZETA_Core_DebugUtils_Diag_PromiseAssert(n != nullptr);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(m_beg != nullptr);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(m_end != nullptr);

    Node* nl{ n };
    Node* nr{ (GetR)(n) };

    Node* m_beg_l{ (GetL)(m_beg) };
    Node* m_end_r{ (GetR)(m_end) };

    (SetR)(m_beg_l, m_end_r);
    (SetL)(m_end_r, m_beg_l);

    (SetR)(nl, m_beg);
    (SetL)(m_beg, nl);

    (SetR)(m_end, nr);
    (SetL)(nr, m_end);
}

template <llist::IsNode Node>
constexpr void llist::ExtractSeg(Node* n_beg, Node* n_end) {
    static_assert(!(IsConst<Node>)());

    ZETA_Core_DebugUtils_Diag_PromiseAssert(n_beg != nullptr);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(n_end != nullptr);

    Node* nl{ (GetL)(n_beg) };
    Node* nr{ (GetR)(n_end) };

    (SetR)(nl, nr);
    (SetL)(nr, nl);

    (SetR)(n_end, n_beg);
    (SetL)(n_beg, n_end);
}

}  // namespace zeta::core
