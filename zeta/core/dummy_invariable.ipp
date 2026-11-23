#pragma once

#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/dummy_invariable.hpp>

namespace zeta::core {

template <typename Type, Type value>
constexpr dummy_invariable::DummyInvariable<Type, value>::DummyInvariable(
    Type const& other_value) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(value == other_value);
}

template <typename Type, Type value>
constexpr dummy_invariable::DummyInvariable<Type, value>::operator Type()
    const {
    return value;
}

template <typename Type, Type value>
constexpr dummy_invariable::DummyInvariable<Type, value>&
dummy_invariable::DummyInvariable<Type, value>::operator=(
    Type const& other_value) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(value == other_value);
    return *this;
}

}  // namespace zeta::core
