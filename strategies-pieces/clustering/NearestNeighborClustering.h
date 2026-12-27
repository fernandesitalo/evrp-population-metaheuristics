//
// Created by italo-fernandes on 1/20/24.
//

#ifndef MASTERDEGREE_NEARESTNEIGHBORCLUSTERING_H
#define MASTERDEGREE_NEARESTNEIGHBORCLUSTERING_H


#include "AbstractClustering.h"
#include "../balancing/BalancingStrategyProposedMethodImpl.h"

class NearestNeighborClustering : public AbstractClustering {
private:
    BalancingStrategyProposedMethodImpl balancingStrategyProposedMethod;
public:
    Chromosome execute(const Instance &instance) override;
    NearestNeighborClustering();
};


#endif //MASTERDEGREE_NEARESTNEIGHBORCLUSTERING_H
