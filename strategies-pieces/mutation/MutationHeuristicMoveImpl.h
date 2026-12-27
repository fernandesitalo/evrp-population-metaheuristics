//
// Created by italo-fernandes on 2/28/24.
//

#ifndef MASTERDEGREE_MUTATIONHEURISTICMOVEIMPL_H
#define MASTERDEGREE_MUTATIONHEURISTICMOVEIMPL_H


#include "AbstractMutation.h"

class MutationHeuristicMoveImpl : public AbstractMutation {
public:
    Chromosome execute(const Chromosome &chromosome, const Instance &instance, int customer = -1) override;
    MutationHeuristicMoveImpl();
};


#endif //MASTERDEGREE_MUTATIONHEURISTICMOVEIMPL_H
