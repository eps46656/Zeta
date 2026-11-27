#pragma once

#include <zeta/core/define.hpp>
#include <zeta/core/integral.hpp>
#include <zeta/core/lcg_random_engine.hpp>
#include <zeta/core/utils.ipp>

#pragma push_macro("EngineTplParamList")
#define EngineTplParamList                                             \
    integral::IsUnsignedIntegralType Integral, Integral a, Integral c, \
        Integral m

#pragma push_macro("EngineTplArgList")
#define EngineTplArgList Integral, a, c, m

namespace zeta::core {

template <EngineTplParamList>
constexpr meta::TypeWrapper<Integral>
lcg_random_engine::Engine<EngineTplArgList>::GetElemType(random::Tag) {
    return {};
}

template <EngineTplParamList>
constexpr size_t lcg_random_engine::Engine<EngineTplArgList>::GetBitsCnt(
    random::Tag) {
    return integral::WidthOf<Integral>;
}

template <EngineTplParamList>
constexpr Integral lcg_random_engine::Engine<EngineTplArgList>::Fetch(
    this Engine& self, random::Tag) {
    if constexpr (m == 0) {
        self.state = a * self.state + c;
    } else {
        self.state = (a * self.state + c) % m;
    }

    return utils::SimpleUnsignedIntegralHash<Integral>(self.state, 0);
}

#pragma push_macro("EngineTplArgList")
#pragma push_macro("EngineTplParamList")

}  // namespace zeta::core
