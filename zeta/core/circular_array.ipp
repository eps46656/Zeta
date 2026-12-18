#pragma once

#include <zeta/core/circular_array.hpp>
#include <zeta/core/comparison.hpp>
#include <zeta/core/comparison_utils.ipp>
#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/debug_utils/lifecycle_sanity.ipp>
#include <zeta/core/debug_utils/revision.ipp>
#include <zeta/core/define.hpp>
#include <zeta/core/integral.hpp>
#include <zeta/core/lifecycle.ipp>
#include <zeta/core/meta.hpp>
#include <zeta/core/seq_cntr.hpp>
#include <zeta/core/seq_cntr.ipp>
#include <zeta/core/seq_endpoint.ipp>
#include <zeta/core/utils.hpp>
#include <zeta/core/utils.ipp>

ZETA_Core_ClangdPreambleBarrier;

namespace zeta::core {

constexpr circular_array::Cursor::Cursor(
    seq_cntr::CursorLimit const& src_cursor) {
    *this = src_cursor;
}

constexpr circular_array::Cursor::operator seq_cntr::CursorLimit(
    this Cursor const& self) {
    seq_cntr::CursorLimit ret;

    mem_ops::MemCopy(&ret, &self, sizeof(Cursor));

    return ret;
}

constexpr circular_array::Cursor& circular_array::Cursor::operator=(
    seq_cntr::CursorLimit const& src_cursor) {
    mem_ops::MemCopy(this, &src_cursor, sizeof(Cursor));
    return *this;
}
constexpr size_t circular_array::RotIdx(size_t rot, size_t idx,
                                        size_t slot_cnt) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(0 < slot_cnt);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(rot < slot_cnt);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(idx < slot_cnt);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(slot_cnt <= ZETA_Core_max_capacity);

    size_t k{ rot + idx };

    return k < slot_cnt ? k : k - slot_cnt;
}

template <meta::IsObjectType Elem>
constexpr Elem* circular_array::ReferElem(Elem* data, size_t elem_stride,
                                          size_t slot_cnt, size_t rot,
                                          size_t idx) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(data != nullptr);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(0 < elem_stride);

    return ptr_utils::PtrByteInc(data,
                                 elem_stride * (RotIdx)(rot, idx, slot_cnt));
}

constexpr size_t circular_array::GetLongestContPred(size_t elem_cnt,
                                                    size_t slot_cnt, size_t rot,
                                                    size_t idx) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(rot == 0 || rot < slot_cnt);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(idx <= elem_cnt);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(elem_cnt <= slot_cnt);

    size_t k{ slot_cnt - rot };

    size_t ret{ idx <= k ? idx : idx - k };

    return ret;
}

template <meta::IsObjectType Elem>
constexpr pair::Pair<Elem*, size_t>
circular_array::ReferElemWithLongestContPred(Elem* data, size_t elem_stride,
                                             size_t elem_cnt, size_t slot_cnt,
                                             size_t rot, size_t idx) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(data != nullptr);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(rot == 0 || rot < slot_cnt);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(idx < elem_cnt);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(elem_cnt <= slot_cnt);

    size_t k{ slot_cnt - rot };

    if (idx < k) {
        return { ptr_utils::PtrByteInc(data, elem_stride * (rot + idx)),
                 idx + 1 };
    }

    return { ptr_utils::PtrByteInc(data, elem_stride * (idx - k)),
             idx - k + 1 };
}

constexpr size_t circular_array::GetLongestContSucr(size_t elem_cnt,
                                                    size_t slot_cnt, size_t rot,
                                                    size_t idx) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(rot == 0 || rot < slot_cnt);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(idx <= elem_cnt);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(elem_cnt <= slot_cnt);

    size_t k{ slot_cnt - rot };

    size_t ret{ (elem_cnt <= k || k <= idx) ? elem_cnt - idx : k - idx };

    return ret;
}

template <meta::IsObjectType Elem>
constexpr pair::Pair<Elem*, size_t>
circular_array::ReferElemWithLongestContSucr(Elem* data, size_t elem_stride,
                                             size_t elem_cnt, size_t slot_cnt,
                                             size_t rot, size_t idx) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(data != nullptr);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(rot == 0 || rot < slot_cnt);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(idx < elem_cnt);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(elem_cnt <= slot_cnt);

    size_t rot_idx{ rot + idx };

    if (slot_cnt <= rot_idx) {
        return { ptr_utils::PtrByteInc(data,
                                       elem_stride * (rot_idx - slot_cnt)),
                 elem_cnt - idx };
    }

    size_t k{ slot_cnt - rot };

    if (elem_cnt < k) { k = elem_cnt; }

    return { ptr_utils::PtrByteInc(data, elem_stride * rot_idx), k - idx };
}

namespace circular_array::detail {

constexpr unsigned long long data_lifecycle_sanity_token_{ 0x2F1A55B0BE06E719 };

constexpr unsigned long long elem_lifecycle_sanity_token_{ 0xAC5C479C78946D39 };

template <meta::IsObjectType Elem>
constexpr void CheckCntr_  // NOLINT(misc-use-internal-linkage)
    (Cntr<Elem> const& self) {
    Elem* data{ self.data };
    constexpr size_t elem_size{ sizeof(Elem) };
    size_t elem_stride{ self.elem_stride };
    size_t elem_cnt{ self.elem_cnt };
    size_t slot_cnt{ self.slot_cnt };
    size_t rot{ self.rot };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(0 < elem_size);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(elem_size <= elem_stride);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(elem_cnt <= slot_cnt);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(slot_cnt <= ZETA_Core_max_capacity);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(slot_cnt == 0 ? rot == 0
                                                          : rot < slot_cnt);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(data != nullptr || slot_cnt == 0);
}

template <meta::IsObjectType Elem>
constexpr void CheckCursor_  // NOLINT(misc-use-internal-linkage)
    (Cntr<Elem> const& self, Cursor const* cursor) {
    (CheckCntr_)(self);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(cursor != nullptr);

#if ZETA_Core_DebugEnable
    ZETA_Core_DebugUtils_Diag_PromiseAssert(self.stamp == cursor->stamp);
#endif

    size_t elem_cnt{ self.elem_cnt };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        seq_cntr::op_check::CanRefer(cursor->idx, 1, elem_cnt));
}

enum struct Direction_ : unsigned char {
    L = 0,
    R = 1,
};

template <Direction_ direction, lifecycle::IsDstStorageView DstStorageView,
          lifecycle::IsSrcStorageView SrcStorageView>
constexpr void DataTransfer_(meta::ValueWrapper<Direction_, direction>,
                             DstStorageView dst_data, SrcStorageView src_data,
                             size_t dst_elem_stride, size_t src_elem_stride,
                             size_t dst_slot_cnt, size_t src_slot_cnt,
                             size_t dst_phy_idx, size_t src_phy_idx,
                             size_t cnt) {
    using DstElem = DstStorageView::Obj;
    using SrcElem = SrcStorageView::Obj;

    ZETA_Core_DebugUtils_Diag_PromiseAssert(!dst_data.IsNull());
    ZETA_Core_DebugUtils_Diag_PromiseAssert(!src_data.IsNull());

    ZETA_Core_DebugUtils_Diag_PromiseAssert(0 < dst_elem_stride);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(0 < src_elem_stride);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_phy_idx < dst_slot_cnt);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(src_phy_idx < src_slot_cnt);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_slot_cnt <
                                            ZETA_Core_max_capacity);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(src_slot_cnt <
                                            ZETA_Core_max_capacity);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(0 < cnt);

    DstElem* dst_end{ ptr_utils::PtrByteInc(dst_data.ptr,
                                            dst_elem_stride * dst_slot_cnt) };

    SrcElem* src_end{ ptr_utils::PtrByteInc(src_data.ptr,
                                            src_elem_stride * src_slot_cnt) };

    if constexpr (direction == Direction_::L) {
        ++dst_phy_idx;
        ++src_phy_idx;
    } else if constexpr (direction == Direction_::R) {
    } else {
        static_assert(false);
    }

    DstElem* dst_elem{ ptr_utils::PtrByteInc(dst_data.ptr,
                                             dst_elem_stride * dst_phy_idx) };

    SrcElem* src_elem{ ptr_utils::PtrByteInc(src_data.ptr,
                                             src_elem_stride * src_phy_idx) };

    for (;;) {
        size_t cur_cnt;

        if constexpr (direction == Direction_::L) {
            cur_cnt = comparison_utils::BasicMin(cnt, dst_phy_idx, src_phy_idx);
        } else if constexpr (direction == Direction_::R) {
            cur_cnt = comparison_utils::BasicMin(
                cnt, dst_slot_cnt - dst_phy_idx, src_slot_cnt - src_phy_idx);
        } else {
            static_assert(false);
        }

        if constexpr (direction == Direction_::L) {
            for (size_t i{ cur_cnt }; 0 < i; --i) {
                dst_elem = ptr_utils::PtrByteDec(dst_elem, dst_elem_stride);
                src_elem = ptr_utils::PtrByteDec(src_elem, src_elem_stride);
                lifecycle::StorageTransfer(DstStorageView{ dst_elem },
                                           SrcStorageView{ src_elem });
            }
        } else if constexpr (direction == Direction_::R) {
            for (size_t i{ cur_cnt }; 0 < i; --i) {
                lifecycle::StorageTransfer(DstStorageView{ dst_elem },
                                           SrcStorageView{ src_elem });
                dst_elem = ptr_utils::PtrByteInc(dst_elem, dst_elem_stride);
                src_elem = ptr_utils::PtrByteInc(src_elem, src_elem_stride);
            }
        } else {
            static_assert(false);
        }

        cnt -= cur_cnt;

        if (cnt == 0) { break; }

        if constexpr (direction == Direction_::L) {
            if (dst_data.ptr == dst_elem) {
                dst_phy_idx = dst_slot_cnt;
                dst_elem    = dst_end;
            } else {
                dst_phy_idx -= cur_cnt;
            }

            if (src_data.ptr == src_elem) {
                src_phy_idx = src_slot_cnt;
                src_elem    = src_end;
            } else {
                src_phy_idx -= cur_cnt;
            }
        } else if constexpr (direction == Direction_::R) {
            if (dst_elem == dst_end) {
                dst_phy_idx = 0;
                dst_elem    = dst_data.ptr;
            } else {
                dst_phy_idx += cur_cnt;
            }

            if (src_elem == src_end) {
                src_phy_idx = 0;
                src_elem    = src_data.ptr;
            } else {
                src_phy_idx += cur_cnt;
            }
        } else {
            static_assert(false);
        }
    }
}

template <
    meta::IsAnySame<seq_endpoint::acceptor::Tag, seq_endpoint::provider::Tag>
        EndpointTag,
    lifecycle::IsStorageView StorageView, typename Endpoint>
constexpr void EndpointTransfer_(EndpointTag, StorageView data,
                                 size_t elem_stride, size_t slot_cnt,
                                 size_t phy_idx, size_t cnt,
                                 Endpoint&& endpoint) {
    using Elem = StorageView::Obj;

    ZETA_Core_DebugUtils_Diag_PromiseAssert(!data.IsNull());
    ZETA_Core_DebugUtils_Diag_PromiseAssert(0 < elem_stride);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(phy_idx < slot_cnt);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(slot_cnt < ZETA_Core_max_capacity);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(0 < cnt);

    Elem* elem{ ptr_utils::PtrByteInc(data.ptr, elem_stride * phy_idx) };

    for (;;) {
        size_t cur_cnt{ comparison_utils::BasicMin(cnt, slot_cnt - phy_idx) };

        if constexpr (meta::IsSame<EndpointTag, seq_endpoint::acceptor::Tag>) {
            seq_endpoint::acceptor::Transfer(
                endpoint, StorageView{ elem },
                static_cast<ptrdiff_t>(elem_stride), cur_cnt);
        } else if constexpr (meta::IsSame<EndpointTag,
                                          seq_endpoint::provider::Tag>) {
            seq_endpoint::provider::Transfer(
                endpoint, StorageView{ elem },
                static_cast<ptrdiff_t>(elem_stride), cur_cnt);
        } else {
            static_assert(false);
        }

        cnt -= cur_cnt;
        if (cnt == 0) { break; }

        phy_idx = 0;
        elem    = data.ptr;
    }
}

}  // namespace circular_array::detail

template <typename DstCntr, typename SrcCntr>
constexpr void circular_array::SegTransfer(DstCntr&& dst_cntr,
                                           SrcCntr&& src_cntr, size_t dst_beg,
                                           size_t src_beg, size_t cnt)
    requires requires {
        requires IsCntr<meta::RemoveConstVolatileReference<DstCntr>>;
        requires IsCntr<meta::RemoveConstVolatileReference<SrcCntr>>;
    }
{
    using DstElem = meta::RemoveConst<typename DstCntr::Elem>;
    using SrcElem = meta::RemoveConst<typename SrcCntr::Elem>;

    using DstStorageView = lifecycle::ForwardStorageView<DstCntr, DstElem>;
    using SrcStorageView = lifecycle::ForwardStorageView<SrcCntr, SrcElem>;

    detail::CheckCntr_(dst_cntr);
    detail::CheckCntr_(src_cntr);

    DstElem* dst_data{ dst_cntr.data };
    size_t dst_elem_stride{ dst_cntr.elem_stride };
    size_t dst_elem_cnt{ dst_cntr.elem_cnt };
    size_t dst_slot_cnt{ dst_cntr.slot_cnt };
    size_t dst_rot{ dst_cntr.rot };

    SrcElem* src_data{ src_cntr.data };
    size_t src_elem_stride{ src_cntr.elem_stride };
    size_t src_elem_cnt{ src_cntr.elem_cnt };
    size_t src_slot_cnt{ src_cntr.slot_cnt };
    size_t src_rot{ src_cntr.rot };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        seq_cntr::op_check::CanDerefer(dst_beg, cnt, dst_elem_cnt));
    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        seq_cntr::op_check::CanDerefer(src_beg, cnt, src_elem_cnt));

    if (cnt == 0) { return; }

    if (&dst_cntr != &src_cntr) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            !ZETA_Core_AreOverlapped(dst_data, dst_data + dst_slot_cnt,
                                     src_data, src_data + src_slot_cnt));

        goto VEC_FW_COPY;
    }

    if (dst_beg < src_beg) { goto VEC_FW_COPY; }

    if (src_beg < dst_beg) { goto VEC_BW_MOVE; }

    return;

VEC_FW_COPY:
    {
        detail::DataTransfer_(meta::AutoValueWrapper<detail::Direction_::R>{},
                              DstStorageView{ dst_data },
                              SrcStorageView{ src_data }, dst_elem_stride,
                              src_elem_stride, dst_slot_cnt, src_slot_cnt,
                              (RotIdx)(dst_rot, dst_beg, dst_slot_cnt),
                              (RotIdx)(src_rot, src_beg, src_slot_cnt), cnt);

        return;
    }

VEC_BW_MOVE:
    {
        detail::DataTransfer_(meta::AutoValueWrapper<detail::Direction_::L>{},
                              DstStorageView{ dst_data },
                              SrcStorageView{ src_data }, dst_elem_stride,
                              src_elem_stride, dst_slot_cnt, src_slot_cnt,
                              (RotIdx)(dst_rot, dst_beg, dst_slot_cnt),
                              (RotIdx)(src_rot, src_beg, src_slot_cnt), cnt);

        return;
    }
}

template <meta::IsObjectType Elem>
constexpr meta::TypeWrapper<Elem> circular_array::Cntr<Elem>::GetElemType(
    seq_cntr::Tag) {
    return {};
}

template <meta::IsObjectType Elem>
constexpr meta::TypeWrapper<circular_array::Cursor>
circular_array::Cntr<Elem>::GetCursorType(seq_cntr::Tag) {
    return {};
}

template <meta::IsObjectType Elem>
template <
    meta::IsAnySame<circular_array::Cntr<Elem>&, circular_array::Cntr<Elem>&&>
        TargetCntr>
constexpr seq_cntr::capability::Flag
circular_array::Cntr<Elem>::GetStaticEnabledCapabilityFlag(
    seq_cntr::Tag, meta::TypeWrapper<TargetCntr>) {
    return seq_cntr::capability::FlagBuilder{
        .GetElemCnt{ true },
        .GetMaxElemCnt{ true },

        .GetLBCursor{ true },
        .GetRBCursor{ true },

        .PeekL{ true },
        .PeekR{ true },

        .Refer{ true },
        .Derefer{ true },

        .Read{ true },
        .Write{ true },
        .ReadWrite{ true },

        .PushL{ true },
        .PushR{ true },
        .Insert{ true },

        .PopL{ true },
        .PopR{ true },
        .Erase{ true },
        .EraseAll{ true },

        .CopyCursor{ true },

        .AreEqualCursor{ true },
        .CompareCursor{ true },
        .GetCursorDist{ true },
        .GetCursorIdx{ true },

        .CursorStepL{ true },
        .CursorStepR{ true },

        .CursorAdvanceL{ true },
        .CursorAdvanceR{ true },
    }();
}

template <meta::IsObjectType Elem>
template <meta::IsAnySame<circular_array::Cntr<Elem> const&,
                          circular_array::Cntr<Elem> const&&>
              TargetCntr>
constexpr seq_cntr::capability::Flag
circular_array::Cntr<Elem>::GetStaticEnabledCapabilityFlag(
    seq_cntr::Tag, meta::TypeWrapper<TargetCntr>) {
    return (GetStaticEnabledCapabilityFlag)(seq_cntr::Tag{},
                                            meta::TypeWrapper<Cntr&>{}) &
           seq_cntr::capability::const_cap_flag;
}

template <meta::IsObjectType Elem>
template <
    meta::IsAnySame<circular_array::Cntr<Elem>&, circular_array::Cntr<Elem>&&>
        TargetCntr>
constexpr seq_cntr::capability::Flag
circular_array::Cntr<Elem>::GetStaticDisabledCapabilityFlag(
    seq_cntr::Tag, meta::TypeWrapper<TargetCntr>) {
    return seq_cntr::capability::empty_cap_flag;
}

template <meta::IsObjectType Elem>
template <meta::IsAnySame<circular_array::Cntr<Elem> const&,
                          circular_array::Cntr<Elem> const&&>
              TargetCntr>
constexpr seq_cntr::capability::Flag
circular_array::Cntr<Elem>::GetStaticDisabledCapabilityFlag(
    seq_cntr::Tag, meta::TypeWrapper<TargetCntr>) {
    return seq_cntr::capability::non_const_cap_flag;
}

template <meta::IsObjectType Elem>
constexpr seq_cntr::capability::Flag
circular_array::Cntr<Elem>::GetDynamicEnabledCapabilityFlag(seq_cntr::Tag) {
    return seq_cntr::capability::empty_cap_flag;
}

template <meta::IsObjectType Elem>
constexpr seq_cntr::capability::Flag
circular_array::Cntr<Elem>::GetDynamicDisabledCapabilityFlag(seq_cntr::Tag) {
    return seq_cntr::capability::empty_cap_flag;
}

template <meta::IsObjectType Elem>
constexpr void* circular_array::Cntr<Elem>::GetReferedInstPtr(
    this Cntr const& self, seq_cntr::Tag) {
    detail::CheckCntr_(self);

    return const_cast<void*>(static_cast<void const*>(&self));
}

template <meta::IsObjectType Elem>
constexpr size_t circular_array::Cntr<Elem>::GetElemStride(
    this Cntr const& self, seq_cntr::Tag) {
    detail::CheckCntr_(self);

    return self.elem_stride;
}

template <meta::IsObjectType Elem>
constexpr size_t circular_array::Cntr<Elem>::GetIdxOffset(this Cntr const& self,
                                                          seq_cntr::Tag) {
    detail::CheckCntr_(self);

    return self.rot;
}

template <meta::IsObjectType Elem>
constexpr size_t circular_array::Cntr<Elem>::GetElemCnt(this Cntr const& self,
                                                        seq_cntr::Tag) {
    detail::CheckCntr_(self);

    return self.elem_cnt;
}

template <meta::IsObjectType Elem>
constexpr size_t circular_array::Cntr<Elem>::GetMaxElemCnt(
    this Cntr const& self, seq_cntr::Tag) {
    detail::CheckCntr_(self);

    return self.slot_cnt;
}

template <meta::IsObjectType Elem>
constexpr void circular_array::Cntr<Elem>::GetLBCursor(this Cntr const& self,
                                                       seq_cntr::Tag,
                                                       Cursor* dst_cursor) {
    detail::CheckCntr_(self);

    if (dst_cursor == nullptr) { return; }

    dst_cursor->idx = static_cast<size_t>(-1);

#if ZETA_Core_DebugEnable
    dst_cursor->stamp = self.stamp;
#endif
}

template <meta::IsObjectType Elem>
constexpr void circular_array::Cntr<Elem>::GetRBCursor(this Cntr const& self,
                                                       seq_cntr::Tag,
                                                       Cursor* dst_cursor) {
    detail::CheckCntr_(self);

    if (dst_cursor == nullptr) { return; }

    dst_cursor->idx = self.elem_cnt;

#if ZETA_Core_DebugEnable
    dst_cursor->stamp = self.stamp;
#endif
}

template <meta::IsObjectType Elem>
constexpr void circular_array::Cntr<Elem>::PeekL(
    this auto&& self, seq_cntr::Tag, Cursor* dst_cursor,
    resolving::Packet<meta::RemoveConst<Elem>, meta::RemoveConst<Elem>>*
        resolving_packet) {
    detail::CheckCntr_(self);

    Elem* data{ self.data };
    size_t elem_stride{ self.elem_stride };
    size_t elem_cnt{ self.elem_cnt };
    size_t slot_cnt{ self.slot_cnt };
    size_t rot{ self.rot };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_cursor != nullptr ||
                                            resolving_packet != nullptr);

    if (resolving_packet != nullptr) {
        resolving_packet->AssertResultIsNotResolved();
    }

    if (dst_cursor != nullptr) {
        dst_cursor->idx = 0;

#if ZETA_Core_DebugEnable
        dst_cursor->stamp = self.stamp;
#endif
    }

    if (resolving_packet == nullptr) { return; }

    Elem* elem{ elem_cnt == 0
                    ? nullptr
                    : (ReferElem)(data, elem_stride, slot_cnt, rot, 0) };

    if (elem == nullptr) {
        resolving_packet->state.resolved = true;
    } else {
        resolving_packet->ResolveFromView(
            lifecycle::ForwardStorageView<decltype(self), Elem>{ elem },
            meta::AutoValueWrapper<true>{}, meta::AutoValueWrapper<true>{});
    }
}

template <meta::IsObjectType Elem>
constexpr void circular_array::Cntr<Elem>::PeekR(
    this auto&& self, seq_cntr::Tag, Cursor* dst_cursor,
    resolving::Packet<meta::RemoveConst<Elem>, meta::RemoveConst<Elem>>*
        resolving_packet) {
    detail::CheckCntr_(self);

    Elem* data{ self.data };
    size_t elem_stride{ self.elem_stride };
    size_t elem_cnt{ self.elem_cnt };
    size_t slot_cnt{ self.slot_cnt };
    size_t rot{ self.rot };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_cursor != nullptr ||
                                            resolving_packet != nullptr);

    if (resolving_packet != nullptr) {
        resolving_packet->AssertResultIsNotResolved();
    }

    if (dst_cursor != nullptr) {
        dst_cursor->idx = elem_cnt - 1;

#if ZETA_Core_DebugEnable
        dst_cursor->stamp = self.stamp;
#endif
    }

    if (resolving_packet == nullptr) { return; }

    Elem* elem{ elem_cnt == 0 ? nullptr
                              : (ReferElem)(data, elem_stride, slot_cnt, rot,
                                            elem_cnt - 1) };

    if (elem == nullptr) {
        resolving_packet->state.resolved = true;
    } else {
        resolving_packet->ResolveFromView(
            lifecycle::ForwardStorageView<decltype(self), Elem>{ elem },
            meta::AutoValueWrapper<true>{}, meta::AutoValueWrapper<true>{});
    }
}

template <meta::IsObjectType Elem>
constexpr void circular_array::Cntr<Elem>::Refer(
    this auto&& self, seq_cntr::Tag, size_t idx, Cursor* dst_cursor,
    resolving::Packet<meta::RemoveConst<Elem>, meta::RemoveConst<Elem>>*
        resolving_packet) {
    detail::CheckCntr_(self);

    Elem* data{ self.data };
    size_t elem_stride{ self.elem_stride };
    size_t elem_cnt{ self.elem_cnt };
    size_t slot_cnt{ self.slot_cnt };
    size_t rot{ self.rot };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        seq_cntr::op_check::CanRefer(idx, 1, elem_cnt));

    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_cursor != nullptr ||
                                            resolving_packet != nullptr);

    if (resolving_packet != nullptr) {
        resolving_packet->AssertResultIsNotResolved();
    }

    if (dst_cursor != nullptr) {
        dst_cursor->idx = idx;

#if ZETA_Core_DebugEnable
        dst_cursor->stamp = self.stamp;
#endif
    }

    if (resolving_packet == nullptr) { return; }

    Elem* elem{ idx < elem_cnt
                    ? (ReferElem)(data, elem_stride, slot_cnt, rot, idx)
                    : nullptr };

    if (elem == nullptr) {
        resolving_packet->state.resolved = true;
    } else {
        resolving_packet->ResolveFromView(
            lifecycle::ForwardStorageView<decltype(self), Elem>{ elem },
            meta::AutoValueWrapper<true>{}, meta::AutoValueWrapper<true>{});
    }
}

template <meta::IsObjectType Elem>
constexpr void circular_array::Cntr<Elem>::Derefer(
    this auto&& self, seq_cntr::Tag, Cursor const* pos_cursor,
    resolving::Packet<meta::RemoveConst<Elem>, meta::RemoveConst<Elem>>*
        resolving_packet) {
    detail::CheckCursor_(self, pos_cursor);

    Elem* data{ self.data };
    size_t elem_stride{ self.elem_stride };
    size_t elem_cnt{ self.elem_cnt };
    size_t slot_cnt{ self.slot_cnt };
    size_t rot{ self.rot };

    size_t idx{ pos_cursor->idx };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(resolving_packet != nullptr);

    resolving_packet->AssertResultIsNotResolved();

    Elem* elem{ idx < elem_cnt
                    ? (ReferElem)(data, elem_stride, slot_cnt, rot, idx)
                    : nullptr };

    if (elem == nullptr) {
        resolving_packet->state.resolved = true;
    } else {
        resolving_packet->ResolveFromView(
            lifecycle::ForwardStorageView<decltype(self), Elem>{ elem },
            meta::AutoValueWrapper<true>{}, meta::AutoValueWrapper<true>{});
    }
}

namespace circular_array::detail {

enum struct ReadWriteOp_ : unsigned char {
    Read,
    Write,
    ReadWrite,
};

template <lifecycle::StorageSemantics cntr_semantics, meta::IsObjectType Elem,
          ReadWriteOp_ op,
          typename Endpoint>
constexpr void ReadWrite_  // NOLINT(misc-use-internal-linkage)
    (meta::ValueWrapper<lifecycle::StorageSemantics, cntr_semantics>,
     Cntr<Elem>& self, meta::ValueWrapper<ReadWriteOp_, op>, size_t idx,
     size_t cnt, Endpoint&& endpoint, Cursor* dst_cursor)
    requires requires {
        requires(cntr_semantics == lifecycle::StorageSemantics::LeftObj ||
                 cntr_semantics == lifecycle::StorageSemantics::ConstLeftObj ||
                 cntr_semantics == lifecycle::StorageSemantics::RightObj ||
                 cntr_semantics == lifecycle::StorageSemantics::ConstRightObj);

        requires(op == ReadWriteOp_::Read || op == ReadWriteOp_::Write ||
                 op == ReadWriteOp_::ReadWrite);

        requires meta::Implies(
            op == ReadWriteOp_::Read,
            seq_endpoint::acceptor::IsAcceptorInstOrRef<Endpoint, Elem>);

        requires meta::Implies(
            op == ReadWriteOp_::Write,
            seq_endpoint::provider::IsProviderInstOrRef<Endpoint, Elem>);

        requires meta::Implies(
            op == ReadWriteOp_::ReadWrite,
            seq_endpoint::acceptor::IsAcceptorInstOrRef<Endpoint, Elem>);
    }
{
    (CheckCntr_)(self);

    Elem* data{ self.data };
    size_t elem_stride{ self.elem_stride };
    size_t elem_cnt{ self.elem_cnt };
    size_t slot_cnt{ self.slot_cnt };
    size_t rot{ self.rot };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        seq_cntr::op_check::CanDerefer(idx, cnt, elem_cnt));

    if constexpr ((op == ReadWriteOp_::Write ||
                   op == ReadWriteOp_::ReadWrite) &&
                  (cntr_semantics == lifecycle::StorageSemantics::LeftObj ||
                   cntr_semantics == lifecycle::StorageSemantics::RightObj)) {
#if ZETA_Core_DebugEnable
        self.stamp = debug_utils::revision::GetStamp();
#endif
    }

    if constexpr (op == ReadWriteOp_::Read || op == ReadWriteOp_::ReadWrite) {
        (EndpointTransfer_)(
            seq_endpoint::acceptor::Tag{},
            lifecycle::StorageView<cntr_semantics, Elem>{ data }, elem_stride,
            slot_cnt, (RotIdx)(rot, idx, slot_cnt), cnt, endpoint);
    } else if constexpr (op == ReadWriteOp_::Write) {
        (EndpointTransfer_)(
            seq_endpoint::provider::Tag{},
            lifecycle::StorageView<cntr_semantics, Elem>{ data }, elem_stride,
            slot_cnt, (RotIdx)(rot, idx, slot_cnt), cnt, endpoint);
    } else {
        static_assert(false);
    }

    idx += cnt;

    if (dst_cursor != nullptr) {
        dst_cursor->idx = idx;

#if ZETA_Core_DebugEnable
        dst_cursor->stamp = self.stamp;
#endif
    }
}

}  // namespace circular_array::detail

template <meta::IsObjectType Elem>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void circular_array::Cntr<Elem>::Read(this auto&& self, seq_cntr::Tag,
                                                Cursor const* pos_cursor,
                                                size_t cnt,
                                                AcceptorInstOrRef&& acceptor,
                                                Cursor* dst_cursor) {
    detail::CheckCursor_(self, pos_cursor);

    detail::ReadWrite_(
        meta::AutoValueWrapper<
            lifecycle::InferStorageSemanticsFromReference<decltype(self)>>{},
        self, meta::AutoValueWrapper<detail::ReadWriteOp_::Read>{},
        pos_cursor->idx, cnt, acceptor, dst_cursor);

#if ZETA_Core_DebugEnable
    pos_cursor->stamp = self.stamp;
#endif
}

template <meta::IsObjectType Elem>
template <seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
constexpr void circular_array::Cntr<Elem>::Write(
    this meta::IsNonConstTypeWithoutReference auto&& self, seq_cntr::Tag,
    Cursor const* pos_cursor, size_t cnt, ProviderInstOrRef&& provider,
    Cursor* dst_cursor) {
    detail::CheckCursor_(self, pos_cursor);

    detail::ReadWrite_(
        meta::AutoValueWrapper<
            lifecycle::InferStorageSemanticsFromReference<decltype(self)>>{},
        self, meta::AutoValueWrapper<detail::ReadWriteOp_::Write>{},
        pos_cursor->idx, cnt, provider, dst_cursor);

#if ZETA_Core_DebugEnable
    pos_cursor->stamp = self.stamp;
#endif
}

template <meta::IsObjectType Elem>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void circular_array::Cntr<Elem>::ReadWrite(
    this meta::IsNonConstTypeWithoutReference auto&& self, seq_cntr::Tag,
    Cursor const* pos_cursor, size_t cnt, AcceptorInstOrRef&& acceptor,
    Cursor* dst_cursor) {
    detail::CheckCursor_(self, pos_cursor);

    detail::ReadWrite_(
        meta::AutoValueWrapper<
            lifecycle::InferStorageSemanticsFromReference<decltype(self)>>{},
        self, meta::AutoValueWrapper<detail::ReadWriteOp_::ReadWrite>{},
        pos_cursor->idx, cnt, acceptor, dst_cursor);

#if ZETA_Core_DebugEnable
    pos_cursor->stamp = self.stamp;
#endif
}

template <meta::IsObjectType Elem>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void circular_array::Cntr<Elem>::IdxRead(
    this auto&& self, size_t idx, size_t cnt, AcceptorInstOrRef&& acceptor) {
    detail::ReadWrite_(
        meta::AutoValueWrapper<
            lifecycle::InferStorageSemanticsFromReference<decltype(self)>>{},
        self, meta::AutoValueWrapper<detail::ReadWriteOp_::Read>{}, idx, cnt,
        acceptor, nullptr);
}

template <meta::IsObjectType Elem>
template <seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
constexpr void circular_array::Cntr<Elem>::IdxWrite(
    this meta::IsNonConstTypeWithoutReference auto&& self, size_t idx,
    size_t cnt, ProviderInstOrRef&& provider) {
    detail::ReadWrite_(
        meta::AutoValueWrapper<
            lifecycle::InferStorageSemanticsFromReference<decltype(self)>>{},
        self, meta::AutoValueWrapper<detail::ReadWriteOp_::Write>{}, idx, cnt,
        provider, nullptr);
}

template <meta::IsObjectType Elem>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void circular_array::Cntr<Elem>::IdxReadWrite(
    this meta::IsNonConstTypeWithoutReference auto&& self, size_t idx,
    size_t cnt, AcceptorInstOrRef&& acceptor) {
    detail::ReadWrite_(
        meta::AutoValueWrapper<
            lifecycle::InferStorageSemanticsFromReference<decltype(self)>>{},
        self, meta::AutoValueWrapper<detail::ReadWriteOp_::ReadWrite>{}, idx,
        cnt, acceptor, nullptr);
}

template <meta::IsObjectType Elem>
template <seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
constexpr void circular_array::Cntr<Elem>::PushL(
    this meta::IsNonConstTypeWithoutReference auto&& self, seq_cntr::Tag,
    size_t cnt, ProviderInstOrRef&& provider, Cursor* dst_beg_cursor,
    Cursor* dst_end_cursor) {
    detail::CheckCntr_(self);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_beg_cursor == nullptr ||
                                            dst_end_cursor == nullptr ||
                                            dst_beg_cursor != dst_end_cursor);

    self.IdxInsert(0, cnt, provider);

    if (dst_beg_cursor != nullptr) {
        dst_beg_cursor->idx = 0;

#if ZETA_Core_DebugEnable
        dst_beg_cursor->stamp = self.stamp;
#endif
    }

    if (dst_end_cursor != nullptr) {
        dst_end_cursor->idx = cnt;

#if ZETA_Core_DebugEnable
        dst_end_cursor->stamp = self.stamp;
#endif
    }
}

template <meta::IsObjectType Elem>
template <seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
constexpr void circular_array::Cntr<Elem>::PushR(
    this meta::IsNonConstTypeWithoutReference auto&& self, seq_cntr::Tag,
    size_t cnt, ProviderInstOrRef&& provider, Cursor* dst_beg_cursor,
    Cursor* dst_end_cursor) {
    detail::CheckCntr_(self);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_beg_cursor == nullptr ||
                                            dst_end_cursor == nullptr ||
                                            dst_beg_cursor != dst_end_cursor);

    size_t old_elem_cnt{ self.elem_cnt };

    self.IdxInsert(old_elem_cnt, cnt, provider);

    if (dst_beg_cursor != nullptr) {
        dst_beg_cursor->idx = old_elem_cnt;

#if ZETA_Core_DebugEnable
        dst_beg_cursor->stamp = self.stamp;
#endif
    }

    if (dst_end_cursor != nullptr) {
        dst_end_cursor->idx = self.elem_cnt;

#if ZETA_Core_DebugEnable
        dst_end_cursor->stamp = self.stamp;
#endif
    }
}

template <meta::IsObjectType Elem>
template <seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
constexpr void circular_array::Cntr<Elem>::Insert(
    this meta::IsNonConstTypeWithoutReference auto&& self, seq_cntr::Tag,
    Cursor* pos_cursor, size_t cnt, ProviderInstOrRef&& provider,
    Cursor* dst_cursor) {
    detail::CheckCursor_(self, pos_cursor);

    size_t idx{ pos_cursor->idx };

    self.IdxInsert(idx, cnt, provider);

#if ZETA_Core_DebugEnable
    pos_cursor->stamp = self.stamp;
#endif

    if (dst_cursor != nullptr) {
        dst_cursor->idx = idx + cnt;

#if ZETA_Core_DebugEnable
        dst_cursor->stamp = self.stamp;
#endif
    }
}

template <meta::IsObjectType Elem>
template <seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
constexpr void circular_array::Cntr<Elem>::IdxInsert(
    this meta::IsNonConstTypeWithoutReference auto&& self, size_t idx,
    size_t cnt, ProviderInstOrRef&& provider) {
    detail::CheckCntr_(self);

    Elem* data{ self.data };
    size_t elem_stride{ self.elem_stride };
    size_t elem_cnt{ self.elem_cnt };
    size_t slot_cnt{ self.slot_cnt };
    size_t rot{ self.rot };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        seq_cntr::op_check::CanInsert(idx, cnt, elem_cnt, slot_cnt));

#if ZETA_Core_DebugEnable
    self.stamp = debug_utils::revision::GetStamp();
#endif

    if (cnt == 0) { return; }

    size_t l_cnt{ idx };
    size_t r_cnt{ elem_cnt - idx };

    self.elem_cnt = elem_cnt += cnt;

    unsigned long long random_seed{ utils::GetRandom() };

    switch (utils::Choose2(l_cnt <= r_cnt, r_cnt <= l_cnt, &random_seed)) {
    case utils::Choose2Result::Case0: {
        self.rot = rot = (rot < cnt ? rot + slot_cnt : rot) - cnt;

        if (l_cnt < cnt) {
            ZETA_Core_DebugUtils_Diag_LogCurPos();

            if (0 < l_cnt) {
                detail::DataTransfer_(
                    meta::AutoValueWrapper<detail::Direction_::R>{},
                    lifecycle::ConstructingMemToObjView<Elem>{ data },
                    lifecycle::RightObjView<Elem>{ data }, elem_stride,
                    elem_stride, slot_cnt, slot_cnt, (RotIdx)(rot, 0, slot_cnt),
                    (RotIdx)(rot, cnt, slot_cnt), l_cnt);
            }

            detail::EndpointTransfer_(
                seq_endpoint::provider::Tag{},
                lifecycle::ConstructingMemToObjView<Elem>{ data }, elem_stride,
                slot_cnt, (RotIdx)(rot, l_cnt, slot_cnt), cnt - l_cnt,
                provider);

            if (0 < l_cnt) {
                detail::EndpointTransfer_(
                    seq_endpoint::provider::Tag{},
                    lifecycle::LeftObjView<Elem>{ data }, elem_stride, slot_cnt,
                    (RotIdx)(rot, cnt, slot_cnt), l_cnt, provider);
            }
        } else {
            ZETA_Core_DebugUtils_Diag_LogCurPos();

            if (0 < cnt) {
                detail::DataTransfer_(
                    meta::AutoValueWrapper<detail::Direction_::R>{},
                    lifecycle::ConstructingMemToObjView<Elem>{ data },
                    lifecycle::RightObjView<Elem>{ data }, elem_stride,
                    elem_stride, slot_cnt, slot_cnt, (RotIdx)(rot, 0, slot_cnt),
                    (RotIdx)(rot, cnt, slot_cnt), cnt);
            }

            if (0 < l_cnt - cnt) {
                detail::DataTransfer_(
                    meta::AutoValueWrapper<detail::Direction_::R>{},
                    lifecycle::LeftObjView<Elem>{ data },
                    lifecycle::RightObjView<Elem>{ data }, elem_stride,
                    elem_stride, slot_cnt, slot_cnt,
                    (RotIdx)(rot, cnt, slot_cnt),
                    (RotIdx)(rot, cnt + cnt, slot_cnt), l_cnt - cnt);
            }

            if (0 < cnt) {
                detail::EndpointTransfer_(
                    seq_endpoint::provider::Tag{},
                    lifecycle::LeftObjView<Elem>{ data }, elem_stride, slot_cnt,
                    (RotIdx)(rot, l_cnt, slot_cnt), cnt, provider);
            }
        }

        break;
    }

    case utils::Choose2Result::Case1: {
        if (cnt < r_cnt) {
            ZETA_Core_DebugUtils_Diag_LogCurPos();

            if (0 < cnt) {
                detail::DataTransfer_(
                    meta::AutoValueWrapper<detail::Direction_::L>{},
                    lifecycle::ConstructingMemToObjView<Elem>{ data },
                    lifecycle::RightObjView<Elem>{ data }, elem_stride,
                    elem_stride, slot_cnt, slot_cnt,
                    (RotIdx)(rot, l_cnt + r_cnt + cnt - 1, slot_cnt),
                    (RotIdx)(rot, l_cnt + r_cnt - 1, slot_cnt), cnt);
            }

            detail::DataTransfer_(
                meta::AutoValueWrapper<detail::Direction_::L>{},
                lifecycle::LeftObjView<Elem>{ data },
                lifecycle::RightObjView<Elem>{ data }, elem_stride, elem_stride,
                slot_cnt, slot_cnt, (RotIdx)(rot, l_cnt + r_cnt - 1, slot_cnt),
                (RotIdx)(rot, l_cnt + r_cnt - cnt - 1, slot_cnt), r_cnt - cnt);

            if (0 < cnt) {
                detail::EndpointTransfer_(
                    seq_endpoint::provider::Tag{},
                    lifecycle::LeftObjView<Elem>{ data }, elem_stride, slot_cnt,
                    (RotIdx)(rot, l_cnt, slot_cnt), cnt, provider);
            }
        } else {
            ZETA_Core_DebugUtils_Diag_LogCurPos();

            if (0 < r_cnt) {
                detail::DataTransfer_(
                    meta::AutoValueWrapper<detail::Direction_::L>{},
                    lifecycle::ConstructingMemToObjView<Elem>{ data },
                    lifecycle::RightObjView<Elem>{ data }, elem_stride,
                    elem_stride, slot_cnt, slot_cnt,
                    (RotIdx)(rot, l_cnt + cnt + r_cnt - 1, slot_cnt),
                    (RotIdx)(rot, l_cnt + r_cnt - 1, slot_cnt), r_cnt);
            }

            if (0 < r_cnt) {
                detail::EndpointTransfer_(
                    seq_endpoint::provider::Tag{},
                    lifecycle::LeftObjView<Elem>{ data }, elem_stride, slot_cnt,
                    (RotIdx)(rot, l_cnt, slot_cnt), r_cnt, provider);
            }

            if (0 < cnt - r_cnt) {
                detail::EndpointTransfer_(
                    seq_endpoint::provider::Tag{},
                    lifecycle::ConstructingMemToObjView<Elem>{ data },
                    elem_stride, slot_cnt,
                    (RotIdx)(rot, l_cnt + r_cnt, slot_cnt), cnt - r_cnt,
                    provider);
            }
        }

        break;
    }

    default: ZETA_Core_DebugUtils_Diag_Unreachable();
    }
}

template <meta::IsObjectType Elem>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void circular_array::Cntr<Elem>::PopL(
    this meta::IsNonConstTypeWithoutReference auto&& self, seq_cntr::Tag,
    size_t cnt, AcceptorInstOrRef&& acceptor, Cursor* dst_cursor) {
    detail::CheckCntr_(self);

    self.IdxErase(0, cnt, acceptor, dst_cursor);
}

template <meta::IsObjectType Elem>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void circular_array::Cntr<Elem>::PopR(
    this meta::IsNonConstTypeWithoutReference auto&& self, seq_cntr::Tag,
    size_t cnt, AcceptorInstOrRef&& acceptor, Cursor* dst_cursor) {
    detail::CheckCntr_(self);

    size_t elem_cnt{ self.elem_cnt };

    self.IdxErase(elem_cnt - cnt, cnt, acceptor, dst_cursor);
}

template <meta::IsObjectType Elem>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void circular_array::Cntr<Elem>::Erase(
    this meta::IsNonConstTypeWithoutReference auto&& self, seq_cntr::Tag,
    Cursor* pos_cursor, size_t cnt, AcceptorInstOrRef&& acceptor) {
    detail::CheckCursor_(self, pos_cursor);

    size_t idx{ pos_cursor->idx };

    self.IdxErase(idx, cnt, acceptor, pos_cursor);
}

template <meta::IsObjectType Elem>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void circular_array::Cntr<Elem>::IdxErase(
    this meta::IsNonConstTypeWithoutReference auto&& self, size_t idx,
    size_t cnt, AcceptorInstOrRef&& acceptor, Cursor* dst_cursor) {
    detail::CheckCntr_(self);

    Elem* data{ self.data };
    size_t elem_stride{ self.elem_stride };
    size_t elem_cnt{ self.elem_cnt };
    size_t slot_cnt{ self.slot_cnt };
    size_t rot{ self.rot };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        seq_cntr::op_check::CanErase(idx, cnt, elem_cnt));

#if ZETA_Core_DebugEnable
    self.stamp = debug_utils::revision::GetStamp();
#endif

    if (cnt == 0) {
        if (dst_cursor != nullptr) {
            dst_cursor->idx = idx;

#if ZETA_Core_DebugEnable
            dst_cursor->stamp = self.stamp;
#endif
        }

        return;
    }

    size_t l_cnt{ idx };
    size_t r_cnt{ elem_cnt - idx - cnt };

    unsigned long long random_seed{ utils::GetRandom() };

    switch (utils::Choose2(l_cnt <= r_cnt, r_cnt <= l_cnt, &random_seed)) {
    case utils::Choose2Result::Case0: {
        if (l_cnt < cnt) {
            ZETA_Core_DebugUtils_Diag_LogCurPos();

            detail::EndpointTransfer_(
                seq_endpoint::acceptor::Tag{},
                lifecycle::DestructingObjToMemView<Elem>{ data }, elem_stride,
                slot_cnt, (RotIdx)(rot, l_cnt, slot_cnt), cnt - l_cnt,
                acceptor);

            if (0 < l_cnt) {
                detail::EndpointTransfer_(
                    seq_endpoint::acceptor::Tag{},
                    lifecycle::RightObjView<Elem>{ data }, elem_stride,
                    slot_cnt, (RotIdx)(rot, cnt, slot_cnt), l_cnt, acceptor);
            }

            if (0 < l_cnt) {
                detail::DataTransfer_(
                    meta::AutoValueWrapper<detail::Direction_::L>{},
                    lifecycle::LeftObjView<Elem>{ data },
                    lifecycle::DestructingObjToMemView<Elem>{ data },
                    elem_stride, elem_stride, slot_cnt, slot_cnt,
                    (RotIdx)(rot, cnt + l_cnt - 1, slot_cnt),
                    (RotIdx)(rot, l_cnt - 1, slot_cnt), l_cnt);
            }
        } else {
            ZETA_Core_DebugUtils_Diag_LogCurPos();

            if (0 < cnt) {
                detail::EndpointTransfer_(
                    seq_endpoint::acceptor::Tag{},
                    lifecycle::RightObjView<Elem>{ data }, elem_stride,
                    slot_cnt, (RotIdx)(rot, l_cnt, slot_cnt), cnt, acceptor);
            }

            if (0 < l_cnt - cnt) {
                detail::DataTransfer_(
                    meta::AutoValueWrapper<detail::Direction_::L>{},
                    lifecycle::LeftObjView<Elem>{ data },
                    lifecycle::RightObjView<Elem>{ data }, elem_stride,
                    elem_stride, slot_cnt, slot_cnt,
                    (RotIdx)(rot, cnt + l_cnt - 1, slot_cnt),
                    (RotIdx)(rot, l_cnt - 1, slot_cnt), l_cnt - cnt);
            }

            if (0 < cnt) {
                detail::DataTransfer_(
                    meta::AutoValueWrapper<detail::Direction_::L>{},
                    lifecycle::LeftObjView<Elem>{ data },
                    lifecycle::DestructingObjToMemView<Elem>{ data },
                    elem_stride, elem_stride, slot_cnt, slot_cnt,
                    (RotIdx)(rot, cnt + cnt - 1, slot_cnt),
                    (RotIdx)(rot, cnt - 1, slot_cnt), cnt);
            }
        }

        rot += cnt;
        self.rot = rot = rot < slot_cnt ? rot : rot - slot_cnt;

        break;
    }

    case utils::Choose2Result::Case1: {
        if (cnt < r_cnt) {
            ZETA_Core_DebugUtils_Diag_LogCurPos();

            if (0 < cnt) {
                detail::EndpointTransfer_(
                    seq_endpoint::acceptor::Tag{},
                    lifecycle::RightObjView<Elem>{ data }, elem_stride,
                    slot_cnt, (RotIdx)(rot, l_cnt, slot_cnt), cnt, acceptor);
            }

            detail::DataTransfer_(
                meta::AutoValueWrapper<detail::Direction_::R>{},
                lifecycle::LeftObjView<Elem>{ data },
                lifecycle::RightObjView<Elem>{ data }, elem_stride, elem_stride,
                slot_cnt, slot_cnt, (RotIdx)(rot, l_cnt, slot_cnt),
                (RotIdx)(rot, l_cnt + cnt, slot_cnt), r_cnt - cnt);

            if (0 < cnt) {
                detail::DataTransfer_(
                    meta::AutoValueWrapper<detail::Direction_::R>{},
                    lifecycle::LeftObjView<Elem>{ data },
                    lifecycle::DestructingObjToMemView<Elem>{ data },
                    elem_stride, elem_stride, slot_cnt, slot_cnt,
                    (RotIdx)(rot, l_cnt + r_cnt - cnt, slot_cnt),
                    (RotIdx)(rot, l_cnt + r_cnt, slot_cnt), cnt);
            }
        } else {
            ZETA_Core_DebugUtils_Diag_LogCurPos();

            if (0 < r_cnt) {
                detail::EndpointTransfer_(
                    seq_endpoint::acceptor::Tag{},
                    lifecycle::RightObjView<Elem>{ data }, elem_stride,
                    slot_cnt, (RotIdx)(rot, l_cnt, slot_cnt), r_cnt, acceptor);
            }

            if (0 < cnt - r_cnt) {
                detail::EndpointTransfer_(
                    seq_endpoint::acceptor::Tag{},
                    lifecycle::DestructingObjToMemView<Elem>{ data },
                    elem_stride, slot_cnt,
                    (RotIdx)(rot, l_cnt + r_cnt, slot_cnt), cnt - r_cnt,
                    acceptor);
            }

            if (0 < r_cnt) {
                detail::DataTransfer_(
                    meta::AutoValueWrapper<detail::Direction_::R>{},
                    lifecycle::LeftObjView<Elem>{ data },
                    lifecycle::DestructingObjToMemView<Elem>{ data },
                    elem_stride, elem_stride, slot_cnt, slot_cnt,
                    (RotIdx)(rot, l_cnt, slot_cnt),
                    (RotIdx)(rot, l_cnt + cnt, slot_cnt), r_cnt);
            }
        }

        break;
    }

    default: ZETA_Core_DebugUtils_Diag_Unreachable();
    }

    self.elem_cnt = (elem_cnt -= cnt);

    if (elem_cnt == 0) { self.rot = rot = 0; }

    if (dst_cursor != nullptr) {
        dst_cursor->idx = idx;

#if ZETA_Core_DebugEnable
        dst_cursor->stamp = self.stamp;
#endif
    }
}

template <meta::IsObjectType Elem>
template <seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void circular_array::Cntr<Elem>::EraseAll(
    this meta::IsNonConstTypeWithoutReference auto&& self, seq_cntr::Tag,
    AcceptorInstOrRef&& acceptor) {
    detail::CheckCntr_(self);

    self.IdxErase(0, self.elem_cnt, acceptor, nullptr);
}

template <meta::IsObjectType Elem>
constexpr void circular_array::Cntr<Elem>::CopyCursor(this Cntr const& self,
                                                      seq_cntr::Tag,
                                                      Cursor const* src_cursor_,
                                                      Cursor* dst_cursor) {
    Cursor const* src_cursor{ static_cast<Cursor const*>(src_cursor_) };

    detail::CheckCursor_(self, src_cursor);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(dst_cursor != nullptr);

    dst_cursor->idx = src_cursor->idx;

#if ZETA_Core_DebugEnable
    dst_cursor->stamp = self.stamp;
#endif
}

template <meta::IsObjectType Elem>
constexpr bool circular_array::Cntr<Elem>::AreEqualCursor(
    this Cntr const& self, seq_cntr::Tag, Cursor const* cursor_a,
    Cursor const* cursor_b) {
    return self.GetCursorIdx(seq_cntr::Tag{}, cursor_a) ==
           self.GetCursorIdx(seq_cntr::Tag{}, cursor_b);
}

template <meta::IsObjectType Elem>
constexpr comparison::Ordering circular_array::Cntr<Elem>::CompareCursor(
    this Cntr const& self, seq_cntr::Tag, Cursor const* cursor_a,
    Cursor const* cursor_b) {
    return comparison::BasicCompare(
        comparison::OpTags::Order{},
        self.GetCursorIdx(seq_cntr::Tag{}, cursor_a) + 1,
        self.GetCursorIdx(seq_cntr::Tag{}, cursor_b) + 1);
}

template <meta::IsObjectType Elem>
constexpr size_t circular_array::Cntr<Elem>::GetCursorDist(
    this Cntr const& self, seq_cntr::Tag, Cursor const* cursor_a,
    Cursor const* cursor_b) {
    return self.GetCursorIdx(seq_cntr::Tag{}, cursor_b) -
           self.GetCursorIdx(seq_cntr::Tag{}, cursor_a);
}

template <meta::IsObjectType Elem>
constexpr size_t circular_array::Cntr<Elem>::GetCursorIdx(
    this Cntr const& self, seq_cntr::Tag, Cursor const* cursor_) {
    Cursor const* cursor{ static_cast<Cursor const*>(cursor_) };

    detail::CheckCursor_(self, cursor);

    return cursor->idx;
}

template <meta::IsObjectType Elem>
constexpr void circular_array::Cntr<Elem>::CursorStepL(this Cntr const& self,
                                                       seq_cntr::Tag,
                                                       Cursor* cursor) {
    self.CursorAdvanceL(seq_cntr::Tag{}, cursor, 1);
}

template <meta::IsObjectType Elem>
constexpr void circular_array::Cntr<Elem>::CursorStepR(this Cntr const& self,
                                                       seq_cntr::Tag,
                                                       Cursor* cursor) {
    self.CursorAdvanceR(seq_cntr::Tag{}, cursor, 1);
}

template <meta::IsObjectType Elem>
constexpr void circular_array::Cntr<Elem>::CursorAdvanceL(this Cntr const& self,
                                                          seq_cntr::Tag,
                                                          Cursor* cursor,
                                                          size_t step) {
    detail::CheckCursor_(self, cursor);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(step <= cursor->idx + 1);

    size_t idx{ cursor->idx - step };

    cursor->idx = idx;

#if ZETA_Core_DebugEnable
    cursor->stamp = self.stamp;
#endif
}

template <meta::IsObjectType Elem>
constexpr void circular_array::Cntr<Elem>::CursorAdvanceR(this Cntr const& self,
                                                          seq_cntr::Tag,
                                                          Cursor* cursor,
                                                          size_t step) {
    detail::CheckCursor_(self, cursor);

    size_t elem_cnt{ self.elem_cnt };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(step <= elem_cnt - cursor->idx);

    size_t idx{ cursor->idx + step };

    cursor->idx = idx;

#if ZETA_Core_DebugEnable
    cursor->stamp = self.stamp;
#endif
}

static_assert(seq_cntr::IsSeqCntr<circular_array::Cntr<int>>);

}  // namespace zeta::core
