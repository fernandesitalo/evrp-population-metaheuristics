//
// Created by italo-fernandes on 1/20/24.
//

#include <iostream>
#include "NearestNeighborClustering.h"

#include "../../commons/Utils.h"

Chromosome NearestNeighborClustering::execute(const Instance &instance) {
    vector<vector<int>> clusters;
    set<int> customers = instance.getCustomers();

    while(!customers.empty()) {
        // select a random customer as seed point in a cluster
        int clusterSeed = *Utils::select_random(customers);
        vector<int> cluster;
        customers.erase(clusterSeed);
        cluster.push_back(clusterSeed);

        double capacityEV = instance.getLoadCapacity();

                            // add at this cluster until reaching the max capacity without exceeding the EVs maximal carrying capacity
        // OR CUSTOMER IS EMPTY
        capacityEV -= instance.getDemandDouble(clusterSeed);

        int lastAdded = clusterSeed;
        while (capacityEV > 0 && !customers.empty()) {
            int closestCustomer = instance.getClosestCustomerFromClientGroup(clusterSeed, customers);
            if(instance.getDemandDouble(closestCustomer) > capacityEV) {
                break;
            }

           // std::cout << "closestCustomer: " << closestCustomer << "   capacityEV: " << capacityEV << "  demandClosest: " << instance.getDemandDouble(closestCustomer) << "\brkgaChromosomeSize";
            cluster.push_back(closestCustomer);
            customers.erase(closestCustomer);
            capacityEV -= instance.getDemandDouble(closestCustomer);
        }
        clusters.push_back(cluster);
    }

    balancingStrategyProposedMethod.execute(clusters, instance);
    return {clusters, ChromosomeOrigin::NearestNeighborClustering};
}

NearestNeighborClustering::NearestNeighborClustering() {
    this->balancingStrategyProposedMethod = BalancingStrategyProposedMethodImpl();
}
