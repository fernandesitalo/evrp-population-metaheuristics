//
// Created by italo-fernandes on 2/28/24.
//

#include "ShuffleAndOptimalSplitImpl.h"
#include "../../commons/MinQueue.h"
#include "../../commons/OptimalSplit.h"
#include <algorithm>
#include <random>


Chromosome ShuffleAndOptimalSplitImpl::execute(const Instance &instance) {

    vector<int> customers = instance.getCustomersVector();

    auto rng = std::default_random_engine { Utils::getSeed() };
    std::shuffle(std::begin(customers), std::end(customers), rng);

    auto clustering = OptimalSplit::optimalSplitProcedureWithoutFleetConsideration(customers, instance);
    return {clustering, ChromosomeOrigin::ShuffleAndOptimalSplitClustering};
}

ShuffleAndOptimalSplitImpl::ShuffleAndOptimalSplitImpl() = default;