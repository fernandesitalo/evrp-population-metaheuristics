//
// Created by Italo Goncalves on 30/05/23.
//

#include "MinQueue.h"

MinQueue::MinQueue() {
    data = deque<pair<pair<double,int>,int>>();
}

pair<double,int> MinQueue::min() {
    return data[0].first;
}

void MinQueue::push(pair<double,int> element) {
    int k = 1;
    while(!this->data.empty() && element <= this->data.back().first) {
        k += this->data.back().second;
        this->data.pop_back();
    }
    this->data.emplace_back(element, k);
}

pair<double,int> MinQueue::pop() {
    if(this->data[0].second == 1) {
        this->data.pop_front();
    } else {
        this->data[0].second -= 1;
    }
    // adjust it later...
    return pair<double,int>(0,0);
}
