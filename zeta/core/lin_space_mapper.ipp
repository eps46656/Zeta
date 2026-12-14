#pragma once

#include <zeta/core/allocator.ipp>
#include <zeta/core/basic_bin_tree_node.ipp>
#include <zeta/core/bin_tree.ipp>
#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/lin_space_mapper.hpp>
#include <zeta/core/rbtree.ipp>

ZETA_Core_ClangdPreambleBarrier;

#pragma push_macro("MapperTplParamList")
#define MapperTplParamList                     \
    integral::IsUnsignedIntegralType Integral, \
        allocator::IsAllocatorLike SegAllocatorLike

#pragma push_macro("MapperTplArgList")
#define MapperTplArgList Integral, SegAllocatorLike

namespace zeta::core {

namespace lin_space_mapper::detail {

template <integral::IsUnsignedIntegralType Integral>
constexpr Seg<Integral>* NToSeg_(Node* n, meta::TypeWrapper<Integral>) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(n != nullptr);
    return ZETA_Core_MemberToStruct(Seg<Integral>, n, n);
}

}  // namespace lin_space_mapper::detail

template <integral::IsUnsignedIntegralType Integral>
constexpr lin_space_mapper::Seg<Integral>::Seg()
    :
#if ZETA_Core_DebugEnable
      obj_hook{
          this,
          sizeof(Seg),
          {
              ZETA_Core_DebugUtils_LifecycleSanity_ObjHook_DeclareMember(n),
          },
      },
#endif
      n{},
      src_beg{},
      dst_beg{},
      size{} {
}

namespace lin_space_mapper::detail {

template <MapperTplParamList>
void CheckMapper_(Mapper<MapperTplArgList> const&) {}

template <allocator::IsAllocatorWithRightReference SegAllocator,
          integral::IsUnsignedIntegralType Integral>
constexpr Seg<Integral>* CreateSeg_(SegAllocator& seg_alctr,
                                    meta::TypeWrapper<Integral>) {
    Seg<Integral>* seg{ new (allocator::SafeAllocate(
        seg_alctr, alignof(Seg<Integral>), sizeof(Seg<Integral>)))
                            Seg<Integral> };

    return seg;
}

template <allocator::IsAllocatorWithRightReference SegAllocator,
          integral::IsUnsignedIntegralType Integral>
void DestroySeg_(SegAllocator& seg_alctr, Seg<Integral>* seg) {
    seg->~Seg();
    allocator::Deallocate(seg_alctr, seg);
}

}  // namespace lin_space_mapper::detail

template <MapperTplParamList>
template <typename SegAllocatorInitArg>
constexpr lin_space_mapper::Mapper<MapperTplArgList>::Mapper(
    SegAllocatorInitArg&& seg_alctr_init_arg)
    :
#if ZETA_Core_DebugEnable
      obj_hook{
          this,
          sizeof(Mapper),
          {
              ZETA_Core_DebugUtils_LifecycleSanity_ObjHook_DeclareMember(
                  seg_alctr),
          },
      },
#endif
      root{ nullptr },
      seg_alctr{ ZETA_Core_Lifecycle_UnpackConstructArgs(
          SegAllocatorLike, SegAllocatorInitArg, seg_alctr_init_arg) } {
}

template <MapperTplParamList>
constexpr lin_space_mapper::Mapper<MapperTplArgList>::~Mapper() {
    detail::CheckMapper_(*this);

    if (this->root == nullptr) { return; }

    auto& seg_alctr{ meta::GetInstRefFromLike(this->seg_alctr) };

    constexpr size_t buffer_capacity{ rbtree::max_height };
    Seg<Integral>* buffer[buffer_capacity];
    size_t buffer_size{ 0 };

    buffer[buffer_size++] = this->root;

    while (0 < buffer_size) {
        Seg<Integral>* seg{ buffer[--buffer_size] };

        Node* nl{ bin_tree::GetL(&seg->n) };
        Node* nr{ bin_tree::GetR(&seg->n) };

        detail::DestroySeg_(seg_alctr, seg);

        if (nl != nullptr) {
            ZETA_Core_DebugUtils_Diag_PromiseAssert(buffer_size <
                                                    buffer_capacity);
            buffer[buffer_size++] =
                detail::NToSeg_(nl, meta::TypeWrapper<Integral>{});
        }

        if (nr != nullptr) {
            ZETA_Core_DebugUtils_Diag_PromiseAssert(buffer_size <
                                                    buffer_capacity);
            buffer[buffer_size++] =
                detail::NToSeg_(nr, meta::TypeWrapper<Integral>{});
        }
    }
}

template <MapperTplParamList>
constexpr pair::Pair<bool, Integral>
lin_space_mapper::Mapper<MapperTplArgList>::LookUp(this Mapper const& self,
                                                   Integral src_pos) {
    detail::CheckMapper_(self);

    if (self.root == nullptr) { return { false, 0 }; }

    for (Seg<Integral>* seg{ self.root };;) {
        Integral seg_src_beg{ seg->src_beg };
        Integral seg_size{ seg->size };

        if (src_pos < seg_src_beg) {
            Node* nl{ bin_tree::GetL(&seg->n) };
            if (nl == nullptr) { return { false, 0 }; }
            seg = detail::NToSeg_(nl, meta::TypeWrapper<Integral>{});
            continue;
        }

        if (src_pos < seg_src_beg + seg_size) {
            return { true, seg->dst_beg + (src_pos - seg_src_beg) };
        }

        Node* nr{ bin_tree::GetR(&seg->n) };
        if (nr == nullptr) { return { false, 0 }; }
        seg = detail::NToSeg_(nr, meta::TypeWrapper<Integral>{});
    }

    ZETA_Core_DebugUtils_Diag_Unreachable();
}

template <MapperTplParamList>
constexpr void lin_space_mapper::Mapper<MapperTplArgList>::SetSeg(
    this Mapper& self, Integral src_beg, Integral dst_beg, Integral size) {
    detail::CheckMapper_(self);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        src_beg <= integral::RangeMaxOf<Integral> - size);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        dst_beg <= integral::RangeMaxOf<Integral> - size);

    auto& seg_alctr{ meta::GetInstRefFromLike(self.seg_alctr) };

    if (size == 0) { return; }

    if (self.root == nullptr) {
        Seg<Integral>* new_seg{ detail::CreateSeg_(
            seg_alctr, meta::TypeWrapper<Integral>{}) };

        new_seg->n.SetPColor(rbtree::black);

        new_seg->src_beg = src_beg;
        new_seg->dst_beg = dst_beg;
        new_seg->size    = size;

        self.root = new_seg;

        return;
    }

    Seg<Integral>* lt_seg{ nullptr };
    Seg<Integral>* ge_seg{ nullptr };

    for (Seg<Integral>* seg{ self.root };;) {
        if (seg->src_beg < src_beg) {
            lt_seg = seg;

            Node* nr{ bin_tree::GetR(&seg->n) };
            if (nr == nullptr) { break; }

            seg = detail::NToSeg_(nr, meta::TypeWrapper<Integral>{});
        } else {
            ge_seg = seg;

            Node* nl{ bin_tree::GetL(&seg->n) };
            if (nl == nullptr) { break; }

            seg = detail::NToSeg_(nl, meta::TypeWrapper<Integral>{});
        }
    }

    Integral src_end{ src_beg + size };

    Seg<Integral>* l_seg;
    Seg<Integral>* r_seg;

    if (lt_seg != nullptr) {
        Integral lt_seg_src_beg{ lt_seg->src_beg };
        Integral lt_seg_size{ lt_seg->size };
        Integral lt_seg_src_end{ lt_seg_src_beg + lt_seg_size };

        if (src_beg <= lt_seg_src_end) {
            if (lt_seg->dst_beg - lt_seg_src_beg == dst_beg - src_beg) {
                if (src_end <= lt_seg_src_end) { return; }

                lt_seg->size = src_end - lt_seg_src_beg;

                l_seg = lt_seg;
                r_seg = ge_seg;

                goto EAT;
            }

            lt_seg->size = src_beg - lt_seg_src_beg;
        }
    }

    if (ge_seg != nullptr) {
        Integral ge_seg_src_beg{ ge_seg->src_beg };
        Integral ge_seg_size{ ge_seg->size };
        Integral ge_seg_src_end{ ge_seg_src_beg + ge_seg_size };

        if (ge_seg_src_beg <= src_end) {
            if (ge_seg_src_end <= src_end) {
                ge_seg->src_beg = src_beg;
                ge_seg->dst_beg = dst_beg;
                ge_seg->size    = size;

                l_seg = ge_seg;

                Node* rn{ bin_tree::StepR(&ge_seg->n) };
                if (rn == nullptr) { return; }

                r_seg = detail::NToSeg_(rn, meta::TypeWrapper<Integral>{});

                goto EAT;
            }

            if (ge_seg->dst_beg - ge_seg_src_beg == dst_beg - src_beg) {
                ge_seg->src_beg = src_beg;
                ge_seg->dst_beg = dst_beg;
                ge_seg->size    = ge_seg_src_end - src_beg;

                return;
            }

            ge_seg->src_beg = src_end;
            ge_seg->dst_beg += src_end - ge_seg_src_beg;
            ge_seg->size = ge_seg_src_end - src_end;
        }
    }

    {
        Seg<Integral>* new_seg{ detail::CreateSeg_(
            seg_alctr, meta::TypeWrapper<Integral>{}) };

        new_seg->src_beg = src_beg;
        new_seg->dst_beg = dst_beg;
        new_seg->size    = size;

        self.root = detail::NToSeg_(
            rbtree::Insert(lt_seg == nullptr ? nullptr : &lt_seg->n,
                           ge_seg == nullptr ? nullptr : &ge_seg->n,
                           &new_seg->n),
            meta::TypeWrapper<Integral>{});

        return;
    }

EAT:
    {
        Integral l_seg_src_beg{ l_seg->src_beg };
        Integral l_seg_size{ l_seg->size };
        Integral l_seg_src_end{ l_seg_src_beg + l_seg_size };
        Integral l_seg_offset{ l_seg->dst_beg - l_seg_src_beg };

        for (;;) {
            if (r_seg == nullptr) { break; }

            Integral r_seg_src_beg{ r_seg->src_beg };
            Integral r_seg_size{ r_seg->size };
            Integral r_seg_src_end{ r_seg_src_beg + r_seg_size };

            if (r_seg_src_end <= l_seg_src_end) {
                self.root = ({
                    Node* new_root_n{ rbtree::Extract(&r_seg->n) };
                    new_root_n == nullptr
                        ? nullptr
                        : detail::NToSeg_(new_root_n,
                                          meta::TypeWrapper<Integral>{});
                });

                detail::DestroySeg_(seg_alctr, r_seg);

                Node* rn{ bin_tree::StepR(&l_seg->n) };
                if (rn == nullptr) { break; }

                r_seg = detail::NToSeg_(rn, meta::TypeWrapper<Integral>{});

                continue;
            }

            if (l_seg_src_end < r_seg_src_beg) { break; }

            Integral r_seg_offset{ r_seg->dst_beg - r_seg_src_beg };

            if (l_seg_offset == r_seg_offset) {
                l_seg->size = r_seg_src_end - l_seg_src_beg;

                self.root = ({
                    Node* new_root_n{ rbtree::Extract(&r_seg->n) };
                    new_root_n == nullptr
                        ? nullptr
                        : detail::NToSeg_(new_root_n,
                                          meta::TypeWrapper<Integral>{});
                });

                detail::DestroySeg_(seg_alctr, r_seg);
            } else {
                r_seg->src_beg = l_seg_src_end;
                r_seg->dst_beg += l_seg_src_end - r_seg_src_beg;
                r_seg->size = r_seg_src_end - l_seg_src_end;
            }

            break;
        }
    }
}

template <MapperTplParamList>
constexpr void lin_space_mapper::Mapper<MapperTplArgList>::ClearSeg(
    this Mapper& self, Integral src_beg, Integral size) {
    detail::CheckMapper_(self);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        src_beg <= integral::RangeMaxOf<Integral> - size);

    if (self.root == nullptr) { return; }

    auto& seg_alctr{ meta::GetInstRefFromLike(self.seg_alctr) };

    Seg<Integral>* le_seg{ nullptr };

    for (Seg<Integral>* seg{ self.root };;) {
        Integral seg_src_beg{ seg->src_beg };

        if (seg_src_beg <= src_beg) {
            le_seg = seg;

            if (seg_src_beg == src_beg) { break; }

            Node* nr{ bin_tree::GetR(&seg->n) };
            if (nr == nullptr) { break; }

            seg = detail::NToSeg_(nr, meta::TypeWrapper<Integral>{});
        } else {
            Node* nl{ bin_tree::GetL(&seg->n) };
            if (nl == nullptr) { break; }

            seg = detail::NToSeg_(nl, meta::TypeWrapper<Integral>{});
        }
    }

    Integral src_end{ src_beg + size };

    Seg<Integral>* ge_seg;

    if (le_seg == nullptr) {
        ge_seg = detail::NToSeg_(bin_tree::GetMostL(&self.root->n).first,
                                 meta::TypeWrapper<Integral>{});
    } else {
        Integral le_seg_src_beg{ le_seg->src_beg };
        Integral le_seg_size{ le_seg->size };
        Integral le_seg_src_end{ le_seg_src_beg + le_seg_size };

        if (le_seg_src_beg == src_beg) {
            ge_seg = le_seg;
        } else {
            le_seg->size = src_beg - le_seg_src_beg;

            if (src_end == le_seg_src_end) { return; }

            if (src_end < le_seg_src_end) {
                Seg<Integral>* new_seg{ detail::CreateSeg_(
                    seg_alctr, meta::TypeWrapper<Integral>{}) };

                new_seg->src_beg = src_end;
                new_seg->dst_beg = le_seg->dst_beg + (src_end - le_seg_src_beg);
                new_seg->size    = le_seg_src_end - src_end;

                self.root =
                    detail::NToSeg_(rbtree::InsertR(&le_seg->n, &new_seg->n),
                                    meta::TypeWrapper<Integral>{});

                return;
            }

            Node* rn{ bin_tree::StepR(&le_seg->n) };
            if (rn == nullptr) { return; }

            ge_seg = detail::NToSeg_(rn, meta::TypeWrapper<Integral>{});
        }
    }

    for (;;) {
        Integral ge_seg_src_beg{ ge_seg->src_beg };
        Integral ge_seg_size{ ge_seg->size };
        Integral ge_seg_src_end{ ge_seg_src_beg + ge_seg_size };

        if (src_end < ge_seg_src_end) {
            ge_seg->src_beg = src_end;
            ge_seg->dst_beg += src_end - ge_seg_src_beg;
            ge_seg->size = ge_seg_src_end - src_end;
            break;
        }

        if (ge_seg_src_end == src_end) {
            self.root = ({
                Node* new_root_n{ rbtree::Extract(&ge_seg->n) };
                new_root_n == nullptr
                    ? nullptr
                    : detail::NToSeg_(new_root_n,
                                      meta::TypeWrapper<Integral>{});
            });

            detail::DestroySeg_(seg_alctr, ge_seg);

            break;
        }

        Node* nr{ bin_tree::StepR(&ge_seg->n) };

        self.root = ({
            Node* new_root_n{ rbtree::Extract(&ge_seg->n) };
            new_root_n == nullptr
                ? nullptr
                : detail::NToSeg_(new_root_n, meta::TypeWrapper<Integral>{});
        });

        detail::DestroySeg_(seg_alctr, ge_seg);

        if (nr == nullptr) { break; }

        ge_seg = detail::NToSeg_(nr, meta::TypeWrapper<Integral>{});
    }
}

template <MapperTplParamList>
constexpr void lin_space_mapper::Mapper<MapperTplArgList>::SanityCheck(
    this Mapper const& self, debug_utils::mem_recording::MemRecorder& dst_seg) {
    detail::CheckMapper_(self);

    if (self.root == nullptr) { return; }

    {
        debug_utils::mem_recording::MemRecorder n_mr;
        rbtree::SanityCheck(n_mr, &self.root->n);
    }

    Seg<Integral>* seg{ detail::NToSeg_(bin_tree::GetMostL(&self.root->n).first,
                                        meta::TypeWrapper<Integral>{}) };

    for (;;) {
        dst_seg.Add(seg, sizeof(Seg<Integral>));

        Integral seg_src_beg{ seg->src_beg };
        Integral seg_dst_beg{ seg->dst_beg };
        Integral seg_size{ seg->size };
        Integral seg_src_end{ seg_src_beg + seg_size };

        ZETA_Core_DebugUtils_Diag_PromiseAssert(seg_size != 0);
        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            integral::RangeMaxOf<Integral> - seg_src_beg >= seg_size);

        Node* rn{ bin_tree::StepR(&seg->n) };
        if (rn == nullptr) { break; }

        Seg<Integral>* r_seg{ detail::NToSeg_(rn,
                                              meta::TypeWrapper<Integral>{}) };

        Integral r_seg_src_beg{ r_seg->src_beg };
        Integral r_seg_dst_beg{ r_seg->dst_beg };

        ZETA_Core_DebugUtils_Diag_PromiseAssert(
            (seg_src_end < r_seg_src_beg) ||
            (seg_src_end == r_seg_src_beg) &&
                (seg_dst_beg - seg_src_beg != r_seg_dst_beg - r_seg_src_beg));

        seg = r_seg;
    }
}

}  // namespace zeta::core

#pragma pop_macro("MapperTplArgList")
#pragma pop_macro("MapperTplParamList")
