//
// Created by italo-fernandes on 3/7/24.
//

#include <cassert>
#include <iostream>
#include "LocalSearchRearrangeCustomers.h"
#include "../../commons/Utils.h"
#include "../add-charging-stations/AddChargingStationsGreedyAndEvaluate.h"

LocalSearchRearrangeCustomers::LocalSearchRearrangeCustomers() = default;

void LocalSearchRearrangeCustomers::execute(Chromosome &chromosome, const Instance &instance) {
    for(auto &route: *chromosome.getRoutesRef()) {
        if(rearrangeRoute(route, instance)){
            chromosome.setOrigin(ChromosomeOrigin::LocalSearchRearrangeCustomers);
        }
    }
}

bool LocalSearchRearrangeCustomers::rearrangeRoute(Route &route, const Instance &instance) {

    Route bestRoute(route);
    double fitnessBefore = getLengthConsideringDepot(instance, route);

    bool stop = false;
    while(!stop) {
        stop = true;
        for (int i = 0; i < route.size(); ++i) {
            for (int j = route.size() - 1; j > i; --j) {

                // Swap indexes i and j
                double distBefore = getLengthConsideringDepot(instance, route);
                double distAfter = getLengthConsideringDepotAndSwapIndexes(i, j, instance, route);

                if(distBefore > distAfter) {
                    route.swapGenes(i,j,instance);
                    stop = false;
                }
            }
        }
    }

    double fitnessAfter = getLengthConsideringDepot(instance, route);
    return !Utils::areSame(fitnessBefore, fitnessAfter) && fitnessBefore > fitnessAfter;
}



double LocalSearchRearrangeCustomers::getLengthConsideringDepot(const Instance &instance, const Route &route) {
    auto nodesHere = route.getNodes();

    if(nodesHere.empty()) {
        return 0.0;
    }

    double totalLength = 0.0;

    totalLength += instance.nodeDist(instance.getDepotNode(), nodesHere[0]);
    totalLength += instance.nodeDist(nodesHere.back(), instance.getDepotNode());

    for(int i = 1 ; i < nodesHere.size() ; ++i) {
        int from = nodesHere[i-1];
        int to = nodesHere[i];
        totalLength += instance.nodeDist(from, to);
    }

    return totalLength;
}

double LocalSearchRearrangeCustomers::getLengthConsideringDepotAndSwapIndexes(int idx1, int idx2, const Instance &instance, const Route &route) {
    auto tempRoute = route;
    tempRoute.setNode(idx1, route.getNode(idx2), instance);
    tempRoute.setNode(idx2, route.getNode(idx1), instance);
    return getLengthConsideringDepot(instance, tempRoute);
}