//
// Created by italo-fernandes on 3/8/24.
//

#ifndef MASTERDEGREE_MUTATIONHEURISTICADDCS_H
#define MASTERDEGREE_MUTATIONHEURISTICADDCS_H


#include "../AbstractMutation.h"

class MutationHeuristicAddCS : public AbstractMutation {
public:
    Chromosome execute(const Chromosome &chromosome, const Instance &instance, int customer = -1) override;
    MutationHeuristicAddCS();
};


#endif //MASTERDEGREE_MUTATIONHEURISTICADDCS_H
