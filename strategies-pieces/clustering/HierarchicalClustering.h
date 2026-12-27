//
// Created by italo-fernandes on 3/1/24.
//

#ifndef MASTERDEGREE_HIERARCHICALCLUSTERING_H
#define MASTERDEGREE_HIERARCHICALCLUSTERING_H


#include "AbstractClustering.h"

class HierarchicalClustering : public AbstractClustering {
private:
    void joinClusters(vector<tuple<int, int, double, vector<int>>> &clusters, int a, int b);

public:
    Chromosome execute(const Instance &instance) override;

    HierarchicalClustering();


};


#endif //MASTERDEGREE_HIERARCHICALCLUSTERING_H
