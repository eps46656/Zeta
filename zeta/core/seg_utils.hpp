#pragma once

#include <zeta/core/circular_array.hpp>
#include <zeta/core/integral.hpp>

namespace zeta::core::seg_utils {

template <meta::IsObjectType Elem>
constexpr void SegShoveL(circular_array::Cntr<Elem>& l_ca,
                         circular_array::Cntr<Elem>& r_ca, size_t shove_cnt);

template <meta::IsObjectType Elem>
constexpr void SegShoveR(circular_array::Cntr<Elem>& l_ca,
                         circular_array::Cntr<Elem>& r_ca, size_t shove_cnt);

template <meta::IsObjectType Elem,
          seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
constexpr void SegInsertShoveL(circular_array::Cntr<Elem>& l_ca,
                               circular_array::Cntr<Elem>& r_ca, size_t rl_cnt,
                               size_t ins_cnt, size_t shove_cnt,
                               ProviderInstOrRef&& provider);

template <meta::IsObjectType Elem,
          seq_endpoint::provider::IsProviderInstOrRef<Elem> ProviderInstOrRef>
constexpr void SegInsertShoveR(circular_array::Cntr<Elem>& l_ca,
                               circular_array::Cntr<Elem>& r_ca, size_t lr_cnt,
                               size_t ins_cnt, size_t shove_cnt,
                               ProviderInstOrRef&& provider);

template <meta::IsObjectType Elem,
          seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void SegEraseShoveL(circular_array::Cntr<Elem>& l_ca,
                              circular_array::Cntr<Elem>& r_ca, size_t rl_cnt,
                              size_t ers_cnt, size_t shove_cnt,
                              AcceptorInstOrRef&& acceptor);

template <meta::IsObjectType Elem,
          seq_endpoint::acceptor::IsAcceptorInstOrRef<Elem> AcceptorInstOrRef>
constexpr void SegEraseShoveR(circular_array::Cntr<Elem>& l_ca,
                              circular_array::Cntr<Elem>& r_ca, size_t lr_cnt,
                              size_t ers_cnt, size_t shove_cnt,
                              AcceptorInstOrRef&& acceptor);

}  // namespace zeta::core::seg_utils
