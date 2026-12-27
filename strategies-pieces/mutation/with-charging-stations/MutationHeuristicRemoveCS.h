//
// Created by italo-fernandes on 3/6/24.
//

#ifndef MASTERDEGREE_MUTATIONHEURISTICREMOVECS_H
#define MASTERDEGREE_MUTATIONHEURISTICREMOVECS_H


#include "../AbstractMutation.h"

class MutationHeuristicRemoveCS : public AbstractMutation {
public:
    Chromosome execute(const Chromosome &chromosome, const Instance &instance, int customer = -1) override;
    MutationHeuristicRemoveCS();
};


#endif //MASTERDEGREE_MUTATIONHEURISTICREMOVECS_H
