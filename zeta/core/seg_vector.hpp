#include <zeta/core/allocator.hpp>
#include <zeta/core/basic_bin_tree_node.hpp>
#include <zeta/core/circular_array.hpp>
#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/define.hpp>
// #include <zeta/core/generic_hash_table.hpp>
#include <zeta/core/dummy_invariable.hpp>
#include <zeta/core/empty_seq_cntr.hpp>
#include <zeta/core/integral.hpp>
#include <zeta/core/meta.hpp>
#include <zeta/core/pool_allocator.hpp>
#include <zeta/core/seq_cntr.hpp>
#include <zeta/core/seq_staging.hpp>
#include <zeta/core/utils.hpp>

ZETA_Core_ClangdPreambleBarrier;

namespace zeta::core::seg_vector {

constexpr size_t max_seg_elem_slot_cnt{ integral::RangeMaxOf<unsigned short> };

using ColorUnderlying = unsigned;

static constexpr ColorUnderlying ref_color{ 1 };
static constexpr ColorUnderlying dat_color{ 2 };

template <bool staging_en>
using Color = meta::Conditional<
    staging_en, ColorUnderlying,
    dummy_invariable::DummyInvariable<ColorUnderlying, dat_color>>;

enum struct StagingMode : unsigned char {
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

template <bool staging_en>
using Node = basic_bin_tree_node::Node<
    void*,
    true,                                 // p_color_en
    staging_en,                           // l_color_en
    false,                                // r_color_en
    true,                                 // acc_size_en
    basic_bin_tree_node::PrimaryColor::P  // primary_color
    >;

template <bool staging_en>
struct Seg {
    ZETA_Core_DebugStructPadding;

    Node<staging_en> n;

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

template <StagingMode staging_mode, seq_cntr::IsSeqCntrInst HeteroOriginInst,
          MaterializationPolicy mat_policy,
          allocator::IsAllocatorLike SegAllocatorLike,
          allocator::IsAllocatorLike DataAllocatorLike>
struct CntrStorage;

template <meta::IsNonConstObjectType Elem_,
          allocator::IsAllocatorLike SegAllocatorLike_,
          allocator::IsAllocatorLike DataAllocatorLike_>
struct CntrStorage<StagingMode::Standalone, empty_seq_cntr::Cntr<Elem_> const,
                   MaterializationPolicy::Conservative, SegAllocatorLike_,
                   DataAllocatorLike_> {
    static constexpr StagingMode staging_mode{ StagingMode::Standalone };

    static constexpr bool staging_en{ false };

    static constexpr MaterializationPolicy mat_policy{
        MaterializationPolicy::Conservative
    };

    using Elem = Elem_;

    using HeteroOrigin = empty_seq_cntr::Cntr<Elem>;

    using HeteroOriginInst = empty_seq_cntr::Cntr<Elem> const;

    using HeteroOriginCursor = meta::GetTypeWrapperType<
        decltype(seq_cntr::GetCursorType<
                 meta::RemoveConstReference<HeteroOrigin>>())>;

    using SegAllocatorLike = SegAllocatorLike_;
    using SegAllocator     = meta::GetInstTypeFromLike<SegAllocatorLike>;

    using DataAllocatorLike = DataAllocatorLike_;
    using DataAllocator     = meta::GetInstTypeFromLike<DataAllocatorLike>;

    unsigned short seg_elem_slot_cnt;

    Node<staging_en>* lb;
    Node<staging_en>* rb;

    Node<staging_en>* root;

    static constexpr empty_seq_cntr::Cntr<Elem> const* origin{ nullptr };

    SegAllocatorLike seg_alctr_like;
    DataAllocatorLike data_alctr_like;

#if ZETA_Core_DebugEnable
    debug_utils::revision::Stamp stamp;
#endif

    template <typename SegAllocatorLikeConstructArg,
              typename DataAllocatorLikeConstructArg>
    constexpr CntrStorage(
        size_t seg_elem_slot_cnt, void* origin,
        SegAllocatorLikeConstructArg&& seg_alctr_like_construct_arg,
        DataAllocatorLikeConstructArg&& data_alctr_like_construct_arg);
};

template <seq_cntr::IsSeqCntrInst HeteroOriginInst_,
          MaterializationPolicy mat_policy_,
          allocator::IsAllocatorLike SegAllocatorLike_,
          allocator::IsAllocatorLike DataAllocatorLike_>
struct CntrStorage<StagingMode::StagingFromHetero, HeteroOriginInst_,
                   mat_policy_, SegAllocatorLike_, DataAllocatorLike_> {
    static constexpr StagingMode staging_mode{ StagingMode::StagingFromHetero };

    static constexpr bool staging_en{ true };

    static constexpr MaterializationPolicy mat_policy{ mat_policy_ };

    using HeteroOriginInst = HeteroOriginInst_;

    using HeteroOrigin = meta::RemoveConst<HeteroOriginInst>;

    using HeteroOriginCursor = meta::GetTypeWrapperType<
        decltype(seq_cntr::GetCursorType<
                 meta::RemoveConstReference<HeteroOrigin>>())>;

    using Elem = meta::GetTypeWrapperType<
        decltype(seq_cntr::GetElemType<HeteroOrigin>())>;

    using SegAllocatorLike = SegAllocatorLike_;
    using SegAllocator     = meta::GetInstTypeFromLike<SegAllocatorLike>;

    using DataAllocatorLike = DataAllocatorLike_;
    using DataAllocator     = meta::GetInstTypeFromLike<DataAllocatorLike>;

    unsigned short seg_elem_slot_cnt;

    Node<staging_en>* lb;
    Node<staging_en>* rb;

    Node<staging_en>* root;

    void* origin;

    SegAllocatorLike seg_alctr_like;
    DataAllocatorLike data_alctr_like;

#if ZETA_Core_DebugEnable
    debug_utils::revision::Stamp stamp;
#endif

    template <typename OriginConstructArg,
              typename SegAllocatorLikeConstructArg,
              typename DataAllocatorLikeConstructArg>
    constexpr CntrStorage(
        size_t seg_elem_slot_cnt, OriginConstructArg* origin_construct_arg,
        SegAllocatorLikeConstructArg&& seg_alctr_like_construct_arg,
        DataAllocatorLikeConstructArg&& data_alctr_like_construct_arg);
};

template <seq_cntr::IsSeqCntrInst HeteroOriginInst_,
          MaterializationPolicy mat_policy_,
          allocator::IsAllocatorLike SegAllocatorLike_,
          allocator::IsAllocatorLike DataAllocatorLike_>
struct CntrStorage<StagingMode::StagingFromHeteroOrHomo, HeteroOriginInst_,
                   mat_policy_, SegAllocatorLike_, DataAllocatorLike_> {
    static constexpr StagingMode staging_mode{
        StagingMode::StagingFromHeteroOrHomo
    };

    static constexpr bool staging_en{ true };

    static constexpr MaterializationPolicy mat_policy{ mat_policy_ };

    using HeteroOriginInst = HeteroOriginInst_;

    using HeteroOrigin = meta::RemoveConst<HeteroOriginInst>;

    using HeteroOriginCursor = meta::GetTypeWrapperType<
        decltype(seq_cntr::GetCursorType<
                 meta::RemoveConstReference<HeteroOrigin>>())>;

    using Elem = meta::GetTypeWrapperType<
        decltype(seq_cntr::GetElemType<HeteroOrigin>())>;

    using SegAllocatorLike = SegAllocatorLike_;
    using SegAllocator     = meta::GetInstTypeFromLike<SegAllocatorLike>;

    using DataAllocatorLike = DataAllocatorLike_;
    using DataAllocator     = meta::GetInstTypeFromLike<DataAllocatorLike>;

    unsigned short seg_elem_slot_cnt;
    OriginKind origin_kind;

    Node<staging_en>* lb;
    Node<staging_en>* rb;

    Node<staging_en>* root;

    void* origin;

    SegAllocatorLike seg_alctr_like;
    DataAllocatorLike data_alctr_like;

#if ZETA_Core_DebugEnable
    debug_utils::revision::Stamp stamp;
#endif

    template <typename OriginConstructArg,
              typename SegAllocatorLikeConstructArg,
              typename DataAllocatorLikeConstructArg>
    constexpr CntrStorage(
        size_t seg_elem_slot_cnt, OriginConstructArg* origin_construct_arg,
        SegAllocatorLikeConstructArg&& seg_alctr_like_construct_arg,
        DataAllocatorLikeConstructArg&& data_alctr_like_construct_arg);
};

template <StagingMode family_, seq_cntr::IsSeqCntrInst HeteroOriginInst_,
          MaterializationPolicy mat_policy_,
          allocator::IsAllocatorLike SegAllocatorLike_,
          allocator::IsAllocatorLike DataAllocatorLike_>
struct Cntr : public CntrStorage<family_, HeteroOriginInst_, mat_policy_,
                                 SegAllocatorLike_, DataAllocatorLike_> {
    using StorageBase = CntrStorage<family_, HeteroOriginInst_, mat_policy_,
                                    SegAllocatorLike_, DataAllocatorLike_>;

    static constexpr StagingMode staging_mode{ StorageBase::staging_mode };

    static constexpr bool staging_en{ StorageBase::staging_en };

    static constexpr MaterializationPolicy mat_policy{
        StorageBase::mat_policy
    };

    using Elem = typename StorageBase::Elem;

    using HeteroOrigin       = typename StorageBase::HeteroOrigin;
    using HeteroOriginInst   = typename StorageBase::HeteroOriginInst;
    using HeteroOriginCursor = typename StorageBase::HeteroOriginCursor;

    using SegAllocatorLike = typename StorageBase::SegAllocatorLike;
    using SegAllocator     = typename StorageBase::SegAllocator;

    using DataAllocatorLike = typename StorageBase::DataAllocatorLike;
    using DataAllocator     = typename StorageBase::DataAllocator;

    template <typename SegAllocatorLikeConstructArg,
              typename DataAllocatorLikeConstructArg>
    constexpr Cntr(
        lifecycle::DirectConstructTag, size_t seg_elem_slot_cnt,
        Node<staging_en>* lb, Node<staging_en>* rb, Node<staging_en>* root,
        SegAllocatorLikeConstructArg&& seg_alctr_like_construct_arg,
        DataAllocatorLikeConstructArg&& data_alctr_like_construct_arg)
        requires(staging_mode == StagingMode::Standalone);

    template <typename SegAllocatorLikeConstructArg,
              typename DataAllocatorLikeConstructArg>
    constexpr Cntr(
        lifecycle::DirectConstructTag, size_t seg_elem_slot_cnt,
        Node<staging_en>* lb, Node<staging_en>* rb, Node<staging_en>* root,
        HeteroOriginInst* hetero_origin,
        SegAllocatorLikeConstructArg&& seg_alctr_like_construct_arg,
        DataAllocatorLikeConstructArg&& data_alctr_like_construct_arg)
        requires(staging_mode == StagingMode::StagingFromHetero ||
                 staging_mode == StagingMode::StagingFromHeteroOrHomo);

    template <typename SegAllocatorLikeConstructArg,
              typename DataAllocatorLikeConstructArg>
    constexpr Cntr(
        lifecycle::DirectConstructTag, size_t seg_elem_slot_cnt,
        Node<staging_en>* lb, Node<staging_en>* rb, Node<staging_en>* root,
        Cntr* homo_origin,
        SegAllocatorLikeConstructArg&& seg_alctr_like_construct_arg,
        DataAllocatorLikeConstructArg&& data_alctr_like_construct_arg)
        requires(staging_mode == StagingMode::StagingFromHeteroOrHomo);

    template <typename OriginConstructArg,
              typename SegAllocatorLikeConstructArg,
              typename DataAllocatorLikeConstructArg,
              MaterializationPolicy src_mat_policy,
              typename SrcSegAllocatorLike, typename SrcDataAllocatorLike>
    constexpr Cntr(
        lifecycle::InternalConstructTag, size_t seg_elem_slot_cnt,
        OriginConstructArg* origin_construct_arg,
        SegAllocatorLikeConstructArg&& seg_alctr_like_construct_arg,
        DataAllocatorLikeConstructArg&& data_alctr_like_construct_arg,
        Cntr<staging_mode, HeteroOriginInst, src_mat_policy,
             SrcSegAllocatorLike, SrcDataAllocatorLike> const* src_cntr);

    template <typename SegAllocatorLikeConstructArg,
              typename DataAllocatorLikeConstructArg>
    constexpr Cntr(
        size_t seg_elem_slot_cnt,
        SegAllocatorLikeConstructArg&& seg_alctr_like_construct_arg,
        DataAllocatorLikeConstructArg&& data_alctr_like_construct_arg)
        requires(staging_mode == StagingMode::Standalone);

    template <typename SegAllocatorLikeConstructArg,
              typename DataAllocatorLikeConstructArg>
    constexpr Cntr(
        size_t seg_elem_slot_cnt, HeteroOriginInst* hetero_origin,
        SegAllocatorLikeConstructArg&& seg_alctr_like_construct_arg,
        DataAllocatorLikeConstructArg&& data_alctr_like_construct_arg)
        requires(staging_mode == StagingMode::StagingFromHetero ||
                 staging_mode == StagingMode::StagingFromHeteroOrHomo);

    template <typename SegAllocatorLikeConstructArg,
              typename DataAllocatorLikeConstructArg>
    constexpr Cntr(
        size_t seg_elem_slot_cnt, Cntr* homo_origin,
        SegAllocatorLikeConstructArg&& seg_alctr_like_construct_arg,
        DataAllocatorLikeConstructArg&& data_alctr_like_construct_arg)
        requires(staging_mode == StagingMode::StagingFromHeteroOrHomo);

    template <typename SegAllocatorLikeConstructArg,
              typename DataAllocatorLikeConstructArg,
              MaterializationPolicy src_mat_policy,
              typename SrcSegAllocatorLike, typename SrcDataAllocatorLike>
    constexpr Cntr(
        size_t seg_elem_slot_cnt,
        SegAllocatorLikeConstructArg&& seg_alctr_like_construct_arg,
        DataAllocatorLikeConstructArg&& data_alctr_like_construct_arg,
        Cntr<staging_mode, HeteroOriginInst, src_mat_policy,
             SrcSegAllocatorLike, SrcDataAllocatorLike> const& src_cntr)
        requires(staging_mode == StagingMode::Standalone);

    template <typename SegAllocatorLikeConstructArg,
              typename DataAllocatorLikeConstructArg,
              MaterializationPolicy src_mat_policy,
              typename SrcSegAllocatorLike, typename SrcDataAllocatorLike>
    constexpr Cntr(
        size_t seg_elem_slot_cnt, HeteroOriginInst* hetero_origin,
        SegAllocatorLikeConstructArg&& seg_alctr_like_construct_arg,
        DataAllocatorLikeConstructArg&& data_alctr_like_construct_arg,
        Cntr<staging_mode, HeteroOriginInst, src_mat_policy,
             SrcSegAllocatorLike, SrcDataAllocatorLike> const& src_cntr)
        requires(staging_mode == StagingMode::StagingFromHetero ||
                 staging_mode == StagingMode::StagingFromHeteroOrHomo);

    template <typename SegAllocatorLikeConstructArg,
              typename DataAllocatorLikeConstructArg,
              MaterializationPolicy src_mat_policy,
              typename SrcSegAllocatorLike, typename SrcDataAllocatorLike>
    constexpr Cntr(
        size_t seg_elem_slot_cnt, Cntr* homo_origin,
        SegAllocatorLikeConstructArg&& seg_alctr_like_construct_arg,
        DataAllocatorLikeConstructArg&& data_alctr_like_construct_arg,
        Cntr<staging_mode, HeteroOriginInst, src_mat_policy,
             SrcSegAllocatorLike, SrcDataAllocatorLike> const& src_cntr)
        requires(staging_mode == StagingMode::StagingFromHeteroOrHomo);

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

    constexpr void Collapse(this Cntr& self)
        requires(staging_mode == StagingMode::StagingFromHeteroOrHomo);

    constexpr void PrintState(this Cntr const& self);

    constexpr Stats GetStats(this Cntr const& self);

    constexpr void SanityCheck(
        this Cntr const& self, debug_utils::mem_recording::MemRecorder& seg_mr,
        debug_utils::mem_recording::MemRecorder& data_mr);

    constexpr std::vector<seq_staging::Seg> GetCanonSeqStagingSchema(
        this Cntr const& self);
};

template <meta::IsNonConstObjectType Elem,
          allocator::IsAllocatorLike SegAllocatorLike,
          allocator::IsAllocatorLike DataAllocatorLike>
using SegVector =
    Cntr<StagingMode::Standalone, empty_seq_cntr::Cntr<Elem> const,
         MaterializationPolicy::Conservative, SegAllocatorLike,
         DataAllocatorLike>;

template <StagingMode staging_mode, seq_cntr::IsSeqCntrInst HeteroOriginInst,
          MaterializationPolicy mat_policy,
          allocator::IsAllocatorLike SegAllocatorLike,
          allocator::IsAllocatorLike DataAllocatorLike>
    requires(staging_mode == StagingMode::StagingFromHetero ||
             staging_mode == StagingMode::StagingFromHeteroOrHomo)
using StagingSegVector = Cntr<staging_mode, HeteroOriginInst, mat_policy,
                              SegAllocatorLike, DataAllocatorLike>;

}  // namespace zeta::core::seg_vector
