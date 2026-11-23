#pragma once

#include <zeta/core/integral.hpp>
#include <zeta/core/meta.hpp>
#include <zeta/core/type_identity.hpp>

namespace zeta::core::comparison {

struct Tag {};

struct Bits {
    using Value = unsigned;

    static constexpr Value less{ 0b001 };
    static constexpr Value equal{ 0b010 };
    static constexpr Value greater{ 0b100 };
};

struct OpTags {
    using Order = meta::ValueWrapper<Bits::Value, 0>;

    using Equal = meta::ValueWrapper<Bits::Value, Bits::equal>;

    using NotEqual =
        meta::ValueWrapper<Bits::Value, Bits::less | Bits::greater>;

    using Less = meta::ValueWrapper<Bits::Value, Bits::less>;

    using LessEqual = meta::ValueWrapper<Bits::Value, Bits::less | Bits::equal>;

    using Greater = meta::ValueWrapper<Bits::Value, Bits::greater>;

    using GreaterEqual =
        meta::ValueWrapper<Bits::Value, Bits::greater | Bits::equal>;
};

template <typename T>
concept IsOpTag = meta::IsAnySame<T,                    //
                                  OpTags::Order,        //
                                  OpTags::Equal,        //
                                  OpTags::NotEqual,     //
                                  OpTags::Less,         //
                                  OpTags::LessEqual,    //
                                  OpTags::Greater,      //
                                  OpTags::GreaterEqual  //
                                  >;

enum struct Ordering : unsigned char {
    Less    = Bits::less,
    Equal   = Bits::equal,
    Greater = Bits::greater,
};

template <IsOpTag OpTag>
constexpr auto DecayOrdering(OpTag, Ordering ordering);

constexpr auto RevereOrderingSide(Ordering ordering);

template <typename Comparator, typename A, typename B>
concept IsComparator =
    requires(Comparator const& cmptr, Tag tag, A const& a, B const& b) {
        requires meta::IsNonQualType<Comparator>;

        requires meta::IsNonConstNonReferenceType<A>;

        requires meta::IsNonConstNonReferenceType<B>;

        requires meta::IsAnySame<
            meta::RemoveConstVolatileReference<decltype(cmptr.Compare(
                tag, OpTags::Order{}, a, b))>,
            void, Ordering>;

        requires meta::IsAnySame<
            meta::RemoveConstVolatileReference<decltype(cmptr.Compare(
                tag, OpTags::Equal{}, a, b))>,
            void, bool>;

        requires meta::IsAnySame<
            meta::RemoveConstVolatileReference<decltype(cmptr.Compare(
                tag, OpTags::NotEqual{}, a, b))>,
            void, bool>;

        requires meta::IsAnySame<
            meta::RemoveConstVolatileReference<decltype(cmptr.Compare(
                tag, OpTags::Less{}, a, b))>,
            void, bool>;

        requires meta::IsAnySame<
            meta::RemoveConstVolatileReference<decltype(cmptr.Compare(
                tag, OpTags::LessEqual{}, a, b))>,
            void, bool>;

        requires meta::IsAnySame<
            meta::RemoveConstVolatileReference<decltype(cmptr.Compare(
                tag, OpTags::Greater{}, a, b))>,
            void, bool>;

        requires meta::IsAnySame<
            meta::RemoveConstVolatileReference<decltype(cmptr.Compare(
                tag, OpTags::GreaterEqual{}, a, b))>,
            void, bool>;
    };

template <typename Comparator, typename A, typename B>
concept IsComparatorForm = IsComparator<meta::RemoveQual<Comparator>, A, B>;

template <typename Comparator, typename A, typename B>
concept IsComparatorQual =
    meta::IsQualType<Comparator> && IsComparatorForm<Comparator, A, B>;

template <typename Comparator, typename A, typename B>
concept IsComparatorLike =
    IsComparatorForm<meta::RemovePointer<Comparator>, A, B>;

template <typename Comparator, IsOpTag OpTag, typename A, typename B>
constexpr auto Compare(Comparator const& cmptr, OpTag, A const& a, B const& b)
    requires IsComparator<Comparator, A, B>;

template <typename A, typename B>
struct NativeOperatorComparatorAdapter {
    static constexpr Ordering Compare(Tag, OpTags::Order, A const& a,
                                      B const& b);

    static constexpr bool Compare(Tag, OpTags::Equal, A const& a, B const& b);

    static constexpr bool Compare(Tag, OpTags::NotEqual, A const& a,
                                  B const& b);

    static constexpr bool Compare(Tag, OpTags::Less, A const& a, B const& b);

    static constexpr bool Compare(Tag, OpTags::LessEqual, A const& a,
                                  B const& b);

    static constexpr bool Compare(Tag, OpTags::Greater, A const& a, B const& b);

    static constexpr bool Compare(Tag, OpTags::GreaterEqual, A const& a,
                                  B const& b);
};

struct EmptyComparator {
    template <IsOpTag OpTag, typename A, typename B>
    static constexpr auto Compare(OpTag, A const&, B const&);
};

using ArchetypeComparator = EmptyComparator;

struct VTable {
    type_identity::TypeHashCode cmptr_type_hash_code;

    type_identity::TypeHashCode elem_type_hash_code_a;
    type_identity::TypeHashCode elem_type_hash_code_b;

    Ordering (*order)(void const* cmptr, void const* a, void const* b);
    bool (*equal)(void const* cmptr, void const* a, void const* b);
    bool (*not_equal)(void const* cmptr, void const* a, void const* b);
    bool (*less)(void const* cmptr, void const* a, void const* b);
    bool (*less_equal)(void const* cmptr, void const* a, void const* b);
    bool (*greater)(void const* cmptr, void const* a, void const* b);
    bool (*greater_equal)(void const* cmptr, void const* a, void const* b);
};

template <typename Comparator, typename A, typename B>
constexpr VTable const& GetVTable()
    requires IsComparator<Comparator, A, B>;

template <typename A, typename B>
struct BasicComparator;

template <typename A, typename B>
    requires(integral::IsIntegralType<A> || meta::IsPointerType<A> ||
             meta::IsArrayType<A>) &&
            (integral::IsIntegralType<B> || meta::IsPointerType<B> ||
             meta::IsArrayType<B>)
struct BasicComparator<A, B> : public NativeOperatorComparatorAdapter<A, B> {};

template <typename CompareType, typename A, typename B>
constexpr auto BasicCompare(CompareType, A const& a, B const& y);

template <typename A, typename B>
struct EnableNativeOperatorByBasicComparison {
    static constexpr bool equal_enable{ false };
    static constexpr bool not_equal_enable{ false };
    static constexpr bool less_enable{ false };
    static constexpr bool less_equal_enable{ false };
    static constexpr bool greater_enable{ false };
    static constexpr bool greater_equal_enable{ false };
};

struct UniversalBasicComparator {
    template <IsOpTag OpTag, typename A, typename B>
    static constexpr auto Compare(Tag, OpTag, A const& a, B const& b);
};

template <typename CompareType, typename A, typename B>
constexpr auto TypeErasedBasicCompare(CompareType, void const* a,
                                      void const* b);

template <IsOpTag OpTag, typename A, typename B>
struct CppStdBasicComparator {
    constexpr decltype(auto) operator()(A const& a, B const& b) const;
};

}  // namespace zeta::core::comparison

template <typename A, typename B>
constexpr bool operator==(A const& a, B const& b)
    requires zeta::core::comparison::EnableNativeOperatorByBasicComparison<
        zeta::core::meta::RemoveConstVolatileReference<A>,
        zeta::core::meta::RemoveConstVolatileReference<B>>::equal_enable;

template <typename A, typename B>
constexpr bool operator!=(A const& a, B const& b)
    requires zeta::core::comparison::EnableNativeOperatorByBasicComparison<
        zeta::core::meta::RemoveConstVolatileReference<A>,
        zeta::core::meta::RemoveConstVolatileReference<B>>::not_equal_enable;

template <typename A, typename B>
constexpr bool operator<(A const& a, B const& b)
    requires zeta::core::comparison::EnableNativeOperatorByBasicComparison<
        zeta::core::meta::RemoveConstVolatileReference<A>,
        zeta::core::meta::RemoveConstVolatileReference<B>>::less_enable;

template <typename A, typename B>
constexpr bool operator<=(A const& a, B const& b)
    requires zeta::core::comparison::EnableNativeOperatorByBasicComparison<
        zeta::core::meta::RemoveConstVolatileReference<A>,
        zeta::core::meta::RemoveConstVolatileReference<B>>::less_equal_enable;

template <typename A, typename B>
constexpr bool operator>(A const& a, B const& b)
    requires zeta::core::comparison::EnableNativeOperatorByBasicComparison<
        zeta::core::meta::RemoveConstVolatileReference<A>,
        zeta::core::meta::RemoveConstVolatileReference<B>>::greater_enable;

template <typename A, typename B>
constexpr bool operator>=(A const& a, B const& b)
    requires zeta::core::comparison::EnableNativeOperatorByBasicComparison<
        zeta::core::meta::RemoveConstVolatileReference<A>,
        zeta::core::meta::RemoveConstVolatileReference<B>>::greater_equal_enable
;
