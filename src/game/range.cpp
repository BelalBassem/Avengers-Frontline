#include "game/range.h"

Range::Range(){
    position = 0.0f;
}

int Range::getHealth(){
    return health;
}

int Range::getDamage(){
    return dph;
}

void Range::damage(int amount){
    if(amount > 0){
        health -= amount;
    }
    if(health < 0){
        health = 0;
    }
}

float Range::getPosition(){
    return position;
}

void Range::setPosition(float position){
    this->position = position;
}

void Range::setBlocked(bool blocked){
    this->blocked = blocked;
}

bool Range::getBlocked(){
    return blocked;
}

void Range::jump(){
    jumping = true;
    ducking = false;
}

void Range::duck(){
    ducking = true;
    jumping = false;
}

void Range::resetPosture(){
    jumping = false;
    ducking = false;
}

bool Range::getJumping(){
    return jumping;
}

bool Range::getDucking(){
    return ducking;
}