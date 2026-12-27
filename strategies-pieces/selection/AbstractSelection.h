//
// Created by italo-fernandes on 1/20/24.
//

#ifndef MASTERDEGREE_ABSTRACTSELECTION_H
#define MASTERDEGREE_ABSTRACTSELECTION_H


#include "../../commons/Chromosome.h"

class AbstractSelection {

public:
    virtual void execute(vector<Chromosome> &population, const vector<Chromosome> &bestGlobals, const Instance &instance, const int &popSize) = 0;
};

#endif //MASTERDEGREE_ABSTRACTSELECTION_H
