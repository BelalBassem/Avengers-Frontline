#pragma once
class Projectile {
public:
    Projectile(float startPosition,float velocity,int damage,bool height);
    float getPosition();
    float getVelocity();
    int getDamage();
    bool getHeight();
    bool isActive();
    void update(float time);
    void deactivate();
private:
    float position;
    float velocity;
    int damage;
    bool height;
    bool active = true;
};
