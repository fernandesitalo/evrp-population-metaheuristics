//
// Created by italo-fernandes on 2/28/24.
//

#ifndef MASTERDEGREE_SELECTIONELITISMIMPL_H
#define MASTERDEGREE_SELECTIONELITISMIMPL_H


#include "AbstractSelection.h"

class SelectionElitismImpl : public AbstractSelection {
public:
    void execute(vector<Chromosome> &population, const vector<Chromosome> &bestGlobals, const Instance &instance, const int &popSize) override;
    SelectionElitismImpl();
};


#endif //MASTERDEGREE_SELECTIONELITISMIMPL_H
