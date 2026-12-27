//
// Created by italo-fernandes on 1/20/24.
//

#ifndef MASTERDEGREE_ABSTRACTCLUSTERING_H
#define MASTERDEGREE_ABSTRACTCLUSTERING_H

#include "../../commons/Chromosome.h"

class AbstractClustering {

public:
    virtual Chromosome execute(const Instance &instance) = 0;
};

#endif //MASTERDEGREE_ABSTRACTCLUSTERING_H
