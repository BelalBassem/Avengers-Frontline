#include "game/enemyUpper.h"

enemyUpper::enemyUpper(){
    position = 0.0f;
}

int enemyUpper::getHealth(){
    return health;
}

int enemyUpper::getDamage(){
    return dph;
}

void enemyUpper::damage(int amount){
    if(amount > 0){
        health -= amount;
    }
    if(health < 0){
        health = 0;
    }
}

float enemyUpper::getPosition(){
    return position;
}

void enemyUpper::setPosition(float position){
    this->position = position;
}

void enemyUpper::setBlocked(bool blocked){
    this->blocked = blocked;
}

bool enemyUpper::getBlocked(){
    return blocked;
}