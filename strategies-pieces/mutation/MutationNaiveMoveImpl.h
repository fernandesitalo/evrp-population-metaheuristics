//
// Created by italo-fernandes on 7/8/24.
//

#ifndef MASTERDEGREE_MUTATIONNAIVEMOVEIMPL_H
#define MASTERDEGREE_MUTATIONNAIVEMOVEIMPL_H


#include "AbstractMutation.h"

class MutationNaiveMoveImpl : public AbstractMutation {
public:
    Chromosome execute(const Chromosome &chromosome, const Instance &instance, int customer = -1) override;
    MutationNaiveMoveImpl();
};



#endif //MASTERDEGREE_MUTATIONNAIVEMOVEIMPL_H
