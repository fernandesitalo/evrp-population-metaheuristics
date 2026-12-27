//
// Created by italo-fernandes on 2/28/24.
//

#include "MutationHeuristicMoveImpl.h"
#include<algorithm>

Chromosome MutationHeuristicMoveImpl::execute(const Chromosome &chromosome, const Instance &instance, int customer) {
    if(chromosome.getNumberOfRoutes() == 1) {
        return chromosome;
    }

//    if(customer == -1) {
//        for (const auto &route: chromosome.getRoutes()) {
//            if (route.getCapacityViolations() > 0) {
//                customer = instance.getRandomCustomerFromRoute(route.getNodes());
//                break;
//            }
//        }
//    }

    // Select a random customer and get his gene position
    int randomCustomer = customer == -1? instance.getRandomCustomer() : customer;
    int randomGenePosition = chromosome.getCustomerGenePosition(randomCustomer, instance);

    Chromosome newChromosome = chromosome;

    // To save infos related to the closest customer from the random customer
    double closestDist = 0;
    int closestCustomer = -1;

    // find the closest customer from the random customer
    for(const auto& route: chromosome.getGenes()) {

        if(route.contains(randomCustomer)){
            int closestCustomerThisRoute = instance.getClosestCustomerFromRoute(randomCustomer, route.getNodes());
            if(closestCustomerThisRoute == -1) {
                continue;
            }
            double thisDist = instance.nodeDist(closestCustomerThisRoute, randomCustomer);
            if(closestCustomer == -1 || closestDist > thisDist) {
                closestDist = thisDist;
                closestCustomer = closestCustomerThisRoute;
            }
        }
    }

    // to avoid any segmentation problems
    if(closestCustomer == -1) {
        return newChromosome;
    }
    // move gene from the random position with the closestCustomerGenePosition
    int closestCustomerGenePosition = newChromosome.getCustomerGenePosition(closestCustomer, instance);
    newChromosome.moveNodeFromTo(randomGenePosition, closestCustomerGenePosition, instance);
    return newChromosome;
}

MutationHeuristicMoveImpl::MutationHeuristicMoveImpl() = default;
