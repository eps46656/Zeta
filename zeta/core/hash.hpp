#pragma once

#include <zeta/core/integral.hpp>
#include <zeta/core/meta.hpp>
#include <zeta/core/type_identity.hpp>

namespace zeta::core::hash {

struct Tag {};

template <typename Hasher, typename Value>
concept IsHasher = requires(Hasher const& hasher, Tag tag, Value const& value,
                            unsigned long long salt) {
    requires meta::IsNonQualType<Hasher>;

    requires meta::IsNonConstNonReferenceType<Value>;

    requires meta::IsSame<meta::RemoveConstVolatileReference<
                              decltype(hasher.Hash(tag, value, salt))>,
                          unsigned long long>;
};

template <typename Hasher, typename Value>
concept IsHasherForm = IsHasher<meta::RemoveQual<Hasher>, Value>;

template <typename Hasher, typename Value>
concept IsHasherQual = meta::IsQualType<Hasher> && IsHasherForm<Hasher, Value>;

template <typename HasherLike, typename Value>
concept IsHasherLike = IsHasherForm<meta::RemovePointer<HasherLike>, Value>;

template <typename Hasher, typename Value>
constexpr unsigned long long Hash(Hasher const& hasher, Value const& value,
                                  unsigned long long salt)
    requires IsHasher<Hasher, Value>;

struct EmptyHasher {
    template <meta::IsNonReferenceType Value>
    static constexpr unsigned long long Hash(Tag, Value const&,
                                             unsigned long long);
};

using ArchetypeHasher = EmptyHasher;

struct VTable {
    type_identity::TypeHashCode cmptr_type_hash_code;

    type_identity::TypeHashCode value_type_hash_code;

    unsigned long long (*hash)(void const* hasher, void const* value,
                               unsigned long long salt);
};

template <typename Hasher, typename Value>
constexpr VTable const& GetVTable()
    requires IsHasher<Hasher, Value>;

template <typename Value>
struct BasicHasher {};

template <integral::IsIntegralType Integral>
struct BasicHasher<Integral> {
    static constexpr unsigned long long Hash(Tag, Integral integral,
                                             unsigned long long salt);
};

template <meta::IsPointerType Pointer>
struct BasicHasher<Pointer> {
    static constexpr unsigned long long Hash(Tag, void* const pointer,
                                             unsigned long long salt);
};

template <meta::IsNonReferenceType Value>
unsigned long long BasicHash(Value const& value, unsigned long long salt);

struct UniversalBasicHasher {
    template <meta::IsNonReferenceType Value>
    static constexpr unsigned long long Hash(Tag, Value const& value,
                                             unsigned long long salt);
};

template <meta::IsNonReferenceType Value>
unsigned long long TypeErasedBasicHash(void const* value,
                                       unsigned long long salt);

template <meta::IsNonReferenceType Value>
struct CppStdBasicHash {
    size_t operator()(Value const& value) const;
};

}  // namespace zeta::core::hash
