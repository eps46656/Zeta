#pragma once

#include <zeta/core/comparison.ipp>
#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/integral_utils.hpp>
#include <zeta/core/utils.hpp>

namespace zeta::core {

template <integral::IsIntegralType Integral>
constexpr Integral integral_utils::FromString(char const* str) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(*str != '\0');

    bool is_neg{ false };

    if (*str == '-') {
        is_neg = true;
        ++str;
    } else if (*str == '+') {
        ++str;
    }

    ZETA_Core_DebugUtils_Diag_PromiseAssert(*str != '\0');

    Integral ret{ 0 };

    while (*str == '\'') { ++str; }

    if (*str == '0') {
        switch (*(++str)) {
        case 'b':
            for (;;) {
                char c{ *(++str) };
                if (c == '\'') { continue; }
                if (c == '\0') { break; }

                ZETA_Core_DebugUtils_Diag_PromiseAssert('0' <= c && c <= '1');

                ret *= 2;
                ret += static_cast<Integral>(c - '0');
            }

            return is_neg ? -ret : ret;

        case 'o':
            for (;;) {
                char c{ *(++str) };
                if (c == '\'') { continue; }
                if (c == '\0') { break; }

                ZETA_Core_DebugUtils_Diag_PromiseAssert('0' <= c && c <= '7');

                ret *= 8;
                ret += static_cast<Integral>(c - '0');
            }

            return is_neg ? -ret : ret;

        case 'd':
            for (;;) {
                char c{ *(++str) };
                if (c == '\'') { continue; }
                if (c == '\0') { break; }

                ZETA_Core_DebugUtils_Diag_PromiseAssert('0' <= c && c <= '9');

                ret *= 10;
                ret += static_cast<Integral>(c - '0');
            }

            return is_neg ? -ret : ret;

        case 'x':
            for (;;) {
                char c{ *(++str) };
                if (c == '\'') { continue; }
                if (c == '\0') { break; }

                ZETA_Core_DebugUtils_Diag_PromiseAssert(
                    ('0' <= c && c <= '9') || ('a' <= c && c <= 'f') ||
                    ('A' <= c && c <= 'F'));

                ret *= 16;

                if ('0' <= c && c <= '9') {
                    ret += static_cast<Integral>(c - '0');
                } else if ('a' <= c && c <= 'f') {
                    ret += static_cast<Integral>(c - 'a' + 10);
                } else {
                    ret += static_cast<Integral>(c - 'A' + 10);
                }
            }

            return is_neg ? -ret : ret;

        case '\0': return 0;

        default: ZETA_Core_DebugUtils_Diag_Unreachable();
        }
    }

    for (;; ++str) {
        char c{ *str };
        if (c == '\'') { continue; }
        if (c == '\0') { break; }

        ZETA_Core_DebugUtils_Diag_PromiseAssert('0' <= c && c <= '9');

        ret *= 10;
        ret += static_cast<Integral>(c - '0');
    }

    return is_neg ? -ret : ret;
}

namespace integral_utils::detail {

template <integral::IsUnsignedIntegralType UnsignedIntegral>
constexpr UnsignedIntegral BlendA_(UnsignedIntegral x) {
    if constexpr (integral::WidthOf<unsigned long long> == 64) {
        x = (x ^ (x >> 30U)) * 0xD22E93CC72E4654BULL;
        x = (x ^ (x >> 27U)) * 0XB455AC65394D0FC5ULL;
        x = x ^ (x >> 31U) + 0xA3744E2B96C98DC5ULL;
    } else if constexpr (integral::WidthOf<unsigned long long> == 32) {
        x = (x ^ (x >> 16U)) * 0xD1638D99ULL;
        x = (x ^ (x >> 16U)) * 0xD2A56C93ULL;
        x = x ^ (x >> 16U) + 0xB472591BULL;
    } else {
        static_assert(false);
    }

    return x;
}

template <integral::IsUnsignedIntegralType UnsignedIntegral>
constexpr UnsignedIntegral BlendB_(UnsignedIntegral x) {
    if constexpr (integral::WidthOf<unsigned long long> == 64) {
        x = (x ^ (x >> 30U)) * 0x95CAC5639A1BCA39ULL;
        x = (x ^ (x >> 27U)) * 0xA363B2D28B53D28BULL;
        x = x ^ (x >> 31U) + 0xE465AC1D693C1D99ULL;
    } else if constexpr (integral::WidthOf<unsigned long long> == 32) {
        x = (x ^ (x >> 16U)) * 0xC3C5E147ULL;
        x = (x ^ (x >> 16U)) * 0x8D1EB169ULL;
        x = x ^ (x >> 16U) + 0xA5D21DC5ULL;
    } else {
        static_assert(false);
    }

    return x;
}

}  // namespace integral_utils::detail

template <integral::IsUnsignedIntegralType UnsignedIntegral>
constexpr UnsignedIntegral integral_utils::SimpleMix(UnsignedIntegral val) {
    using OpUnsignedIntegral = meta::GetTypeWrapperType<decltype([]() {
        if constexpr (integral::WidthOf<UnsignedIntegral> <
                      integral::WidthOf<unsigned long long>) {
            return meta::TypeWrapper<unsigned long long>{};
        } else {
            return meta::TypeWrapper<UnsignedIntegral>{};
        }
    }())>;

    constexpr size_t width{ integral::WidthOf<UnsignedIntegral> };

    OpUnsignedIntegral a{ val };

    for (size_t i{ 0 }; i < width; i += integral::WidthOf<unsigned long long>) {
        a = detail::BlendA_(a);
    }

    return a;
}

template <integral::IsUnsignedIntegralType UnsignedIntegral>
constexpr UnsignedIntegral integral_utils::SimpleMix(UnsignedIntegral val,
                                                     UnsignedIntegral salt) {
    using OpUnsignedIntegral = meta::GetTypeWrapperType<decltype([]() {
        if constexpr (integral::WidthOf<UnsignedIntegral> <
                      integral::WidthOf<unsigned long long>) {
            return meta::TypeWrapper<unsigned long long>{};
        } else {
            return meta::TypeWrapper<UnsignedIntegral>{};
        }
    }())>;

    constexpr size_t width{ integral::WidthOf<UnsignedIntegral> };

    OpUnsignedIntegral a{ val };
    OpUnsignedIntegral b{ salt };

    for (size_t i{ 0 }; i < width; i += integral::WidthOf<unsigned long long>) {
        OpUnsignedIntegral old_a{ a };
        OpUnsignedIntegral old_b{ b };

        a = detail::BlendA_(old_a) + old_b;
        b = old_a + detail::BlendB_(old_b);
    }

    return a ^ b;
}

}  // namespace zeta::core
