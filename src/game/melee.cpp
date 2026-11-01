#include "game/melee.h"

Melee::Melee(){
    position = 0.0f;
}

int Melee::getHealth(){
    return health;
}

int Melee::getDamage(){
    return dph;
}

void Melee::damage(int amount){
    if(amount > 0){
        health -= amount;
    }
    if(health < 0){
        health = 0;
    }    
}

float Melee::getPosition(){
    return position;
}

void Melee::setPosition(float position){
    this->position = position;
}

void Melee::setBlocked(bool blocked){
    this->blocked = blocked;
}

bool Melee::getBlocked(){
    return blocked;
}

void Melee::jump(){
    jumping = true;
    ducking = false;
}

void Melee::duck(){
    ducking = true;
    jumping = false;
}

void Melee::resetPosture(){
    jumping = false;
    ducking = false;
}

bool Melee::getJumping(){
    return jumping;
}

bool Melee::getDucking(){
    return ducking;
}