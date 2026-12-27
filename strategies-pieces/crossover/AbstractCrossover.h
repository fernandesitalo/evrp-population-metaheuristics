//
// Created by italo-fernandes on 1/20/24.
//

#ifndef MASTERDEGREE_ABSTRACTCROSSOVER_H
#define MASTERDEGREE_ABSTRACTCROSSOVER_H

#include "../../commons/Chromosome.h"

class AbstractCrossover {

public:
    virtual vector<Chromosome> execute(const Chromosome &chromosomeA, const Chromosome &chromosomeB, const Instance &instance) const = 0;
};


#endif //MASTERDEGREE_ABSTRACTCROSSOVER_H
