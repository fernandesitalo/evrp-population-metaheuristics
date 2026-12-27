//
// Created by italo-fernandes on 1/20/24.
//

#include "SelectionProposedMethodImpl.h"
#include "../../commons/Utils.h"
#include <algorithm>
#include <algorithm>
#include <iostream>
#include <cassert>

void SelectionProposedMethodImpl::execute(vector<Chromosome> &population, const vector<Chromosome> &bestGlobals, const Instance &instance, const int &popSize) {
    // I DON'T CARE ABOUT REPEATING INDIVIDUALS
    vector<long double> accProbabilities;
    vector<long double> allFitness;
    vector<long double> normalizedProbabilities;
    Chromosome best = population[0];
    Chromosome worst = population[0];
    double totalSumAllFitness = 0;
    for(auto &chromosome: population) {
        allFitness.push_back(chromosome.getFitnessAndViolations(instance));

        if(best.getFitnessAndViolations(instance) > chromosome.getFitnessAndViolations(instance)) {
            best = chromosome;
        }
        if(worst.getFitnessAndViolations(instance) < chromosome.getFitnessAndViolations(instance)) {
            worst = chromosome;
        }

        totalSumAllFitness += chromosome.getFitnessAndViolations(instance);
    }

    for(auto fitness: allFitness) {
        long double probability = 1.0 - fitness / totalSumAllFitness;
        normalizedProbabilities.push_back(probability);
    }

    for(auto np: normalizedProbabilities) {
        long double last = accProbabilities.empty()? 0 : accProbabilities.back();
        accProbabilities.push_back(last + np);
    }



    vector<Chromosome> newPopulation;
    newPopulation.push_back(best);

    for(const auto& otherBest: bestGlobals) {
        newPopulation.push_back(otherBest);
    }

    while(popSize > newPopulation.size()) {
        long double randomNumber = Utils::generateRandomNumberReal(0.0L, accProbabilities.back());
        auto it = upper_bound(accProbabilities.begin(), accProbabilities.end(), randomNumber);
        int idx = min(int(it - accProbabilities.begin()), (int) population.size() - 1);
        newPopulation.push_back(population[idx]);
    }

    population = newPopulation;
}

SelectionProposedMethodImpl::SelectionProposedMethodImpl() = default;
