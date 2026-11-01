#include "game/projectile.h"

Projectile::Projectile(float startPosition,float velocity,int damage,bool height){
    position = startPosition;
    this->velocity = velocity;
    this->damage = damage;
    this->height = height;
}

void Projectile::update(float time){
    if(active){
        position += velocity * time;
    }
}

void Projectile::deactivate(){
    active = false;
}

float Projectile::getPosition(){
    return position;
}

float Projectile::getVelocity(){
    return velocity;
}

int Projectile::getDamage(){
    return damage;
}

bool Projectile::getHeight(){
    return height;
}

bool Projectile::isActive(){
    return active;
}