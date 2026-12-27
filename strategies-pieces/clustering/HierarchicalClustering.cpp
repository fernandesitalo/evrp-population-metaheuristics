//
// Created by italo-fernandes on 3/1/24.
//

#include <tuple>
#include "HierarchicalClustering.h"
#include "../../commons/Utils.h"


Chromosome HierarchicalClustering::execute(const Instance &instance) {
    // cada customer esta no seu cluster!

    // sum X, sum Y, Capacidade do cluster, customers do cluster
    vector<tuple<int, int, double, vector<int>>> clusters;

    for(auto customer: instance.getCustomers()) {
        clusters.emplace_back(instance.getCoordNode(customer).getX(),
                            instance.getCoordNode(customer).getY(),
                            instance.getDemand(customer),
                            vector<int>{customer});
    }

    joinClusters(clusters, Utils::generateRandomNumber(0, (int) clusters.size() - 1),
                 Utils::generateRandomNumber(0, (int) clusters.size() - 1));

    while(clusters.size() >= 2) {

        int a = -1, b = -1;
        double closestDist = 0;
        for(int i = 0 ; i < clusters.size() ; ++i) {
            for(int j = i + 1 ; j < clusters.size() ; ++j) {

                double averageXi = std::get<0>(clusters[i]) / (double) std::get<3>(clusters[i]).size();
                double averageYi = std::get<1>(clusters[i]) / (double) std::get<3>(clusters[i]).size();
                double capacityI = std::get<2>(clusters[i]);

                Coord averageI(averageXi, averageYi);

                double averageXj = std::get<0>(clusters[j]) / (double) std::get<3>(clusters[j]).size();
                double averageYj = std::get<1>(clusters[j]) / (double) std::get<3>(clusters[j]).size();
                double capacityJ = std::get<2>(clusters[i]);

                Coord averageJ(averageXj, averageYj);

                if ((a == -1 && b == -1) || closestDist > averageI.dist(averageJ)
                                            && instance.getLoadCapacity() >= capacityI + capacityJ) {
                    closestDist = averageI.dist(averageJ);
                    a = i;
                    b = j;
                }
            }
        }

        if(a == -1 && b == -1) {
            break;
        }

        joinClusters(clusters, a, b);

    }

    vector<vector<int>> hierarchicalCluster;
    for(auto cluster : clusters) {
        hierarchicalCluster.push_back(std::get<3>(cluster));
    }

    return {hierarchicalCluster, ChromosomeOrigin::HierarchicalClustering};
}

void HierarchicalClustering::joinClusters(vector<tuple<int, int, double, vector<int>>> &clusters, int a, int b) {

    if(a == b) return;

    // ensure that 'a' always will be less than 'b'
    if(a > b) {
        swap(a,b);
    }

    // join cluster a and cluster b

    auto tupleA = clusters[a];
    auto tupleB = clusters[b];

    clusters.erase(clusters.begin() + a);
    clusters.erase(clusters.begin() + b - 1);

    double sumXa = std::get<0>(tupleA);
    double sumYa = std::get<1>(tupleA);
    double sumCapacityA = std::get<2>(tupleA);

    double sumXb = std::get<0>(tupleB);
    double sumYb = std::get<1>(tupleB);
    double sumCapacityB = std::get<2>(tupleB);

    vector<int> customersAB = std::get<3>(tupleA);
    vector<int> customersB = std::get<3>(tupleB);
    customersAB.insert(customersAB.end(), customersB.begin(), customersB.end());

    clusters.emplace_back(sumXa + sumXb,
                          sumYa + sumYb,
                          sumCapacityA + sumCapacityB,
                          customersAB);
}


HierarchicalClustering::HierarchicalClustering() = default;
