//
// Created by italo-fernandes on 3/8/24.
//

#ifndef MASTERDEGREE_LOCALSEARCHTWOOPTSHORTIMPL_H
#define MASTERDEGREE_LOCALSEARCHTWOOPTSHORTIMPL_H


#include "AbstractLocalSearch.h"

class LocalSearchTwoOptShortImpl : public AbstractLocalSearch {
public:
    void execute(Chromosome &chromosome, const Instance &instance) override;
    LocalSearchTwoOptShortImpl();
};


#endif //MASTERDEGREE_LOCALSEARCHTWOOPTSHORTIMPL_H
