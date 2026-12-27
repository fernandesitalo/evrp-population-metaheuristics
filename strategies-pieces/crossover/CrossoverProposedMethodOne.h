//
// Created by italo-fernandes on 1/20/24.
//

#ifndef MASTERDEGREE_CROSSOVERPROPOSEDMETHODONE_H
#define MASTERDEGREE_CROSSOVERPROPOSEDMETHODONE_H


#include "AbstractCrossover.h"

class CrossoverProposedMethodOne : public AbstractCrossover {
public:
    vector<Chromosome> execute(const Chromosome &chromosomeA, const Chromosome &chromosomeB, const Instance &instance) const override;
    CrossoverProposedMethodOne();
};


#endif //MASTERDEGREE_CROSSOVERPROPOSEDMETHODONE_H
