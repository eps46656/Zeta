#pragma once

#include <unordered_set>
#include <zeta/core/assoc_cntr.hpp>
#include <zeta/core/debug_utils/revision.hpp>
#include <zeta/core/define.hpp>
#include <zeta/core/pair.hpp>
#include <zeta/core/resolving.hpp>

ZETA_Core_ClangdPreambleBarrier;

namespace zeta::core::debug_hash_table {

struct ObjWrapper {
    mutable void const* ptr;
};

// if ptr == hasher_wrapper.context_packet or cmptr_wrapper.context_packet,
// ptr points to the inserting packet which contained inserting key and
// provider (if an inserting method is executing). Otherwise, ptr points to
// the element in the hash table.

template <meta::IsNonConstObjectType Elem, hash::IsHasherLike<Elem> HasherLike>
struct HasherProxy {
    using is_transparent = void;

    HasherLike hasher_like;

    mutable void const* op_key_ptr;
    mutable unsigned long long op_key_hash_code;

    constexpr unsigned long long operator()(
        ObjWrapper const& obj_wrapper) const;
};

template <meta::IsNonConstObjectType Elem,
          comparison::IsComparatorLike<Elem, Elem> ComparatorLike>
struct EqProxy {
    using is_transparent = void;

    ComparatorLike cmptr_like;

    mutable void const* op_key_ptr;
    mutable bool (*op_key_eq_elem_func)(
        EqProxy<Elem, ComparatorLike> const& eq_proxy, void const* op_key_ptr,
        void const* elem_ptr);

    constexpr bool operator()(ObjWrapper const& a, ObjWrapper const& b) const;
};

template <meta::IsNonConstObjectType Elem_,
          hash::IsHasherLike<Elem_> HasherLike_,
          comparison::IsComparatorLike<Elem_, Elem_> ComparatorLike_>
struct Cursor {
    using Elem           = Elem_;
    using HasherLike     = HasherLike_;
    using ComparatorLike = ComparatorLike_;

    using HashTable =
        std::unordered_multiset<ObjWrapper, HasherProxy<Elem, HasherLike>,
                                EqProxy<Elem, ComparatorLike>>;

    using Iterator = HashTable::iterator;

    Iterator iter;
    bool is_lb;

#if ZETA_Core_DebugEnable
    debug_utils::revision::Stamp stamp;
#endif

    constexpr Cursor() = default;

    constexpr Cursor(assoc_cntr::CursorLimit const& src_cursor);

    constexpr operator assoc_cntr::CursorLimit(this Cursor const& self);

    constexpr Cursor& operator=(Cursor const& src_cursor) = default;

    constexpr Cursor& operator=(assoc_cntr::CursorLimit const& src_cursor);

    constexpr bool operator==(Cursor const&) const = default;
    constexpr bool operator!=(Cursor const&) const = default;
};

template <meta::IsNonConstObjectType Elem_,
          hash::IsHasherLike<Elem_> HasherLike_,
          comparison::IsComparatorLike<Elem_, Elem_> ComparatorLike_>
struct Cntr {
    using Elem           = Elem_;
    using HasherLike     = HasherLike_;
    using ComparatorLike = ComparatorLike_;

    using HashTable =
        std::unordered_multiset<ObjWrapper, HasherProxy<Elem, HasherLike>,
                                EqProxy<Elem, ComparatorLike>>;

    using Cursor = Cursor<Elem, HasherLike, ComparatorLike>;

    HashTable hash_table;

#if ZETA_Core_DebugEnable
    debug_utils::revision::Stamp stamp;
#endif

    template <typename HasherLikeInitArg, typename ComparatorLikeInitArg>
    constexpr Cntr(HasherLikeInitArg&& hasher_like_init_arg,
                   ComparatorLikeInitArg&& cmptr_like_init_arg);

    constexpr ~Cntr();

    static constexpr meta::TypeWrapper<Elem> GetElemType(assoc_cntr::Tag);

    static constexpr meta::TypeWrapper<Cursor> GetCursorType(assoc_cntr::Tag);

    template <meta::IsAnySame<Cntr&, Cntr&&> TargetCntr>
    static constexpr assoc_cntr::capability::Flag
        GetStaticEnabledCapabilityFlag(assoc_cntr::Tag,
                                       meta::TypeWrapper<TargetCntr>);

    template <meta::IsAnySame<Cntr const&, Cntr const&&> TargetCntr>
    static constexpr assoc_cntr::capability::Flag
        GetStaticEnabledCapabilityFlag(assoc_cntr::Tag,
                                       meta::TypeWrapper<TargetCntr>);

    template <meta::IsAnySame<Cntr&, Cntr&&> TargetCntr>
    static constexpr assoc_cntr::capability::Flag
        GetStaticDisabledCapabilityFlag(assoc_cntr::Tag,
                                        meta::TypeWrapper<TargetCntr>);

    template <meta::IsAnySame<Cntr const&, Cntr const&&> TargetCntr>
    static constexpr assoc_cntr::capability::Flag
        GetStaticDisabledCapabilityFlag(assoc_cntr::Tag,
                                        meta::TypeWrapper<TargetCntr>);

    static constexpr assoc_cntr::capability::Flag
        GetDynamicEnabledCapabilityFlag(assoc_cntr::Tag);

    static constexpr assoc_cntr::capability::Flag
        GetDynamicDisabledCapabilityFlag(assoc_cntr::Tag);

    constexpr void* GetReferedInstPtr(this Cntr const& self, assoc_cntr::Tag);

    constexpr size_t GetElemCnt(this Cntr const& self, assoc_cntr::Tag);

    static constexpr size_t GetMaxElemCnt(assoc_cntr::Tag);

    constexpr void GetLBCursor(this Cntr const& self, assoc_cntr::Tag,
                               Cursor* dst_cursor);

    constexpr void GetRBCursor(this Cntr const& self, assoc_cntr::Tag,
                               Cursor* dst_cursor);

    constexpr void PeekL(this auto&& self, assoc_cntr::Tag, Cursor* dst_cursor,
                         resolving::Packet<Elem, Elem>* resolving_packet);

    constexpr void PeekR(this auto&& self, assoc_cntr::Tag, Cursor* dst_cursor,
                         resolving::Packet<Elem, Elem>* resolving_packet);

    constexpr void Derefer(this auto&& self, assoc_cntr::Tag,
                           Cursor const* pos_cursor,
                           resolving::Packet<Elem, Elem>* resolving_packet);

    template <typename Key>
    constexpr bool Find(this auto&& self, assoc_cntr::Tag, Key const& key,
                        Cursor* dst_cursor,
                        resolving::Packet<Elem, Elem>* resolving_packet);

    template <
        seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
    constexpr void Write(this meta::IsNonConstTypeWithoutReference auto&& self,
                         assoc_cntr::Tag, Cursor* pos_cursor,
                         ProviderInstOrRef&& provider, Cursor* dst_cursor);

    template <typename Key, seq_endpoint::provider::IsProviderInstOrRef<Elem>
                                ProviderInstOrRef>
    constexpr void Insert(this meta::IsNonConstTypeWithoutReference auto&& self,
                          assoc_cntr::Tag, Key const& key,
                          ProviderInstOrRef&& provider, Cursor* dst_cursor,
                          resolving::Packet<Elem, Elem>* resolving_packet);

    template <
        seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
    constexpr void PopL(this meta::IsNonConstTypeWithoutReference auto&& self,
                        assoc_cntr::Tag, size_t cnt,
                        AcceptorInstOrRef&& acceptor, Cursor* dst_cursor);

    template <
        seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
    constexpr void PopR(this meta::IsNonConstTypeWithoutReference auto&& self,
                        assoc_cntr::Tag, size_t cnt,
                        AcceptorInstOrRef&& acceptor, Cursor* dst_cursor);

    template <
        seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
    constexpr void Erase(this meta::IsNonConstTypeWithoutReference auto&& self,
                         assoc_cntr::Tag, Cursor* pos_cursor, size_t cnt,
                         AcceptorInstOrRef&& acceptor);

    template <
        seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
    constexpr void EraseAll(
        this meta::IsNonConstTypeWithoutReference auto&& self, assoc_cntr::Tag,
        AcceptorInstOrRef&& acceptor);

    constexpr void CopyCursor(this Cntr const& self, assoc_cntr::Tag,
                              Cursor const* src_cursor, Cursor* dst_cursor);

    constexpr bool AreEqualCursor(this Cntr const& self, assoc_cntr::Tag,
                                  Cursor const* cursor_a,
                                  Cursor const* cursor_b);

    constexpr void CursorStepL(this Cntr const& self, assoc_cntr::Tag,
                               Cursor* cursor);

    constexpr void CursorStepR(this Cntr const& self, assoc_cntr::Tag,
                               Cursor* cursor);

    constexpr void CursorAdvanceL(this Cntr const& self, assoc_cntr::Tag,
                                  Cursor* cursor, size_t step);

    constexpr void CursorAdvanceR(this Cntr const& self, assoc_cntr::Tag,
                                  Cursor* cursor, size_t step);
};

}  // namespace zeta::core::debug_hash_table
