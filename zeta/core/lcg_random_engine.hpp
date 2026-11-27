#pragma once

#include <zeta/core/define.hpp>
#include <zeta/core/integral.hpp>
#include <zeta/core/integral_utils.ipp>
#include <zeta/core/random.hpp>

namespace zeta::core::lcg_random_engine {

template <integral::IsUnsignedIntegralType Integral_, Integral_ a_,
          Integral_ c_, Integral_ m_>
struct Engine {
    using Integral = Integral_;

    static constexpr Integral a{ a_ };
    static constexpr Integral c{ c_ };
    static constexpr Integral m{ m_ };

    Integral state;

    static constexpr meta::TypeWrapper<Integral> GetElemType(random::Tag);

    static constexpr size_t GetBitsCnt(random::Tag);

    constexpr Integral Fetch(this Engine& self, random::Tag);
};

using minstd_rand0 =
    Engine<integral::ubit32_t,
           integral_utils::FromString<integral::ubit32_t>("16807"),
           integral_utils::FromString<integral::ubit32_t>("0"),
           integral_utils::FromString<integral::ubit32_t>("0xffff'ffff")>;

using minstd_rand =
    Engine<integral::ubit32_t,
           integral_utils::FromString<integral::ubit32_t>("48271"),
           integral_utils::FromString<integral::ubit32_t>("0"),
           integral_utils::FromString<integral::ubit32_t>("0xffff'ffff")>;

using rand48 =
    Engine<integral::ubit64_t,
           integral_utils::FromString<integral::ubit64_t>("0x5deece66d"),
           integral_utils::FromString<integral::ubit64_t>("0xB"),
           integral_utils::FromString<integral::ubit64_t>(
               "0x1'0000'0000'0000")>;

}  // namespace zeta::core::lcg_random_engine
