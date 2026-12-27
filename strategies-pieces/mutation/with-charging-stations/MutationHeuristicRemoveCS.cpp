//
// Created by italo-fernandes on 3/6/24.
//

#include "MutationHeuristicRemoveCS.h"
#include "../../../commons/Utils.h"

MutationHeuristicRemoveCS::MutationHeuristicRemoveCS() = default;

Chromosome MutationHeuristicRemoveCS::execute(const Chromosome &chromosome, const Instance &instance, int custumer) {
    Chromosome newChromosome = chromosome;

//    if(Utils::generateRandomNumber(0,100) > 50) {
//        newChromosome.addCsInARandomRoute(instance);
//    }
//    if(Utils::generateRandomNumber(0,100)  > 50) {
        newChromosome.removeCsInARandomRoute(instance);
//    }

    newChromosome.validate(instance);
    newChromosome.setOrigin(ChromosomeOrigin::MutationAddAndOrRemoveCS);

    return newChromosome;
}
