//
// Created by italo-fernandes on 7/8/24.
//

#ifndef MASTERDEGREE_MUTATIONNAIVESWAPIMPL_H
#define MASTERDEGREE_MUTATIONNAIVESWAPIMPL_H

#include "AbstractMutation.h"

class MutationNaiveSwapImpl : public AbstractMutation {
public:
    Chromosome execute(const Chromosome &chromosome, const Instance &instance, int customer = -1) override;

    MutationNaiveSwapImpl();
};


#endif //MASTERDEGREE_MUTATIONNAIVESWAPIMPL_H
