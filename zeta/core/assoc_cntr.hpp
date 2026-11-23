#pragma once

#include <zeta/core/comparison.ipp>
#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/function_ref.hpp>
#include <zeta/core/integral.hpp>
#include <zeta/core/lin_seq_endpoint.hpp>
#include <zeta/core/poly_seq_endpoint.hpp>
#include <zeta/core/quad_cap_sys.ipp>
#include <zeta/core/resolving.hpp>
#include <zeta/core/resolving.ipp>
#include <zeta/core/seq_endpoint.hpp>
#include <zeta/core/seq_endpoint.ipp>
#include <zeta/core/type_identity.hpp>
#include <zeta/core/utils.hpp>

namespace zeta::core::assoc_cntr {

constexpr size_t max_max_elem_cnt{ integral::RangeMaxOf<size_t> / 2 };

namespace capability {

// clang-format off

// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define ZETA_Core_AssocCntr_CapabilityWithoutAlwaysNever_XMacro(func, sep)     \
    func(GetElemCnt, 2, true) sep                                              \
    func(GetMaxElemCnt, 3, true) sep                                           \
                                                                               \
    func(GetLBCursor, 4, true) sep                                             \
    func(GetRBCursor, 5, true) sep                                             \
                                                                               \
    func(PeekL, 6, true) sep                                                   \
    func(PeekR, 7, true) sep                                                   \
                                                                               \
    func(Derefer, 8, true) sep                                                 \
                                                                               \
    func(Find, 9, true) sep                                                    \
                                                                               \
    func(Write, 10, false) sep                                                 \
                                                                               \
    func(Insert, 11, false) sep                                                \
                                                                               \
    func(PopL, 12, false) sep                                                  \
    func(PopR, 13, false) sep                                                  \
    func(Erase, 14, false) sep                                                 \
    func(EraseAll, 15, false) sep                                              \
                                                                               \
    func(CopyCursor, 16, true) sep                                             \
                                                                               \
    func(AreEqualCursor, 17, true) sep                                         \
    func(CompareCursor, 18, true) sep                                          \
    func(GetCursorDist, 19, true) sep                                          \
    func(GetCursorIdx, 20, true) sep                                           \
                                                                               \
    func(CursorStepL, 21, true) sep                                            \
    func(CursorStepR, 22, true) sep                                            \
                                                                               \
    func(CursorAdvanceL, 23, true) sep                                         \
    func(CursorAdvanceR, 24, true)


// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define ZETA_Core_AssocCntr_Capability_XMacro(func, sep)                       \
    func(Always, 0, false) sep                                                 \
    func(Never, 1, false) sep                                                  \
    ZETA_Core_AssocCntr_CapabilityWithoutAlwaysNever_XMacro(func, sep)

// clang-format on

enum struct Kind : unsigned char {
#pragma push_macro("F")

// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define F(name, num, is_const) name = num,

    ZETA_Core_AssocCntr_Capability_XMacro(F, )

#pragma pop_macro("F")
};

using Flag = unsigned;

// NOLINTNEXTLINE(cppcoreguidelines-avoid-const-or-ref-data-members)
struct FlagBuilder {
#pragma push_macro("F")

// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define F(name, num, is_const) bool const name;

    // NOLINTNEXTLINE(cppcoreguidelines-avoid-const-or-ref-data-members)
    ZETA_Core_AssocCntr_CapabilityWithoutAlwaysNever_XMacro(F, );

#pragma pop_macro("F")

    constexpr Flag operator()() const {
#pragma push_macro("F")

// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define F(name, num, is_const) \
    (static_cast<Flag>(this->name) << meta::EnumToUnderlying(Kind::name))

        return (static_cast<Flag>(1) << meta::EnumToUnderlying(Kind::Always)) |
               ZETA_Core_AssocCntr_CapabilityWithoutAlwaysNever_XMacro(F, |);

#pragma pop_macro("F")
    }
};

constexpr Flag empty_cap_flag{ FlagBuilder{
#pragma push_macro("F")

// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define F(name, num, is_const) .name = false,

    ZETA_Core_AssocCntr_CapabilityWithoutAlwaysNever_XMacro(F, )

#pragma pop_macro("F")
}() };

constexpr Flag full_cap_flag{ FlagBuilder{
#pragma push_macro("F")

// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define F(name, num, is_const) .name = true,

    ZETA_Core_AssocCntr_CapabilityWithoutAlwaysNever_XMacro(F, )

#pragma pop_macro("F")
}() };

constexpr Flag non_const_cap_flag{ FlagBuilder{
#pragma push_macro("F")

// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define F(name, num, is_const) .name = !is_const,

    ZETA_Core_AssocCntr_CapabilityWithoutAlwaysNever_XMacro(F, )

#pragma pop_macro("F")
}() };

constexpr Flag const_cap_flag{ FlagBuilder{
#pragma push_macro("F")

// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define F(name, num, is_const) .name = is_const,

    ZETA_Core_AssocCntr_CapabilityWithoutAlwaysNever_XMacro(F, )

#pragma pop_macro("F")
}() };

static_assert((non_const_cap_flag & const_cap_flag) == empty_cap_flag);

static_assert((non_const_cap_flag | const_cap_flag) == full_cap_flag);

constexpr quad_cap_sys::Config<Flag, empty_cap_flag, full_cap_flag> config;

}  // namespace capability

struct CursorLimit {
    void* content[8];
} __attribute__((aligned(alignof(max_align_t))));

struct Tag {};

struct WrappedKey {
    void const* key;
    type_identity::TypeHashCode key_type_hash_code;
};

#pragma push_macro("ElemOf")
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define ElemOf(CntrForm)                                              \
    zeta::core::meta::GetTypeWrapperType<                             \
        decltype(zeta::core::meta::RemoveQual<CntrForm>::GetElemType( \
            zeta::core::assoc_cntr::Tag{}))>

#pragma push_macro("CursorOf")
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define CursorOf(CntrForm)                                              \
    zeta::core::meta::GetTypeWrapperType<                               \
        decltype(zeta::core::meta::RemoveQual<CntrForm>::GetCursorType( \
            zeta::core::assoc_cntr::Tag{}))>

#pragma push_macro("RequiresMethod")
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define RequiresMethod(cap, method, ret, ...)                                \
    requires meta::Implies(                                                  \
        (meta::RemoveQual<CntrQual>::GetStaticDisabledCapabilityFlag(        \
             tag, meta::TypeWrapper<CntrQual>{}) &                           \
         (static_cast<capability::Flag>(1)                                   \
          << meta::EnumToUnderlying(capability::Kind::cap))) == 0,           \
        requires {                                                           \
            meta::IsMatched<meta::RemoveReferenceFromType<                   \
                                decltype(static_cast<CntrQual>(cntr).method( \
                                    tag, __VA_ARGS__))>,                     \
                            decltype(ret)>;                                  \
        })

template <typename CntrQual>
concept IsAssocCntrQual_ = requires(
    CntrQual cntr, Tag tag, meta::TypeWrapper<CntrQual> cntr_qual_wrapper,
    bool bool_val, size_t size_val, WrappedKey wrapped_key,
    CursorOf(CntrQual) * cursor_ptr,
    resolving::Packet<ElemOf(CntrQual), ElemOf(CntrQual)>* resolving_packet_ptr,
    hash::ArchetypeHasher key_hasher,
    comparison::ArchetypeComparator key_elem_cmptr,
    seq_endpoint::acceptor::ArchetypeAcceptor acceptor,
    seq_endpoint::provider::ArchetypeProvider provider,
    comparison::Ordering ordering_val, meta::AlwaysMatchedTag unused) {
    requires meta::IsQualType<CntrQual>;

    requires meta::IsNonQualObjectType<meta::GetTypeWrapperType<
        decltype(meta::RemoveQual<CntrQual>::GetElemType(Tag{}))>>;

    requires meta::IsNonQualObjectType<meta::GetTypeWrapperType<
        decltype(meta::RemoveQual<CntrQual>::GetCursorType(tag))>>;

    requires meta::IsSame<
        meta::RemoveReferenceFromType<
            decltype(meta::RemoveQual<CntrQual>::GetStaticEnabledCapabilityFlag(
                tag, cntr_qual_wrapper))>,
        capability::Flag>;

    requires quad_cap_sys::CheckFlag(
        capability::config,
        meta::RemoveQual<CntrQual>::GetStaticEnabledCapabilityFlag(
            tag, cntr_qual_wrapper));

    requires meta::IsSame<meta::RemoveReferenceFromType<
                              decltype(meta::RemoveReferenceFromType<CntrQual>::
                                           GetStaticDisabledCapabilityFlag(
                                               tag, cntr_qual_wrapper))>,
                          capability::Flag>;

    requires quad_cap_sys::CheckFlag(
        capability::config,
        meta::RemoveQual<CntrQual>::GetStaticDisabledCapabilityFlag(
            tag, cntr_qual_wrapper));

    requires meta::IsSame<
        meta::RemoveReferenceFromType<
            decltype(cntr.GetDynamicEnabledCapabilityFlag(tag))>,
        capability::Flag>;

    requires meta::IsSame<
        meta::RemoveReferenceFromType<
            decltype(cntr.GetDynamicDisabledCapabilityFlag(tag))>,
        capability::Flag>;

    requires quad_cap_sys::CheckFlags(
        capability::config,
        meta::RemoveQual<CntrQual>::GetStaticEnabledCapabilityFlag(
            tag, cntr_qual_wrapper),
        meta::RemoveQual<CntrQual>::GetStaticDisabledCapabilityFlag(
            tag, cntr_qual_wrapper));

    requires meta::IsSame<
        meta::RemoveReferenceFromType<decltype(cntr.GetReferedInstPtr(tag))>,
        void*>;

    RequiresMethod(  //
        GetElemCnt,  // capability
        GetElemCnt,  // method
                     //
        size_val     // ret
    );

    RequiresMethod(     //
        GetMaxElemCnt,  // capability
        GetMaxElemCnt,  // method
                        //
        size_val        // ret
    );

    RequiresMethod(   //
        GetLBCursor,  // capability
        GetLBCursor,  // method
                      //
        unused,       // ret
                      //
        cursor_ptr    // cursor
    );

    RequiresMethod(   //
        GetRBCursor,  // capability
        GetRBCursor,  // method
                      //
        unused,       // ret
                      //
        cursor_ptr    // cursor
    );

    RequiresMethod(           //
        PeekL,                // capability
        PeekL,                // method
                              //
        unused,               // ret
                              //
        cursor_ptr,           // dst_cursor, optional
        resolving_packet_ptr  // dst_resolving_packet, optional
    );

    RequiresMethod(           //
        PeekR,                // capability
        PeekR,                // method
                              //
        unused,               // ret
                              //
        cursor_ptr,           // dst_cursor, optional
        resolving_packet_ptr  // dst_resolving_packet, optional
    );

    RequiresMethod(           //
        Derefer,              // capability
        Derefer,              // method
                              //
        unused,               // ret
                              //
        cursor_ptr,           // pos_cursor
        resolving_packet_ptr  // dst_resolving_packet, optional
    );

    RequiresMethod(           //
        Find,                 // capability
        Find,                 // method
                              //
        bool_val,             // ret
                              //
        wrapped_key,          // key
        cursor_ptr,           // dst_cursor
        resolving_packet_ptr  // resolving_packet
    );

    RequiresMethod(  //
        Write,       // capability
        Write,       // method
                     //
        unused,      // ret
                     //
        cursor_ptr,  // pos_cursor
        provider,    // provider
        cursor_ptr   // dst_cursor
    );

    RequiresMethod(           //
        Insert,               // capability
        Insert,               // method
                              //
        unused,               // ret
                              //
        wrapped_key,          // key
        provider,             // provider
        cursor_ptr,           // dst_cursor
        resolving_packet_ptr  // resolving_packet
    );

    RequiresMethod(  //
        PopL,        // capability
        PopL,        // method
                     //
        unused,      // ret
                     //
        size_val,    // cnt
        acceptor,    // acceptor
        cursor_ptr   // dst_cursor, optional
    );

    RequiresMethod(  //
        PopR,        // capability
        PopR,        // method
                     //
        unused,      // ret
                     //
        size_val,    // cnt
        acceptor,    // acceptor
        cursor_ptr   // dst_cursor, optional
    );

    RequiresMethod(  //
        Erase,       // capability
        Erase,       // method
                     //
        unused,      // ret
                     //
        cursor_ptr,  // pos_cursor
        size_val,    // cnt
        acceptor     // acceptor
    );

    RequiresMethod(  //
        EraseAll,    // capability
        EraseAll,    // method
                     //
        unused,      // ret
                     //
        acceptor     // acceptor
    );

    RequiresMethod(  //
        CopyCursor,  // capability
        CopyCursor,  // method
                     //
        unused,      // ret
                     //
        cursor_ptr,  // src_cursor
        cursor_ptr   // dst_cursor
    );

    RequiresMethod(      //
        AreEqualCursor,  // capability
        AreEqualCursor,  // method
                         //
        bool_val,        // ret
                         //
        cursor_ptr,      // cursor_a
        cursor_ptr       // cursor_b
    );

    RequiresMethod(     //
        CompareCursor,  // capability
        CompareCursor,  // method
                        //
        ordering_val,   // ret
                        //
        cursor_ptr,     // cursor_a
        cursor_ptr      // cursor_b
    );

    RequiresMethod(     //
        GetCursorDist,  // capability
        GetCursorDist,  // method
                        //
        size_val,       // ret
                        //
        cursor_ptr,     // cursor_a
        cursor_ptr      // cursor_b
    );

    RequiresMethod(    //
        GetCursorIdx,  // capability
        GetCursorIdx,  // method
                       //
        size_val,      // ret
                       //
        cursor_ptr     // cursor
    );

    RequiresMethod(   //
        CursorStepL,  // capability
        CursorStepL,  // method
                      //
        unused,       // ret
                      //
        cursor_ptr    // cursor
    );

    RequiresMethod(   //
        CursorStepR,  // capability
        CursorStepR,  // method
                      //
        unused,       // ret
                      //
        cursor_ptr    // cursor
    );

    RequiresMethod(      //
        CursorAdvanceL,  // capability
        CursorAdvanceL,  // method
                         //
        unused,          // ret
                         //
        cursor_ptr,      // cursor
        size_val         // step
    );

    RequiresMethod(      //
        CursorAdvanceR,  // capability
        CursorAdvanceR,  // method
                         //
        unused,          // ret
                         //
        cursor_ptr,      // cursor
        size_val         // step
    );
};

#pragma pop_macro("RequiresMethod")

template <typename Cntr>
concept IsAssocCntr =
    meta::IsNonQualType<Cntr> && IsAssocCntrQual_<Cntr&> &&
    IsAssocCntrQual_<Cntr const&> && IsAssocCntrQual_<Cntr&&> &&
    IsAssocCntrQual_<Cntr const&&>;

template <typename Cntr>
concept IsAssocCntrForm = IsAssocCntr<meta::RemoveQual<Cntr>>;

template <typename CntrQual>
concept IsAssocCntrQual =
    meta::IsQualType<CntrQual> && IsAssocCntrForm<CntrQual>;

template <typename CntrLike>
concept IsAssocCntrLike = IsAssocCntrForm<meta::RemovePointer<CntrLike>>;

template <IsAssocCntrForm CntrForm>
constexpr void CheckCapabilityFlags(CntrForm&& cntr);

template <IsAssocCntr Cntr>
constexpr meta::TypeWrapper<ElemOf(Cntr)> GetElemType();

template <IsAssocCntr Cntr>
constexpr meta::TypeWrapper<CursorOf(Cntr)> GetCursorType();

template <IsAssocCntrQual CntrQual>
constexpr capability::Flag GetStaticEnabledCapabilityFlag(
    meta::TypeWrapper<CntrQual>);

template <IsAssocCntrQual CntrQual>
constexpr capability::Flag GetStaticDisabledCapabilityFlag(
    meta::TypeWrapper<CntrQual>);

template <IsAssocCntrForm CntrForm>
constexpr capability::Flag GetDynamicEnabledCapabilityFlag(CntrForm&& cntr);

template <IsAssocCntrForm CntrForm>
constexpr capability::Flag GetDynamicDisabledCapabilityFlag(CntrForm&& cntr);

template <IsAssocCntrForm CntrForm>
constexpr void* GetReferedInstPtr(CntrForm&& cntr);

template <IsAssocCntrForm CntrForm>
constexpr size_t GetElemCnt(CntrForm&& cntr);

template <IsAssocCntrForm CntrForm>
constexpr size_t GetMaxElemCnt(CntrForm&& cntr);

template <IsAssocCntrForm CntrForm>
constexpr decltype(auto) GetLBCursor(CntrForm&& cntr,
                                     CursorOf(CntrForm&&) * dst_cursor);

template <IsAssocCntrForm CntrForm>
constexpr decltype(auto) GetRBCursor(CntrForm&& cntr,
                                     CursorOf(CntrForm&&) * dst_cursor);

template <IsAssocCntrForm CntrForm>
constexpr decltype(auto) PeekL(
    CntrForm&& cntr, CursorOf(CntrForm&&) * dst_cursor,
    resolving::Packet<ElemOf(CntrForm&&), ElemOf(CntrForm&&)>*
        resolving_packet_ptr);

template <IsAssocCntrForm CntrForm>
constexpr decltype(auto) PeekR(
    CntrForm&& cntr, CursorOf(CntrForm&&) * dst_cursor,
    resolving::Packet<ElemOf(CntrForm&&), ElemOf(CntrForm&&)>*
        resolving_packet_ptr);

template <IsAssocCntrForm CntrForm>
constexpr decltype(auto) Derefer(
    CntrForm&& cntr, CursorOf(CntrForm&&) * pos_cursor,
    resolving::Packet<ElemOf(CntrForm&&), ElemOf(CntrForm&&)>*
        resolving_packet_ptr);

template <IsAssocCntrForm CntrForm, typename Key>
constexpr decltype(auto) Find(
    CntrForm&& cntr, Key const& key, CursorOf(CntrForm&&) * dst_cursor,
    resolving::Packet<ElemOf(CntrForm&&), ElemOf(CntrForm&&)>*
        resolving_packet_ptr);

template <IsAssocCntrForm CntrForm,
          seq_endpoint::provider::IsProvider<ElemOf(CntrForm&&)> Provider>
constexpr decltype(auto) Write(CntrForm&& cntr, CursorOf(CntrForm) * pos_cursor,
                               Provider&& provider,
                               CursorOf(CntrForm) * dst_cursor);

template <IsAssocCntrForm CntrForm, typename Key,
          seq_endpoint::provider::IsProvider<ElemOf(CntrForm&&)> Provider>
constexpr decltype(auto) Insert(
    CntrForm&& cntr, Key const& key, Provider&& provider,
    CursorOf(CntrForm) * dst_cursor,
    resolving::Packet<ElemOf(CntrForm&&), ElemOf(CntrForm&&)>*
        resolving_packet_ptr);

template <IsAssocCntrForm CntrForm,
          seq_endpoint::acceptor::IsAcceptorInstOrRef<ElemOf(CntrForm)>
              AcceptorInstOrRef>
constexpr decltype(auto) PopL(CntrForm&& cntr, size_t cnt,
                              AcceptorInstOrRef&& acceptor,
                              CursorOf(CntrForm) * dst_cursor);

template <IsAssocCntrForm CntrForm,
          seq_endpoint::acceptor::IsAcceptorInstOrRef<ElemOf(CntrForm)>
              AcceptorInstOrRef>
constexpr decltype(auto) PopR(CntrForm&& cntr, size_t cnt,
                              AcceptorInstOrRef&& acceptor,
                              CursorOf(CntrForm) * dst_cursor);

template <IsAssocCntrForm CntrForm,
          seq_endpoint::acceptor::IsAcceptorInstOrRef<ElemOf(CntrForm)>
              AcceptorInstOrRef>
constexpr decltype(auto) Erase(CntrForm&& cntr, CursorOf(CntrForm) * pos_cursor,
                               size_t cnt, AcceptorInstOrRef&& acceptor);

template <IsAssocCntrForm CntrForm>
constexpr decltype(auto) EraseAll(CntrForm&& cntr);

template <IsAssocCntrForm CntrForm>
constexpr decltype(auto) CopyCursor(CntrForm&& cntr,
                                    CursorOf(CntrForm) * src_cursor,
                                    CursorOf(CntrForm) * dst_cursor);

template <IsAssocCntrForm CntrForm>
constexpr bool AreEqualCursor(CntrForm&& cntr, CursorOf(CntrForm) * cursor_a,
                              CursorOf(CntrForm) * cursor_b);

template <IsAssocCntrForm CntrForm>
constexpr comparison::Ordering CompareCursor(CntrForm&& cntr,
                                             CursorOf(CntrForm) * cursor_a,
                                             CursorOf(CntrForm) * cursor_b);

template <IsAssocCntrForm CntrForm>
constexpr size_t GetCursorDist(CntrForm&& cntr, CursorOf(CntrForm) * cursor_a,
                               CursorOf(CntrForm) * cursor_b);

template <IsAssocCntrForm CntrForm>
constexpr size_t GetCursorIdx(CntrForm&& cntr, CursorOf(CntrForm) * cursor);

template <IsAssocCntrForm CntrForm>
constexpr decltype(auto) CursorStepL(CntrForm&& cntr,
                                     CursorOf(CntrForm) * cursor);

template <IsAssocCntrForm CntrForm>
constexpr decltype(auto) CursorStepR(CntrForm&& cntr,
                                     CursorOf(CntrForm) * cursor);

template <IsAssocCntrForm CntrForm>
constexpr decltype(auto) CursorAdvanceL(CntrForm&& cntr,
                                        CursorOf(CntrForm) * cursor,
                                        size_t step);

template <IsAssocCntrForm CntrForm>
constexpr decltype(auto) CursorAdvanceR(CntrForm&& cntr,
                                        CursorOf(CntrForm) * cursor,
                                        size_t step);

template <meta::IsNonQualObjectType Elem>
struct VTable {
    size_t (*get_elem_cnt)(void* cntr);

    size_t (*get_max_elem_cnt)(void* cntr);

    void (*get_lb_cursor)(void* cntr, CursorLimit* dst_cursor);

    void (*get_rb_cursor)(void* cntr, CursorLimit* dst_cursor);

    void (*peek_l)(void* cntr, CursorLimit* dst_cursor,
                   resolving::Packet<Elem, Elem>* resolving_packet);

    void (*peek_r)(void* cntr, CursorLimit* dst_cursor,
                   resolving::Packet<Elem, Elem>* resolving_packet);

    void (*derefer)(void* cntr, CursorLimit* pos_cursor,
                    resolving::Packet<Elem, Elem>* resolving_packet);

    bool (*find)(void* cntr, WrappedKey const& wrapped_key,
                 CursorLimit* dst_cursor,
                 resolving::Packet<Elem, Elem>* resolving_packet);

    struct {
        void (*basic)(void* cntr, CursorLimit* pos_cursor,
                      seq_endpoint::provider::BasicProvider provider,
                      CursorLimit* dst_cursor);

        void (*poly)(void* cntr, CursorLimit* pos_cursor,
                     poly_seq_endpoint::provider::Provider<Elem> provider,
                     CursorLimit* dst_cursor);
    } write;

    struct {
        void (*basic)(void* cntr, WrappedKey const& wrapped_key,
                      seq_endpoint::provider::BasicProvider provider,
                      CursorLimit* dst_cursor,
                      resolving::Packet<Elem, Elem>* resolving_packet);

        void (*poly)(void* cntr, WrappedKey const& wrapped_key,
                     poly_seq_endpoint::provider::Provider<Elem> provider,
                     CursorLimit* dst_cursor,
                     resolving::Packet<Elem, Elem>* resolving_packet);
    } insert;

    struct {
        void (*basic)(void* cntr, size_t cnt,
                      seq_endpoint::acceptor::BasicAcceptor acceptor,
                      CursorLimit* dst_cursor);

        void (*poly)(void* cntr, size_t cnt,
                     poly_seq_endpoint::acceptor::Acceptor<Elem> acceptor,
                     CursorLimit* dst_cursor);
    } pop_l;

    struct {
        void (*basic)(void* cntr, size_t cnt,
                      seq_endpoint::acceptor::BasicAcceptor acceptor,
                      CursorLimit* dst_cursor);

        void (*poly)(void* cntr, size_t cnt,
                     poly_seq_endpoint::acceptor::Acceptor<Elem> acceptor,
                     CursorLimit* dst_cursor);
    } pop_r;

    struct {
        void (*basic)(void* cntr, CursorLimit* pos_cursor,
                      seq_endpoint::acceptor::BasicAcceptor acceptor);

        void (*poly)(void* cntr, CursorLimit* pos_cursor,
                     poly_seq_endpoint::acceptor::Acceptor<Elem> acceptor);
    } erase;

    struct {
        void (*basic)(void* cntr,
                      seq_endpoint::acceptor::BasicAcceptor acceptor);

        void (*poly)(void* cntr,
                     poly_seq_endpoint::acceptor::Acceptor<Elem> acceptor);
    } erase_all;

    void (*copy_cursor)(void* cntr, CursorLimit* src_cursor,
                        CursorLimit* dst_cursor);

    bool (*are_equal_cursor)(void* cntr, CursorLimit* cursor_a,
                             CursorLimit* cursor_b);

    comparison::Ordering (*compare_cursor)(void* cntr, CursorLimit* cursor_a,
                                           CursorLimit* cursor_b);

    size_t (*get_cursor_dist)(void* cntr, CursorLimit* cursor_a,
                              CursorLimit* cursor_b);

    size_t (*get_cursor_idx)(void* cntr, CursorLimit* cursor);

    void (*cursor_step_l)(void* cntr, CursorLimit* cursor);

    void (*cursor_step_r)(void* cntr, CursorLimit* cursor);

    void (*cursor_advance_l)(void* cntr, CursorLimit* cursor, size_t step);

    void (*cursor_advance_r)(void* cntr, CursorLimit* cursor, size_t step);
};

template <IsAssocCntrQual CntrQual>
constexpr VTable<ElemOf(CntrQual)> const& GetVTable();

}  // namespace zeta::core::assoc_cntr
