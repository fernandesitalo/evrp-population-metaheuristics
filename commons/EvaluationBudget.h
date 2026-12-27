#ifndef MASTERDEGREE_EVALUATIONBUDGET_H
#define MASTERDEGREE_EVALUATIONBUDGET_H

#include "Instance.h"

#include <cstdint>

// IEEE WCCI 2020 EVRP competition evaluation budget.
//
// Official technical report (Mavrovouniotis et al., 2020), Section 4:
//   n = |I| + 1 + |F|
// where |I| is the number of customers, |F| is the number of charging
// stations, and +1 is the depot. Equivalently n is DIMENSION + STATIONS
// from the original .evrp headers, and n equals Instance::getNumberOfNodes()
// on the adapted contest files.
//
// The official stopping criterion is 25000 * n objective-function evaluations.
// One counted evaluation is one candidate route or complete-solution fitness
// computation, including charging-station insertion/polishing and every
// decoded candidate examined by RVND or other local search.
class EvaluationBudget {
public:
    static constexpr long long kOfficialEvaluationsPerNode = 25000;

    static int officialProblemSize(const Instance &instance);
    static long long officialMaxEvaluations(const Instance &instance);

    static void reset(long long maxEvaluations = 0);
    static long long count();
    static long long limit();
    static bool limited();
    static bool exhausted();
    static long long remaining();

    // Returns false when a limited budget cannot afford `units` more evaluations.
    static bool canAfford(long long units = 1);

    // Consumes `units` evaluations when affordable. Returns false and leaves
    // the counter unchanged when a limited budget would be exceeded.
    static bool tryConsume(long long units = 1);

    // Always increments the counter. Used only to finish an already-started
    // incumbent decode so reported solutions keep a defined fitness.
    static void consumeUnchecked(long long units = 1);
};

#endif
