#include <stdio.h>
#include <time.h>

#include <memory>
#include <unordered_set>
#include <utility>
#include <vector>
#include <zeta/core/comparison.hpp>
#include <zeta/core/comparison.ipp>
#include <zeta/core/debug_utils/diag.ipp>
#include <zeta/core/function_ref.ipp>
#include <zeta/core/hash.hpp>
#include <zeta/core/hash.ipp>
#include <zeta/core/pair.hpp>
#include <zeta/core/pair.ipp>
// #include <zeta/core/poly_assoc_cntr.hpp>
// #include <zeta/core/poly_assoc_cntr.ipp>
#include <zeta/core_test/assoc_cntr_utils.hpp>
#include <zeta/core_test/debug_hash_table_utils.hpp>
#include <zeta/core_test/dynamic_hash_table_utils.hpp>
#include <zeta/core_test/random.hpp>
#include <zeta/core_test/sample_object.hpp>

namespace zeta::core_test {

template <core::meta::IsNonQualObjectType Elem>
using PolyAssocCntr = core::poly_assoc_cntr::Cntr<Elem>;

inline void main1() {
    unsigned random_seed{ static_cast<unsigned>(time(nullptr)) };
    unsigned fixed_seed{ 1729615114 };

    // unsigned seed { random_seed};
    unsigned seed{ fixed_seed };

    ZETA_Core_DebugUtils_Logging_ImmLogCurPos();

    ZETA_Core_DebugUtils_Logging_ImmLogVar(random_seed);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(fixed_seed);
    ZETA_Core_DebugUtils_Logging_ImmLogVar(seed);

    random::SetRandomSeed(seed);

    using Elem = core_test::sample_object::SampleObject;

    auto* assoc_cntr_a{ debug_hash_table_utils::Create<Elem>() };

    auto* assoc_cntr_b{ dynamic_hash_table_utils::Create<Elem>() };

    std::shared_ptr<void> cursor;

#define ASSOC_CNTRS *assoc_cntr_a, *assoc_cntr_b

    /*
    core::tuple::Tuple<decltype(*assoc_cntr_a), decltype(*assoc_cntr_b)>
        assoc_cntrs{ *assoc_cntr_a, *assoc_cntr_b };
    */

    std::unordered_set<Elem, core::hash::CppStdBasicHash<Elem>,
                       core::comparison::CppStdBasicComparator<
                           core::comparison::OpTags::Equal, Elem, Elem>>
        elems_s;
    std::vector<Elem> elems_v;

    auto GenerateUniqueElem{ [&] {
        Elem ret{ random::GenRandom<Elem>() };
        while (!elems_s.insert(ret).second) { ret = random::GenRandom<Elem>(); }
        elems_v.push_back(ret);
        return ret;
    } };

    auto PopRecordedElem{ [&] {
        ZETA_Core_DebugUtils_Diag_PromiseAssert(!elems_s.empty());

        size_t idx{ random::GenUniformRandomInt<size_t>(0,
                                                        elems_v.size() - 1) };

        auto iter{ elems_s.find(elems_v[idx]) };

        ZETA_Core_DebugUtils_Diag_PromiseAssert(iter != elems_s.end());

        auto ret{ *iter };

        elems_s.erase(iter);

        elems_v[idx] = elems_v.back();
        elems_v.pop_back();

        return ret;
    } };

    for (unsigned long long _{ 0 }; _ < 1; ++_) {
        for (unsigned long long i{ 0 }; i < 128; ++i) {
            ZETA_Core_DebugUtils_Logging_ImmLogVar(i);
            assoc_cntr_utils::SyncInsert(GenerateUniqueElem(), ASSOC_CNTRS);
            assoc_cntr_utils::Equal(ASSOC_CNTRS);
        }

        for (size_t p{ 0 }; p < 4; ++p) {
            for (unsigned long long i{ 0 }; i < 32; ++i) {
                ZETA_Core_DebugUtils_Logging_ImmLogVar(i);
                ZETA_Core_DebugUtils_Diag_PromiseAssert(
                    assoc_cntr_utils::SyncInsert(GenerateUniqueElem(),
                                                 ASSOC_CNTRS));
                assoc_cntr_utils::Equal(ASSOC_CNTRS);
            }

            for (unsigned long long i{ 0 }; i < 32; ++i) {
                ZETA_Core_DebugUtils_Logging_ImmLogVar(i);
                ZETA_Core_DebugUtils_Diag_PromiseAssert(
                    assoc_cntr_utils::SyncErase(PopRecordedElem(),
                                                ASSOC_CNTRS));
                assoc_cntr_utils::Equal(ASSOC_CNTRS);
            }
        }
    }

    assoc_cntr_utils::Destroy(assoc_cntr_a);
    assoc_cntr_utils::Destroy(assoc_cntr_b);
}

}  // namespace zeta::core_test

int main() {
    printf("main start\n");
    zeta::core_test::main1();
    printf("ok\n");
    return 0;
}
