//
// Created by italo-fernandes on 1/20/24.
//

#ifndef MASTERDEGREE_ABSTRACTMUTATION_H
#define MASTERDEGREE_ABSTRACTMUTATION_H

#include "../../commons/Chromosome.h"

class AbstractMutation {

public:
    virtual Chromosome execute(const Chromosome &chromosome, const Instance &instance, int customer = -1) = 0;
};

#endif //MASTERDEGREE_ABSTRACTMUTATION_H
