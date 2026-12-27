//
// Created by italo-fernandes on 7/8/24.
//

#include "MutationNaiveSwapImpl.h"
#include "../../commons/Utils.h"
#include <algorithm>

Chromosome MutationNaiveSwapImpl::execute(const Chromosome &chromosome, const Instance &instance, int customer) {
    int randomCustomer1 = customer == -1? instance.getRandomCustomer() : customer;
    int randomCustomer2 = customer == -1? instance.getRandomCustomer() : customer;

    int randomGenePosition1 = chromosome.getCustomerGenePosition(randomCustomer1, instance);
    int randomGenePosition2 = chromosome.getCustomerGenePosition(randomCustomer2, instance);

    Chromosome newChromosome = chromosome;

    int auxGene = newChromosome.getGene(randomGenePosition1);
    newChromosome.setGene(randomGenePosition1, newChromosome.getGene(randomGenePosition2), instance);
    newChromosome.setGene(randomGenePosition2, auxGene, instance);

    return newChromosome;
}

MutationNaiveSwapImpl::MutationNaiveSwapImpl() = default;

