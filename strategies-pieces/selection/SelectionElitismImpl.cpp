//
// Created by italo-fernandes on 2/28/24.
//

#include "SelectionElitismImpl.h"
#include<algorithm>
#include<iostream>

void SelectionElitismImpl::execute(vector<Chromosome> &population, const vector<Chromosome> &bestGlobals, const Instance &instance, const int &popSize) {

    std::sort(population.begin(),population.end(), [&instance](Chromosome &a,Chromosome &b)
    { return a.getFitnessAndViolations(instance) < b.getFitnessAndViolations(instance) ; });

    while(population.size() > popSize) {
        population.pop_back();
    }
}

SelectionElitismImpl::SelectionElitismImpl() = default;
