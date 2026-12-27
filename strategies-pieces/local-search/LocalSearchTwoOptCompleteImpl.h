//
// Created by italo-fernandes on 1/20/24.
//

#ifndef MASTERDEGREE_LOCALSEARCHTWOOPTCOMPLETEIMPL_H
#define MASTERDEGREE_LOCALSEARCHTWOOPTCOMPLETEIMPL_H


#include "AbstractLocalSearch.h"

class LocalSearchTwoOptCompleteImpl : public AbstractLocalSearch {
public:
    void execute(Chromosome &chromosome, const Instance &instance) override;
    LocalSearchTwoOptCompleteImpl();
};


#endif //MASTERDEGREE_LOCALSEARCHTWOOPTCOMPLETEIMPL_H
