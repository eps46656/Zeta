#pragma once

#include <zeta/core/lifecycle.hpp>
#include <zeta/core/meta.hpp>

namespace zeta::core::seq_endpoint {

enum struct Kind : unsigned char {
    Acceptor = 0b01,
    Provider = 0b10,
};

namespace acceptor {

using Tag = meta::AutoValueWrapper<Kind::Acceptor>;

template <typename Acceptor, typename Elem>
concept IsAcceptor =
    requires(Acceptor& acceptor, Tag tag, ptrdiff_t elem_stride, size_t cnt) {
        requires meta::IsNonQualType<Acceptor>;

        requires meta::IsNonConstObjectType<Elem>;

        requires meta::IsSame<
            meta::RemoveConstVolatileReference<decltype(acceptor.IsEnd(tag))>,
            bool>;

#pragma push_macro("TransferCase")
#define TransferCase(storage_semantics_name)                                \
    requires meta::IsSame<                                                  \
        meta::RemoveConstVolatileReference<decltype(acceptor.Transfer(      \
            tag,                                                            \
            lifecycle::StorageView<                                         \
                lifecycle::StorageSemantics::storage_semantics_name, Elem>{ \
                nullptr },                                                  \
            elem_stride, cnt))>,                                            \
        size_t>

        TransferCase(DestructingObjToMem);
        TransferCase(LeftObj);
        TransferCase(ConstLeftObj);
        TransferCase(RightObj);
        TransferCase(ConstRightObj);

#pragma pop_macro("TransferCase")
    };

template <typename T, typename Elem>
concept IsAcceptorInst = IsAcceptor<meta::RemoveConst<T>, Elem>;

template <typename T, typename Elem>
concept IsAcceptorInstOrRef = IsAcceptor<meta::RemoveConstReference<T>, Elem>;

template <typename T, typename Elem>
concept IsAcceptorRef =
    meta::IsReferenceType<T> && IsAcceptorInstOrRef<T, Elem>;

template <typename T, typename Elem>
concept IsAcceptorLike = IsAcceptorInstOrRef<meta::RemovePointer<T>, Elem>;

template <typename AcceptorInstOrRef>
constexpr decltype(auto) IsEnd(AcceptorInstOrRef&& acceptor);

template <typename AcceptorInstOrRef,
          lifecycle::IsSrcStorageView SrcStorageView>
constexpr decltype(auto) Transfer(AcceptorInstOrRef&& acceptor,
                                  SrcStorageView src, ptrdiff_t src_elem_stride,
                                  size_t cnt);

struct EmptyAcceptor {
    static constexpr bool IsEnd(Tag);

    template <lifecycle::IsSrcStorageView SrcStorageView>
    static constexpr size_t Transfer(Tag, SrcStorageView src,
                                     ptrdiff_t src_elem_stride, size_t cnt);
};

struct BasicAcceptor {
    static constexpr bool IsEnd(Tag);

    template <lifecycle::IsSrcStorageView SrcStorageView>
    static constexpr size_t Transfer(Tag, SrcStorageView src,
                                     ptrdiff_t src_elem_stride, size_t cnt);
};

template <typename T>
concept IsBasicAcceptor = meta::IsSame<T, BasicAcceptor>;

template <typename T>
concept IsBasicAcceptorInstOrRef =
    meta::IsSame<meta::RemoveConstReference<T>, BasicAcceptor>;

using ArchetypeAcceptor = BasicAcceptor;

}  // namespace acceptor

namespace provider {

using Tag = meta::AutoValueWrapper<Kind::Provider>;

template <typename Provider, typename Elem>
concept IsProvider =
    requires(Provider& provider, Tag tag, ptrdiff_t elem_stride, size_t cnt) {
        requires meta::IsNonQualType<Provider>;

        requires meta::IsObjectType<Elem>;

        requires meta::IsSame<
            meta::RemoveConstVolatileReference<decltype(provider.IsEnd(tag))>,
            bool>;

#pragma push_macro("TransferCase")
#define TransferCase(storage_semantics_name)                                \
    requires meta::IsSame<                                                  \
        meta::RemoveConstVolatileReference<decltype(provider.Transfer(      \
            tag,                                                            \
            lifecycle::StorageView<                                         \
                lifecycle::StorageSemantics::storage_semantics_name, Elem>{ \
                nullptr },                                                  \
            elem_stride, cnt))>,                                            \
        size_t>

        TransferCase(ConstructingMemToObj);
        TransferCase(LeftObj);
        TransferCase(RightObj);

#pragma pop_macro("TransferCase")
    };

template <typename T, typename Elem>
concept IsProviderInst = IsProvider<meta::RemoveConst<T>, Elem>;

template <typename T, typename Elem>
concept IsProviderInstOrRef = IsProvider<meta::RemoveConstReference<T>, Elem>;

template <typename T, typename Elem>
concept IsProviderRef =
    meta::IsReferenceType<T> && IsProviderInstOrRef<T, Elem>;

template <typename T, typename Elem>
concept IsProviderLike = IsProviderInstOrRef<meta::RemovePointer<T>, Elem>;

template <typename ProviderInstOrRef>
constexpr decltype(auto) IsEnd(ProviderInstOrRef&& provider);

template <typename ProviderInstOrRef,
          lifecycle::IsDstStorageView DstStorageView>
constexpr decltype(auto) Transfer(ProviderInstOrRef&& provider,
                                  DstStorageView dst, ptrdiff_t dst_elem_stride,
                                  size_t cnt);

struct EmptyProvider {
    static constexpr bool IsEnd(Tag);

    template <lifecycle::IsDstStorageView DstStorageView>
    static constexpr size_t Transfer(Tag, DstStorageView, ptrdiff_t, size_t);
};

struct BasicProvider {
    static constexpr bool IsEnd(Tag);

    template <lifecycle::IsDstStorageView DstStorageView>
    static constexpr size_t Transfer(Tag, DstStorageView dst,
                                     ptrdiff_t dst_elem_stride, size_t cnt);
};

template <typename Provider>
concept IsBasicProvider = meta::IsSame<Provider, BasicProvider>;

template <typename ProviderInstOrRef>
concept IsBasicProviderInstOrRef =
    meta::IsSame<meta::RemoveQual<ProviderInstOrRef>, BasicProvider>;

using ArchetypeProvider = BasicProvider;

}  // namespace provider

}  // namespace zeta::core::seq_endpoint
