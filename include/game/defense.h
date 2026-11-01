#pragma once
class Defense{
    public:
    Defense();
    int getHealth();
    void damage(int amount);
    float getPosition();
    void setPosition(float position);

    private:
    int health = 7;
    float position;
};
