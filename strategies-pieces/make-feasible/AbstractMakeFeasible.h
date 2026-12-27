//
// Created by italo-fernandes on 1/20/24.
//

#ifndef MASTERDEGREE_ABSTRACTMAKEFEASIBLE_H
#define MASTERDEGREE_ABSTRACTMAKEFEASIBLE_H

class AbstractMakeFeasible {
public:
    virtual void execute(Chromosome &chromosome, const Instance &instance) = 0;
};


#endif //MASTERDEGREE_ABSTRACTMAKEFEASIBLE_H
