//
// Created by Italo Goncalves on 30/05/23.
//

#ifndef MASTERDEGREE_MINQUEUE_H
#define MASTERDEGREE_MINQUEUE_H


#include <deque>
#include <utility>
using namespace std;

class MinQueue {
    deque<pair<pair<double,int>,int>> data;

public:
    MinQueue();
    void push(pair<double,int> element);
    pair<double,int> min();
    pair<double,int> pop();
};


#endif //MASTERDEGREE_MINQUEUE_H
