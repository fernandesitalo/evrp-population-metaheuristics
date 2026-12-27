//
// Created by italo-fernandes on 1/20/24.
//

#ifndef MASTERDEGREE_MAKEFEASIBLEPROPOSEDMETHODIMPL_H
#define MASTERDEGREE_MAKEFEASIBLEPROPOSEDMETHODIMPL_H


#include "../../commons/Chromosome.h"
#include "AbstractMakeFeasible.h"

class MakeFeasibleProposedMethodImpl : public AbstractMakeFeasible {
public:
    void execute(Chromosome &chromosome, const Instance &instance) override;
    MakeFeasibleProposedMethodImpl();
};


#endif //MASTERDEGREE_MAKEFEASIBLEPROPOSEDMETHODIMPL_H
