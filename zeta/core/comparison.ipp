#pragma once

#include <zeta/core/comparison.hpp>
#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/define.hpp>
#include <zeta/core/integral.hpp>
#include <zeta/core/meta.hpp>

namespace zeta::core {

template <comparison::IsOpTag OpTag>
constexpr auto comparison::DecayOrdering(OpTag, Ordering ordering) {
    if constexpr (meta::IsSame<OpTag, OpTags::Order>) {
        return ordering;
    } else {
        return (meta::GetValueWrapperValue<OpTag> &
                meta::EnumToUnderlying(ordering)) != 0;
    }
}

constexpr auto comparison::RevereOrderingSide(Ordering ordering) {
    switch (ordering) {
    case Ordering::Less: return Ordering::Greater;
    case Ordering::Equal: return Ordering::Equal;
    case Ordering::Greater: return Ordering::Less;
    default: ZETA_Core_DebugUtils_Diag_Unreachable();
    }
}

template <typename Comparator, comparison::IsOpTag OpTag, typename A,
          typename B>
constexpr auto comparison::Compare(Comparator const& cmptr, OpTag, A const& a,
                                   B const& b)
    requires IsComparator<Comparator, A, B>
{
    return cmptr.Compare(Tag{}, OpTag{}, a, b);
}

template <typename A, typename B>
constexpr comparison::Ordering
comparison::NativeOperatorComparatorAdapter<A, B>::Compare(Tag, OpTags::Order,
                                                           A const& a,
                                                           B const& b) {
    return static_cast<Ordering>(
        (a < b ? Bits::less : (Bits::equal | Bits::greater)) &
        (a > b ? Bits::greater : (Bits::equal | Bits::less)));
}

template <typename A, typename B>
constexpr bool comparison::NativeOperatorComparatorAdapter<A, B>::Compare(
    Tag, OpTags::Equal, A const& a, B const& b) {
    return a == b;
}

template <typename A, typename B>
constexpr bool comparison::NativeOperatorComparatorAdapter<A, B>::Compare(
    Tag, OpTags::NotEqual, A const& a, B const& b) {
    return a != b;
}

template <typename A, typename B>
constexpr bool comparison::NativeOperatorComparatorAdapter<A, B>::Compare(
    Tag, OpTags::Less, A const& a, B const& b) {
    return a < b;
}

template <typename A, typename B>
constexpr bool comparison::NativeOperatorComparatorAdapter<A, B>::Compare(
    Tag, OpTags::LessEqual, A const& a, B const& b) {
    return a <= b;
}

template <typename A, typename B>
constexpr bool comparison::NativeOperatorComparatorAdapter<A, B>::Compare(
    Tag, OpTags::Greater, A const& a, B const& b) {
    return a > b;
}

template <typename A, typename B>
constexpr bool comparison::NativeOperatorComparatorAdapter<A, B>::Compare(
    Tag, OpTags::GreaterEqual, A const& a, B const& b) {
    return a >= b;
}

template <comparison::IsOpTag OpTag, typename A, typename B>
constexpr auto comparison::EmptyComparator::Compare(OpTag, A const&, B const&) {
    if constexpr (meta::IsSame<OpTag, OpTags::Order>) {
        return Ordering::Equal;
    } else {
        return (meta::GetValueWrapperValue<OpTag> & Bits::equal) != 0;
    }
}

namespace comparison::detail {

template <typename CompareType, typename A, typename B>
constexpr VTable BuildVTable_() {
    VTable vtable;

    vtable.cmptr_type_hash_code = type_identity::type_hash_code<CompareType>;

    vtable.elem_type_hash_code_a = type_identity::type_hash_code<A>;
    vtable.elem_type_hash_code_b = type_identity::type_hash_code<B>;

#pragma push_macro("F")
#define F(op_func_name, op_tag_name)                                           \
    if constexpr (meta::IsSame<decltype((Compare)(OpTags::op_tag_name{}, A{},  \
                                                  B{})),                       \
                               void>) {                                        \
        vtable.op_func_name = nullptr;                                         \
    } else {                                                                   \
        vtable.op_func_name = [](void const* cmptr, void const* a,             \
                                 void const* b) {                              \
            return (Compare)(*static_cast<CompareType const*>(cmptr),          \
                             OpTags::op_tag_name{}, *static_cast<A const*>(a), \
                             *static_cast<B const*>(b));                       \
        };                                                                     \
    }                                                                          \
    static_assert(true)

    F(order, Order);
    F(equal, Equal);
    F(not_equal, NotEqual);
    F(less, Less);
    F(less_equal, LessEqual);
    F(greater, Greater);
    F(greater_equal, GreaterEqual);

#pragma pop_macro("F")

    return vtable;
}

template <typename CompareType, typename A, typename B>
inline constexpr VTable vtable_{ (BuildVTable_<CompareType, A, B>)() };

}  // namespace comparison::detail

template <typename Comparator, typename A, typename B>
constexpr comparison::VTable const& comparison::GetVTable()
    requires IsComparator<Comparator, A, B>
{
    return detail::vtable_<Comparator, A, B>;
}

template <typename OpTag, typename A, typename B>
constexpr auto comparison::BasicCompare(OpTag, A const& a, B const& b) {
    return (Compare)(BasicComparator<A, B>{}, OpTag{}, a, b);
}

template <comparison::IsOpTag OpTag, typename A, typename B>
constexpr auto comparison::UniversalBasicComparator::Compare(Tag, OpTag,
                                                             A const& a,
                                                             B const& b) {
    return (BasicCompare)(OpTag{}, a, b);
}

template <typename CompareType, typename A, typename B>
constexpr auto comparison::TypeErasedBasicCompare(CompareType, void const* a,
                                                  void const* b) {
    return (BasicCompare)(CompareType{}, *static_cast<A const*>(a),
                          *static_cast<B const*>(b));
}

template <comparison::IsOpTag Op, typename A, typename B>
constexpr decltype(auto)
comparison::CppStdBasicComparator<Op, A, B>::operator()(A const& a,
                                                        B const& b) const {
    return (BasicCompare)(Op{}, a, b);
}

}  // namespace zeta::core

template <typename A, typename B>
constexpr bool operator==(A const& a, B const& b)
    requires zeta::core::comparison::EnableNativeOperatorByBasicComparison<
        zeta::core::meta::RemoveConstVolatileReference<A>,
        zeta::core::meta::RemoveConstVolatileReference<B>>::enable_equal
{
    return zeta::core::comparison::BasicCompare(
        zeta::core::comparison::OpTags::Equal{}, a, b);
}

template <typename A, typename B>
constexpr bool operator!=(A const& a, B const& b)
    requires zeta::core::comparison::EnableNativeOperatorByBasicComparison<
        zeta::core::meta::RemoveConstVolatileReference<A>,
        zeta::core::meta::RemoveConstVolatileReference<B>>::enable_not_equal
{
    return zeta::core::comparison::BasicCompare(
        zeta::core::comparison::OpTags::NotEqual{}, a, b);
}

template <typename A, typename B>
constexpr bool operator<(A const& a, B const& b)
    requires zeta::core::comparison::EnableNativeOperatorByBasicComparison<
        zeta::core::meta::RemoveConstVolatileReference<A>,
        zeta::core::meta::RemoveConstVolatileReference<B>>::enable_less
{
    return zeta::core::comparison::BasicCompare(
        zeta::core::comparison::OpTags::Less{}, a, b);
}

template <typename A, typename B>
constexpr bool operator<=(A const& a, B const& b)
    requires zeta::core::comparison::EnableNativeOperatorByBasicComparison<
        zeta::core::meta::RemoveConstVolatileReference<A>,
        zeta::core::meta::RemoveConstVolatileReference<B>>::enable_less_equal
{
    return zeta::core::comparison::BasicCompare(
        zeta::core::comparison::OpTags::LessEqual{}, a, b);
}

template <typename A, typename B>
constexpr bool operator>(A const& a, B const& b)
    requires zeta::core::comparison::EnableNativeOperatorByBasicComparison<
        zeta::core::meta::RemoveConstVolatileReference<A>,
        zeta::core::meta::RemoveConstVolatileReference<B>>::enable_greater
{
    return zeta::core::comparison::BasicCompare(
        zeta::core::comparison::OpTags::Greater{}, a, b);
}

template <typename A, typename B>
constexpr bool operator>=(A const& a, B const& b)
    requires zeta::core::comparison::EnableNativeOperatorByBasicComparison<
        zeta::core::meta::RemoveConstVolatileReference<A>,
        zeta::core::meta::RemoveConstVolatileReference<B>>::enable_greater_equal
{
    return zeta::core::comparison::BasicCompare(
        zeta::core::comparison::OpTags::GreaterEqual{}, a, b);
}
