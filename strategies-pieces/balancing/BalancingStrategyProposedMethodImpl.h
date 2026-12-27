//
// Created by italo-fernandes on 1/20/24.
//

#ifndef MASTERDEGREE_BALANCINGSTRATEGYPROPOSEDMETHODIMPL_H
#define MASTERDEGREE_BALANCINGSTRATEGYPROPOSEDMETHODIMPL_H


#include "AbstractBalancing.h"

class BalancingStrategyProposedMethodImpl: public AbstractBalancing {
public:
    void execute(vector<vector<int>> &clusters, const Instance &instance) override;
    BalancingStrategyProposedMethodImpl();
};


#endif //MASTERDEGREE_BALANCINGSTRATEGYPROPOSEDMETHODIMPL_H
