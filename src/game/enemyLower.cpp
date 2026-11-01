#include "game/enemyLower.h"

enemyLower::enemyLower(){
    position = 0.0f;
}

int enemyLower::getHealth(){
    return health;
}

int enemyLower::getDamage(){
    return dph;
}

void enemyLower::damage(int amount){
    if(amount > 0){
        health -= amount;
    }
    if(health < 0){
        health = 0;
    }
}

float enemyLower::getPosition(){
    return position;
}

void enemyLower::setPosition(float position){
    this->position = position;
}

void enemyLower::setBlocked(bool blocked){
    this->blocked = blocked;
}

bool enemyLower::getBlocked(){
    return blocked;
}