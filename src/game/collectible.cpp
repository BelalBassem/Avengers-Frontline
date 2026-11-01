#include "game/collectible.h"

Collectible::Collectible(float position){
    this->position = position;
    value = 10;
}

float Collectible::getPosition(){
    return position;
}

int Collectible::getValue(){
    return value;
}
