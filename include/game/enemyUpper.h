#pragma once
class enemyUpper{
    public:
    enemyUpper();
    int getHealth();
    int getDamage();
    void damage(int amount);
    float getPosition();
    void setPosition(float position);
    void setBlocked(bool blocked);
    bool getBlocked();

    private:
    int health = 5;
    int dph = 1;
    float position;
    bool blocked = false;
};
