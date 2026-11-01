#include "game/defense.h"

Defense::Defense(){
    position = 0.0f;
}

int Defense::getHealth(){
    return health;
}

void Defense::damage(int amount){
    if(amount > 0){
        health -= amount;
    }
    if(health < 0){
        health = 0;
    }
}

float Defense::getPosition(){
    return position;
}

void Defense::setPosition(float position){
    this->position = position;
}
