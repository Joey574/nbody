#include "quadtree/quadtree.hpp"

void quadtree::Insert(const data& d) {
    switch (type_) {
        case Type::BH:
            return InsertBh(d);
        case Type::FMM:
            return;
    }
}

void quadtree::Acc(data& d) const {
    switch (type_) {
        case Type::BH:
            return AccBh(d);
        case Type::FMM:
            return;
    }
}
