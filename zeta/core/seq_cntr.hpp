/*
@file zeta/core/seq_cntr.hpp
*/

#pragma once

#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/define.hpp>
#include <zeta/core/function_ref.hpp>
#include <zeta/core/integral.hpp>
#include <zeta/core/lifecycle.hpp>
#include <zeta/core/lin_seq_endpoint.hpp>
#include <zeta/core/meta.hpp>
#include <zeta/core/poly_seq_endpoint.ipp>
#include <zeta/core/quad_cap_sys.hpp>
#include <zeta/core/resolving.ipp>
#include <zeta/core/utils.hpp>

namespace zeta::core::seq_cntr {

constexpr size_t max_max_elem_cnt{ integral::RangeMaxOf<size_t> / 2 };

namespace capability {

// clang-format off

// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define ZETA_Core_SeqCntr_CapabilityWithoutAlwaysNever_XMacro(func, sep)       \
    func(GetElemCnt, 4, true) sep                                              \
    func(GetMaxElemCnt, 5, true) sep                                           \
                                                                               \
    func(GetLBCursor, 6, true) sep                                             \
    func(GetRBCursor, 7, true) sep                                             \
                                                                               \
    func(PeekL, 8, true) sep                                                   \
    func(PeekR, 9, true) sep                                                   \
                                                                               \
    func(Refer, 10, true) sep                                                  \
    func(Derefer, 11, true) sep                                                \
                                                                               \
    func(Read, 12, true) sep                                                   \
    func(Write, 13, false) sep                                                 \
    func(ReadWrite, 14, false) sep                                             \
                                                                               \
    func(PushL, 15, false) sep                                                 \
    func(PushR, 16, false) sep                                                 \
    func(Insert, 17, false) sep                                                \
                                                                               \
    func(PopL, 18, false) sep                                                  \
    func(PopR, 19, false) sep                                                  \
    func(Erase, 20, false) sep                                                 \
    func(EraseAll, 21, false) sep                                              \
                                                                               \
    func(CopyCursor, 22, true) sep                                             \
                                                                               \
    func(AreEqualCursor, 23, true) sep                                         \
    func(CompareCursor, 24, true) sep                                          \
    func(GetCursorDist, 25, true) sep                                          \
    func(GetCursorIdx, 26, true) sep                                           \
                                                                               \
    func(CursorStepL, 27, true) sep                                            \
    func(CursorStepR, 28, true) sep                                            \
                                                                               \
    func(CursorAdvanceL, 29, true) sep                                         \
    func(CursorAdvanceR, 30, true)

// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define ZETA_Core_SeqCntr_Capability_XMacro(func, sep)                         \
    func(Always, 0, false) sep                                                 \
    func(Never, 1, false) sep                                                  \
    ZETA_Core_SeqCntr_CapabilityWithoutAlwaysNever_XMacro(func, sep)

// clang-format on

enum struct Kind : unsigned char {
#pragma push_macro("F")

// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define F(name, num, is_const) name = num,

    ZETA_Core_SeqCntr_Capability_XMacro(F, )

#pragma pop_macro("F")
};

using Flag = unsigned;

// NOLINTNEXTLINE(cppcoreguidelines-avoid-const-or-ref-data-members)
struct FlagBuilder {
#pragma push_macro("F")

// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define F(name, num, is_const) bool const name;

    // NOLINTNEXTLINE(cppcoreguidelines-avoid-const-or-ref-data-members)
    ZETA_Core_SeqCntr_CapabilityWithoutAlwaysNever_XMacro(F, );

#pragma pop_macro("F")

    constexpr Flag operator()() const {
#pragma push_macro("F")

// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define F(name, num, is_const) \
    (static_cast<Flag>(this->name) << meta::EnumToUnderlying(Kind::name))

        return (static_cast<Flag>(1) << meta::EnumToUnderlying(Kind::Always)) |
               ZETA_Core_SeqCntr_CapabilityWithoutAlwaysNever_XMacro(F, |);

#pragma pop_macro("F")
    }
};

constexpr Flag empty_cap_flag{ FlagBuilder{
#pragma push_macro("F")

// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define F(name, num, is_const) .name{ false },

    ZETA_Core_SeqCntr_CapabilityWithoutAlwaysNever_XMacro(F, )

#pragma pop_macro("F")
}() };

constexpr Flag full_cap_flag{ FlagBuilder{
#pragma push_macro("F")

// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define F(name, num, is_const) .name{ true },

    ZETA_Core_SeqCntr_CapabilityWithoutAlwaysNever_XMacro(F, )

#pragma pop_macro("F")
}() };

constexpr Flag non_const_cap_flag{ FlagBuilder{
#pragma push_macro("F")

// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define F(name, num, is_const) .name{ !is_const },

    ZETA_Core_SeqCntr_CapabilityWithoutAlwaysNever_XMacro(F, )

#pragma pop_macro("F")
}() };

constexpr Flag const_cap_flag{ FlagBuilder{
#pragma push_macro("F")

// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define F(name, num, is_const) .name{ is_const },

    ZETA_Core_SeqCntr_CapabilityWithoutAlwaysNever_XMacro(F, )

#pragma pop_macro("F")
}() };

static_assert((non_const_cap_flag & const_cap_flag) == empty_cap_flag);

static_assert((non_const_cap_flag | const_cap_flag) == full_cap_flag);

constexpr quad_cap_sys::Config<Flag, empty_cap_flag, full_cap_flag> config;

}  // namespace capability

struct alignas(max_align_t) CursorLimit {
    void* content[8];
};

struct Tag {};

#pragma push_macro("ElemOf")
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define ElemOf(CntrInstOrRef)                                              \
    zeta::core::meta::GetTypeWrapperType<                                  \
        decltype(zeta::core::meta::RemoveQual<CntrInstOrRef>::GetElemType( \
            zeta::core::seq_cntr::Tag{}))>

#pragma push_macro("CursorOf")
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define CursorOf(CntrInstOrRef)                          \
    zeta::core::meta::GetTypeWrapperType<                \
        decltype(zeta::core::meta::RemoveConstReference< \
                 CntrInstOrRef>::GetCursorType(zeta::core::seq_cntr::Tag{}))>

#pragma push_macro("RequiresMethod")
// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define RequiresMethod(cap, method, ret, ...)                                  \
    requires meta::Implies(                                                    \
        (meta::RemoveConstReference<CntrRef>::GetStaticDisabledCapabilityFlag( \
             tag, meta::TypeWrapper<CntrRef>{}) &                              \
         (static_cast<capability::Flag>(1)                                     \
          << meta::EnumToUnderlying(capability::Kind::cap))) == 0,             \
        requires {                                                             \
            meta::IsMatched<meta::RemoveReferenceFromType<                     \
                                decltype(static_cast<CntrRef>(cntr).method(    \
                                    tag, __VA_ARGS__))>,                       \
                            decltype(ret)>;                                    \
        })

template <typename CntrRef>
concept IsSeqCntrRef_ = requires(
    CntrRef cntr, Tag tag, meta::TypeWrapper<CntrRef> cntr_qual_wrapper,
    bool bool_val, size_t size_val, CursorOf(CntrRef) * cursor_ptr,
    resolving::Packet<ElemOf(CntrRef), ElemOf(CntrRef)>* resolving_packet_ptr,
    seq_endpoint::acceptor::ArchetypeAcceptor acceptor,
    seq_endpoint::provider::ArchetypeProvider provider,
    comparison::Ordering ordering_val, meta::AlwaysMatchedTag unused) {
    requires meta::IsQualType<CntrRef>;

    // -------------------------------------------------------------------------

    requires meta::IsNonQualObjectType<meta::GetTypeWrapperType<
        decltype(meta::RemoveConstReference<CntrRef>::GetElemType(Tag{}))>>;

    requires meta::IsNonQualObjectType<meta::GetTypeWrapperType<
        decltype(meta::RemoveConstReference<CntrRef>::GetCursorType(tag))>>;

    // -------------------------------------------------------------------------

    requires meta::IsSame<meta::RemoveReferenceFromType<
                              decltype(meta::RemoveConstReference<CntrRef>::
                                           GetStaticEnabledCapabilityFlag(
                                               tag, cntr_qual_wrapper))>,
                          capability::Flag>;

    requires quad_cap_sys::CheckFlag(
        capability::config,
        meta::RemoveConstReference<CntrRef>::GetStaticEnabledCapabilityFlag(
            tag, cntr_qual_wrapper));

    requires meta::IsSame<meta::RemoveReferenceFromType<
                              decltype(meta::RemoveReferenceFromType<CntrRef>::
                                           GetStaticDisabledCapabilityFlag(
                                               tag, cntr_qual_wrapper))>,
                          capability::Flag>;

    requires quad_cap_sys::CheckFlag(
        capability::config,
        meta::RemoveConstReference<CntrRef>::GetStaticDisabledCapabilityFlag(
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
        meta::RemoveConstReference<CntrRef>::GetStaticEnabledCapabilityFlag(
            tag, cntr_qual_wrapper),
        meta::RemoveConstReference<CntrRef>::GetStaticDisabledCapabilityFlag(
            tag, cntr_qual_wrapper));

    // -------------------------------------------------------------------------

    requires meta::IsSame<
        meta::RemoveReferenceFromType<decltype(cntr.GetReferedInstPtr(tag))>,
        void*>;

    // -------------------------------------------------------------------------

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

    // -------------------------------------------------------------------------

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

    // -------------------------------------------------------------------------

    RequiresMethod(           //
        PeekL,                // capability
        PeekL,                // method
                              //
        unused,               // ret
                              //
        cursor_ptr,           // dst_cursor, optional
        resolving_packet_ptr  // dst_resolving_packet, optional
    );

    // -------------------------------------------------------------------------

    RequiresMethod(           //
        PeekR,                // capability
        PeekR,                // method
                              //
        unused,               // ret
                              //
        cursor_ptr,           // dst_cursor, optional
        resolving_packet_ptr  // dst_resolving_packet, optional
    );

    // -------------------------------------------------------------------------

    RequiresMethod(           //
        Refer,                // capability
        Refer,                // method
                              //
        unused,               // ret
                              //
        size_val,             // idx
        cursor_ptr,           // dst_cursor, optional
        resolving_packet_ptr  // dst_resolving_packet, optional
    );

    // -------------------------------------------------------------------------

    RequiresMethod(           //
        Derefer,              // capability
        Derefer,              // method
                              //
        unused,               // ret
                              //
        cursor_ptr,           // pos_cursor
        resolving_packet_ptr  // dst_resolving_packet, optional
    );

    // -------------------------------------------------------------------------

    RequiresMethod(  //
        Read,        // capability
        Read,        // method
                     //
        unused,      // ret
                     //
        cursor_ptr,  // pos_cursor
        size_val,    // cnt
        acceptor,    // acceptor
        cursor_ptr   // dst_cursor
    );

    RequiresMethod(  //
        Write,       // capability
        Write,       // method
                     //
        unused,      // ret
                     //
        cursor_ptr,  // pos_cursor, point to original position
        size_val,    // cnt
        provider,    // provider
        cursor_ptr   // dst_cursor, optional, point
                     // to final position after write
    );

    RequiresMethod(  //
        ReadWrite,   // capability
        ReadWrite,   // method
                     //
        unused,      // ret
                     //
        cursor_ptr,  // pos_cursor
        size_val,    // cnt
        acceptor,    // acceptor
        cursor_ptr   // dst_cursor
    );

    RequiresMethod(  //
        PushL,       // capability
        PushL,       // method
                     //
        unused,      // ret
                     //
        size_val,    // cnt
        provider,    // provider
        cursor_ptr,  // dst_beg_cursor
        cursor_ptr   // dst_end_cursor
    );

    RequiresMethod(  //
        PushR,       // capability
        PushR,       // method
                     //
        unused,      // ret
                     //
        size_val,    // cnt
        provider,    // provider
        cursor_ptr,  // dst_beg_cursor
        cursor_ptr   // dst_end_cursor
    );

    RequiresMethod(  //
        Insert,      // capability
        Insert,      // method
                     //
        unused,      // ret
                     //
        cursor_ptr,  // pos_cursor
        size_val,    // cnt
        provider,    // provider
        cursor_ptr   // dst_cursor
    );

    // -------------------------------------------------------------------------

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

    // -------------------------------------------------------------------------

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
        bool_val,        //
                         //
        cursor_ptr,      // cursor_a
        cursor_ptr       // cursor_b
    );

    RequiresMethod(     //
        CompareCursor,  // capability
        CompareCursor,  // method
                        //
        ordering_val,   //
                        //
        cursor_ptr,     // cursor_a
        cursor_ptr      // cursor_b
    );

    RequiresMethod(     //
        GetCursorDist,  // capability
        GetCursorDist,  // method
                        //
        size_val,       //
                        //
        cursor_ptr,     // cursor_a
        cursor_ptr      // cursor_b
    );

    RequiresMethod(    //
        GetCursorIdx,  // capability
        GetCursorIdx,  // method
                       //
        size_val,      //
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

template <typename T>
concept IsSeqCntr =
    meta::IsNonQualType<T> && IsSeqCntrRef_<T&> && IsSeqCntrRef_<T const&> &&
    IsSeqCntrRef_<T&&> && IsSeqCntrRef_<T const&&>;

template <typename T>
concept IsSeqCntrInst = IsSeqCntr<meta::RemoveConst<T>>;

template <typename T>
concept IsSeqCntrInstOrRef = IsSeqCntr<meta::RemoveConstReference<T>>;

template <typename T>
concept IsSeqCntrRef = meta::IsReferenceType<T> && IsSeqCntrInstOrRef<T>;

template <typename T>
concept IsSeqCntrPtr =
    meta::IsPointerType<T> && IsSeqCntrInst<meta::RemovePointer<T>>;

template <typename T>
concept IsSeqCntrLike = IsSeqCntrInstOrRef<meta::RemovePointer<T>>;

// -----------------------------------------------------------------------------

template <IsSeqCntrInstOrRef CntrInstOrRef>
constexpr void CheckCapabilityFlags(CntrInstOrRef&& cntr);

template <IsSeqCntr Cntr>
constexpr meta::TypeWrapper<ElemOf(Cntr)> GetElemType();

template <IsSeqCntr Cntr>
constexpr meta::TypeWrapper<CursorOf(Cntr)> GetCursorType();

template <IsSeqCntrRef CntrRef>
constexpr capability::Flag GetStaticEnabledCapabilityFlag(
    meta::TypeWrapper<CntrRef>);

template <IsSeqCntrRef CntrRef>
constexpr capability::Flag GetStaticDisabledCapabilityFlag(
    meta::TypeWrapper<CntrRef>);

template <IsSeqCntrInstOrRef CntrInstOrRef>
constexpr capability::Flag GetDynamicEnabledCapabilityFlag(
    CntrInstOrRef&& cntr);

template <IsSeqCntrInstOrRef CntrInstOrRef>
constexpr capability::Flag GetDynamicDisabledCapabilityFlag(
    CntrInstOrRef&& cntr);

template <IsSeqCntrInstOrRef CntrInstOrRef>
constexpr void* GetReferedInstPtr(CntrInstOrRef&& cntr);

template <IsSeqCntrInstOrRef CntrInstOrRef>
constexpr size_t GetElemCnt(CntrInstOrRef&& cntr);

template <IsSeqCntrInstOrRef CntrInstOrRef>
constexpr size_t GetMaxElemCnt(CntrInstOrRef&& cntr);

template <IsSeqCntrInstOrRef CntrInstOrRef>
constexpr decltype(auto) GetLBCursor(CntrInstOrRef&& cntr,
                                     CursorOf(CntrInstOrRef&&) * dst_cursor);

template <IsSeqCntrInstOrRef CntrInstOrRef>
constexpr decltype(auto) GetRBCursor(CntrInstOrRef&& cntr,
                                     CursorOf(CntrInstOrRef&&) * dst_cursor);

template <IsSeqCntrInstOrRef CntrInstOrRef>
constexpr decltype(auto) PeekL(
    CntrInstOrRef&& cntr, CursorOf(CntrInstOrRef&&) * dst_cursor,
    resolving::Packet<ElemOf(CntrInstOrRef&&), ElemOf(CntrInstOrRef&&)>*
        resolving_packet);

template <IsSeqCntrInstOrRef CntrInstOrRef>
constexpr decltype(auto) PeekR(
    CntrInstOrRef&& cntr, CursorOf(CntrInstOrRef&&) * dst_cursor,
    resolving::Packet<ElemOf(CntrInstOrRef&&), ElemOf(CntrInstOrRef&&)>*
        resolving_packet);

template <IsSeqCntrInstOrRef CntrInstOrRef>
constexpr decltype(auto) Refer(
    CntrInstOrRef&& cntr, size_t idx, CursorOf(CntrInstOrRef&&) * dst_cursor,
    resolving::Packet<ElemOf(CntrInstOrRef&&), ElemOf(CntrInstOrRef&&)>*
        resolving_packet);

template <IsSeqCntrInstOrRef CntrInstOrRef>
constexpr decltype(auto) Derefer(
    CntrInstOrRef&& cntr, CursorOf(CntrInstOrRef&&) * pos_cursor,
    resolving::Packet<ElemOf(CntrInstOrRef&&), ElemOf(CntrInstOrRef&&)>*
        resolving_packet);

template <IsSeqCntrInstOrRef CntrInstOrRef,
          seq_endpoint::acceptor::IsAcceptorInstOrRef<ElemOf(CntrInstOrRef&&)>
              AcceptorInstOrRef>
constexpr decltype(auto) Read(CntrInstOrRef&& cntr,
                              CursorOf(CntrInstOrRef&&) * pos_cursor,
                              size_t cnt, AcceptorInstOrRef&& acceptor,
                              CursorOf(CntrInstOrRef&&) * dst_cursor);

template <IsSeqCntrInstOrRef CntrInstOrRef,
          seq_endpoint::provider::IsProviderInstOrRef<ElemOf(CntrInstOrRef&&)>
              ProviderInstOrRef>
constexpr decltype(auto) Write(CntrInstOrRef&& cntr,
                               CursorOf(CntrInstOrRef&&) * pos_cursor,
                               size_t cnt, ProviderInstOrRef&& provider,
                               CursorOf(CntrInstOrRef&&) * dst_cursor);

template <IsSeqCntrInstOrRef CntrInstOrRef,
          seq_endpoint::acceptor::IsAcceptorInstOrRef<ElemOf(CntrInstOrRef&&)>
              Acceptor>
constexpr decltype(auto) ReadWrite(CntrInstOrRef&& cntr,
                                   CursorOf(CntrInstOrRef&&) * pos_cursor,
                                   size_t cnt, Acceptor&& acceptor,
                                   CursorOf(CntrInstOrRef&&) * dst_cursor);

template <IsSeqCntrInstOrRef CntrInstOrRef,
          seq_endpoint::provider::IsProviderInstOrRef<ElemOf(CntrInstOrRef&&)>
              ProviderInstOrRef>
constexpr decltype(auto) PushL(CntrInstOrRef&& cntr, size_t cnt,
                               ProviderInstOrRef&& provider,
                               CursorOf(CntrInstOrRef&&) * dst_beg_cursor,
                               CursorOf(CntrInstOrRef&&) * dst_end_cursor);

template <IsSeqCntrInstOrRef CntrInstOrRef,
          seq_endpoint::provider::IsProviderInstOrRef<ElemOf(CntrInstOrRef&&)>
              ProviderInstOrRef>
constexpr decltype(auto) PushR(CntrInstOrRef&& cntr, size_t cnt,
                               ProviderInstOrRef&& provider,
                               CursorOf(CntrInstOrRef&&) * dst_beg_cursor,
                               CursorOf(CntrInstOrRef&&) * dst_end_cursor);

template <IsSeqCntrInstOrRef CntrInstOrRef,
          seq_endpoint::provider::IsProviderInstOrRef<ElemOf(CntrInstOrRef&&)>
              ProviderInstOrRef>
constexpr decltype(auto) Insert(CntrInstOrRef&& cntr,
                                CursorOf(CntrInstOrRef&&) * pos_cursor,
                                size_t cnt, ProviderInstOrRef&& provider,
                                CursorOf(CntrInstOrRef&&) * dst_cursor);

template <IsSeqCntrInstOrRef CntrInstOrRef,
          seq_endpoint::acceptor::IsAcceptorInstOrRef<ElemOf(CntrInstOrRef&&)>
              Acceptor>
constexpr decltype(auto) PopL(CntrInstOrRef&& cntr, size_t cnt,
                              Acceptor&& acceptor,
                              CursorOf(CntrInstOrRef&&) * dst_cursor);

template <IsSeqCntrInstOrRef CntrInstOrRef,
          seq_endpoint::acceptor::IsAcceptorInstOrRef<ElemOf(CntrInstOrRef&&)>
              Acceptor>
constexpr decltype(auto) PopR(CntrInstOrRef&& cntr, size_t cnt,
                              Acceptor&& acceptor,
                              CursorOf(CntrInstOrRef&&) * dst_cursor);

template <IsSeqCntrInstOrRef CntrInstOrRef,
          seq_endpoint::acceptor::IsAcceptorInstOrRef<ElemOf(CntrInstOrRef&&)>
              Acceptor>
constexpr decltype(auto) Erase(CntrInstOrRef&& cntr,
                               CursorOf(CntrInstOrRef&&) * pos_cursor,
                               size_t cnt, Acceptor&& acceptor);

template <IsSeqCntrInstOrRef CntrInstOrRef,
          seq_endpoint::acceptor::IsAcceptorInstOrRef<ElemOf(CntrInstOrRef&&)>
              AcceptorInstOrRef>
constexpr decltype(auto) EraseAll(CntrInstOrRef&& cntr,
                                  AcceptorInstOrRef&& acceptor);

template <IsSeqCntrInstOrRef CntrInstOrRef>
constexpr decltype(auto) CopyCursor(CntrInstOrRef&& cntr,
                                    CursorOf(CntrInstOrRef&&) * src_cursor,
                                    CursorOf(CntrInstOrRef&&) * dst_cursor);

template <IsSeqCntrInstOrRef CntrInstOrRef>
constexpr bool AreEqualCursor(CntrInstOrRef&& cntr,
                              CursorOf(CntrInstOrRef&&) * cursor_a,
                              CursorOf(CntrInstOrRef&&) * cursor_b);

template <IsSeqCntrInstOrRef CntrInstOrRef>
constexpr comparison::Ordering CompareCursor(
    CntrInstOrRef&& cntr, CursorOf(CntrInstOrRef&&) * cursor_a,
    CursorOf(CntrInstOrRef&&) * cursor_b);

template <IsSeqCntrInstOrRef CntrInstOrRef>
constexpr size_t GetCursorDist(CntrInstOrRef&& cntr,
                               CursorOf(CntrInstOrRef&&) * cursor_a,
                               CursorOf(CntrInstOrRef&&) * cursor_b);

template <IsSeqCntrInstOrRef CntrInstOrRef>
constexpr size_t GetCursorIdx(CntrInstOrRef&& cntr,
                              CursorOf(CntrInstOrRef&&) * cursor);

template <IsSeqCntrInstOrRef CntrInstOrRef>
constexpr decltype(auto) CursorStepL(CntrInstOrRef&& cntr,
                                     CursorOf(CntrInstOrRef&&) * cursor);

template <IsSeqCntrInstOrRef CntrInstOrRef>
constexpr decltype(auto) CursorStepR(CntrInstOrRef&& cntr,
                                     CursorOf(CntrInstOrRef&&) * cursor);

template <IsSeqCntrInstOrRef CntrInstOrRef>
constexpr decltype(auto) CursorAdvanceL(CntrInstOrRef&& cntr,
                                        CursorOf(CntrInstOrRef&&) * cursor,
                                        size_t step);

template <IsSeqCntrInstOrRef CntrInstOrRef>
constexpr decltype(auto) CursorAdvanceR(CntrInstOrRef&& cntr,
                                        CursorOf(CntrInstOrRef&&) * cursor,
                                        size_t step);

template <meta::IsNonQualObjectType Elem>
struct VTable {
    unsigned long long custom_tags[4];

    size_t (*get_elem_cnt)(void* cntr);

    size_t (*get_max_elem_cnt)(void* cntr);

    void (*get_lb_cursor)(void* cntr, CursorLimit* dst_cursor);

    void (*get_rb_cursor)(void* cntr, seq_cntr::CursorLimit* dst_cursor);

    void (*peek_l)(void* cntr, CursorLimit* dst_cursor,
                   resolving::Packet<Elem, Elem>* resolving_packet);

    void (*peek_r)(void* cntr, CursorLimit* dst_cursor,
                   resolving::Packet<Elem, Elem>* resolving_packet);

    void (*refer)(void* cntr, size_t idx, CursorLimit* dst_cursor,
                  resolving::Packet<Elem, Elem>* resolving_packet);

    void (*derefer)(void* cntr, CursorLimit* pos_cursor,
                    resolving::Packet<Elem, Elem>* resolving_packet);

    struct {
        void (*basic)(void* cntr, CursorLimit* pos_cursor, size_t cnt,
                      seq_endpoint::acceptor::BasicAcceptor acceptor,
                      CursorLimit* dst_cursor);

        void (*poly)(void* cntr, CursorLimit* pos_cursor, size_t cnt,
                     poly_seq_endpoint::acceptor::Acceptor<Elem> acceptor,
                     CursorLimit* dst_cursor);
    } read;

    struct {
        void (*basic)(void* cntr, CursorLimit* pos_cursor, size_t cnt,
                      seq_endpoint::provider::BasicProvider provider,
                      CursorLimit* dst_cursor);

        void (*poly)(void* cntr, CursorLimit* pos_cursor, size_t cnt,
                     poly_seq_endpoint::provider::Provider<Elem> provider,
                     CursorLimit* dst_cursor);
    } write;

    struct {
        void (*poly)(void* cntr, CursorLimit* pos_cursor, size_t cnt,
                     poly_seq_endpoint::acceptor::Acceptor<Elem> acceptor,
                     CursorLimit* dst_cursor);
    } read_write;

    struct {
        void (*basic)(void* cntr, size_t cnt,
                      seq_endpoint::provider::BasicProvider provider,
                      CursorLimit* dst_beg_cursor, CursorLimit* dst_end_cursor);

        void (*poly)(void* cntr, size_t cnt,
                     poly_seq_endpoint::provider::Provider<Elem> provider,
                     CursorLimit* dst_beg_cursor, CursorLimit* dst_end_cursor);
    } push_l;

    struct {
        void (*basic)(void* cntr, size_t cnt,
                      seq_endpoint::provider::BasicProvider provider,
                      CursorLimit* dst_beg_cursor, CursorLimit* dst_end_cursor);

        void (*poly)(void* cntr, size_t cnt,
                     poly_seq_endpoint::provider::Provider<Elem> provider,
                     CursorLimit* dst_beg_cursor, CursorLimit* dst_end_cursor);
    } push_r;

    struct {
        void (*basic)(void* cntr, CursorLimit* pos_cursor, size_t cnt,
                      seq_endpoint::provider::BasicProvider provider,
                      CursorLimit* dst_cursor);

        void (*poly)(void* cntr, CursorLimit* pos_cursor, size_t cnt,
                     poly_seq_endpoint::provider::Provider<Elem> provider,
                     CursorLimit* dst_cursor);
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
        void (*basic)(void* cntr, CursorLimit* pos_cursor, size_t cnt,
                      seq_endpoint::acceptor::BasicAcceptor acceptor);

        void (*poly)(void* cntr, CursorLimit* pos_cursor, size_t cnt,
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

    unsigned long long (*custom_methods[4])(void* cntr, unsigned long long arg0,
                                            unsigned long long arg1,
                                            unsigned long long arg2,
                                            unsigned long long arg3);
};

template <IsSeqCntrRef CntrRef>
constexpr VTable<ElemOf(CntrRef)> const& GetVTable();

namespace op_check {

constexpr bool CanRefer(size_t idx, size_t cnt, size_t elem_cnt);

constexpr bool CanDerefer(size_t idx, size_t cnt, size_t elem_cnt);

constexpr bool CanPushL(size_t cnt, size_t elem_cnt, size_t max_elem_cnt);

constexpr bool CanPushR(size_t cnt, size_t elem_cnt, size_t max_elem_cnt);

constexpr bool CanInsert(size_t idx, size_t cnt, size_t elem_cnt,
                         size_t max_elem_cnt);

constexpr bool CanPopL(size_t cnt, size_t elem_cnt);

constexpr bool CanPopR(size_t cnt, size_t elem_cnt);

constexpr bool CanErase(size_t idx, size_t cnt, size_t elem_cnt);

constexpr bool CanStepL(size_t idx, size_t elem_cnt);

constexpr bool CanStepR(size_t idx, size_t elem_cnt);

constexpr bool CanAdvanceL(size_t idx, size_t step, size_t elem_cnt);

constexpr bool CanAdvanceR(size_t idx, size_t step, size_t elem_cnt);

}  // namespace op_check

}  // namespace zeta::core::seq_cntr

#pragma pop_macro("CursorOf")
#pragma pop_macro("ElemOf")
