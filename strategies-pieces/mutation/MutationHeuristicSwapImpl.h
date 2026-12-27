//
// Created by italo-fernandes on 1/20/24.
//

#ifndef MASTERDEGREE_MUTATIONHEURISTICSWAPIMPL_H
#define MASTERDEGREE_MUTATIONHEURISTICSWAPIMPL_H


#include "AbstractMutation.h"

class MutationHeuristicSwapImpl: public AbstractMutation {
public:
    Chromosome execute(const Chromosome &chromosome, const Instance &instance, int customer = -1) override;
    MutationHeuristicSwapImpl();
};


#endif //MASTERDEGREE_MUTATIONHEURISTICSWAPIMPL_H
