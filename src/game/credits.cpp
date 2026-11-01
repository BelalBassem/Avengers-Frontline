#include "game/credits.h"

Credits::Credits(int startingValue){
    money = startingValue;
}

void Credits::addMoney(int value){
    if(value > 0){
        money += value;
    }
}

int Credits::getMoney(){
    return money;
}

bool Credits::spendMoney(int value){
    if(value >= 0 && value <= money){
        money -= value;
        return true;
    }
    return false;
}
