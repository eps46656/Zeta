#pragma once

#include <zeta/core/circular_array.hpp>
#include <zeta/core/circular_array.ipp>
#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/define.hpp>
#include <zeta/core/integral.hpp>
#include <zeta/core/meta.hpp>
#include <zeta/core/seg_utils.hpp>
#include <zeta/core/seq_cntr_utils.ipp>
#include <zeta/core/utils.ipp>

namespace zeta::core {

template <meta::IsObjectType Elem>
constexpr void seg_utils::SegShoveL(circular_array::Cntr<Elem>& l_ca,
                                    circular_array::Cntr<Elem>& r_ca,
                                    size_t shove_cnt) {
    size_t l_vac{ l_ca.slot_cnt - l_ca.elem_cnt };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(shove_cnt <= l_vac);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(shove_cnt <= r_ca.elem_cnt);

    if (shove_cnt == 0) { return; }

    seq_cntr_utils::provider::Provider<circular_array::Cntr<Elem>&&> r_provider{
        .cntr{ meta::Move(r_ca) },
        .cursor{},
        .cnt{ seq_cntr::max_max_elem_cnt },
    };

    seq_cntr::Refer(r_ca, 0, &r_provider.cursor, nullptr);

    seq_cntr::PushR(l_ca, shove_cnt, r_provider, nullptr, nullptr);

    seq_cntr::PopL(r_ca, shove_cnt, seq_endpoint::acceptor::BasicAcceptor{},
                   nullptr);
}

template <meta::IsObjectType Elem>
constexpr void seg_utils::SegShoveR(circular_array::Cntr<Elem>& l_ca,
                                    circular_array::Cntr<Elem>& r_ca,
                                    size_t shove_cnt) {
    size_t r_vac{ r_ca.slot_cnt - r_ca.elem_cnt };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(shove_cnt <= r_vac);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(shove_cnt <= l_ca.elem_cnt);

    if (shove_cnt == 0) { return; }

    seq_cntr_utils::provider::Provider<circular_array::Cntr<Elem>&&> l_provider{
        .cntr{ meta::Move(l_ca) },
        .cursor{},
        .cnt{ seq_cntr::max_max_elem_cnt },
    };

    seq_cntr::Refer(l_ca, l_ca.elem_cnt - shove_cnt, &l_provider.cursor,
                    nullptr);

    seq_cntr::PushL(r_ca, shove_cnt, l_provider, nullptr, nullptr);

    seq_cntr::PopR(l_ca, shove_cnt, seq_endpoint::acceptor::BasicAcceptor{},
                   nullptr);
}

template <meta::IsObjectType Elem,
          seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderRemoveQual>
constexpr void seg_utils::SegInsertShoveL(circular_array::Cntr<Elem>& l_ca,
                                          circular_array::Cntr<Elem>& r_ca,
                                          size_t rl_cnt, size_t ins_cnt,
                                          size_t shove_cnt,
                                          ProviderRemoveQual&& provider) {
    size_t l_vac{ l_ca.slot_cnt - l_ca.elem_cnt };
    size_t r_vac{ r_ca.slot_cnt - r_ca.elem_cnt };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(rl_cnt <= r_ca.elem_cnt);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(ins_cnt <= l_vac + r_vac);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(shove_cnt <= l_vac);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(shove_cnt <=
                                            r_ca.elem_cnt + ins_cnt);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        r_ca.elem_cnt + ins_cnt - shove_cnt <= r_ca.slot_cnt);

    if (ins_cnt == 0 && shove_cnt == 0) { return; }

    size_t cnt_a{ comparison_utils::BasicMin(rl_cnt, shove_cnt) };
    size_t cnt_b{ comparison_utils::BasicMin(ins_cnt, shove_cnt - cnt_a) };
    size_t cnt_c{ shove_cnt - cnt_a - cnt_b };

    seq_cntr_utils::provider::Provider<circular_array::Cntr<Elem>&&> r_provider{
        .cntr{ meta::Move(r_ca) },
        .cursor{},
        .cnt{ seq_cntr::max_max_elem_cnt },
    };

    seq_cntr::Refer(r_ca, 0, &r_provider.cursor, nullptr);

    if (0 < cnt_a) {
        seq_cntr::PushR(l_ca, cnt_a, r_provider, nullptr, nullptr);
    }

    if (0 < cnt_b) { seq_cntr::PushR(l_ca, cnt_b, provider, nullptr, nullptr); }

    if (0 < cnt_c) {
        seq_cntr::PushR(l_ca, cnt_c, r_provider, nullptr, nullptr);
    }

    seq_cntr::PopL(r_ca, cnt_a + cnt_c, seq_endpoint::acceptor::BasicAcceptor{},
                   nullptr);

    if (0 < ins_cnt - cnt_b) {
        r_ca.IdxInsert(rl_cnt - cnt_a, ins_cnt - cnt_b, provider);
    }
}

template <meta::IsObjectType Elem,
          seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
constexpr void seg_utils::SegInsertShoveR(circular_array::Cntr<Elem>& l_ca,
                                          circular_array::Cntr<Elem>& r_ca,
                                          size_t lr_cnt, size_t ins_cnt,
                                          size_t shove_cnt,
                                          ProviderInstOrRef&& provider) {
    size_t l_vac{ l_ca.slot_cnt - l_ca.elem_cnt };
    size_t r_vac{ r_ca.slot_cnt - r_ca.elem_cnt };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(lr_cnt <= l_ca.elem_cnt);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(ins_cnt <= l_vac + r_vac);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(shove_cnt <= r_vac);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(shove_cnt <=
                                            l_ca.elem_cnt + ins_cnt);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        l_ca.elem_cnt + ins_cnt - shove_cnt <= l_ca.slot_cnt);

    if (ins_cnt == 0 && shove_cnt == 0) { return; }

    size_t cnt_a{ comparison_utils::BasicMin(lr_cnt, shove_cnt) };
    size_t cnt_b{ comparison_utils::BasicMin(ins_cnt, shove_cnt - cnt_a) };
    size_t cnt_c{ shove_cnt - cnt_a - cnt_b };

    size_t ll_cnt{ l_ca.elem_cnt - lr_cnt };

    seq_cntr_utils::provider::Provider<circular_array::Cntr<Elem>&&> l_provider{
        .cntr{ meta::Move(l_ca) },
        .cursor{},
        .cnt{ seq_cntr::max_max_elem_cnt },
    };

    if (0 < cnt_a) {
        seq_cntr::Refer(l_ca, l_ca.elem_cnt - cnt_a, &l_provider.cursor,
                        nullptr);

        seq_cntr::PushL(r_ca, cnt_a, l_provider, nullptr, nullptr);

        seq_cntr::PopR(l_ca, cnt_a, seq_endpoint::acceptor::BasicAcceptor{},
                       nullptr);
    }

    if (0 < ins_cnt - cnt_b) {
        l_ca.IdxInsert(ll_cnt, ins_cnt - cnt_b, provider);
    }

    if (0 < cnt_b) { seq_cntr::PushL(r_ca, cnt_b, provider, nullptr, nullptr); }

    if (0 < cnt_c) {
        seq_cntr::Refer(l_ca, ll_cnt - cnt_c, &l_provider.cursor, nullptr);

        seq_cntr::PushL(r_ca, cnt_c, l_provider, nullptr, nullptr);

        seq_cntr::PopR(l_ca, cnt_c, seq_endpoint::acceptor::BasicAcceptor{},
                       nullptr);
    }
}

template <meta::IsObjectType Elem,
          seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void seg_utils::SegEraseShoveL(circular_array::Cntr<Elem>& l_ca,
                                         circular_array::Cntr<Elem>& r_ca,
                                         size_t rl_cnt, size_t ers_cnt,
                                         size_t shove_cnt,
                                         AcceptorInstOrRef&& acceptor) {
    size_t l_vac{ l_ca.slot_cnt - l_ca.elem_cnt };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(rl_cnt <= r_ca.elem_cnt);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(ers_cnt <= r_ca.elem_cnt - rl_cnt);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(shove_cnt <= l_vac);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(shove_cnt <=
                                            r_ca.elem_cnt - ers_cnt);

    if (ers_cnt == 0 && shove_cnt == 0) { return; }

    size_t cnt_a{ comparison_utils::BasicMin(rl_cnt, shove_cnt) };
    size_t cnt_b{ ers_cnt };
    size_t cnt_c{ shove_cnt - cnt_a };

    seq_cntr_utils::provider::Provider<circular_array::Cntr<Elem>&&> r_provider{
        .cntr{ meta::Move(r_ca) },
        .cursor{},
        .cnt{ seq_cntr::max_max_elem_cnt },
    };

    if (0 < cnt_a) {
        seq_cntr::Refer(r_ca, 0, &r_provider.cursor, nullptr);

        seq_cntr::PushR(l_ca, cnt_a, r_provider, nullptr, nullptr);

        seq_cntr::PopL(r_ca, cnt_a, seq_endpoint::acceptor::BasicAcceptor{},
                       nullptr);
    }

    if (0 < cnt_b) {
        seq_cntr::Refer(r_ca, rl_cnt - cnt_a, &r_provider.cursor, nullptr);

        seq_cntr::Erase(r_ca, &r_provider.cursor, cnt_b, acceptor);
    }

    if (0 < cnt_c) {
        seq_cntr::Refer(r_ca, 0, &r_provider.cursor, nullptr);

        seq_cntr::PushR(l_ca, cnt_c, r_provider, nullptr, nullptr);

        seq_cntr::PopL(r_ca, cnt_c, seq_endpoint::acceptor::BasicAcceptor{},
                       nullptr);
    }
}

template <meta::IsObjectType Elem,
          seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void seg_utils::SegEraseShoveR(circular_array::Cntr<Elem>& l_ca,
                                         circular_array::Cntr<Elem>& r_ca,
                                         size_t lr_cnt, size_t ers_cnt,
                                         size_t shove_cnt,
                                         AcceptorInstOrRef&& acceptor) {
    size_t r_vac{ r_ca.slot_cnt - r_ca.elem_cnt };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(lr_cnt <= l_ca.elem_cnt);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(ers_cnt <= l_ca.elem_cnt - lr_cnt);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(shove_cnt <= r_vac);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(shove_cnt <=
                                            l_ca.elem_cnt - ers_cnt);

    if (ers_cnt == 0 && shove_cnt == 0) { return; }

    size_t cnt_a{ comparison_utils::BasicMin(lr_cnt, shove_cnt) };
    size_t cnt_b{ ers_cnt };
    size_t cnt_c{ shove_cnt - cnt_a };

    size_t ll_cnt{ l_ca.elem_cnt - lr_cnt - ers_cnt };

    seq_cntr_utils::provider::Provider<circular_array::Cntr<Elem>&&> l_provider{
        .cntr{ meta::Move(l_ca) },
        .cursor{},
        .cnt{ seq_cntr::max_max_elem_cnt },
    };

    if (0 < cnt_a) {
        seq_cntr::Refer(l_ca, l_ca.elem_cnt - cnt_a, &l_provider.cursor,
                        nullptr);

        seq_cntr::PushL(r_ca, cnt_a, l_provider, nullptr, nullptr);

        seq_cntr::PopR(l_ca, cnt_a, seq_endpoint::acceptor::BasicAcceptor{},
                       nullptr);
    }

    if (0 < cnt_b) {
        seq_cntr::Refer(l_ca, ll_cnt, &l_provider.cursor, nullptr);

        seq_cntr::Erase(l_ca, &l_provider.cursor, cnt_b, acceptor);
    }

    if (0 < cnt_c) {
        seq_cntr::Refer(l_ca, ll_cnt - cnt_c, &l_provider.cursor, nullptr);

        seq_cntr::PushL(r_ca, cnt_c, l_provider, nullptr, nullptr);

        seq_cntr::PopR(l_ca, cnt_c, seq_endpoint::acceptor::BasicAcceptor{},
                       nullptr);
    }
}

namespace seg_utils::detail {

template <typename... LAgents, typename... RAgents, typename Operator,
          size_t dst_idx, size_t src_idx>
constexpr void SegElemPairwiseProduct_(tuple::Tuple<LAgents&&...> dst_agents,
                                       tuple::Tuple<RAgents&&...> src_agents,
                                       size_t cnt, Operator&& opr,
                                       meta::ValueWrapper<size_t, dst_idx>,
                                       meta::ValueWrapper<size_t, src_idx>) {
    constexpr size_t dst_acceptor_cnt{ sizeof...(LAgents) };
    constexpr size_t src_provider_cnt{ sizeof...(RAgents) };

    if constexpr (dst_idx == dst_acceptor_cnt || src_idx == src_provider_cnt) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(cnt == 0);
    } else {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(0 < cnt);

        auto&& dst_agent{ dst_agents.template Access<dst_idx>() };
        auto&& src_agent{ src_agents.template Access<src_idx>() };

        size_t dst_elem_cnt{ opr.GetElemCnt(dst_agent) };
        size_t src_elem_cnt{ opr.GetElemCnt(src_agent) };

        size_t prod_cnt{ comparison_utils::BasicMin(cnt, dst_elem_cnt,
                                                    src_elem_cnt) };

        if (0 < prod_cnt) { opr.Product(dst_agent, src_agent, prod_cnt); }

        if (cnt == prod_cnt) { return; }

        switch ((static_cast<unsigned>(dst_elem_cnt == prod_cnt) << 1) |
                (static_cast<unsigned>(src_elem_cnt == prod_cnt) << 0)) {
        case 0b11:
            (SegElemPairwiseProduct_)(
                dst_agents, src_agents, cnt - prod_cnt, opr,
                meta::ValueWrapper<size_t, dst_idx + 1>{},
                meta::ValueWrapper<size_t, src_idx + 1>{});
            return;
        case 0b10:
            (SegElemPairwiseProduct_)(dst_agents, src_agents, cnt - prod_cnt,
                                      opr,
                                      meta::ValueWrapper<size_t, dst_idx + 1>{},
                                      meta::ValueWrapper<size_t, src_idx>{});
            return;
        case 0b01:
            (SegElemPairwiseProduct_)(
                dst_agents, src_agents, cnt - prod_cnt, opr,
                meta::ValueWrapper<size_t, dst_idx>{},
                meta::ValueWrapper<size_t, src_idx + 1>{});
            return;
        default: ZETA_Core_DebugUtils_Diag_Unreachable();
        }
    }
}

}  // namespace seg_utils::detail

template <typename... LAgents, typename... RAgents, typename Operator>
constexpr void seg_utils::SegElemPairwiseProduct(
    tuple::Tuple<LAgents&&...> l_agents, tuple::Tuple<RAgents&&...> r_agents,
    size_t cnt, Operator&& opr) {
    (detail::SegElemPairwiseProduct_)(l_agents, r_agents, cnt, opr,
                                      meta::ValueWrapper<size_t, 0>{},
                                      meta::ValueWrapper<size_t, 0>{});
}

}  // namespace zeta::core
