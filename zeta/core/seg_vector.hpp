#include <zeta/core/allocator.hpp>
#include <zeta/core/basic_bin_tree_node.hpp>
#include <zeta/core/circular_array.hpp>
#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/define.hpp>
// #include <zeta/core/generic_hash_table.hpp>
#include <zeta/core/conservative_staging_model.hpp>
#include <zeta/core/dummy_invariable.hpp>
#include <zeta/core/empty_seq_cntr.hpp>
#include <zeta/core/integral.hpp>
#include <zeta/core/meta.hpp>
#include <zeta/core/pool_allocator.hpp>
#include <zeta/core/seq_cntr.hpp>
#include <zeta/core/utils.hpp>

ZETA_Core_ClangdPreambleBarrier;

namespace zeta::core::seg_vector {

constexpr size_t max_seg_elem_slot_cnt{ integral::RangeMaxOf<unsigned short> };

using ColorUnderlying = unsigned;

static constexpr ColorUnderlying ref_color{ 1 };
static constexpr ColorUnderlying dat_color{ 2 };

template <bool en_staging>
using Color = meta::Conditional<
    en_staging, ColorUnderlying,
    dummy_invariable::DummyInvariable<ColorUnderlying, dat_color>>;

enum struct Family : unsigned char {
    Standalone,
    StagingFromHetero,
    StagingFromHeteroOrHomo,
};

enum struct OriginKind : unsigned char {
    Homo,
    Hetero,
};

enum struct MaterializationPolicy : unsigned char {
    Conservative,
    Opportunistic,
};

template <meta::IsObjectType Elem>
using CircularArray = circular_array::Cntr<Elem>;

template <bool staging>
using Node = basic_bin_tree_node::Node<
    void*,
    true,                                 // PColor
    staging,                              // LColor
    false,                                // RColor
    true,                                 // AccSize
    basic_bin_tree_node::PrimaryColor::P  // PrimaryColor
    >;

template <bool staging>
struct Seg {
    ZETA_Core_DebugStructPadding;

    Node<staging> n;

    ZETA_Core_DebugStructPadding;

    union {
        struct {
            size_t beg;
            size_t elem_cnt;
        } ref;

        struct {
            void* data;
            unsigned short elem_cnt;
            unsigned short rot;
        } dat;
    };

    constexpr Seg();
};

struct Cursor {
    size_t idx;
    void* n;
    size_t seg_idx;

    mutable bool elem_ptr_is_resolved;
    mutable void* elem_ptr;

#if ZETA_Core_DebugEnable
    mutable debug_utils::revision::Stamp stamp;
#endif

    constexpr Cursor() = default;

    constexpr Cursor(Cursor const& src_cursor) = default;

    constexpr Cursor(seq_cntr::CursorLimit const& src_cursor);

    constexpr operator seq_cntr::CursorLimit(this Cursor const& self);

    constexpr Cursor& operator=(Cursor const& src_cursor) = default;

    constexpr Cursor& operator=(seq_cntr::CursorLimit const& src_cursor);

    constexpr bool operator==(Cursor const&) const = default;
    constexpr bool operator!=(Cursor const&) const = default;
};

enum struct WriteBackStrategy : unsigned char {
    L      = 0b001,
    R      = 0b010,
    LR     = 0b011,
    Random = 0b100,
    Auto   = 0b111,
};

struct Stats {
    size_t ref_seg_cnt;
    size_t dat_seg_cnt;

    size_t ref_size;
    size_t dat_size;
};

template <Family family, seq_cntr::IsSeqCntrInst OriginInst,
          MaterializationPolicy mat_policy,
          allocator::IsAllocatorLike SegAllocatorLike,
          allocator::IsAllocatorLike DataAllocatorLike>
struct CntrStorage;

template <meta::IsNonConstObjectType Elem_,
          allocator::IsAllocatorLike SegAllocatorLike_,
          allocator::IsAllocatorLike DataAllocatorLike_>
struct CntrStorage<Family::Standalone, empty_seq_cntr::Cntr<Elem_> const,
                   MaterializationPolicy::Conservative, SegAllocatorLike_,
                   DataAllocatorLike_> {
    static constexpr Family family{ Family::Standalone };

    static constexpr bool en_staging{ false };

    static constexpr MaterializationPolicy mat_policy{
        MaterializationPolicy::Conservative
    };

    using Elem = Elem_;

    using Origin = empty_seq_cntr::Cntr<Elem>;

    using OriginInst = empty_seq_cntr::Cntr<Elem> const;

    using OriginCursor = meta::GetTypeWrapperType<
        decltype(seq_cntr::GetCursorType<
                 meta::RemoveConstReference<Origin>>())>;

    using SegAllocatorLike = SegAllocatorLike_;
    using SegAllocator     = meta::GetInstTypeFromLike<SegAllocatorLike>;

    using DataAllocatorLike = DataAllocatorLike_;
    using DataAllocator     = meta::GetInstTypeFromLike<DataAllocatorLike>;

    unsigned short seg_elem_slot_cnt;

    Node<en_staging>* lb;
    Node<en_staging>* rb;

    Node<en_staging>* root;

    SegAllocatorLike seg_alctr_like;
    DataAllocatorLike data_alctr_like;

#if ZETA_Core_DebugEnable
    debug_utils::revision::Stamp stamp;
#endif

    template <typename InitOriginInst, typename SegAllocatorLikeConstructArg,
              typename DataAllocatorLikeConstructArg>
    constexpr CntrStorage(
        size_t seg_elem_slot_cnt, InitOriginInst* origin,
        SegAllocatorLikeConstructArg&& seg_alctr_like_construct_arg,
        DataAllocatorLikeConstructArg&& data_alctr_like_construct_arg);
};

template <seq_cntr::IsSeqCntrInst OriginInst_,
          MaterializationPolicy mat_policy_,
          allocator::IsAllocatorLike SegAllocatorLike_,
          allocator::IsAllocatorLike DataAllocatorLike_>
struct CntrStorage<Family::StagingFromHetero, OriginInst_, mat_policy_,
                   SegAllocatorLike_, DataAllocatorLike_> {
    static constexpr Family family{ Family::StagingFromHetero };

    static constexpr bool en_staging{ true };

    static constexpr MaterializationPolicy mat_policy{ mat_policy_ };

    using OriginInst = OriginInst_;

    using Origin = meta::RemoveConst<OriginInst>;

    using OriginCursor = meta::GetTypeWrapperType<
        decltype(seq_cntr::GetCursorType<
                 meta::RemoveConstReference<Origin>>())>;

    using Elem =
        meta::GetTypeWrapperType<decltype(seq_cntr::GetElemType<Origin>())>;

    using SegAllocatorLike = SegAllocatorLike_;
    using SegAllocator     = meta::GetInstTypeFromLike<SegAllocatorLike>;

    using DataAllocatorLike = DataAllocatorLike_;
    using DataAllocator     = meta::GetInstTypeFromLike<DataAllocatorLike>;

    unsigned short seg_elem_slot_cnt;

    Node<en_staging>* lb;
    Node<en_staging>* rb;

    Node<en_staging>* root;

    void* origin;

    SegAllocatorLike seg_alctr_like;
    DataAllocatorLike data_alctr_like;

#if ZETA_Core_DebugEnable
    debug_utils::revision::Stamp stamp;
#endif

    template <typename InitOriginInst, typename SegAllocatorLikeConstructArg,
              typename DataAllocatorLikeConstructArg>
    constexpr CntrStorage(
        size_t seg_elem_slot_cnt, InitOriginInst* origin,
        SegAllocatorLikeConstructArg&& seg_alctr_like_construct_arg,
        DataAllocatorLikeConstructArg&& data_alctr_like_construct_arg);
};

template <seq_cntr::IsSeqCntrInst OriginInst_,
          MaterializationPolicy mat_policy_,
          allocator::IsAllocatorLike SegAllocatorLike_,
          allocator::IsAllocatorLike DataAllocatorLike_>
struct CntrStorage<Family::StagingFromHeteroOrHomo, OriginInst_, mat_policy_,
                   SegAllocatorLike_, DataAllocatorLike_> {
    static constexpr Family family{ Family::StagingFromHeteroOrHomo };

    static constexpr bool en_staging{ true };

    static constexpr MaterializationPolicy mat_policy{ mat_policy_ };

    using OriginInst = OriginInst_;

    using Origin = meta::RemoveConst<OriginInst>;

    using OriginCursor = meta::GetTypeWrapperType<
        decltype(seq_cntr::GetCursorType<
                 meta::RemoveConstReference<Origin>>())>;

    using Elem =
        meta::GetTypeWrapperType<decltype(seq_cntr::GetElemType<Origin>())>;

    using SegAllocatorLike = SegAllocatorLike_;
    using SegAllocator     = meta::GetInstTypeFromLike<SegAllocatorLike>;

    using DataAllocatorLike = DataAllocatorLike_;
    using DataAllocator     = meta::GetInstTypeFromLike<DataAllocatorLike>;

    unsigned short seg_elem_slot_cnt;
    OriginKind origin_kind;

    Node<en_staging>* lb;
    Node<en_staging>* rb;

    Node<en_staging>* root;

    void* origin;

    SegAllocatorLike seg_alctr_like;
    DataAllocatorLike data_alctr_like;

#if ZETA_Core_DebugEnable
    debug_utils::revision::Stamp stamp;
#endif

    template <typename InitOriginInst, typename SegAllocatorLikeConstructArg,
              typename DataAllocatorLikeConstructArg>
    constexpr CntrStorage(
        size_t seg_elem_slot_cnt, InitOriginInst* origin,
        SegAllocatorLikeConstructArg&& seg_alctr_like_construct_arg,
        DataAllocatorLikeConstructArg&& data_alctr_like_construct_arg);
};

template <Family family_, seq_cntr::IsSeqCntrInst OriginInst_,
          MaterializationPolicy mat_policy_,
          allocator::IsAllocatorLike SegAllocatorLike_,
          allocator::IsAllocatorLike DataAllocatorLike_>
struct Cntr : public CntrStorage<family_, OriginInst_, mat_policy_,
                                 SegAllocatorLike_, DataAllocatorLike_> {
    using StorageBase = CntrStorage<family_, OriginInst_, mat_policy_,
                                    SegAllocatorLike_, DataAllocatorLike_>;

    static constexpr Family family{ StorageBase::family };

    static constexpr bool en_staging{ StorageBase::en_staging };

    static constexpr MaterializationPolicy mat_policy{
        StorageBase::mat_policy
    };

    using Elem = typename StorageBase::Elem;

    using Origin       = typename StorageBase::Origin;
    using OriginInst   = typename StorageBase::OriginInst;
    using OriginCursor = typename StorageBase::OriginCursor;

    using SegAllocatorLike = typename StorageBase::SegAllocatorLike;
    using SegAllocator     = typename StorageBase::SegAllocator;

    using DataAllocatorLike = typename StorageBase::DataAllocatorLike;
    using DataAllocator     = typename StorageBase::DataAllocator;

    template <typename InitOriginInst, typename SegAllocatorLikeConstructArg,
              typename DataAllocatorLikeConstructArg>
    constexpr Cntr(
        lifecycle::InternalConstructTag, size_t seg_elem_slot_cnt,
        InitOriginInst* origin,
        SegAllocatorLikeConstructArg&& seg_alctr_like_construct_arg,
        DataAllocatorLikeConstructArg&& data_alctr_like_construct_arg);

    template <typename InitOriginInst, typename SegAllocatorLikeConstructArg,
              typename DataAllocatorLikeConstructArg, typename SrcOriginInst,
              MaterializationPolicy src_mat_policy,
              typename SrcSegAllocatorLike, typename SrcDataAllocatorLike>
    constexpr Cntr(
        lifecycle::InternalConstructTag, size_t seg_elem_slot_cnt,
        InitOriginInst* origin,
        SegAllocatorLikeConstructArg&& seg_alctr_like_construct_arg,
        DataAllocatorLikeConstructArg&& data_alctr_like_construct_arg,
        Cntr<family, SrcOriginInst, src_mat_policy, SrcSegAllocatorLike,
             SrcDataAllocatorLike> const& src_cntr);

    template <typename SegAllocatorLikeConstructArg,
              typename DataAllocatorLikeConstructArg>
    constexpr Cntr(
        size_t seg_elem_slot_cnt,
        SegAllocatorLikeConstructArg&& seg_alctr_like_construct_arg,
        DataAllocatorLikeConstructArg&& data_alctr_like_construct_arg)
        requires(family == Family::Standalone);

    template <typename SegAllocatorLikeConstructArg,
              typename DataAllocatorLikeConstructArg>
    constexpr Cntr(
        size_t seg_elem_slot_cnt, OriginInst* origin,
        SegAllocatorLikeConstructArg&& seg_alctr_like_construct_arg,
        DataAllocatorLikeConstructArg&& data_alctr_like_construct_arg)
        requires(family == Family::StagingFromHetero ||
                 family == Family::StagingFromHeteroOrHomo);

    template <typename SegAllocatorLikeConstructArg,
              typename DataAllocatorLikeConstructArg>
    constexpr Cntr(
        size_t seg_elem_slot_cnt, Cntr* origin,
        SegAllocatorLikeConstructArg&& seg_alctr_like_construct_arg,
        DataAllocatorLikeConstructArg&& data_alctr_like_construct_arg)
        requires(family == Family::StagingFromHeteroOrHomo);

    template <typename SegAllocatorLikeConstructArg,
              typename DataAllocatorLikeConstructArg, typename SrcOriginInst,
              MaterializationPolicy src_mat_policy,
              typename SrcSegAllocatorLike, typename SrcDataAllocatorLike>
    constexpr Cntr(
        size_t seg_elem_slot_cnt,
        SegAllocatorLikeConstructArg&& seg_alctr_like_construct_arg,
        DataAllocatorLikeConstructArg&& data_alctr_like_construct_arg,
        Cntr<family, SrcOriginInst, src_mat_policy, SrcSegAllocatorLike,
             SrcDataAllocatorLike> const& src_cntr)
        requires(family == Family::Standalone);

    template <typename SegAllocatorLikeConstructArg,
              typename DataAllocatorLikeConstructArg, typename SrcOriginInst,
              MaterializationPolicy src_mat_policy,
              typename SrcSegAllocatorLike, typename SrcDataAllocatorLike>
    constexpr Cntr(
        size_t seg_elem_slot_cnt, OriginInst* origin,
        SegAllocatorLikeConstructArg&& seg_alctr_like_construct_arg,
        DataAllocatorLikeConstructArg&& data_alctr_like_construct_arg,
        Cntr<family, SrcOriginInst, src_mat_policy, SrcSegAllocatorLike,
             SrcDataAllocatorLike> const& src_cntr)
        requires(family == Family::StagingFromHetero ||
                 family == Family::StagingFromHeteroOrHomo);

    template <typename SegAllocatorLikeConstructArg,
              typename DataAllocatorLikeConstructArg, typename SrcOriginInst,
              MaterializationPolicy src_mat_policy,
              typename SrcSegAllocatorLike, typename SrcDataAllocatorLike>
    constexpr Cntr(
        size_t seg_elem_slot_cnt, Cntr* origin,
        SegAllocatorLikeConstructArg&& seg_alctr_like_construct_arg,
        DataAllocatorLikeConstructArg&& data_alctr_like_construct_arg,
        Cntr<family, SrcOriginInst, src_mat_policy, SrcSegAllocatorLike,
             SrcDataAllocatorLike> const& src_cntr)
        requires(family == Family::StagingFromHeteroOrHomo);

    constexpr ~Cntr();

    static constexpr meta::TypeWrapper<Elem> GetElemType(seq_cntr::Tag);

    static constexpr meta::TypeWrapper<Cursor> GetCursorType(seq_cntr::Tag);

    template <meta::IsAnySame<Cntr&, Cntr&&> TargetCntr>
    static constexpr seq_cntr::capability::Flag GetStaticEnabledCapabilityFlag(
        seq_cntr::Tag, meta::TypeWrapper<TargetCntr>);

    template <meta::IsAnySame<Cntr const&, Cntr const&&> TargetCntr>
    static constexpr seq_cntr::capability::Flag GetStaticEnabledCapabilityFlag(
        seq_cntr::Tag, meta::TypeWrapper<TargetCntr>);

    template <meta::IsAnySame<Cntr&, Cntr&&> TargetCntr>
    static constexpr seq_cntr::capability::Flag GetStaticDisabledCapabilityFlag(
        seq_cntr::Tag, meta::TypeWrapper<TargetCntr>);

    template <meta::IsAnySame<Cntr const&, Cntr const&&> TargetCntr>
    static constexpr seq_cntr::capability::Flag GetStaticDisabledCapabilityFlag(
        seq_cntr::Tag, meta::TypeWrapper<TargetCntr>);

    static constexpr seq_cntr::capability::Flag GetDynamicEnabledCapabilityFlag(
        seq_cntr::Tag);

    static constexpr seq_cntr::capability::Flag
        GetDynamicDisabledCapabilityFlag(seq_cntr::Tag);

    constexpr void* GetReferedInstPtr(this Cntr const& self, seq_cntr::Tag);

    constexpr size_t GetElemSize(this Cntr const& self, seq_cntr::Tag);

    constexpr size_t GetElemCnt(this Cntr const& self, seq_cntr::Tag);

    constexpr size_t GetMaxElemCnt(this Cntr const& self, seq_cntr::Tag);

    constexpr void GetLBCursor(this Cntr const& self, seq_cntr::Tag,
                               Cursor* dst_cursor);

    constexpr void GetRBCursor(this Cntr const& self, seq_cntr::Tag,
                               Cursor* dst_cursor);

    constexpr void PeekL(this auto&& self, seq_cntr::Tag, Cursor* dst_cursor,
                         resolving::Packet<Elem, Elem>* resolving_packet);

    constexpr void PeekR(this auto&& self, seq_cntr::Tag, Cursor* dst_cursor,
                         resolving::Packet<Elem, Elem>* resolving_packet);

    constexpr void Refer(this auto&& self, seq_cntr::Tag, size_t idx,
                         Cursor* dst_cursor,
                         resolving::Packet<Elem, Elem>* resolving_packet);

    constexpr void Derefer(this auto&& self, seq_cntr::Tag,
                           Cursor const* pos_cursor,
                           resolving::Packet<Elem, Elem>* resolving_packet);

    template <typename Predictor>
    constexpr void* FindFirst(this auto&& self, seq_cntr::Tag,
                              Predictor&& predictor, Cursor* dst_cursor,
                              resolving::Packet<Elem, Elem>* resolving_packet);

    template <
        seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
    constexpr void Read(this auto&& self, seq_cntr::Tag,
                        Cursor const* pos_cursor, size_t cnt,
                        AcceptorInstOrRef&& acceptor, Cursor* dst_cursor);

    template <
        seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
    constexpr void Write(this meta::IsNonConstTypeWithoutReference auto&& self,
                         seq_cntr::Tag, Cursor* pos_cursor, size_t cnt,
                         ProviderInstOrRef&& provider, Cursor* dst_cursor);

    template <
        seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
    constexpr void ReadWrite(
        this meta::IsNonConstTypeWithoutReference auto&& self, seq_cntr::Tag,
        Cursor* pos_cursor, size_t cnt, AcceptorInstOrRef&& acceptor,
        Cursor* dst_cursor);

    template <
        seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
    constexpr void PushL(this meta::IsNonConstTypeWithoutReference auto&& self,
                         seq_cntr::Tag, size_t cnt,
                         ProviderInstOrRef&& provider, Cursor* dst_beg_cursor,
                         Cursor* dst_end_cursor);

    template <
        seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
    constexpr void PushR(this meta::IsNonConstTypeWithoutReference auto&& self,
                         seq_cntr::Tag, size_t cnt,
                         ProviderInstOrRef&& provider, Cursor* dst_beg_cursor,
                         Cursor* dst_end_cursor);

    template <
        seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
    constexpr void Insert(this meta::IsNonConstTypeWithoutReference auto&& self,
                          seq_cntr::Tag, Cursor* pos_cursor, size_t cnt,
                          ProviderInstOrRef&& provider, Cursor* dst_cursor);

    template <
        seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
    constexpr void PopL(this meta::IsNonConstTypeWithoutReference auto&& self,
                        seq_cntr::Tag, size_t cnt, AcceptorInstOrRef&& acceptor,
                        Cursor* dst_cursor);

    template <
        seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
    constexpr void PopR(this meta::IsNonConstTypeWithoutReference auto&& self,
                        seq_cntr::Tag, size_t cnt, AcceptorInstOrRef&& acceptor,
                        Cursor* dst_cursor);

    template <
        seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
    constexpr void Erase(this meta::IsNonConstTypeWithoutReference auto&& self,
                         seq_cntr::Tag, Cursor* pos_cursor, size_t cnt,
                         AcceptorInstOrRef&& acceptor);

    template <
        seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
    constexpr void EraseAll(
        this meta::IsNonConstTypeWithoutReference auto&& self, seq_cntr::Tag,
        AcceptorInstOrRef&& acceptor);

    constexpr void Reset(this Cntr& self);

    constexpr void CopyCursor(this Cntr const& self, seq_cntr::Tag,
                              Cursor const* src_cursor, Cursor* dst_cursor);

    constexpr bool AreEqualCursor(this Cntr const& self, seq_cntr::Tag,
                                  Cursor const* cursor_a,
                                  Cursor const* cursor_b);

    constexpr comparison::Ordering CompareCursor(this Cntr const& self,
                                                 seq_cntr::Tag,
                                                 Cursor const* cursor_a,
                                                 Cursor const* cursor_b);

    constexpr size_t GetCursorDist(this Cntr const& self, seq_cntr::Tag,
                                   Cursor const* cursor_a,
                                   Cursor const* cursor_b);

    constexpr size_t GetCursorIdx(this Cntr const& self, seq_cntr::Tag,
                                  Cursor const* cursor);

    constexpr void CursorStepL(this Cntr const& self, seq_cntr::Tag,
                               Cursor* cursor);

    constexpr void CursorStepR(this Cntr const& self, seq_cntr::Tag,
                               Cursor* cursor);

    constexpr void CursorAdvanceL(this Cntr const& self, seq_cntr::Tag,
                                  Cursor* cursor, size_t step);

    constexpr void CursorAdvanceR(this Cntr const& self, seq_cntr::Tag,
                                  Cursor* cursor, size_t step);

    constexpr void PrintState(this Cntr const& self);

    constexpr Stats GetStats(this Cntr const& self);

    constexpr void SanityCheck(
        this Cntr const& self, debug_utils::mem_recording::MemRecorder& seg_mr,
        debug_utils::mem_recording::MemRecorder& data_mr);

    constexpr std::deque<conservative_staging_model::Seg> GetCanonicalSegSeq(
        this Cntr const& self);
};

template <meta::IsNonConstObjectType Elem,
          allocator::IsAllocatorLike SegAllocatorLike,
          allocator::IsAllocatorLike DataAllocatorLike>
using SegVector = Cntr<Family::Standalone, empty_seq_cntr::Cntr<Elem> const,
                       MaterializationPolicy::Conservative, SegAllocatorLike,
                       DataAllocatorLike>;

template <seq_cntr::IsSeqCntrInst OriginInst, MaterializationPolicy mat_policy,
          allocator::IsAllocatorLike SegAllocatorLike,
          allocator::IsAllocatorLike DataAllocatorLike>
using StagingSegVector = Cntr<Family::StagingFromHetero, OriginInst, mat_policy,
                              SegAllocatorLike, DataAllocatorLike>;

}  // namespace zeta::core::seg_vector
