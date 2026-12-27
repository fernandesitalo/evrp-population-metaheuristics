//
// Created by italo-fernandes on 1/20/24.
//

#ifndef MASTERDEGREE_ABSTRACTBALANCING_H
#define MASTERDEGREE_ABSTRACTBALANCING_H

#include "../../commons/Chromosome.h"

class AbstractBalancing {

public:
    virtual void execute(vector<vector<int>> &cluster, const Instance &instance) = 0;
};


#endif //MASTERDEGREE_ABSTRACTBALANCING_H
