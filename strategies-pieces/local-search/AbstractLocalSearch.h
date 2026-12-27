//
// Created by italo-fernandes on 1/20/24.
//

#ifndef MASTERDEGREE_ABSTRACTLOCALSEARCH_H
#define MASTERDEGREE_ABSTRACTLOCALSEARCH_H

#include "../../commons/Chromosome.h"

class AbstractLocalSearch {

public:
    virtual void execute(Chromosome &chromosome, const Instance &instance) = 0;
};



#endif //MASTERDEGREE_ABSTRACTLOCALSEARCH_H
