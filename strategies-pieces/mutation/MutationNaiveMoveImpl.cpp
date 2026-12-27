//
// Created by italo-fernandes on 7/8/24.
//

#include "MutationNaiveMoveImpl.h"

Chromosome MutationNaiveMoveImpl::execute(const Chromosome &chromosome, const Instance &instance, int customer) {
    if(chromosome.getNumberOfRoutes() == 1) {
        return chromosome;
    }

    // Select a random customer and get his gene position
    int randomCustomer1 = customer == -1? instance.getRandomCustomer() : customer;
    int randomCustomer2 = customer == -1? instance.getRandomCustomer() : customer;
    int randomGenePosition1 = chromosome.getCustomerGenePosition(randomCustomer1, instance);
    int randomGenePosition2 = chromosome.getCustomerGenePosition(randomCustomer2, instance);


    Chromosome newChromosome = chromosome;
    newChromosome.moveNodeFromTo(randomGenePosition1, randomGenePosition2, instance);

    return newChromosome;
}

MutationNaiveMoveImpl::MutationNaiveMoveImpl() = default;
