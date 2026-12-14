#pragma once

#include <zeta/core/basic_llist_node.hpp>
#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/debug_utils/lifecycle_sanity.ipp>
#include <zeta/core/llist.hpp>

ZETA_Core_ClangdPreambleBarrier;

#pragma push_macro("NodeTplParamList")
#define NodeTplParamList typename Link, bool l_color_en, bool r_color_en

#pragma push_macro("NodeTplArgList")
#define NodeTplArgList Link, l_color_en, r_color_en

namespace zeta::core {

namespace basic_llist_node::detail {

constexpr unsigned long long lifecycle_sanity_token_{ 0x2DA4B596CB2D8370 };

}

template <NodeTplParamList>
constexpr basic_llist_node::Node<NodeTplArgList>::Node()
#if ZETA_Core_DebugEnable
    : obj_hook{
          this,
          sizeof(*this),
          {
              ZETA_Core_DebugUtils_LifecycleSanity_ObjHook_DeclareMember(l),
              ZETA_Core_DebugUtils_LifecycleSanity_ObjHook_DeclareMember(r),
          },
          detail::lifecycle_sanity_token_,
      }
#endif
{
    if constexpr (l_color_en) {
        this->l.SetPtrColor(alignof(Node), this, this, 0);
    } else {
        this->l.SetPtr(alignof(Node), this, this);
    }

    if constexpr (r_color_en) {
        this->r.SetPtrColor(alignof(Node), this, this, 0);
    } else {
        this->r.SetPtr(alignof(Node), this, this);
    }
}

template <NodeTplParamList>
constexpr bool basic_llist_node::Node<NodeTplArgList>::IsConst(
    llist::Tag, meta::TypeWrapper<Node>) {
    return false;
}

template <NodeTplParamList>
constexpr bool basic_llist_node::Node<NodeTplArgList>::IsConst(
    llist::Tag, meta::TypeWrapper<Node const>) {
    return true;
}

template <NodeTplParamList>
constexpr basic_llist_node::Node<NodeTplArgList>*
basic_llist_node::Node<NodeTplArgList>::GetLPtr(this Node& self) {
    return static_cast<Node*>(self.l.GetPtr(alignof(Node), &self));
}

template <NodeTplParamList>
constexpr basic_llist_node::Node<NodeTplArgList>*
basic_llist_node::Node<NodeTplArgList>::GetRPtr(this Node& self) {
    return static_cast<Node*>(self.r.GetPtr(alignof(Node), &self));
}

template <NodeTplParamList>
constexpr basic_llist_node::Node<NodeTplArgList>*
basic_llist_node::Node<NodeTplArgList>::GetL(this Node& self, llist::Tag) {
    return self.GetLPtr();
}

template <NodeTplParamList>
constexpr basic_llist_node::Node<NodeTplArgList>*
basic_llist_node::Node<NodeTplArgList>::GetR(this Node& self, llist::Tag) {
    return self.GetRPtr();
}

template <NodeTplParamList>
constexpr basic_llist_node::Node<NodeTplArgList> const*
basic_llist_node::Node<NodeTplArgList>::GetLPtr(this Node const& self) {
    return const_cast<Node&>(self).GetLPtr();
}

template <NodeTplParamList>
constexpr basic_llist_node::Node<NodeTplArgList> const*
basic_llist_node::Node<NodeTplArgList>::GetRPtr(this Node const& self) {
    return const_cast<Node&>(self).GetRPtr();
}

template <NodeTplParamList>
constexpr basic_llist_node::Node<NodeTplArgList> const*
basic_llist_node::Node<NodeTplArgList>::GetL(this Node const& self,
                                             llist::Tag) {
    return self.GetLPtr();
}

template <NodeTplParamList>
constexpr basic_llist_node::Node<NodeTplArgList> const*
basic_llist_node::Node<NodeTplArgList>::GetR(this Node const& self,
                                             llist::Tag) {
    return self.GetRPtr();
}

template <NodeTplParamList>
constexpr unsigned basic_llist_node::Node<NodeTplArgList>::GetLColor(
    this Node const& self) {
    return self.l.GetColor(alignof(Node), &self);
}

template <NodeTplParamList>
constexpr unsigned basic_llist_node::Node<NodeTplArgList>::GetRColor(
    this Node const& self) {
    return self.r.GetColor(alignof(Node), &self);
}

template <NodeTplParamList>
constexpr void basic_llist_node::Node<NodeTplArgList>::SetLPtr(this Node& self,
                                                               Node* m) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(m != nullptr);

    self.l.SetPtr(alignof(Node), &self, m);
}

template <NodeTplParamList>
constexpr void basic_llist_node::Node<NodeTplArgList>::SetRPtr(this Node& self,
                                                               Node* m) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(m != nullptr);

    self.r.SetPtr(alignof(Node), &self, m);
}

template <NodeTplParamList>
constexpr void basic_llist_node::Node<NodeTplArgList>::SetL(this Node& self,
                                                            llist::Tag,
                                                            Node* m) {
    self.SetLPtr(m);
}

template <NodeTplParamList>
constexpr void basic_llist_node::Node<NodeTplArgList>::SetR(this Node& self,
                                                            llist::Tag,
                                                            Node* m) {
    self.SetRPtr(m);
}

template <NodeTplParamList>
constexpr void basic_llist_node::Node<NodeTplArgList>::SetLColor(
    this Node& self, llist::Tag, unsigned color) {
    self.l.SetColor(alignof(Node), &self, color);
}

template <NodeTplParamList>
constexpr void basic_llist_node::Node<NodeTplArgList>::SetRColor(
    this Node& self, llist::Tag, unsigned color) {
    self.r.SetColor(alignof(Node), &self, color);
}

}  // namespace zeta::core

#pragma pop_macro("NodeTplArgList")
#pragma pop_macro("NodeTplParamList")
