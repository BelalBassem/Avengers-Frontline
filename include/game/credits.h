#pragma once
class Credits{
    public:
    Credits(int startingValue);
    int getMoney();
    void addMoney(int value);
    bool spendMoney(int value);

    private:
    int money;
};
