#pragma once
class enemyMelee{
    public:
    enemyMelee();
    int getHealth();
    int getDamage();
    void damage(int amount);
    float getPosition();
    void setPosition(float position);
    void setBlocked(bool blocked);
    bool getBlocked();

    private:
    int health = 7;
    int dph = 2;
    float position;
    bool blocked = false;
};
