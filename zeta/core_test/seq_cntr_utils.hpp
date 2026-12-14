#pragma once

#include <unordered_map>
#include <vector>
#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/debug_utils/memory.ipp>
#include <zeta/core/define.hpp>
#include <zeta/core/meta.hpp>
#include <zeta/core/poly_seq_cntr.hpp>
#include <zeta/core/poly_seq_cntr.ipp>
#include <zeta/core/seq_cntr.hpp>
#include <zeta/core/static_seq.hpp>
#include <zeta/core/utils.hpp>
#include <zeta/core/utils.ipp>
#include <zeta/core_test/ptr_iter.hpp>
#include <zeta/core_test/random.hpp>

namespace zeta::core_test::seq_cntr_utils {

template <typename Elem>
constexpr size_t GenRandomStride(random::RandomContext& random_context,
                                 size_t elem_size) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(1 <= elem_size);

    return elem_size + random::GenUniformRandomInt<size_t>(
                           random_context, 0,
                           std::max<size_t>(2, elem_size * 2 / alignof(Elem))) *
                           alignof(Elem);
}

constexpr auto& GetSanityCheckFuncs() {
    static std::unordered_map<void const*, void (*)(void const* sc)> instance;
    return instance;
}

constexpr void AddSanityCheckFunc(void const* sc,
                                  void (*SanityCheck)(void const* sc)) {
    auto& map{ (GetSanityCheckFuncs)() };

    auto iter{ map.insert({ sc, SanityCheck }).first };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(iter->second == SanityCheck);
}

constexpr void SanityCheck(void const* sc) {
    if (sc == nullptr) { return; }

    auto& map{ (GetSanityCheckFuncs)() };

    auto iter{ map.find(sc) };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(iter != map.end());
    ZETA_Core_DebugUtils_Diag_PromiseAssert(iter->second != nullptr);

    iter->second(sc);
}

template <typename Elem>
constexpr void SanityCheck(core::poly_seq_cntr::Cntr<Elem> const* sc) {
    (SanityCheck)(sc->target_cntr);
}

constexpr auto& GetDestroyFuncs() {
    static std::unordered_map<void*, void (*)(void* sc)> instance;
    return instance;
}

constexpr void AddDestroyFunc(void* sc, void (*Destroy)(void* sc)) {
    auto& map{ (GetDestroyFuncs)() };

    auto iter{ map.insert({ sc, Destroy }).first };

    ZETA_Core_DebugUtils_Diag_LogVar(sc);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(iter->second == Destroy);
}

constexpr void Destroy(void* sc) {
    if (sc == nullptr) { return; }

    auto& map{ (GetDestroyFuncs)() };

    auto iter{ map.find(sc) };

    ZETA_Core_DebugUtils_Diag_LogVar(sc);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(iter != map.end());
    ZETA_Core_DebugUtils_Diag_PromiseAssert(iter->second != nullptr);

    iter->second(sc);
}

template <typename Elem>
constexpr void Destroy(core::poly_seq_cntr::Cntr<Elem>* sc) {
    (Destroy)(sc->target_cntr);
}

template <zeta::core::meta::IsNonConstObjectType Elem>
struct RollHashAcceptor {
    unsigned long long roll_hash{ 0 };

    static constexpr bool IsEnd(zeta::core::seq_endpoint::acceptor::Tag) {
        return false;
    }

    template <zeta::core::lifecycle::IsSrcStorageView SrcStorageView>
    constexpr size_t Transfer(this RollHashAcceptor& self,
                              zeta::core::seq_endpoint::acceptor::Tag,
                              SrcStorageView src, ptrdiff_t elem_stride,
                              size_t cnt) {
        zeta::core::lin_seq_utils::Check(src.ptr, elem_stride, cnt);

        if (cnt == 0) { return 0; }

        for (size_t i{ 0 }; i < cnt; ++i) {
            self.roll_hash =
                zeta::core::hash::BasicHash(*src.ptr, self.roll_hash);

            if constexpr (src.semantics ==
                          zeta::core::lifecycle::StorageSemantics::
                              DestructingObjToMem) {
                if (0 < elem_stride) {
                    zeta::core::lifecycle::InvokeDestructor(*src.ptr);
                }
            }

            src.ptr = zeta::core::ptr_utils::PtrByteInc(src.ptr, elem_stride);
        }

        if (elem_stride == 0) {
            zeta::core::lifecycle::InvokeDestructor(*src.ptr);
        }

        return cnt;
    }
};

template <typename Elem>
struct RandomProvider {
    random::RandomContext& random_context;

    static constexpr bool IsEnd(zeta::core::seq_endpoint::provider::Tag) {
        return false;
    }

    template <zeta::core::lifecycle::IsDstStorageView DstStorageView>
    constexpr size_t Transfer(this RandomProvider& self,
                              zeta::core::seq_endpoint::provider::Tag,
                              DstStorageView dst, ptrdiff_t elem_stride,
                              size_t cnt) {
        zeta::core::lin_seq_utils::Check(dst.ptr, elem_stride, cnt);

        for (size_t i{ 0 }; i < cnt; ++i) {
            Elem elem{ random::GenRandom<Elem>(self.random_context) };

            core::lifecycle::StorageTransfer(
                dst, zeta::core::lifecycle::RightObjView<Elem>{ &elem });

            dst.ptr = zeta::core::ptr_utils::PtrByteInc(dst.ptr, elem_stride);
        }

        return cnt;
    }
};

template <core::seq_cntr::IsSeqCntrInst SeqCntrInst0>
constexpr auto MirrorGetElemType() {
    return core::seq_cntr::GetElemType<SeqCntrInst0>();
}

template <core::seq_cntr::IsSeqCntrInst SeqCntrInst0,
          core::seq_cntr::IsSeqCntrInst SeqCntrInst1,
          core::seq_cntr::IsSeqCntrInst... SeqCntrInst>
constexpr auto MirrorGetElemType() {
    auto elem_type_a{ core::seq_cntr::GetElemType<SeqCntrInst0>() };

    auto elem_type_b{ (MirrorGetElemType<SeqCntrInst1, SeqCntrInst...>)() };

    static_assert(core::meta::IsSame<
                  core::meta::GetTypeWrapperType<decltype(elem_type_a)>,
                  core::meta::GetTypeWrapperType<decltype(elem_type_b)>>);

    return elem_type_a;
}

template <core::seq_cntr::IsSeqCntrInst SeqCntrInst0>
constexpr size_t MirrorGetElemCnt(SeqCntrInst0* sc0) {
    return core::seq_cntr::GetElemCnt(*sc0);
}

template <core::seq_cntr::IsSeqCntrInst SeqCntrInst0,
          core::seq_cntr::IsSeqCntrInst SeqCntrInst1,
          core::seq_cntr::IsSeqCntrInst... SeqCntrInst>
constexpr size_t MirrorGetElemCnt(SeqCntrInst0* sc0, SeqCntrInst1* sc1,
                                  SeqCntrInst*... scs) {
    size_t elem_cnt_a{ (MirrorGetElemCnt)(sc0) };

    size_t elem_cnt_b{ (MirrorGetElemCnt)(sc1, scs...) };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(elem_cnt_a == elem_cnt_b);

    return elem_cnt_a;
}

template <typename SeqCntr, core::lifecycle::IsDstStorageView DstStorageView>
constexpr void Read_(random::RandomContext& random_context, SeqCntr* sc,
                     size_t idx, size_t cnt, DstStorageView dst,
                     size_t dst_stride) {
    using Cursor = core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetCursorType<
                 core::meta::RemoveConstReference<SeqCntr>>())>;

    Cursor pos_cursor;

    size_t size{ core::seq_cntr::GetElemCnt(*sc) };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(cnt <= size);

    core::seq_cntr::Refer(*sc, idx, &pos_cursor, nullptr);

    (SanityCheck)(sc);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        core::seq_cntr::GetCursorIdx(*sc, &pos_cursor) == idx);

    (SanityCheck)(sc);

    Cursor fallback_dst_cursor;

    Cursor* dst_cursor{ random::GenUniformRandomInt<int>(random_context, 0,
                                                         1) == 0
                            ? &pos_cursor
                            : &fallback_dst_cursor };

    core::lin_seq_endpoint::acceptor::Acceptor<DstStorageView> mem_reader{
        .data{ dst },
        .elem_stride{ static_cast<ptrdiff_t>(dst_stride) },
        .elem_cnt{ cnt },
    };

    core::seq_cntr::Read(*sc, &pos_cursor, cnt, mem_reader, dst_cursor);

    (SanityCheck)(sc);

    if (&pos_cursor != dst_cursor) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            core::seq_cntr::GetCursorIdx(*sc, &pos_cursor) == idx);
    }

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        core::seq_cntr::GetCursorIdx(*sc, dst_cursor) == idx + cnt);

    (SanityCheck)(sc);
}

template <typename SeqCntr, core::lifecycle::IsDstStorageView DstStorageView>
constexpr void Read(random::RandomContext& random_context, SeqCntr* sc,
                    size_t idx, size_t cnt, DstStorageView dst,
                    size_t dst_stride) {
    size_t elem_cnt{ core::seq_cntr::GetElemCnt(*sc) };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(cnt <= elem_cnt);

    size_t cnt_a{ core::comparison_utils::BasicMin(cnt, elem_cnt - idx) };
    size_t cnt_b{ cnt - cnt_a };

    if (0 < cnt_a) {
        (Read_)(random_context, sc, idx, cnt_a, dst, dst_stride);

        dst.ptr = core::ptr_utils::PtrByteInc(dst.ptr, dst_stride * cnt_a);
        idx     = (idx + cnt_a) % elem_cnt;
    }

    if (0 < cnt_b) { (Read_)(random_context, sc, 0, cnt_b, dst, dst_stride); }
}

template <typename SeqCntr, core::lifecycle::IsSrcStorageView SrcStorageView>
constexpr void Write_(random::RandomContext& random_context, SeqCntr* sc,
                      size_t idx, size_t cnt, SrcStorageView src,
                      size_t src_stride) {
    using Elem = core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetElemType<
                 core::meta::RemoveConstReference<SeqCntr>>())>;

    using Cursor = core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetCursorType<
                 core::meta::RemoveConstReference<SeqCntr>>())>;

    constexpr size_t elem_size{ sizeof(Elem) };

    Cursor pos_cursor;

    size_t elem_cnt{ core::seq_cntr::GetElemCnt(*sc) };

    (SanityCheck)(sc);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(cnt <= elem_cnt);

    core::seq_cntr::Refer(*sc, idx, &pos_cursor, nullptr);

    (SanityCheck)(sc);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        core::seq_cntr::GetCursorIdx(*sc, &pos_cursor) == idx);

    (SanityCheck)(sc);

    Cursor fallback_dst_cursor;

    Cursor* dst_cursor{ random::GenUniformRandomInt<int>(random_context, 0,
                                                         1) == 0
                            ? &pos_cursor
                            : &fallback_dst_cursor };

    core::seq_cntr::Write(
        *sc, &pos_cursor, cnt,
        core::lin_seq_endpoint::provider::Provider<SrcStorageView>{
            .data{ src },
            .elem_stride{ static_cast<ptrdiff_t>(src_stride) },
            .elem_cnt{ core::seq_cntr::max_max_elem_cnt },
        },
        dst_cursor);

    (SanityCheck)(sc);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(core::seq_cntr::GetElemCnt(*sc) ==
                                            elem_cnt);

    if (&pos_cursor != dst_cursor) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            core::seq_cntr::GetCursorIdx(*sc, &pos_cursor) == idx);

        (SanityCheck)(sc);
    }

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        core::seq_cntr::GetCursorIdx(*sc, dst_cursor) == idx + cnt);

    (SanityCheck)(sc);

    Elem* buffer{ cnt == 0 ? nullptr
                           : core::debug_utils::memory::Malloc<Elem>(
                                 src_stride * (cnt - 1) + elem_size) };

    (Read)(random_context, sc, idx, cnt,
           core::lifecycle::ConstructingMemToObjView<Elem>{ buffer },
           src_stride);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        core::comparison_utils::BasicLinObjSeqLexCompare(
            core::comparison::OpTags::Equal{}, src.ptr, buffer,
            static_cast<ptrdiff_t>(src_stride),
            static_cast<ptrdiff_t>(src_stride), cnt, cnt));

    core::lifecycle::InvokeLinSeqDestructor(buffer, src_stride, cnt);

    core::debug_utils::memory::Free(buffer);
}

template <typename SeqCntr, core::lifecycle::IsSrcStorageView SrcStorageView>
constexpr void Write(random::RandomContext& random_context, SeqCntr* sc,
                     size_t idx, size_t cnt, SrcStorageView src,
                     size_t src_stride) {
    size_t elem_cnt{ core::seq_cntr::GetElemCnt(*sc) };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(cnt <= elem_cnt);

    size_t cnt_a{ core::comparison_utils::BasicMin(cnt, elem_cnt - idx) };
    size_t cnt_b{ cnt - cnt_a };

    if (0 < cnt_a) {
        (Write_)(random_context, sc, idx, cnt_a, src, src_stride);

        src.ptr = core::ptr_utils::PtrByteInc(src.ptr, src_stride * cnt_a);
        idx     = (idx + cnt_a) % elem_cnt;
    }

    if (0 < cnt_b) { (Write_)(random_context, sc, 0, cnt_b, src, src_stride); }
}

template <typename SeqCntr, core::lifecycle::IsSrcStorageView SrcStorageView>
constexpr void PushL(random::RandomContext& random_context, SeqCntr* sc,
                     size_t cnt, SrcStorageView src, size_t src_stride) {
    using Cursor = core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetCursorType<
                 core::meta::RemoveConstReference<SeqCntr>>())>;

    size_t old_elem_cnt{ core::seq_cntr::GetElemCnt(*sc) };

    bool test_dst_beg_cursor{ random::GenUniformRandomInt<int>(random_context,
                                                               0, 1) != 0 };
    bool test_dst_end_cursor{ random::GenUniformRandomInt<int>(random_context,
                                                               0, 1) != 0 };

    Cursor dst_beg_cursor_storage;
    Cursor dst_end_cursor_storage;

    Cursor* dst_beg_cursor{ test_dst_beg_cursor ? &dst_beg_cursor_storage
                                                : nullptr };
    Cursor* dst_end_cursor{ test_dst_end_cursor ? &dst_end_cursor_storage
                                                : nullptr };

    core::seq_cntr::PushL(
        *sc, cnt,
        core::lin_seq_endpoint::provider::Provider<SrcStorageView>{
            .data{ src },
            .elem_stride{ static_cast<ptrdiff_t>(src_stride) },
            .elem_cnt{ core::seq_cntr::max_max_elem_cnt },
        },
        dst_beg_cursor, dst_end_cursor);

    (SanityCheck)(sc);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(core::seq_cntr::GetElemCnt(*sc) ==
                                            old_elem_cnt + cnt);

    if (test_dst_beg_cursor) {
        ZETA_Core_DebugUtils_Diag_LogVar(
            core::seq_cntr::GetCursorIdx(*sc, dst_beg_cursor));

        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            core::seq_cntr::GetCursorIdx(*sc, dst_beg_cursor) == 0);
    }

    if (test_dst_end_cursor) {
        ZETA_Core_DebugUtils_Diag_LogVar(
            core::seq_cntr::GetCursorIdx(*sc, dst_end_cursor));

        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            core::seq_cntr::GetCursorIdx(*sc, dst_end_cursor) == cnt);
    }
}

template <typename SeqCntr, core::lifecycle::IsSrcStorageView SrcStorageView>
constexpr void PushR(random::RandomContext& random_context, SeqCntr* sc,
                     size_t cnt, SrcStorageView src, size_t src_stride) {
    using Cursor = core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetCursorType<
                 core::meta::RemoveConstReference<SeqCntr>>())>;

    size_t old_elem_cnt{ core::seq_cntr::GetElemCnt(*sc) };

    bool test_dst_beg_cursor{ random::GenUniformRandomInt<int>(random_context,
                                                               0, 1) != 0 };
    bool test_dst_end_cursor{ random::GenUniformRandomInt<int>(random_context,
                                                               0, 1) != 0 };

    Cursor dst_beg_cursor_storage;
    Cursor dst_end_cursor_storage;

    Cursor* dst_beg_cursor{ test_dst_beg_cursor ? &dst_beg_cursor_storage
                                                : nullptr };
    Cursor* dst_end_cursor{ test_dst_end_cursor ? &dst_end_cursor_storage
                                                : nullptr };

    if (src.ptr == nullptr) {
        core::seq_cntr::PushR(*sc, cnt,
                              core::seq_endpoint::provider::BasicProvider{},
                              dst_beg_cursor, dst_end_cursor);
    } else {
        core::seq_cntr::PushR(
            *sc, cnt,
            core::lin_seq_endpoint::provider::Provider<SrcStorageView>{
                .data{ src },
                .elem_stride{ static_cast<ptrdiff_t>(src_stride) },
                .elem_cnt{ core::seq_cntr::max_max_elem_cnt },
            },
            dst_beg_cursor, dst_end_cursor);
    }

    (SanityCheck)(sc);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(core::seq_cntr::GetElemCnt(*sc) ==
                                            old_elem_cnt + cnt);

    if (test_dst_beg_cursor) {
        ZETA_Core_DebugUtils_Diag_LogVar(
            core::seq_cntr::GetCursorIdx(*sc, dst_beg_cursor));

        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            core::seq_cntr::GetCursorIdx(*sc, dst_beg_cursor) == old_elem_cnt);
    }

    if (test_dst_end_cursor) {
        ZETA_Core_DebugUtils_Diag_LogVar(
            core::seq_cntr::GetCursorIdx(*sc, dst_end_cursor));

        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            core::seq_cntr::GetCursorIdx(*sc, dst_end_cursor) ==
            old_elem_cnt + cnt);
    }
}

template <typename SeqCntr,
          core::lifecycle::IsOptionalDstStorageView DstStorageView>
constexpr void PopL(random::RandomContext& random_context, SeqCntr* sc,
                    size_t cnt, DstStorageView dst, size_t dst_elem_stride) {
    using Cursor = core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetCursorType<
                 core::meta::RemoveConstReference<SeqCntr>>())>;

    ZETA_Core_DebugUtils_Diag_PromiseAssert(cnt <=
                                            core::seq_cntr::GetElemCnt(*sc));

    (SanityCheck)(sc);

    bool test_dst_cursor{ random::GenUniformRandomInt<int>(random_context, 0,
                                                           1) == 0 };

    Cursor dst_cursor_storage;

    Cursor* dst_cursor{ test_dst_cursor ? &dst_cursor_storage : nullptr };

    if constexpr (dst.IsNull()) {
        core::seq_cntr::PopL(*sc, cnt,
                             core::seq_endpoint::acceptor::BasicAcceptor{},
                             dst_cursor);
    } else {
        core::seq_cntr::PopL(
            *sc, cnt,
            core::lin_seq_endpoint::acceptor::Acceptor<DstStorageView>{
                .data{ dst },
                .elem_stride{ static_cast<ptrdiff_t>(dst_elem_stride) },
                .elem_cnt{ core::seq_cntr::max_max_elem_cnt },
            },
            dst_cursor);
    }

    (SanityCheck)(sc);

    if (test_dst_cursor) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            core::seq_cntr::GetCursorIdx(*sc, dst_cursor) == 0);
    }

    (SanityCheck)(sc);
}

template <typename SeqCntr,
          core::lifecycle::IsOptionalDstStorageView DstStorageView>
constexpr void PopR(random::RandomContext& random_context, SeqCntr* sc,
                    size_t cnt, DstStorageView dst, size_t dst_elem_stride) {
    using Cursor = core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetCursorType<
                 core::meta::RemoveConstReference<SeqCntr>>())>;

    ZETA_Core_DebugUtils_Diag_PromiseAssert(cnt <=
                                            core::seq_cntr::GetElemCnt(*sc));

    (SanityCheck)(sc);

    bool test_dst_cursor{ random::GenUniformRandomInt<int>(random_context, 0,
                                                           1) == 0 };

    Cursor dst_cursor_storage;

    Cursor* dst_cursor{ test_dst_cursor ? &dst_cursor_storage : nullptr };

    if constexpr (dst.IsNull()) {
        ZETA_Core_DebugUtils_Diag_LogCurPos();
        core::seq_cntr::PopR(*sc, cnt,
                             core::seq_endpoint::acceptor::BasicAcceptor{},
                             dst_cursor);
    } else {
        ZETA_Core_DebugUtils_Diag_LogCurPos();
        core::seq_cntr::PopR(
            *sc, cnt,
            core::lin_seq_endpoint::acceptor::Acceptor<DstStorageView>{
                .data{ dst },
                .elem_stride{ static_cast<ptrdiff_t>(dst_elem_stride) },
                .elem_cnt{ core::seq_cntr::max_max_elem_cnt },
            },
            dst_cursor);
    }

    (SanityCheck)(sc);

    if (test_dst_cursor) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            core::seq_cntr::GetCursorIdx(*sc, dst_cursor) ==
            core::seq_cntr::GetElemCnt(*sc));
    }

    (SanityCheck)(sc);
}

template <typename SeqCntr, typename Provider>
constexpr void Insert(random::RandomContext& random_context, SeqCntr* sc,
                      size_t idx, size_t cnt, Provider&& provider) {
    using Cursor = core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetCursorType<
                 core::meta::RemoveConstReference<SeqCntr>>())>;

    Cursor pos_cursor;

    core::seq_cntr::Refer(*sc, idx, &pos_cursor, nullptr);

    (SanityCheck)(sc);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        core::seq_cntr::GetCursorIdx(*sc, &pos_cursor) == idx);

    (SanityCheck)(sc);

    int test_dst_cursor{ random::GenUniformRandomInt<int>(random_context, 0,
                                                          2) };

    /*
        0: dst_cursor is nullptr
        1: dst_cursor is not pos_cursor
        2: dst_cursor is pos_cursor
    */

    Cursor dst_cursor_storage;
    Cursor* dst_cursor;

    switch (test_dst_cursor) {
    case 0: dst_cursor = nullptr; break;
    case 1: dst_cursor = &dst_cursor_storage; break;
    case 2: dst_cursor = &pos_cursor; break;
    default: ZETA_Core_DebugUtils_Diag_Unreachable();
    }

    size_t old_elem_cnt{ core::seq_cntr::GetElemCnt(*sc) };

    core::seq_cntr::Insert(*sc, &pos_cursor, cnt,
                           core::meta::Forward<Provider>(provider), dst_cursor);

    (SanityCheck)(sc);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(core::seq_cntr::GetElemCnt(*sc) ==
                                            old_elem_cnt + cnt);

    (SanityCheck)(sc);

    if (dst_cursor != &pos_cursor) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            core::seq_cntr::GetCursorIdx(*sc, &pos_cursor) == idx);

        (SanityCheck)(sc);
    }

    if (dst_cursor != nullptr) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            core::seq_cntr::GetCursorIdx(*sc, dst_cursor) == idx + cnt);

        (SanityCheck)(sc);
    }
}

template <typename SeqCntr,
          core::lifecycle::IsOptionalDstStorageView DstStorageView>
constexpr void Erase(SeqCntr* sc, size_t idx, size_t cnt, DstStorageView dst,
                     size_t dst_elem_stride) {
    using Cursor = core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetCursorType<
                 core::meta::RemoveConstReference<SeqCntr>>())>;

    if (sc == nullptr) { return; }

    (SanityCheck)(sc);

    size_t elem_cnt{ core::seq_cntr::GetElemCnt(*sc) };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(cnt <= elem_cnt);

    Cursor pos_cursor;

    core::seq_cntr::Refer(*sc, idx, &pos_cursor, nullptr);

    (SanityCheck)(sc);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        core::seq_cntr::GetCursorIdx(*sc, &pos_cursor) == idx);

    (SanityCheck)(sc);

    size_t origin_cnt{ cnt };

    size_t cur_cnt{ std::min(elem_cnt - idx, cnt) };

    {
        size_t old_elem_cnt{ core::seq_cntr::GetElemCnt(*sc) };

        if constexpr (dst.IsNull()) {
            core::seq_cntr::Erase(
                *sc, &pos_cursor, cur_cnt,
                core::seq_endpoint::acceptor::BasicAcceptor{});
        } else {
            core::lin_seq_endpoint::acceptor::Acceptor<DstStorageView> acceptor{
                .data{ dst },
                .elem_stride{ static_cast<ptrdiff_t>(dst_elem_stride) },
                .elem_cnt{ origin_cnt },
            };

            core::seq_cntr::Erase(*sc, &pos_cursor, cur_cnt, acceptor);

            dst.ptr = acceptor.data.ptr;
        }

        (SanityCheck)(sc);

        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            core::seq_cntr::GetElemCnt(*sc) == old_elem_cnt - cur_cnt);
    }

    cnt -= cur_cnt;

    ZETA_Core_DebugUtils_Diag_PromiseAssert(core::seq_cntr::GetElemCnt(*sc) ==
                                            elem_cnt - cur_cnt);

    (SanityCheck)(sc);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        core::seq_cntr::GetCursorIdx(*sc, &pos_cursor) == idx);

    (SanityCheck)(sc);

    core::seq_cntr::PeekL(*sc, &pos_cursor, nullptr);

    (SanityCheck)(sc);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        core::seq_cntr::GetCursorIdx(*sc, &pos_cursor) == 0);

    {
        cur_cnt = cnt;

        size_t old_elem_cnt{ core::seq_cntr::GetElemCnt(*sc) };

        if constexpr (dst.IsNull()) {
            core::seq_cntr::Erase(
                *sc, &pos_cursor, cur_cnt,
                core::seq_endpoint::acceptor::BasicAcceptor{});
        } else {
            core::lin_seq_endpoint::acceptor::Acceptor<DstStorageView> acceptor{
                .data{ dst },
                .elem_stride{ static_cast<ptrdiff_t>(dst_elem_stride) },
                .elem_cnt{ origin_cnt },
            };

            core::seq_cntr::Erase(*sc, &pos_cursor, cur_cnt, acceptor);

            dst.ptr = acceptor.data.ptr;
        }

        (SanityCheck)(sc);

        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            core::seq_cntr::GetElemCnt(*sc) == old_elem_cnt - cur_cnt);
    }
}

template <typename SeqCntr>
constexpr void CheckCursor(random::RandomContext& random_context, SeqCntr* sc,
                           size_t max_op_size) {
    using Cursor = core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetCursorType<
                 core::meta::RemoveConstReference<SeqCntr>>())>;

    ZETA_Core_DebugUtils_Diag_PromiseAssert(sc != nullptr);

    size_t size{ core::seq_cntr::GetElemCnt(*sc) };

    Cursor cursor;

    core::seq_cntr::GetLBCursor(*sc, &cursor);

    for (size_t idx{ static_cast<size_t>(-1) }; idx != size; ++idx) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            core::seq_cntr::GetCursorIdx(*sc, &cursor) == idx);

        core::seq_cntr::CursorStepR(*sc, &cursor);
    }

    core::seq_cntr::GetRBCursor(*sc, &cursor);

    for (size_t idx{ size }; idx != static_cast<size_t>(-1); --idx) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            core::seq_cntr::GetCursorIdx(*sc, &cursor) == idx);

        core::seq_cntr::CursorStepL(*sc, &cursor);
    }

    Cursor cursor_a;
    Cursor cursor_b;
    Cursor cursor_c;

    for (size_t i{ 0 }; i < max_op_size; ++i) {
        size_t idx_a{ static_cast<size_t>(
            random::GenUniformRandomInt<long long>(random_context, -1, size)) };
        size_t idx_b{ static_cast<size_t>(
            random::GenUniformRandomInt<long long>(random_context, -1, size)) };

        core::seq_cntr::Refer(*sc, idx_a, &cursor_a, nullptr);
        core::seq_cntr::Refer(*sc, idx_b, &cursor_b, nullptr);

        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            core::seq_cntr::GetCursorIdx(*sc, &cursor_a) == idx_a);
        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            core::seq_cntr::GetCursorIdx(*sc, &cursor_b) == idx_b);

        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            core::seq_cntr::AreEqualCursor(*sc, &cursor_a, &cursor_b) ==
            (idx_a == idx_b));

        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            core::seq_cntr::CompareCursor(*sc, &cursor_a, &cursor_b) ==
            core::comparison::BasicCompare(core::comparison::OpTags::Order{},
                                           idx_a + 1, idx_b + 1));

        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            core::seq_cntr::GetCursorDist(*sc, &cursor_a, &cursor_b) ==
            idx_b - idx_a);

        core::seq_cntr::Refer(*sc, idx_a, &cursor_c, nullptr);

        if (idx_a + 1 <= idx_b + 1) {
            core::seq_cntr::CursorAdvanceR(*sc, &cursor_c, idx_b - idx_a);
        } else {
            core::seq_cntr::CursorAdvanceL(*sc, &cursor_c, idx_a - idx_b);
        }

        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            core::seq_cntr::GetCursorIdx(*sc, &cursor_c) == idx_b);

        core::seq_cntr::Refer(*sc, idx_b, &cursor_c, nullptr);

        if (idx_a + 1 <= idx_b + 1) {
            core::seq_cntr::CursorAdvanceL(*sc, &cursor_c, idx_b - idx_a);
        } else {
            core::seq_cntr::CursorAdvanceR(*sc, &cursor_c, idx_a - idx_b);
        }

        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            core::seq_cntr::GetCursorIdx(*sc, &cursor_c) == idx_a);
    }
}

template <typename SeqCntr>
constexpr size_t MirrorGetElemCnt(std::vector<SeqCntr*> const& scs) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(!scs.empty());

    size_t elem_cnt{ core::seq_cntr::GetElemCnt(*scs[0]) };

    for (auto& sc : scs) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            elem_cnt == core::seq_cntr::GetElemCnt(*sc));
    }

    return elem_cnt;
}

template <typename SeqCntr>
constexpr void MirrorRandomRead_(
    random::RandomContext& random_context, SeqCntr* sc, size_t idx, size_t cnt,
    bool& read, core::lifecycle::StorageLifeState& buffer_life_state_a,
    core::lifecycle::StorageLifeState& buffer_life_state_b,
    core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetElemType<SeqCntr>())>* buffer_a,
    core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetElemType<SeqCntr>())>* buffer_b,
    size_t elem_stride_a, size_t elem_stride_b) {
    using Elem = core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetElemType<SeqCntr>())>;

    if (buffer_life_state_b == core::lifecycle::StorageLifeState::Mem) {
        (Read)(random_context, sc, idx, cnt,
               core::lifecycle::ConstructingMemToObjView<Elem>{ buffer_b },
               elem_stride_b);
    } else {
        (Read)(random_context, sc, idx, cnt,
               core::lifecycle::LeftObjView<Elem>{ buffer_b }, elem_stride_b);
    }

    buffer_life_state_b = core::lifecycle::StorageLifeState::Obj;

    if (read) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            core::comparison_utils::BasicLinObjSeqLexCompare(
                core::comparison::OpTags::Equal{}, buffer_a, buffer_b,
                static_cast<ptrdiff_t>(elem_stride_a),
                static_cast<ptrdiff_t>(elem_stride_b), cnt, cnt));
    } else {
        read = true;

        switch (random::GenUniformRandomInt<int>(random_context, 0, 2)) {
        case 0:
            if (buffer_life_state_a == core::lifecycle::StorageLifeState::Mem) {
                core::utils::DisjointLinSeqTransfer(
                    core::lifecycle::ConstructingMemToObjView<Elem>{ buffer_a },
                    core::lifecycle::ConstLeftObjView<Elem>{ buffer_b },
                    elem_stride_a, elem_stride_b, cnt);
            } else {
                core::utils::DisjointLinSeqTransfer(
                    core::lifecycle::LeftObjView<Elem>{ buffer_a },
                    core::lifecycle::ConstLeftObjView<Elem>{ buffer_b },
                    elem_stride_a, elem_stride_b, cnt);
            }

            break;

        case 1:
            if (buffer_life_state_a == core::lifecycle::StorageLifeState::Mem) {
                core::utils::DisjointLinSeqTransfer(
                    core::lifecycle::ConstructingMemToObjView<Elem>{ buffer_a },
                    core::lifecycle::RightObjView<Elem>{ buffer_b },
                    elem_stride_a, elem_stride_b, cnt);
            } else {
                core::utils::DisjointLinSeqTransfer(
                    core::lifecycle::LeftObjView<Elem>{ buffer_a },
                    core::lifecycle::RightObjView<Elem>{ buffer_b },
                    elem_stride_a, elem_stride_b, cnt);
            }

            break;

        case 2:
            if (buffer_life_state_a == core::lifecycle::StorageLifeState::Mem) {
                core::utils::DisjointLinSeqTransfer(
                    core::lifecycle::ConstructingMemToObjView<Elem>{ buffer_a },
                    core::lifecycle::DestructingObjToMemView<Elem>{ buffer_b },
                    elem_stride_a, elem_stride_b, cnt);
            } else {
                core::utils::DisjointLinSeqTransfer(
                    core::lifecycle::LeftObjView<Elem>{ buffer_a },
                    core::lifecycle::DestructingObjToMemView<Elem>{ buffer_b },
                    elem_stride_a, elem_stride_b, cnt);
            }

            buffer_life_state_b = core::lifecycle::StorageLifeState::Mem;

            break;

        default: ZETA_Core_DebugUtils_Diag_Unreachable();
        };

        buffer_life_state_a = core::lifecycle::StorageLifeState::Obj;
    }
}

template <typename... SeqCntrs>
constexpr void MirrorRandomRead(random::RandomContext& random_context,
                                size_t max_op_size, SeqCntrs*... scs) {
    using Elem = core::meta::GetTypeWrapperType<decltype((
        MirrorGetElemType<SeqCntrs...>)())>;

    constexpr size_t elem_size{ sizeof(Elem) };

    size_t elem_cnt{ (MirrorGetElemCnt)(scs...) };

    size_t idx{ random::GenUniformRandomInt<size_t>(random_context, 0,
                                                    elem_cnt) };
    size_t cnt{ random::GenUniformRandomInt<size_t>(
        random_context, 0, std::min(max_op_size, elem_cnt)) };

    size_t elem_stride_a{ (GenRandomStride<Elem>)(random_context, elem_size) };
    size_t elem_stride_b{ (GenRandomStride<Elem>)(random_context, elem_size) };

    ZETA_Core_DebugUtils_Logging_ImmLogVar(elem_cnt);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(idx);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(cnt);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(elem_stride_a);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(elem_stride_b);

    Elem* buffer_a{ cnt == 0 ? nullptr
                             : core::debug_utils::memory::Malloc<Elem>(
                                   elem_stride_a * (cnt - 1) + elem_size) };

    Elem* buffer_b{ cnt == 0 ? nullptr
                             : core::debug_utils::memory::Malloc<Elem>(
                                   elem_stride_b * (cnt - 1) + elem_size) };

    core::lifecycle::StorageLifeState buffer_life_state_a;
    core::lifecycle::StorageLifeState buffer_life_state_b;

    switch (random::GenUniformRandomInt<int>(random_context, 0, 1)) {
    case 0: buffer_life_state_a = core::lifecycle::StorageLifeState::Mem; break;
    case 1: buffer_life_state_a = core::lifecycle::StorageLifeState::Obj; break;
    default: ZETA_Core_DebugUtils_Diag_Unreachable();
    }

    switch (random::GenUniformRandomInt<int>(random_context, 0, 1)) {
    case 0: buffer_life_state_b = core::lifecycle::StorageLifeState::Mem; break;
    case 1: buffer_life_state_b = core::lifecycle::StorageLifeState::Obj; break;
    default: ZETA_Core_DebugUtils_Diag_Unreachable();
    }

    if (buffer_life_state_a == core::lifecycle::StorageLifeState::Obj) {
        core::lifecycle::InvokeLinSeqConstructor(buffer_a, elem_stride_a, cnt);
    }

    if (buffer_life_state_b == core::lifecycle::StorageLifeState::Obj) {
        core::lifecycle::InvokeLinSeqConstructor(buffer_b, elem_stride_b, cnt);
    }

    bool read{ false };

    ((MirrorRandomRead_)(random_context, scs, idx, cnt, read,
                         buffer_life_state_a, buffer_life_state_b, buffer_a,
                         buffer_b, elem_stride_a, elem_stride_b),
     ...);

    if (buffer_life_state_a == core::lifecycle::StorageLifeState::Obj) {
        core::lifecycle::InvokeLinSeqDestructor(buffer_a, elem_stride_a, cnt);
    }

    if (buffer_life_state_b == core::lifecycle::StorageLifeState::Obj) {
        core::lifecycle::InvokeLinSeqDestructor(buffer_b, elem_stride_b, cnt);
    }

    core::debug_utils::memory::Free(buffer_a);
    core::debug_utils::memory::Free(buffer_b);
}

template <typename SeqCntr>
constexpr void MirrorRandomWrite_(
    random::RandomContext& random_context, SeqCntr* sc, size_t idx, size_t cnt,
    core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetElemType<SeqCntr>())>* buffer_a,
    core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetElemType<SeqCntr>())>* buffer_b,
    size_t elem_stride) {
    using Elem = core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetElemType<SeqCntr>())>;

    (Write)(random_context, sc, idx, cnt,
            core::lifecycle::ConstLeftObjView<Elem>{ buffer_a }, elem_stride);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        core::comparison_utils::BasicLinObjSeqLexCompare(
            core::comparison::OpTags::Equal{}, buffer_a, buffer_b,
            static_cast<ptrdiff_t>(elem_stride),
            static_cast<ptrdiff_t>(elem_stride), cnt, cnt));
}

template <typename... SeqCntrs>
constexpr void MirrorRandomWrite(random::RandomContext& random_context,
                                 size_t max_op_size, SeqCntrs*... scs) {
    using Elem = core::meta::GetTypeWrapperType<decltype((
        MirrorGetElemType<SeqCntrs...>)())>;

    constexpr size_t elem_size{ sizeof(Elem) };

    size_t elem_cnt{ (MirrorGetElemCnt)(scs...) };

    size_t idx{ random::GenUniformRandomInt<size_t>(random_context, 0,
                                                    elem_cnt) };
    size_t cnt{ random::GenUniformRandomInt<size_t>(
        random_context, 0, std::min(max_op_size, elem_cnt)) };

    size_t elem_stride{ (GenRandomStride<Elem>)(random_context, elem_size) };

    ZETA_Core_DebugUtils_Logging_ImmLogVar(elem_cnt);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(idx);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(cnt);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(elem_stride);

    Elem* buffer_a{ cnt == 0 ? nullptr
                             : core::debug_utils::memory::Malloc<Elem>(
                                   elem_stride * (cnt - 1) + elem_size) };
    Elem* buffer_b{ cnt == 0 ? nullptr
                             : core::debug_utils::memory::Malloc<Elem>(
                                   elem_stride * (cnt - 1) + elem_size) };

    random::GenRandomLinSeq(random_context,
                            core::lifecycle::StorageLifeState::Mem, buffer_a,
                            elem_stride, cnt);

    core::utils::DisjointLinSeqTransfer(
        core::lifecycle::ConstructingMemToObjView<Elem>{ buffer_b },
        core::lifecycle::ConstLeftObjView<Elem>{ buffer_a }, elem_stride,
        elem_stride, cnt);

    ((MirrorRandomWrite_)(random_context, scs, idx, cnt, buffer_a, buffer_b,
                          elem_stride),
     ...);

    core::lifecycle::InvokeLinSeqDestructor(buffer_a, elem_stride, cnt);
    core::lifecycle::InvokeLinSeqDestructor(buffer_b, elem_stride, cnt);

    core::debug_utils::memory::Free(buffer_a);
    core::debug_utils::memory::Free(buffer_b);
}

template <typename SeqCntr>
constexpr void MirrorRandomPushL_(
    random::RandomContext& random_context, SeqCntr* sc, size_t cnt,
    core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetElemType<SeqCntr>())>* buffer_a,
    core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetElemType<SeqCntr>())>* buffer_b,
    size_t elem_stride) {
    using Elem = core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetElemType<SeqCntr>())>;

    (PushL)(random_context, sc, cnt,
            core::lifecycle::ConstLeftObjView<Elem>{ buffer_a }, elem_stride);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        core::comparison_utils::BasicLinObjSeqLexCompare(
            core::comparison::OpTags::Equal{}, buffer_a, buffer_b,
            static_cast<ptrdiff_t>(elem_stride),
            static_cast<ptrdiff_t>(elem_stride), cnt, cnt));
}

template <typename... SeqCntrs>
constexpr void MirrorRandomPushL(random::RandomContext& random_context,
                                 size_t max_op_size, SeqCntrs*... scs) {
    using Elem = core::meta::GetTypeWrapperType<decltype((
        MirrorGetElemType<SeqCntrs...>)())>;

    constexpr size_t elem_size{ sizeof(Elem) };

    size_t elem_cnt{ (MirrorGetElemCnt)(scs...) };

    size_t elem_stride{ (GenRandomStride<Elem>)(random_context, elem_size) };

    size_t cnt{ random::GenUniformRandomInt<size_t>(random_context, 0,
                                                    max_op_size) };

    ZETA_Core_DebugUtils_Logging_ImmLogVar(elem_cnt);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(cnt);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(elem_stride);

    Elem* buffer_a{ cnt == 0 ? nullptr
                             : core::debug_utils::memory::Malloc<Elem>(
                                   elem_stride * (cnt - 1) + elem_size) };
    Elem* buffer_b{ cnt == 0 ? nullptr
                             : core::debug_utils::memory::Malloc<Elem>(
                                   elem_stride * (cnt - 1) + elem_size) };

    random::GenRandomLinSeq(random_context,
                            core::lifecycle::StorageLifeState::Mem, buffer_a,
                            elem_stride, cnt);

    core::utils::DisjointLinSeqTransfer(
        core::lifecycle::ConstructingMemToObjView<Elem>{ buffer_b },
        core::lifecycle::ConstLeftObjView<Elem>{ buffer_a }, elem_stride,
        elem_stride, cnt);

    ((MirrorRandomPushL_)(random_context, scs, cnt, buffer_a, buffer_b,
                          elem_stride),
     ...);

    core::lifecycle::InvokeLinSeqDestructor(buffer_a, elem_stride, cnt);
    core::lifecycle::InvokeLinSeqDestructor(buffer_b, elem_stride, cnt);

    core::debug_utils::memory::Free(buffer_a);
    core::debug_utils::memory::Free(buffer_b);
}

template <typename SeqCntr>
constexpr void MirrorRandomPushR_(
    random::RandomContext& random_context, SeqCntr* sc, size_t cnt,
    core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetElemType<SeqCntr>())>* buffer_a,
    core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetElemType<SeqCntr>())>* buffer_b,
    size_t elem_stride) {
    using Elem = core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetElemType<SeqCntr>())>;

    (PushR)(random_context, sc, cnt,
            core::lifecycle::ConstLeftObjView<Elem>{ buffer_a }, elem_stride);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        core::comparison_utils::BasicLinObjSeqLexCompare(
            core::comparison::OpTags::Equal{}, buffer_a, buffer_b,
            static_cast<ptrdiff_t>(elem_stride),
            static_cast<ptrdiff_t>(elem_stride), cnt, cnt));
}

template <typename... SeqCntrs>
constexpr void MirrorRandomPushR(random::RandomContext& random_context,
                                 size_t max_op_size, SeqCntrs*... scs) {
    using Elem = core::meta::GetTypeWrapperType<decltype((
        MirrorGetElemType<SeqCntrs...>)())>;

    constexpr size_t elem_size{ sizeof(Elem) };

    size_t elem_cnt{ (MirrorGetElemCnt)(scs...) };

    size_t cnt{ random::GenUniformRandomInt<size_t>(random_context, 0,
                                                    max_op_size) };

    size_t elem_stride{ (GenRandomStride<Elem>)(random_context, elem_size) };

    ZETA_Core_DebugUtils_Logging_ImmLogVar(elem_cnt);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(cnt);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(elem_stride);

    Elem* buffer_a{ cnt == 0 ? nullptr
                             : core::debug_utils::memory::Malloc<Elem>(
                                   elem_stride * (cnt - 1) + elem_size) };
    Elem* buffer_b{ cnt == 0 ? nullptr
                             : core::debug_utils::memory::Malloc<Elem>(
                                   elem_stride * (cnt - 1) + elem_size) };

    random::GenRandomLinSeq(random_context,
                            core::lifecycle::StorageLifeState::Mem, buffer_a,
                            elem_stride, cnt);

    core::utils::DisjointLinSeqTransfer(
        core::lifecycle::ConstructingMemToObjView<Elem>{ buffer_b },
        core::lifecycle::ConstLeftObjView<Elem>{ buffer_a }, elem_stride,
        elem_stride, cnt);

    ((MirrorRandomPushR_)(random_context, scs, cnt, buffer_a, buffer_b,
                          elem_stride),
     ...);

    core::lifecycle::InvokeLinSeqDestructor(buffer_a, elem_stride, cnt);
    core::lifecycle::InvokeLinSeqDestructor(buffer_b, elem_stride, cnt);

    core::debug_utils::memory::Free(buffer_a);
    core::debug_utils::memory::Free(buffer_b);
}

template <typename SeqCntr>
constexpr void MirrorRandomPopL_(
    random::RandomContext& random_context, size_t& sc_i, SeqCntr* sc,
    size_t cnt, core::lifecycle::StorageLifeState& buffer_life_state_a,
    core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetElemType<SeqCntr>())>* buffer_a,
    size_t elem_stride_a,
    core::lifecycle::StorageLifeState& buffer_life_state_b,
    core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetElemType<SeqCntr>())>* buffer_b,
    size_t elem_stride_b) {
    using Elem = core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetElemType<SeqCntr>())>;

    switch (sc_i == 0 ? buffer_life_state_a : buffer_life_state_b) {
    case core::lifecycle::StorageLifeState::Mem: {
        Elem* cur_buffer{ sc_i == 0 ? buffer_a : buffer_b };
        size_t cur_elem_stride{ sc_i == 0 ? elem_stride_a : elem_stride_b };

        if (cur_buffer == nullptr) {
            (PopL)(random_context, sc, cnt, core::lifecycle::NullView<Elem>{},
                   cur_elem_stride);
        } else {
            (PopL)(
                random_context, sc, cnt,
                core::lifecycle::ConstructingMemToObjView<Elem>{ cur_buffer },
                cur_elem_stride);
        }

        break;
    }

    case core::lifecycle::StorageLifeState::Obj: {
        Elem* cur_buffer{ sc_i == 0 ? buffer_a : buffer_b };
        size_t cur_elem_stride{ sc_i == 0 ? elem_stride_a : elem_stride_b };

        if (cur_buffer == nullptr) {
            (PopL)(random_context, sc, cnt, core::lifecycle::NullView<Elem>{},
                   cur_elem_stride);
        } else {
            (PopL)(random_context, sc, cnt,
                   core::lifecycle::LeftObjView<Elem>{ cur_buffer },
                   cur_elem_stride);
        }

        break;
    }

    default: ZETA_Core_DebugUtils_Diag_Unreachable();
    }

    if (sc_i == 0) {
        buffer_life_state_a = core::lifecycle::StorageLifeState::Obj;
    } else {
        buffer_life_state_b = core::lifecycle::StorageLifeState::Obj;
    }

    if (buffer_a != nullptr && buffer_b != nullptr && 0 < sc_i) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            core::comparison_utils::BasicLinObjSeqLexCompare(
                core::comparison::OpTags::Equal{}, buffer_a, buffer_b,
                static_cast<ptrdiff_t>(elem_stride_a),
                static_cast<ptrdiff_t>(elem_stride_b), cnt, cnt));
    }

    ++sc_i;
}

template <typename... SeqCntrs>
constexpr void MirrorRandomPopL(random::RandomContext& random_context,
                                size_t max_op_size, SeqCntrs*... scs) {
    using Elem = core::meta::GetTypeWrapperType<decltype((
        MirrorGetElemType<SeqCntrs...>)())>;

    constexpr size_t elem_size{ sizeof(Elem) };

    size_t elem_cnt{ (MirrorGetElemCnt)(scs...) };

    size_t cnt{ random::GenUniformRandomInt<size_t>(
        random_context, 0, std::min(max_op_size, elem_cnt)) };

    bool read{ random::GenUniformRandomInt<int>(random_context, 0, 1) == 0 };

    size_t elem_stride_a{ (GenRandomStride<Elem>)(random_context, elem_size) };
    size_t elem_stride_b{ (GenRandomStride<Elem>)(random_context, elem_size) };

    ZETA_Core_DebugUtils_Logging_ImmLogVar(elem_cnt);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(cnt);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(read);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(elem_stride_a);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(elem_stride_b);

    Elem* buffer_a{ !read || cnt == 0
                        ? nullptr
                        : core::debug_utils::memory::Malloc<Elem>(
                              elem_stride_a * (cnt - 1) + elem_size) };

    Elem* buffer_b{ !read || cnt == 0
                        ? nullptr
                        : core::debug_utils::memory::Malloc<Elem>(
                              elem_stride_b * (cnt - 1) + elem_size) };

    core::lifecycle::StorageLifeState buffer_life_state_a;
    core::lifecycle::StorageLifeState buffer_life_state_b;

    switch (random::GenUniformRandomInt<int>(random_context, 0, 1)) {
    case 0: buffer_life_state_a = core::lifecycle::StorageLifeState::Mem; break;
    case 1: buffer_life_state_a = core::lifecycle::StorageLifeState::Obj; break;
    default: ZETA_Core_DebugUtils_Diag_Unreachable();
    }

    switch (random::GenUniformRandomInt<int>(random_context, 0, 1)) {
    case 0: buffer_life_state_b = core::lifecycle::StorageLifeState::Mem; break;
    case 1: buffer_life_state_b = core::lifecycle::StorageLifeState::Obj; break;
    default: ZETA_Core_DebugUtils_Diag_Unreachable();
    }

    if (read && buffer_life_state_a == core::lifecycle::StorageLifeState::Obj) {
        core::lifecycle::InvokeLinSeqConstructor(buffer_a, elem_stride_a, cnt);
    }

    if (read && buffer_life_state_b == core::lifecycle::StorageLifeState::Obj) {
        core::lifecycle::InvokeLinSeqConstructor(buffer_b, elem_stride_b, cnt);
    }

    size_t sc_i{ 0 };

    ((MirrorRandomPopL_)(random_context, sc_i, scs, cnt, buffer_life_state_a,
                         buffer_a, elem_stride_a, buffer_life_state_b, buffer_b,
                         elem_stride_b),
     ...);

    if (read && buffer_life_state_a == core::lifecycle::StorageLifeState::Obj) {
        core::lifecycle::InvokeLinSeqDestructor(buffer_a, elem_stride_a, cnt);
    }

    if (read && buffer_life_state_b == core::lifecycle::StorageLifeState::Obj) {
        core::lifecycle::InvokeLinSeqDestructor(buffer_b, elem_stride_b, cnt);
    }

    if (buffer_a != nullptr) { core::debug_utils::memory::Free(buffer_a); }
    if (buffer_b != nullptr) { core::debug_utils::memory::Free(buffer_b); }
}

template <typename SeqCntr>
constexpr void MirrorRandomPopR_(
    random::RandomContext& random_context, size_t& sc_i, SeqCntr* sc,
    size_t cnt, core::lifecycle::StorageLifeState& buffer_life_state_a,
    core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetElemType<SeqCntr>())>* buffer_a,
    size_t elem_stride_a,
    core::lifecycle::StorageLifeState& buffer_life_state_b,
    core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetElemType<SeqCntr>())>* buffer_b,
    size_t elem_stride_b) {
    using Elem = core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetElemType<SeqCntr>())>;

    switch (sc_i == 0 ? buffer_life_state_a : buffer_life_state_b) {
    case core::lifecycle::StorageLifeState::Mem: {
        Elem* cur_buffer{ sc_i == 0 ? buffer_a : buffer_b };
        size_t cur_elem_stride{ sc_i == 0 ? elem_stride_a : elem_stride_b };

        if (cur_buffer == nullptr) {
            (PopR)(random_context, sc, cnt, core::lifecycle::NullView<Elem>{},
                   cur_elem_stride);
        } else {
            (PopR)(
                random_context, sc, cnt,
                core::lifecycle::ConstructingMemToObjView<Elem>{ cur_buffer },
                cur_elem_stride);
        }

        break;
    }

    case core::lifecycle::StorageLifeState::Obj: {
        Elem* cur_buffer{ sc_i == 0 ? buffer_a : buffer_b };
        size_t cur_elem_stride{ sc_i == 0 ? elem_stride_a : elem_stride_b };

        if (cur_buffer == nullptr) {
            (PopR)(random_context, sc, cnt, core::lifecycle::NullView<Elem>{},
                   cur_elem_stride);
        } else {
            (PopR)(random_context, sc, cnt,
                   core::lifecycle::LeftObjView<Elem>{ cur_buffer },
                   cur_elem_stride);
        }
        break;
    }

    default: ZETA_Core_DebugUtils_Diag_Unreachable();
    }

    if (sc_i == 0) {
        buffer_life_state_a = core::lifecycle::StorageLifeState::Obj;
    } else {
        buffer_life_state_b = core::lifecycle::StorageLifeState::Obj;
    }

    if (buffer_a != nullptr && buffer_b != nullptr && 0 < sc_i) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            core::comparison_utils::BasicLinObjSeqLexCompare(
                core::comparison::OpTags::Equal{}, buffer_a, buffer_b,
                static_cast<ptrdiff_t>(elem_stride_a),
                static_cast<ptrdiff_t>(elem_stride_b), cnt, cnt));
    }

    ++sc_i;
}

template <typename... SeqCntrs>
constexpr void MirrorRandomPopR(random::RandomContext& random_context,
                                size_t max_op_size, SeqCntrs*... scs) {
    using Elem = core::meta::GetTypeWrapperType<decltype((
        MirrorGetElemType<SeqCntrs...>)())>;

    constexpr size_t elem_size{ sizeof(Elem) };

    size_t elem_cnt{ (MirrorGetElemCnt)(scs...) };

    size_t cnt{ random::GenUniformRandomInt<size_t>(
        random_context, 0, std::min(max_op_size, elem_cnt)) };

    bool read{ random::GenUniformRandomInt<int>(random_context, 0, 1) == 0 };

    size_t elem_stride_a{ (GenRandomStride<Elem>)(random_context, elem_size) };
    size_t elem_stride_b{ (GenRandomStride<Elem>)(random_context, elem_size) };

    ZETA_Core_DebugUtils_Logging_ImmLogVar(elem_cnt);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(cnt);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(read);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(elem_stride_a);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(elem_stride_b);

    Elem* buffer_a{ !read || cnt == 0
                        ? nullptr
                        : core::debug_utils::memory::Malloc<Elem>(
                              elem_stride_a * (cnt - 1) + elem_size) };

    Elem* buffer_b{ !read || cnt == 0
                        ? nullptr
                        : core::debug_utils::memory::Malloc<Elem>(
                              elem_stride_b * (cnt - 1) + elem_size) };

    core::lifecycle::StorageLifeState buffer_life_state_a;
    core::lifecycle::StorageLifeState buffer_life_state_b;

    switch (random::GenUniformRandomInt<int>(random_context, 0, 1)) {
    case 0: buffer_life_state_a = core::lifecycle::StorageLifeState::Mem; break;
    case 1: buffer_life_state_a = core::lifecycle::StorageLifeState::Obj; break;
    default: ZETA_Core_DebugUtils_Diag_Unreachable();
    }

    switch (random::GenUniformRandomInt<int>(random_context, 0, 1)) {
    case 0: buffer_life_state_b = core::lifecycle::StorageLifeState::Mem; break;
    case 1: buffer_life_state_b = core::lifecycle::StorageLifeState::Obj; break;
    default: ZETA_Core_DebugUtils_Diag_Unreachable();
    }

    if (buffer_a != nullptr &&
        buffer_life_state_a == core::lifecycle::StorageLifeState::Obj) {
        core::lifecycle::InvokeLinSeqConstructor(buffer_a, elem_stride_a, cnt);
    }

    if (buffer_b != nullptr &&
        buffer_life_state_b == core::lifecycle::StorageLifeState::Obj) {
        core::lifecycle::InvokeLinSeqConstructor(buffer_b, elem_stride_b, cnt);
    }

    size_t sc_i{ 0 };

    ((MirrorRandomPopR_)(random_context, sc_i, scs, cnt, buffer_life_state_a,
                         buffer_a, elem_stride_a, buffer_life_state_b, buffer_b,
                         elem_stride_b),
     ...);

    if (buffer_a != nullptr &&
        buffer_life_state_a == core::lifecycle::StorageLifeState::Obj) {
        core::lifecycle::InvokeLinSeqDestructor(buffer_a, elem_stride_a, cnt);
        core::debug_utils::memory::Free(buffer_a);
    }

    if (buffer_b != nullptr &&
        buffer_life_state_b == core::lifecycle::StorageLifeState::Obj) {
        core::lifecycle::InvokeLinSeqDestructor(buffer_b, elem_stride_b, cnt);
        core::debug_utils::memory::Free(buffer_b);
    }
}

template <typename SeqCntr>
constexpr void MirrorRandomInsert_(
    random::RandomContext& random_context, SeqCntr* sc, size_t idx, size_t cnt,
    core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetElemType<SeqCntr>())>* buffer_a,
    core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetElemType<SeqCntr>())>* buffer_b,
    size_t elem_stride) {
    using Elem = core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetElemType<SeqCntr>())>;

    (Insert)(random_context, sc, idx, cnt,
             core::lin_seq_endpoint::provider::Provider<
                 core::lifecycle::ConstLeftObjView<Elem>>{
                 .data{ buffer_b },
                 .elem_stride{ static_cast<ptrdiff_t>(elem_stride) },
                 .elem_cnt{ core::seq_cntr::max_max_elem_cnt },
             });

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        core::comparison_utils::BasicLinObjSeqLexCompare(
            core::comparison::OpTags::Equal{}, buffer_a, buffer_b,
            static_cast<ptrdiff_t>(elem_stride),
            static_cast<ptrdiff_t>(elem_stride), cnt, cnt));
}

template <typename... SeqCntrs>
constexpr void MirrorRandomInsert(random::RandomContext& random_context,
                                  size_t max_op_size, SeqCntrs*... scs) {
    using Elem = core::meta::GetTypeWrapperType<decltype((
        MirrorGetElemType<SeqCntrs...>)())>;

    constexpr size_t elem_size{ sizeof(Elem) };

    size_t elem_cnt{ (MirrorGetElemCnt)(scs...) };

    size_t idx{ random::GenUniformRandomInt<size_t>(random_context, 0,
                                                    elem_cnt) };
    size_t cnt{ random::GenUniformRandomInt<size_t>(random_context, 0,
                                                    max_op_size) };

    size_t elem_stride{ (GenRandomStride<Elem>)(random_context, elem_size) };

    ZETA_Core_DebugUtils_Logging_ImmLogVar(elem_cnt);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(idx);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(cnt);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(elem_stride);

    Elem* buffer_a{ cnt == 0 ? nullptr
                             : core::debug_utils::memory::Malloc<Elem>(
                                   elem_stride * (cnt - 1) + elem_size) };
    Elem* buffer_b{ cnt == 0 ? nullptr
                             : core::debug_utils::memory::Malloc<Elem>(
                                   elem_stride * (cnt - 1) + elem_size) };

    random::GenRandomLinSeq(random_context,
                            core::lifecycle::StorageLifeState::Mem, buffer_a,
                            elem_stride, cnt);

    core::utils::DisjointLinSeqTransfer(
        core::lifecycle::ConstructingMemToObjView<Elem>{ buffer_b },
        core::lifecycle::ConstLeftObjView<Elem>{ buffer_a }, elem_stride,
        elem_stride, cnt);

    ((MirrorRandomInsert_)(random_context, scs, idx, cnt, buffer_a, buffer_b,
                           elem_stride),
     ...);

    core::lifecycle::InvokeLinSeqDestructor(buffer_a, elem_stride, cnt);
    core::lifecycle::InvokeLinSeqDestructor(buffer_b, elem_stride, cnt);

    core::debug_utils::memory::Free(buffer_a);
    core::debug_utils::memory::Free(buffer_b);
}

template <typename SeqCntr>
constexpr void MirrorRandomErase_(
    size_t& sc_i, SeqCntr* sc, size_t idx, size_t cnt, bool read,
    core::lifecycle::StorageLifeState& buffer_life_state_a,
    core::lifecycle::StorageLifeState& buffer_life_state_b,
    core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetElemType<SeqCntr>())>* buffer_a,
    core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetElemType<SeqCntr>())>* buffer_b,
    size_t elem_stride_a, size_t elem_stride_b

) {
    using Elem = core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetElemType<SeqCntr>())>;

    {
        core::lifecycle::StorageLifeState cur_buffer_life_state{
            sc_i == 0 ? buffer_life_state_a : buffer_life_state_b
        };

        Elem* cur_buffer{ sc_i == 0 ? buffer_a : buffer_b };

        size_t cur_elem_stride{ sc_i == 0 ? elem_stride_a : elem_stride_b };

        if (cur_buffer == nullptr) {
            (Erase)(sc, idx, cnt, core::lifecycle::NullView<Elem>{},
                    cur_elem_stride);
        } else {
            switch (cur_buffer_life_state) {
            case core::lifecycle::StorageLifeState::Mem:
                (Erase)(sc, idx, cnt,
                        core::lifecycle::ConstructingMemToObjView<Elem>{
                            cur_buffer },
                        cur_elem_stride);
                break;

            case core::lifecycle::StorageLifeState::Obj:
                (Erase)(sc, idx, cnt,
                        core::lifecycle::LeftObjView<Elem>{ cur_buffer },
                        cur_elem_stride);
                break;

            default: ZETA_Core_DebugUtils_Diag_Unreachable();
            }
        }
    }

    if (sc_i == 0) {
        buffer_life_state_a = core::lifecycle::StorageLifeState::Obj;
    } else {
        buffer_life_state_b = core::lifecycle::StorageLifeState::Obj;
    }

    if (read && 0 < sc_i) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            core::comparison_utils::BasicLinObjSeqLexCompare(
                core::comparison::OpTags::Equal{}, buffer_a, buffer_b,
                static_cast<ptrdiff_t>(elem_stride_a),
                static_cast<ptrdiff_t>(elem_stride_b), cnt, cnt));
    }

    ++sc_i;
}

template <typename... SeqCntrs>
constexpr void MirrorRandomErase(random::RandomContext& random_context,
                                 size_t max_op_size, SeqCntrs*... scs) {
    using Elem = core::meta::GetTypeWrapperType<decltype((
        MirrorGetElemType<SeqCntrs...>)())>;

    constexpr size_t elem_size{ sizeof(Elem) };

    size_t elem_cnt{ (MirrorGetElemCnt)(scs...) };

    size_t idx{ random::GenUniformRandomInt<size_t>(random_context, 0,
                                                    elem_cnt) };
    size_t cnt{ random::GenUniformRandomInt<size_t>(
        random_context, 0, std::min(max_op_size, elem_cnt)) };

    bool read{ random::GenUniformRandomInt<int>(random_context, 0, 1) == 0 };

    size_t elem_stride_a{ (GenRandomStride<Elem>)(random_context, elem_size) };
    size_t elem_stride_b{ (GenRandomStride<Elem>)(random_context, elem_size) };

    Elem* buffer_a{ !read || cnt == 0
                        ? nullptr
                        : core::debug_utils::memory::Malloc<Elem>(
                              elem_stride_a * (cnt - 1) + elem_size) };

    Elem* buffer_b{ !read || cnt == 0
                        ? nullptr
                        : core::debug_utils::memory::Malloc<Elem>(
                              elem_stride_b * (cnt - 1) + elem_size) };

    core::lifecycle::StorageLifeState buffer_life_state_a;
    core::lifecycle::StorageLifeState buffer_life_state_b;

    switch (random::GenUniformRandomInt<int>(random_context, 0, 1)) {
    case 0: buffer_life_state_a = core::lifecycle::StorageLifeState::Mem; break;
    case 1: buffer_life_state_a = core::lifecycle::StorageLifeState::Obj; break;
    default: ZETA_Core_DebugUtils_Diag_Unreachable();
    }

    switch (random::GenUniformRandomInt<int>(random_context, 0, 1)) {
    case 0: buffer_life_state_b = core::lifecycle::StorageLifeState::Mem; break;
    case 1: buffer_life_state_b = core::lifecycle::StorageLifeState::Obj; break;
    default: ZETA_Core_DebugUtils_Diag_Unreachable();
    }

    if (read && buffer_life_state_a == core::lifecycle::StorageLifeState::Obj) {
        core::lifecycle::InvokeLinSeqConstructor(buffer_a, elem_stride_a, cnt);
    }

    if (read && buffer_life_state_b == core::lifecycle::StorageLifeState::Obj) {
        core::lifecycle::InvokeLinSeqConstructor(buffer_b, elem_stride_b, cnt);
    }

    size_t sc_i{ 0 };

    ((MirrorRandomErase_)(sc_i, scs, idx, cnt, read, buffer_life_state_a,
                          buffer_life_state_b, buffer_a, buffer_b,
                          elem_stride_a, elem_stride_b),
     ...);

    if (read && buffer_life_state_a == core::lifecycle::StorageLifeState::Obj) {
        core::lifecycle::InvokeLinSeqDestructor(buffer_a, elem_stride_a, cnt);
    }

    if (read && buffer_life_state_b == core::lifecycle::StorageLifeState::Obj) {
        core::lifecycle::InvokeLinSeqDestructor(buffer_b, elem_stride_b, cnt);
    }

    if (buffer_a != nullptr) { core::debug_utils::memory::Free(buffer_a); }
    if (buffer_b != nullptr) { core::debug_utils::memory::Free(buffer_b); }
}

template <typename SeqCntr>
constexpr void MirrorRandomInit_(
    random::RandomContext& random_context, SeqCntr* sc, size_t elem_cnt,
    core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetElemType<SeqCntr>())>* buffer_a,
    core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetElemType<SeqCntr>())>* buffer_b,
    size_t elem_stride) {
    using Elem = core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetElemType<SeqCntr>())>;

    (Erase)(sc, 0, core::seq_cntr::GetElemCnt(*sc),
            core::lifecycle::NullView<Elem>{}, 0);

    (PushR)(random_context, sc, elem_cnt,
            core::lifecycle::ConstLeftObjView<Elem>{ buffer_b }, elem_stride);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        core::comparison_utils::BasicLinObjSeqLexCompare(
            core::comparison::OpTags::Equal{}, buffer_a, buffer_b,
            static_cast<ptrdiff_t>(elem_stride),
            static_cast<ptrdiff_t>(elem_stride), elem_cnt, elem_cnt));
}

template <typename... SeqCntrs>
constexpr void MirrorRandomInit(random::RandomContext& random_context,
                                size_t elem_cnt, SeqCntrs*... scs) {
    using Elem = core::meta::GetTypeWrapperType<decltype((
        MirrorGetElemType<SeqCntrs...>)())>;

    constexpr size_t elem_size{ sizeof(Elem) };

    size_t stride{ (GenRandomStride<Elem>)(random_context, elem_size) };

    ZETA_Core_DebugUtils_Logging_ImmLogVar(elem_size);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(stride);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(elem_cnt);

    Elem* buffer_a{ elem_cnt == 0 ? nullptr
                                  : core::debug_utils::memory::Malloc<Elem>(
                                        stride * (elem_cnt - 1) + elem_size) };
    Elem* buffer_b{ elem_cnt == 0 ? nullptr
                                  : core::debug_utils::memory::Malloc<Elem>(
                                        stride * (elem_cnt - 1) + elem_size) };

    random::GenRandomLinSeq(random_context,
                            core::lifecycle::StorageLifeState::Mem, buffer_a,
                            stride, elem_cnt);

    ZETA_Core_DebugUtils_Logging_ImmLogCurPos();

    core::utils::DisjointLinSeqTransfer(
        core::lifecycle::ConstructingMemToObjView<Elem>{ buffer_b },
        core::lifecycle::ConstLeftObjView<Elem>{ buffer_a }, stride, stride,
        elem_cnt);

    ZETA_Core_DebugUtils_Logging_ImmLogCurPos();

    ((MirrorRandomInit_)(random_context, scs, elem_cnt, buffer_a, buffer_b,
                         stride),
     ...);

    ZETA_Core_DebugUtils_Logging_ImmLogCurPos();

    core::lifecycle::InvokeLinSeqDestructor(buffer_a, stride, elem_cnt);
    core::lifecycle::InvokeLinSeqDestructor(buffer_b, stride, elem_cnt);

    core::debug_utils::memory::Free(buffer_a);
    core::debug_utils::memory::Free(buffer_b);
}

template <typename SeqCntrA, typename SeqCntrB>
constexpr void MirrorCompare2_(SeqCntrA* sc_a, SeqCntrB* sc_b) {
    using ElemA = core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetElemType<SeqCntrA>())>;

    using ElemB = core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetElemType<SeqCntrB>())>;

    using CursorA = core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetCursorType<
                 core::meta::RemoveConstReference<SeqCntrA>>())>;

    using CursorB = core::meta::GetTypeWrapperType<
        decltype(core::seq_cntr::GetCursorType<
                 core::meta::RemoveConstReference<SeqCntrB>>())>;

    constexpr size_t elem_size_a{ sizeof(ElemA) };
    constexpr size_t elem_size_b{ sizeof(ElemB) };

    size_t elem_cnt{ (MirrorGetElemCnt)(sc_a, sc_b) };

    CursorA cursor_a;
    CursorB cursor_b;

    ElemA buffer_a;
    ElemB buffer_b;

    core::seq_cntr::PeekL(*sc_a, &cursor_a, nullptr);
    core::seq_cntr::PeekL(*sc_b, &cursor_b, nullptr);

    for (size_t i{ 0 }; i < elem_cnt; ++i) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            core::seq_cntr::GetCursorIdx(*sc_a, &cursor_a) == i);

        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            core::seq_cntr::GetCursorIdx(*sc_b, &cursor_b) == i);

        core::seq_cntr::Read(
            *sc_a, &cursor_a, 1,
            core::lin_seq_endpoint::acceptor::Acceptor<
                core::lifecycle::LeftObjView<ElemA>>{
                .data{ &buffer_a },
                .elem_stride{ static_cast<ptrdiff_t>(elem_size_a) },
                .elem_cnt{ 1 },
            },
            &cursor_a);

        core::seq_cntr::Read(
            *sc_b, &cursor_b, 1,
            core::lin_seq_endpoint::acceptor::Acceptor<
                core::lifecycle::LeftObjView<ElemB>>{
                .data{ &buffer_b },
                .elem_stride{ static_cast<ptrdiff_t>(elem_size_b) },
                .elem_cnt{ 1 },
            },
            &cursor_b);

        ZETA_Core_DebugUtils_Diag_PromiseAssert(core::comparison::BasicCompare(
            core::comparison::OpTags::Equal{}, buffer_a, buffer_b));
    }

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        core::seq_cntr::GetCursorIdx(*sc_a, &cursor_a) == elem_cnt);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        core::seq_cntr::GetCursorIdx(*sc_b, &cursor_b) == elem_cnt);

    core::seq_cntr::PeekR(*sc_a, &cursor_a, nullptr);
    core::seq_cntr::PeekR(*sc_b, &cursor_b, nullptr);

    for (size_t i{ elem_cnt }; 0 < i--;) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            core::seq_cntr::GetCursorIdx(*sc_a, &cursor_a) == i);

        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            core::seq_cntr::GetCursorIdx(*sc_b, &cursor_b) == i);

        core::seq_cntr::Read(
            *sc_a, &cursor_a, 1,
            core::lin_seq_endpoint::acceptor::Acceptor<
                core::lifecycle::LeftObjView<ElemA>>{
                .data{ &buffer_a },
                .elem_stride{ static_cast<ptrdiff_t>(elem_size_a) },
                .elem_cnt{ 1 },
            },
            nullptr);

        core::seq_cntr::Read(
            *sc_b, &cursor_b, 1,
            core::lin_seq_endpoint::acceptor::Acceptor<
                core::lifecycle::LeftObjView<ElemB>>{
                .data{ &buffer_b },
                .elem_stride{ static_cast<ptrdiff_t>(elem_size_b) },
                .elem_cnt{ 1 },
            },
            nullptr);

        ZETA_Core_DebugUtils_Diag_PromiseAssert(core::comparison::BasicCompare(
            core::comparison::OpTags::Equal{}, buffer_a, buffer_b));

        core::seq_cntr::CursorStepL(*sc_a, &cursor_a);

        core::seq_cntr::CursorStepL(*sc_b, &cursor_b);
    }

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        core::seq_cntr::GetCursorIdx(*sc_a, &cursor_a) ==
        static_cast<size_t>(-1));

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        core::seq_cntr::GetCursorIdx(*sc_b, &cursor_b) ==
        static_cast<size_t>(-1));
}

constexpr void MirrorCompare_() {}

template <typename SeqCntr0>
constexpr void MirrorCompare_(SeqCntr0) {}

template <typename SeqCntr0, typename SeqCntr1, typename... SeqCntrs>
void MirrorCompare_(SeqCntr0 sc0, SeqCntr1 sc1, SeqCntrs*... scs) {
    (MirrorCompare2_)(sc0, sc1);
    (MirrorCompare_)(sc1, scs...);
}

template <typename SeqCntr0, typename SeqCntr1, typename... SeqCntrs>
void MirrorCompare(SeqCntr0 sc0, SeqCntr1 sc1, SeqCntrs*... scs) {
    (MirrorCompare_)(sc0, sc1, scs..., sc0);
}

enum Op : int {
    READ,
    WRITE,
    PUSH_L,
    PUSH_R,
    POP_L,
    POP_R,
    INSERT,
    ERASE,

    CURSOR_STEP_L,
    CURSOR_STEP_R,
    CURSOR_ADVANCE_L,
    CURSOR_ADVANCE_R,
};

template <typename Hook, typename... SeqCntrs>
void DoRandomOperations(random::RandomContext& random_context,  //

                        size_t iter_cnt,  //

                        size_t read_max_op_size,   //
                        size_t write_max_op_size,  //
                        size_t push_l_max_op_size,
                        size_t push_r_max_op_size,  //
                        size_t pop_l_max_op_size,   //
                        size_t pop_r_max_op_size,   //
                        size_t insert_max_op_size,  //
                        size_t erase_max_op_size,   //

                        size_t cursor_step_l_max_op_size,  //
                        size_t cursor_step_r_max_op_size,  //
                        size_t cursor_advance_l_op_size,   //
                        size_t cursor_advance_r_op_size,   //

                        Hook const& hook,  //

                        SeqCntrs*... scs) {
    ZETA_Core_Unused(cursor_step_l_max_op_size);
    ZETA_Core_Unused(cursor_step_r_max_op_size);
    ZETA_Core_Unused(cursor_advance_l_op_size);
    ZETA_Core_Unused(cursor_advance_r_op_size);

    std::vector<int> ops;

    if (0 < read_max_op_size) { ops.push_back(Op::READ); }

    if (0 < write_max_op_size) { ops.push_back(Op::WRITE); }

    if (0 < push_l_max_op_size) { ops.push_back(Op::PUSH_L); }

    if (0 < push_r_max_op_size) { ops.push_back(Op::PUSH_R); }

    if (0 < pop_l_max_op_size) { ops.push_back(Op::POP_L); }

    if (0 < pop_r_max_op_size) { ops.push_back(Op::POP_R); }

    if (0 < insert_max_op_size) { ops.push_back(Op::INSERT); }

    if (0 < erase_max_op_size) { ops.push_back(Op::ERASE); }

    ZETA_Core_DebugUtils_Diag_PromiseAssert(!ops.empty());

    for (size_t iter_i{ 0 }; iter_i < iter_cnt; ++iter_i) {
        switch (ops[random::GenUniformRandomInt<size_t>(random_context, 0,
                                                        ops.size() - 1)]) {
        case Op::READ:
            ZETA_Core_DebugUtils_Logging_ImmLogMsg("READ");
            (MirrorRandomRead)(random_context, read_max_op_size, scs...);
            break;

        case Op::WRITE:
            ZETA_Core_DebugUtils_Logging_ImmLogMsg("WRITE");
            (MirrorRandomWrite)(random_context, write_max_op_size, scs...);
            break;

        case Op::PUSH_L:
            ZETA_Core_DebugUtils_Logging_ImmLogMsg("PUSH_L");
            (MirrorRandomPushL)(random_context, push_l_max_op_size, scs...);
            break;

        case Op::PUSH_R:
            ZETA_Core_DebugUtils_Logging_ImmLogMsg("PUSH_R");
            (MirrorRandomPushR)(random_context, push_r_max_op_size, scs...);
            break;

        case Op::POP_L:
            ZETA_Core_DebugUtils_Logging_ImmLogMsg("POP_L");
            (MirrorRandomPopL)(random_context, pop_l_max_op_size, scs...);
            break;

        case Op::POP_R:
            ZETA_Core_DebugUtils_Logging_ImmLogMsg("POP_R");
            (MirrorRandomPopR)(random_context, pop_r_max_op_size, scs...);
            break;

        case Op::INSERT:
            ZETA_Core_DebugUtils_Logging_ImmLogMsg("INSERT");
            (MirrorRandomInsert)(random_context, insert_max_op_size, scs...);
            break;

        case Op::ERASE:
            ZETA_Core_DebugUtils_Logging_ImmLogMsg("ERASE");
            (MirrorRandomErase)(random_context, erase_max_op_size, scs...);
            break;

        default: ZETA_Core_DebugUtils_Diag_Unreachable();
        }

        ((SanityCheck)(scs), ...);

        ((CheckCursor)(random_context, scs, 16), ...);

        (MirrorCompare)(scs...);

        hook();
    }
}

}  // namespace zeta::core_test::seq_cntr_utils
