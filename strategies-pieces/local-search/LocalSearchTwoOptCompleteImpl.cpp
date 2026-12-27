//
// Created by italo-fernandes on 1/20/24.
//

#include <iostream>
#include <cassert>
#include "LocalSearchTwoOptCompleteImpl.h"
#include "../../commons/EvaluationBudget.h"
#include "../../commons/Utils.h"
#include "../add-charging-stations/AddChargingStationsGreedyAndEvaluate.h"

void LocalSearchTwoOptCompleteImpl::execute(Chromosome &chromosome, const Instance &instance) {

    if(chromosome.getNumberOfRoutes() == 1) return;

    double fitnessBefore = chromosome.getFitnessAndViolations(instance);

    Chromosome bestChromosome = chromosome;

    for(int i = 0 ; i < chromosome.getNumberOfGenes() ; ++i) {
        for(int j = i+1; j < chromosome.getNumberOfGenes() ; ++j) {
            // 1. swap position i and position j
            // 2. evaluate
            // 3. save the better

            if (EvaluationBudget::exhausted()) {
                chromosome = bestChromosome;
                chromosome.setOrigin(ChromosomeOrigin::LocalSearchTwoOpt);
                return;
            }

            // it will reset fitness
            Chromosome newChromosome = chromosome;
            newChromosome.swapGenes(i , j , instance);

            AddChargingStationsGreedyAndEvaluate addChargingStationsGreedyAndEvaluate;
            addChargingStationsGreedyAndEvaluate.execute(newChromosome, instance);

            if(bestChromosome.getFitnessAndViolations(instance) > newChromosome.getFitnessAndViolations(instance)) {
                // 4. substitute the current chromosome for the best choice
                bestChromosome = newChromosome;
            }
        }
    }

    chromosome = bestChromosome;

    double fitnessAfter = chromosome.getFitnessAndViolations(instance);

    assert(fitnessBefore >= fitnessAfter);

//    cout << "%% " << fitnessBefore << " " << fitnessAfter << "\n";
    if(!Utils::areSame(fitnessAfter, fitnessBefore) && fitnessBefore < fitnessAfter) {
        throw std::domain_error("error XXX");
    }
    chromosome.setOrigin(ChromosomeOrigin::LocalSearchTwoOpt);
}

LocalSearchTwoOptCompleteImpl::LocalSearchTwoOptCompleteImpl() = default;