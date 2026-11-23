#pragma once

#include <zeta/core/array.hpp>
#include <zeta/core/seq_cntr.hpp>
#include <zeta/core/seq_endpoint.hpp>

namespace zeta::core::seq_cntr_utils {

namespace acceptor {

template <seq_cntr::IsSeqCntrRef CntrRef>
struct Acceptor {
    using Elem = meta::GetTypeWrapperType<
        decltype(seq_cntr::GetElemType<meta::RemoveConstReference<CntrRef>>())>;

    using Cursor = meta::GetTypeWrapperType<
        decltype(seq_cntr::GetCursorType<
                 meta::RemoveConstReference<CntrRef>>())>;

    CntrRef cntr;
    Cursor cursor;
    size_t cnt;

    constexpr bool IsEnd(this Acceptor const& self,
                         seq_endpoint::acceptor::Tag);

    template <lifecycle::IsSrcStorageView SrcStorageView>
    constexpr size_t Transfer(this Acceptor& self, seq_endpoint::acceptor::Tag,
                              SrcStorageView src, ptrdiff_t src_elem_stride,
                              size_t cnt);
};

}  // namespace acceptor

namespace provider {

template <seq_cntr::IsSeqCntrRef CntrRef>
struct Provider {
    static_assert(meta::IsReferenceType<CntrRef>);

    using Elem = meta::GetTypeWrapperType<
        decltype(seq_cntr::GetElemType<meta::RemoveConstReference<CntrRef>>())>;

    using Cursor = meta::GetTypeWrapperType<
        decltype(seq_cntr::GetCursorType<
                 meta::RemoveConstReference<CntrRef>>())>;

    CntrRef cntr;
    Cursor cursor;
    size_t cnt;

    constexpr bool IsEnd(this Provider const& self,
                         seq_endpoint::provider::Tag);

    template <lifecycle::IsDstStorageView DstStorageView>
    constexpr size_t Transfer(this Provider& self, seq_endpoint::provider::Tag,
                              DstStorageView dst, ptrdiff_t dst_elem_stride,
                              size_t cnt);
};

}  // namespace provider

template <seq_cntr::IsSeqCntrInstOrRef DstSeqCntrInstOrRef,
          seq_cntr::IsSeqCntrInstOrRef SrcSeqCntrInstOrRef>
constexpr void RangeTransfer(DstSeqCntrInstOrRef&& dst_cntr,
                             SrcSeqCntrInstOrRef&& src_cntr, size_t dst_beg,
                             size_t src_beg, size_t cnt);

template <seq_cntr::IsSeqCntrInstOrRef DstSeqCntrInstOrRef,
          seq_cntr::IsSeqCntrInstOrRef SrcSeqCntrInstOrRef>
constexpr void Transfer(DstSeqCntrInstOrRef&& dst_cntr,
                        SrcSeqCntrInstOrRef&& src_cntr);

enum struct CapabilityKind : unsigned char {
    StaticEnable   = 0b0001,
    StaticDisable  = 0b0010,
    DynamicEnable  = 0b0100,
    DynamicDisable = 0b1000,

    SE = StaticEnable,
    SD = StaticDisable,
    DE = DynamicEnable,
    DD = DynamicDisable,
};

template <size_t ChannelCnt>
struct CapabilityFlagConfigurator {
#pragma push_macro("F")

// NOLINTNEXTLINE(cppcoreguidelines-macro-usage)
#define F(name, num, is_const) \
    array::Array<CapabilityKind, ChannelCnt> const name;

    ZETA_Core_SeqCntr_Capability_XMacro(F, );

#pragma pop_macro("F")

    constexpr seq_cntr::capability::Flag BuildFlag(
        this CapabilityFlagConfigurator const& self, size_t channel_idx,
        CapabilityKind capability_kind);
};

}  // namespace zeta::core::seq_cntr_utils
