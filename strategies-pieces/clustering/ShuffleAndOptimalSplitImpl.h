//
// Created by italo-fernandes on 2/28/24.
//

#ifndef MASTERDEGREE_SHUFFLEANDOPTIMALSPLITIMPL_H
#define MASTERDEGREE_SHUFFLEANDOPTIMALSPLITIMPL_H

#include "AbstractClustering.h"

class ShuffleAndOptimalSplitImpl : public AbstractClustering {
public:
    Chromosome execute(const Instance &instance) override;
    ShuffleAndOptimalSplitImpl();
};


#endif //MASTERDEGREE_SHUFFLEANDOPTIMALSPLITIMPL_H
