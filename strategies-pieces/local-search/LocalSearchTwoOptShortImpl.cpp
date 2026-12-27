//
// Created by italo-fernandes on 3/8/24.
//

#include <stdexcept>
#include <cassert>
#include "LocalSearchTwoOptShortImpl.h"
#include "../../commons/EvaluationBudget.h"
#include "../../commons/Utils.h"
#include "../add-charging-stations/AddChargingStationsGreedyAndEvaluate.h"

LocalSearchTwoOptShortImpl::LocalSearchTwoOptShortImpl() = default;

void LocalSearchTwoOptShortImpl::execute(Chromosome &chromosome, const Instance &instance) {

    if(chromosome.getNumberOfRoutes() == 1) return;

    Chromosome bestChromosome = chromosome;

    double fitnessBefore = chromosome.getFitnessAndViolations(instance);

    int r1 = Utils::generateRandomNumber(0, chromosome.getNumberOfRoutes() - 1);
    int r2 = (r1 + Utils::generateRandomNumber(0, chromosome.getNumberOfRoutes() - 2)) % chromosome.getNumberOfRoutes();

    int offset1 = 0;
    int offset2 = 0;

    int routeIdx = 0;
    while(r1 > routeIdx) offset1 += chromosome.getRoutes()[routeIdx].size(), routeIdx++;
    routeIdx = 0;
    while(r2 > routeIdx) offset2 += chromosome.getRoutes()[routeIdx].size(), routeIdx++;


    for(int i = 0 ; i < chromosome.getRoutes()[r1].size() ; ++i) {
        for(int j = 0; j < chromosome.getRoutes()[r2].size() ; ++j) {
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
            newChromosome.swapGenes(i + offset1, j + offset2, instance);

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
