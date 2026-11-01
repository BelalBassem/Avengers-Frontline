#pragma once
class Melee{
    public:
    Melee();
    int getHealth();
    int getDamage();
    void damage(int amount);
    float getPosition();
    void setPosition(float position);
    void setBlocked(bool blocked);
    bool getBlocked();
    void jump();
    void duck();
    void resetPosture();
    bool getJumping();
    bool getDucking();

    private:
    int health = 5;
    int dph = 1;
    float position;
    bool blocked = false;
    bool jumping = false;
    bool ducking = false;
};
