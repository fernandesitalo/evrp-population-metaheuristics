//
// Created by italo-fernandes on 2/29/24.
//

#ifndef MASTERDEGREE_ORDERINGBYANGLEBYRANDOMCLIENTANDOPTIMALSPLIT_H
#define MASTERDEGREE_ORDERINGBYANGLEBYRANDOMCLIENTANDOPTIMALSPLIT_H


#include "AbstractClustering.h"

class OrderingByAngleByRandomClientAndOptimalSplit : public AbstractClustering {
public:
    Chromosome execute(const Instance &instance) override;
    OrderingByAngleByRandomClientAndOptimalSplit();
};

#endif //MASTERDEGREE_ORDERINGBYANGLEBYRANDOMCLIENTANDOPTIMALSPLIT_H
