#pragma once

#include <zeta/core/integral.hpp>
#include <zeta/core/meta.hpp>

namespace zeta::core::random {

template <typename Engine>
struct EngineTraits;  // IWYU pragma: export

struct Tag {};

template <typename Engine>
concept IsEngine = requires(Engine& engine, Tag tag,
                            meta::TypeWrapper<Engine> engine_type_wrapper) {
    requires meta::IsNonQualType<Engine>;

    requires integral::IsUnsignedIntegralType<meta::GetTypeWrapperType<
        decltype(meta::RemoveReferenceFromType<Engine>::GetElemType(tag))>>;

    requires meta::IsSame<
        meta::RemoveConstVolatileReference<
            decltype(meta::RemoveReferenceFromType<Engine>::GetBitsCnt(tag))>,
        size_t>;

    requires integral::IsUnsignedIntegralType<
        meta::RemoveConstVolatileReference<decltype(engine.Fetch(tag))>>;

    requires 1 <= meta::RemoveReferenceFromType<Engine>::GetBitsCnt(tag);

    requires meta::RemoveReferenceFromType<Engine>::GetBitsCnt(tag) <=
                 integral::WidthOf<meta::RemoveConstVolatileReference<
                     decltype(engine.Fetch(tag))>>;
};

template <typename Engine>
concept IsEngineLike = IsEngine<meta::RemovePointer<Engine>> ||
                       IsEngine<meta::RemoveReferenceFromType<Engine>>;

template <IsEngine Engine>
constexpr meta::GetTypeWrapperType<
    decltype(meta::RemoveReferenceFromType<Engine>::GetElemType(Tag{}))>
    GetElemType();

template <IsEngine Engine>
constexpr size_t GetBitsCnt();

template <IsEngine Engine>
constexpr auto Fetch(Engine& engine);

template <IsEngine Engine, integral::IsUnsignedIntegralType UnsignedIntegral>
constexpr UnsignedIntegral GetRandomInt(Engine& engine,
                                        meta::TypeWrapper<UnsignedIntegral>);

template <IsEngine Engine, integral::IsIntegralType Integral>
constexpr Integral GenUniformRandomInt(Engine& engine, Integral min,
                                       Integral max);

template <IsEngine Engine, integral::IsUnsignedIntegralType Integral>
constexpr Integral GetUnbiasedRandomInt(Engine& engine, Integral min,
                                        Integral max);

}  // namespace zeta::core::random
