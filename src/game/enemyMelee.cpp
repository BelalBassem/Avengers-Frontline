#include "game/enemyMelee.h"

enemyMelee::enemyMelee(){
    position = 0.0f;
}

int enemyMelee::getHealth(){
    return health;
}

int enemyMelee::getDamage(){
    return dph;
}

void enemyMelee::damage(int amount){
    if(amount > 0){
        health -= amount;
    }
    if(health < 0){
        health = 0;
    }
}

float enemyMelee::getPosition(){
    return position;
}

void enemyMelee::setPosition(float position){
    this->position = position;
}

void enemyMelee::setBlocked(bool blocked){
    this->blocked = blocked;
}

bool enemyMelee::getBlocked(){
    return blocked;
}