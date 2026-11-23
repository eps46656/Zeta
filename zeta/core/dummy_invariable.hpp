#pragma once

#include <zeta/core/meta.hpp>

namespace zeta::core::dummy_invariable {

template <typename Type_, Type_ value_>
struct DummyInvariable {
    using Type = Type_;

    static constexpr Type value{ value_ };

    constexpr DummyInvariable() = default;

    constexpr DummyInvariable(DummyInvariable const&) = default;

    constexpr DummyInvariable(Type const& other_value);

    constexpr operator Type() const;

    constexpr DummyInvariable& operator=(DummyInvariable const&) = default;

    constexpr DummyInvariable& operator=(Type const& other_value);
};

}  // namespace zeta::core::dummy_invariable
