#pragma once

#include <stdint.h>

#include <random>
#include <unordered_map>
#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/define.hpp>
#include <zeta/core/integral.hpp>
#include <zeta/core/integral_utils.ipp>
#include <zeta/core/meta.hpp>
#include <zeta/core/pair.hpp>

namespace zeta::core_test::random {

struct RandomContext {
    std::mt19937_64 engine;

    constexpr RandomContext() = default;

    constexpr RandomContext(unsigned seed) : engine{ seed } {}

    constexpr RandomContext(RandomContext const&) = default;

    constexpr RandomContext& operator=(RandomContext const&) = default;

    constexpr std::mt19937_64& GetEngine() { return engine; }

    constexpr void SetSeed(unsigned random_seed) { engine.seed(random_seed); }
};

inline RandomContext default_random_context;

template <typename RetInt, typename LBInt, typename RBInt>
constexpr RetInt GenUniformRandomInt(RandomContext& random_context, LBInt lb,
                                     RBInt rb) {
    static_assert(core::integral::IsIntegralType<RetInt>);
    static_assert(core::integral::IsIntegralType<LBInt>);
    static_assert(core::integral::IsIntegralType<RBInt>);

    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        core::integral_math::Compare(core::comparison::OpTags::LessEqual{},
                                     core::integral::RangeMinOf<RetInt>, lb));
    ZETA_Core_DebugUtils_Diag_PromiseAssert(
        core::integral_math::Compare(core::comparison::OpTags::LessEqual{}, rb,
                                     core::integral::RangeMaxOf<RetInt>));

    RetInt ret_lb{ static_cast<RetInt>(lb) };
    RetInt ret_rb{ static_cast<RetInt>(rb) };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(ret_lb <= ret_rb);

    using GenInt =
        core::meta::Conditional<core::integral::IsSignedIntegralType<RetInt>,
                                signed long long, unsigned long long>;

    std::uniform_int_distribution<GenInt> generator{
        static_cast<GenInt>(ret_lb), static_cast<GenInt>(ret_rb)
    };

    return static_cast<RetInt>(generator(random_context.GetEngine()));
}

constexpr void GenRandomMem(RandomContext& random_context, void* data_,
                            size_t size) {
    unsigned char* data{ static_cast<unsigned char*>(data_) };

    for (size_t i{ 0 }; i < size; ++i) {
        data[i] = GenUniformRandomInt<unsigned char, unsigned char>(
            random_context, 0, 255);
    }
}

constexpr double GenUniformRandomDouble(RandomContext& random_context,
                                        double lb, double rb) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(lb <= rb);

    std::uniform_real_distribution<double> generator{ lb, rb };

    return generator(random_context.GetEngine());
}

constexpr std::vector<size_t> ChooseRandomDistinct(
    RandomContext& random_context, size_t min, size_t max, size_t k) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(min <= max);

    size_t range{ max - min + 1 };

    ZETA_Core_DebugUtils_Diag_PromiseAssert(k <= range);

    if (range / 4 <= k || range <= 64) {
        std::vector<size_t> ret;
        ret.resize(range);

        for (size_t i{ 0 }; i < range; ++i) { ret[i] = min + i; }

        std::shuffle(ret.begin(), ret.end(), random_context.GetEngine());

        ret.resize(k);

        return ret;
    }

    std::vector<size_t> ret;
    ret.reserve(k);

    std::unordered_map<size_t, size_t> mapping;

    for (size_t i{ 0 }; i < k; ++i) {
        size_t j{ (GenUniformRandomInt<size_t, size_t>)(random_context, i,
                                                        range - 1) };

        auto iter_i{ mapping.insert({ i, i }).first };
        auto iter_j{ mapping.insert({ j, j }).first };

        std::swap(iter_i->second, iter_j->second);

        ret.push_back(min + iter_i->second);
    }

    return ret;
}

constexpr size_t WeightedChoose(RandomContext& random_context,
                                std::vector<size_t> const& weights) {
    using size_limits = std::numeric_limits<size_t>;

    constexpr size_t size_max{ size_limits::max() };

    size_t sum_weight{ 0 };

    for (auto const& weight : weights) {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(weight <=
                                                size_max - sum_weight);

        sum_weight += weight;
    }

    ZETA_Core_DebugUtils_Diag_PromiseAssert(0 < sum_weight);

    size_t k{ (GenUniformRandomInt<size_t, size_t>)(random_context, 0,
                                                    sum_weight - 1) };

    for (size_t i{ 0 }; i < weights.size(); ++i) {
        if (k < weights[i]) { return i; }
        k -= weights[i];
    }

    ZETA_Core_DebugUtils_Diag_Unreachable();
}

constexpr std::vector<size_t> GenRandomPartition(RandomContext& random_context,
                                                 size_t total,
                                                 size_t part_cnt) {
    ZETA_Core_DebugUtils_Diag_PromiseAssert(0 < part_cnt);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(part_cnt <= total);

    if (part_cnt == 1) { return std::vector<size_t>{ total }; }

    std::vector<size_t> cnts;
    cnts.resize(part_cnt - 1);

    for (size_t i{ 0 }; i < part_cnt - 1; ++i) {
        cnts[i] = (GenUniformRandomInt<size_t, size_t>)(random_context, 0,
                                                        total - part_cnt);
    }

    std::sort(cnts.begin(), cnts.end());

    std::vector<size_t> partition;
    partition.resize(part_cnt);

    partition[0] = cnts[0] + 1;

    for (size_t i{ 1 }; i < part_cnt - 1; ++i) {
        partition[i] = cnts[i] - cnts[i - 1] + 1;
    }

    partition[part_cnt - 1] = total - part_cnt - cnts[part_cnt - 2] + 1;

    return partition;
}

constexpr std::vector<size_t> GenRandomPartition(
    RandomContext& random_context,
    std::vector<std::pair<size_t, size_t>> const& part_ranges, size_t total) {
    using size_limits = std::numeric_limits<size_t>;

    constexpr size_t size_max{ size_limits::max() };

    size_t part_cnt{ part_ranges.size() };

    size_t sum_part_range_min{ 0 };
    size_t sum_part_range_max{ 0 };

    for (size_t part_i{ 0 }; part_i < part_cnt; ++part_i) {
        auto const& part_range{ part_ranges[part_i] };

        ZETA_Core_DebugUtils_Diag_PromiseAssert(part_range.first <=
                                                part_range.second);

        ZETA_Core_DebugUtils_Diag_PromiseAssert(part_range.first <=
                                                size_max - sum_part_range_min);

        ZETA_Core_DebugUtils_Diag_PromiseAssert(part_range.second <=
                                                size_max - sum_part_range_max);

        sum_part_range_min += part_range.first;
        sum_part_range_max += part_range.second;
    }

    ZETA_Core_DebugUtils_Diag_PromiseAssert(sum_part_range_min <= total);
    ZETA_Core_DebugUtils_Diag_PromiseAssert(total <= sum_part_range_max);

    std::vector<size_t> beads;

    if (0 < total - sum_part_range_min) {
        beads =
            (ChooseRandomDistinct)(random_context, 0,
                                   sum_part_range_max - sum_part_range_min - 1,
                                   total - sum_part_range_min);

        std::sort(beads.begin(), beads.end());
    }

    std::vector<size_t> ret;
    ret.resize(part_cnt);

    size_t acc_part_range_bead_beg{ 0 };

    for (size_t part_i{ 0 }, bead_i{ 0 }; part_i < part_cnt; ++part_i) {
        auto const& part_range{ part_ranges[part_i] };

        size_t acc_part_range_bead_end{ acc_part_range_bead_beg +
                                        part_range.second - part_range.first };

        size_t cur_beads_cnt{ 0 };

        for (; bead_i < beads.size() && beads[bead_i] < acc_part_range_bead_end;
             ++bead_i) {
            ++cur_beads_cnt;
        }

        ret[part_i] = part_ranges[part_i].first + cur_beads_cnt;

        ZETA_Core_DebugUtils_Diag_PromiseAssert(ret[part_i] <=
                                                part_ranges[part_i].second);

        acc_part_range_bead_beg = acc_part_range_bead_end;
    }

    return ret;
}

template <typename Value>
struct RandomCore;

template <typename Value>
constexpr Value GenRandom(RandomContext& random_context) {
    return RandomCore<Value>::F(random_context);
}

template <typename Value, typename Iterator>
constexpr void GenRandoms(Iterator beg, Iterator end) {
    for (; beg != end; ++beg) { *beg = (GenRandom<Value>)(); }
}

template <typename T>
    requires(core::integral::IsIntegralType<T> || core::meta::IsPointerType<T>)
struct RandomCore<T> {
    static constexpr T F(RandomContext& random_context) {
        if constexpr (core::integral::IsIntegralType<T>) {
            return (GenUniformRandomInt<T>)(random_context,
                                            core::integral::RangeMinOf<T>,
                                            core::integral::RangeMaxOf<T>);
        }

        if constexpr (core::meta::IsPointerType<T>) {
            return reinterpret_cast<T>(
                (GenUniformRandomInt<uintptr_t>)(random_context, 0x1'0000'0000,
                                                 0x1'ffff'ffff) *
                alignof(T));
        }
    }
};

template <>
struct RandomCore<float> {
    static constexpr float F(RandomContext& random_context) {
        return static_cast<float>(
            (GenUniformRandomDouble)(random_context, -1.0, 1.0));
    }
};

template <>
struct RandomCore<double> {
    static constexpr double F(RandomContext& random_context) {
        return (GenUniformRandomDouble)(random_context, -1.0, 1.0);
    }
};

template <typename T, size_t size>
struct RandomCore<std::array<T, size>> {
    static constexpr std::array<T, size> F(RandomContext& random_context) {
        std::array<T, size> ret;

        for (size_t i{ 0 }; i < size; ++i) {
            ret[i] = (GenRandom<T>)(random_context);
        }

        return ret;
    }
};

template <typename First, typename Second>
struct RandomCore<core::pair::Pair<First, Second>> {
    static constexpr core::pair::Pair<First, Second> F(
        RandomContext& random_context) {
        return { (GenRandom<First>)(random_context),
                 (GenRandom<Second>)(random_context) };
    }
};

template <typename Elem>
constexpr void GenRandomLinSeq(RandomContext& random_context,
                               core::lifecycle::StorageLifeState life_state,
                               Elem* data, size_t elem_stride, size_t cnt) {
    for (size_t i{ cnt }; 0 < i--;
         data = core::ptr_utils::PtrByteInc(data, elem_stride)) {
        switch (life_state) {
        case core::lifecycle::StorageLifeState::Mem:
            new (data) Elem{ (GenRandom<Elem>)(random_context) };
            break;

        case core::lifecycle::StorageLifeState::Obj:
            *data = (GenRandom<Elem>)(random_context);
            break;

        default: ZETA_Core_DebugUtils_Diag_Unreachable();
        }
    }
}

}  // namespace zeta::core_test::random
