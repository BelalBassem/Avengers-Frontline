#pragma once
class Collectible {
    public:
    Collectible(float position);
    float getPosition();
    int getValue();

    private:
    float position;
    int value;
};
