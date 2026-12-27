//
// Created by italo-fernandes on 3/8/24.
//

#include "MutationHeuristicAddCS.h"

MutationHeuristicAddCS::MutationHeuristicAddCS() = default;

Chromosome MutationHeuristicAddCS::execute(const Chromosome &chromosome, const Instance &instance, int customer) {
    Chromosome newChromosome = chromosome;

//    if(Utils::generateRandomNumber(0,100) > 50) {
        newChromosome.addCsInARandomRoute(instance);
//    }
//    if(Utils::generateRandomNumber(0,100)  > 50) {
//    newChromosome.removeCsInARandomRoute(instance);
//    }

    newChromosome.validate(instance);
    newChromosome.setOrigin(ChromosomeOrigin::MutationAddAndOrRemoveCS);

    return newChromosome;
}
