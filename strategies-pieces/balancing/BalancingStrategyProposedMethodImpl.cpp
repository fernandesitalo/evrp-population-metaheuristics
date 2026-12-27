//
// Created by italo-fernandes on 1/20/24.
//

#include "BalancingStrategyProposedMethodImpl.h"
#include "../../commons/Utils.h"
#include <algorithm>

void BalancingStrategyProposedMethodImpl::execute(vector<vector<int>> &clusters, const Instance &instance) {
    // the last route can have just a few or just one client .: we need to balance this
    // randomly select a customer from the last route - customer A
    // Select a customer closest to A to add in his clusters that satisfy this two condictions
    // 1. the maximal capacity doesn't exceed.
    // 2. the difference between the demands_cluster(A) - demands_cluster(B) is less than before

    if(clusters.size() == 1) return;

    auto lastCluster = clusters.back();
    clusters.pop_back();
    double demandLastRoute = instance.getDemandFromRoute(lastCluster);

    while(true) {
        int selectedCustomer = *Utils::select_random(set<int>(lastCluster.begin(), lastCluster.end()));
        pair<int, int> aux = instance.getClosestCustomerFromRoutes(selectedCustomer, clusters);
        int closestCluster = aux.first;
        int closestCustomer = aux.second;
        double demandOtherRouteBefore = instance.getDemandFromRoute(clusters[closestCluster]);

        bool condition1 = instance.getLoadCapacity() >= demandLastRoute + instance.getDemandDouble(closestCustomer);

        double deltaBefore = fabs(demandLastRoute - demandOtherRouteBefore);
        double demandLastRouteAfter = demandLastRoute + instance.getDemandDouble(closestCustomer);
        double demandOtherRouteAfter = demandOtherRouteBefore - instance.getDemandDouble(closestCustomer);
        double deltaAfter = fabs(demandLastRouteAfter - demandOtherRouteAfter);
        
        bool condition2 = deltaBefore > deltaAfter;
        
        if(!condition1 || !condition2) {
            break;
        }

        // update demand last route - to don't recalculate
        demandLastRoute += instance.getDemandDouble(closestCustomer);
        lastCluster.push_back(closestCustomer);

        // remove the customer from that another route.
        auto it = find(clusters[closestCluster].begin(), clusters[closestCluster].end(),closestCustomer);
        if (it != clusters[closestCluster].end()) {
            clusters[closestCluster].erase(it);
        }
    }

    clusters.push_back(lastCluster);
}

BalancingStrategyProposedMethodImpl::BalancingStrategyProposedMethodImpl() = default;
