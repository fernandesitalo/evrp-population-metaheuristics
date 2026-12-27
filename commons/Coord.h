//
// Created by italo-fernandes on 11/22/23.
//

#ifndef MASTERDEGREE_COORD_H
#define MASTERDEGREE_COORD_H

#include <cmath>

class Coord {
private:
    const double x;
    const double y;

public:
    Coord(double x, double y) : x(x), y(y) {}
    double dist(Coord other) const {
        return hypot(other.getX() - this->x, other.getY() - this->y);
    }
    double getX() const{ return x;}
    double getY() const{ return y;}

    Coord add(Coord coord) const {
        return {this->x + coord.x, this->y + coord.y};
    }

    Coord div(double d) const {
        return {this->x/d, this->y/d};
    }
};

#endif //MASTERDEGREE_COORD_H
