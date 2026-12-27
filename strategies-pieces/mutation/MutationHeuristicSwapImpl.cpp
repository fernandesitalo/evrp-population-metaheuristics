//
// Created by italo-fernandes on 1/20/24.
//

#include "MutationHeuristicSwapImpl.h"
#include "../../commons/Utils.h"
#include <algorithm>

Chromosome MutationHeuristicSwapImpl::execute(const Chromosome &chromosome, const Instance &instance, int customer) {

//    if(customer == -1) {
//        for (const auto &route: chromosome.getRoutes()) {
//            if (route.getBatteryViolations() > 0) {
//                customer = instance.getRandomCustomerFromRoute(route.getNodes());
//                break;
//            }
//        }
//    }

    int randomCustomer = customer == -1? instance.getRandomCustomer() : customer;
    int randomGenePosition = chromosome.getCustomerGenePosition(randomCustomer, instance);
    int randomGene = chromosome.getGene(randomGenePosition);

    vector<int> route =  chromosome.getRouteFromCustomer(randomGene);
    set<int> routeGeneSet(route.begin(), route.end());

    double closestDist = -1;
    int anotherIdxGene = 0;

    for(int i = 0 ; i < chromosome.getNumberOfGenes(); ++i) {
        int thisGene = chromosome.getGene(i);
        if(thisGene == randomGene) continue;
        if(!instance.isCustomer(thisGene)) continue;

        if(routeGeneSet.find(thisGene) == routeGeneSet.end()) {
            if(0 > closestDist || closestDist > instance.nodeDist(thisGene, randomGene)) {
                closestDist = instance.nodeDist(thisGene, randomGene);
                anotherIdxGene = i;
            }
        }
    }

    Chromosome newChromosome = chromosome;

    int auxGene = newChromosome.getGene(randomGenePosition);
    newChromosome.setGene(randomGenePosition, newChromosome.getGene(anotherIdxGene), instance);
    newChromosome.setGene(anotherIdxGene, auxGene, instance);

    return newChromosome;
}

MutationHeuristicSwapImpl::MutationHeuristicSwapImpl() = default;

