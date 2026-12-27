#ifndef MASTERDEGREE_CONSTANTS_H
#define MASTERDEGREE_CONSTANTS_H


#include <cxxabi.h>

#define INF_DOUBLE_VALUE std::numeric_limits<double>::infinity()
#define NEGATIVE_INF_DOUBLE_VALUE (-std::numeric_limits<double>::infinity())
#define EPS (1e-10)
#define COMPARE_IF_EQUALS_DOUBLE(A, B) (isinf(A) == isinf(B) || EPS > fabs((A)-(B)))
#define COMPARE_IF_IS_GREATER(A, B) ((A) - (B) > EPS)
#define COMPARE_IF_IS_LESS(A, B) ((B) - (A) > EPS)
#define COMPARE_IF_IS_GREATER_OR_EQUAL(A, B) ((A) - (B) >= -EPS)
#define COMPARE_IF_IS_LESS_OR_EQUAL(A, B) ((B) - (A) >= -EPS)

// Historical static weights. Used only when --penalty legacy is selected.
// The default normalized penalty lives in commons/Penalty.h.
#define CAPACITY_VIOLATIONS_VALUE 10000.0
#define TIME_VIOLATIONS_VALUE 10000.0
#define BATTERY_VIOLATIONS_VALUE 10000.0


#define IS_NOT_CS 0

typedef vector<vector<pair<int, double>>> typeGraph;

#include "Instance.h"
using namespace std;
#include <iostream>
#include <cassert>
#include <algorithm>


#define EMIT_METRICS false


enum class ChromosomeOrigin {
    InitialValue,

    LocalSearchTwoOpt,
    LocalSearchRearrangeCustomers,
    LocalSearchRvnd,
    MakeFeasible,

    MutationAddAndOrRemoveCS,
    MutationHeuristicSwap,
    MutationHeuristicMove,
    MutationHeuristicNewRoute,
    MutationSplitRouteImpl,

    CrossoverProposedMethod,

    HierarchicalClustering,
    NearestNeighborClustering,
    OrderingByAngleClustering,
    ShuffleAndOptimalSplitClustering,
    ClarkeWrightClustering,
    SweepClustering,
    RandomizedNearestNeighborClustering,

    BalancingMethod,

    Decoder,

    Testing,
    endOrigin,
};


static string enumToString(ChromosomeOrigin originEnum) {
    switch (originEnum) {
        case ChromosomeOrigin::LocalSearchTwoOpt:
            return "LocalSearchTwoOpt";
        case ChromosomeOrigin::InitialValue:
            return "InitialValue";
        case ChromosomeOrigin::LocalSearchRearrangeCustomers:
            return "LocalSearchRearrangeCustomers";
        case ChromosomeOrigin::LocalSearchRvnd:
            return "LocalSearchRvnd";
        case ChromosomeOrigin::MakeFeasible:
            return "MakeFeasible";
        case ChromosomeOrigin::MutationAddAndOrRemoveCS:
            return "MutationAddAndOrRemoveCS";
        case ChromosomeOrigin::MutationHeuristicSwap:
            return "MutationHeuristicSwap";
        case ChromosomeOrigin::MutationHeuristicNewRoute:
            return "MutationHeuristicNewRoute";
        case ChromosomeOrigin::MutationHeuristicMove:
            return "MutationHeuristicMove";
        case ChromosomeOrigin::MutationSplitRouteImpl:
            return "MutationSplitRouteImpl";
        case ChromosomeOrigin::CrossoverProposedMethod:
            return "CrossoverProposedMethod";
        case ChromosomeOrigin::HierarchicalClustering:
            return "HierarchicalClustering";
        case ChromosomeOrigin::NearestNeighborClustering:
            return "NearestNeighborClustering";
        case ChromosomeOrigin::OrderingByAngleClustering:
            return "OrderingByAngleClustering";
        case ChromosomeOrigin::ShuffleAndOptimalSplitClustering:
            return "ShuffleAndOptimalSplitClustering";
        case ChromosomeOrigin::ClarkeWrightClustering:
            return "ClarkeWrightClustering";
        case ChromosomeOrigin::SweepClustering:
            return "SweepClustering";
        case ChromosomeOrigin::RandomizedNearestNeighborClustering:
            return "RandomizedNearestNeighborClustering";
        case ChromosomeOrigin::BalancingMethod:
            return "BalancingMethod";
        case ChromosomeOrigin::Decoder:
            return "Decoder";
        case ChromosomeOrigin::Testing:
            return "Testing";
        case ChromosomeOrigin::endOrigin:
            return "endOrigin";
        default:
            return "Unknown";
    }
}

template <class T>
static char* get_typename(T& object){
    return abi::__cxa_demangle(typeid(object).name(), 0, 0, 0);
}



#endif //MASTERDEGREE_CONSTANTS_H
