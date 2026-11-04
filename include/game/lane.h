#pragma once
#include <vector>
#include "melee.h"
#include "range.h"
#include "defense.h"
#include "enemyUpper.h"
#include "enemyLower.h"
#include "enemyMelee.h"
#include "projectile.h"
#include "collectible.h"
class Lane{
    public:
    Lane(int index = 0);
    void addMelee(Melee melee);
    void addRange(Range range);
    void addDefense(Defense defense);
    void addEnemyUpper(::enemyUpper enemy);
    void addEnemyLower(::enemyLower enemy);
    void addEnemyMelee(::enemyMelee enemy);
    void addProjectile(Projectile projectile);
    void addCollectible(Collectible collectible);
    void jumpPlayers();
    void duckPlayers();
    int update(float time);
    int getEnemyCount();
    bool enemyWin();
    std::vector<Melee> melee;
    std::vector<Defense> defense;
    std::vector<Range> range;
    std::vector<::enemyUpper> enemyUpper;
    std::vector<::enemyLower> enemyLower;
    std::vector<::enemyMelee> enemyMelee;
    std::vector<Projectile> projectiles;
    std::vector<Collectible> collectibles;

    private:
    int index;
    bool breached = false;
    double timer = 0;
    double postureEnd = 0;
    double nextEnemyShotTime = 0;
    int nextUpperShooter = 0;
    int nextLowerShooter = 0;
    bool nextEnemyShotHigh = true;
    void moveCharacters(float time);
    void handleMelee(bool alliedAttack,bool enemyAttack);
    void shootProjectiles(bool alliedAttack,bool enemyAttack);
    void handleProjectiles(float time);
    void removeDefeated();
    int collectRewards();
    float stopPlayer(float oldPosition,float newPosition,float enemyPosition,float distance);
    float stopEnemy(float oldPosition,float newPosition,float playerPosition,float distance);
    float shotDistance(float oldPosition,float newPosition,float targetPosition,float radius);
};
