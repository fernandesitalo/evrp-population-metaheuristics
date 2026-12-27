//
// Created by italo-fernandes on 1/20/24.
//

#ifndef MASTERDEGREE_SELECTIONPROPOSEDMETHODIMPL_H
#define MASTERDEGREE_SELECTIONPROPOSEDMETHODIMPL_H


#include "AbstractSelection.h"

class SelectionProposedMethodImpl : public AbstractSelection {
public:
    void execute(vector<Chromosome> &population, const vector<Chromosome> &bestGlobals, const Instance &instance, const int &popSize) override;
    SelectionProposedMethodImpl();
};


#endif //MASTERDEGREE_SELECTIONPROPOSEDMETHODIMPL_H
