//
// Created by italo-fernandes on 2/29/24.
//

#include <algorithm>
#include "OrderingByAngleByRandomClientAndOptimalSplit.h"
#include "../../commons/OptimalSplit.h"

OrderingByAngleByRandomClientAndOptimalSplit::OrderingByAngleByRandomClientAndOptimalSplit() = default;

Chromosome OrderingByAngleByRandomClientAndOptimalSplit::execute(const Instance &instance) {

    int customerRef1 = instance.getRandomCustomer();
    int customerRef2 = instance.getRandomCustomer();

    Coord ref1 = instance.getCoordNode(customerRef1);
    Coord ref2 = instance.getCoordNode(customerRef2);

    Coord refMiddle = ref1.add(ref2).div(2.0);

    vector<pair<double, int>> anglesAndCustomerIdx;

    for(auto customer: instance.getCustomers()) {
        double angle = instance.getAngleFromCustomer(refMiddle, customer);
        anglesAndCustomerIdx.emplace_back(angle, customer);
    }

    std::sort(anglesAndCustomerIdx.begin(),anglesAndCustomerIdx.end());

    vector<int> customerSequence;

    for(auto angleCustomer: anglesAndCustomerIdx) {
        customerSequence.push_back(angleCustomer.second);
    }

    auto clustering = OptimalSplit::optimalSplitProcedureWithoutFleetConsideration(customerSequence, instance);

    return {clustering, ChromosomeOrigin::OrderingByAngleClustering};
}
