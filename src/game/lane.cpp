#include "game/lane.h"
#include <algorithm>
#include <cmath>

namespace {
constexpr double postureDuration = 1;
constexpr double enemyShotInterval = 4;
constexpr double laneShotStagger = 0.6;
constexpr float enemyProjectileSpeed = 150;
}

Lane::Lane(int index){
    this->index=index;
    nextEnemyShotTime=2+index*laneShotStagger;
}

void Lane::addMelee(Melee melee){
    this->melee.push_back(melee);
}

void Lane::addRange(Range range){
    this->range.push_back(range);
}

void Lane::addDefense(Defense defense){
    this->defense.push_back(defense);
}

void Lane::addEnemyUpper(::enemyUpper enemy){
    enemyUpper.push_back(enemy);
}

void Lane::addEnemyLower(::enemyLower enemy){
    enemyLower.push_back(enemy);
}

void Lane::addEnemyMelee(::enemyMelee enemy){
    enemyMelee.push_back(enemy);
}

void Lane::addProjectile(Projectile projectile){
    projectiles.push_back(projectile);
}

void Lane::addCollectible(Collectible collectible){
    collectibles.push_back(collectible);
}

void Lane::jumpPlayers(){
    for(int i = 0 ; i < melee.size() ; i++){
        melee[i].jump();
    }
    for(int i = 0 ; i < range.size() ; i++){
        range[i].jump();
    }
    postureEnd=timer+postureDuration;
}

void Lane::duckPlayers(){
    for(int i = 0 ; i < melee.size() ; i++){
        melee[i].duck();
    }
    for(int i = 0 ; i < range.size() ; i++){
        range[i].duck();
    }
    postureEnd=timer+postureDuration;
}

int Lane::getEnemyCount(){
    int count=0;
    for(int i = 0 ; i < enemyUpper.size() ; i++){
        if(enemyUpper[i].getHealth() > 0){
            count += 1;
        }
    }
    for(int i = 0 ; i < enemyLower.size() ; i++){
        if(enemyLower[i].getHealth() > 0){
            count += 1;
        }
    }
    for(int i = 0 ; i < enemyMelee.size() ; i++){
        if(enemyMelee[i].getHealth() > 0){
            count += 1;
        }
    }
    return count;
}

bool Lane::enemyWin(){
    for(int i = 0 ; i < enemyUpper.size() ; i++){
        if(enemyUpper[i].getHealth()>0 && enemyUpper[i].getPosition()<=0){
            breached=true;
        }
    }
    for(int i = 0 ; i < enemyLower.size() ; i++){
        if(enemyLower[i].getHealth()>0 && enemyLower[i].getPosition()<=0){
            breached=true;
        }
    }
    for(int i = 0 ; i < enemyMelee.size() ; i++){
        if(enemyMelee[i].getHealth()>0 && enemyMelee[i].getPosition()<=0){
            breached=true;
        }
    }
    return breached;
}

int Lane::update(float time){
    if(!std::isfinite(time) || time<=0 || enemyWin())return 0;
    int collected=0;
    while(time>0 && !enemyWin()){
        float step=std::min<float>(time,1.0/60);
        time-=step;
        double previous=timer;
        timer+=step;
        bool alliedAttack=previous==0 || int((timer+0.00001)/0.8)>int((previous+0.00001)/0.8);
        bool enemyAttack=previous==0 || int((timer+0.00001)/1.0)>int((previous+0.00001)/1.0);
        bool alliedRangedAttack=int((timer+0.00001)/1.6)>int((previous+0.00001)/1.6);
        bool enemyRangedAttack=timer+0.00001>=nextEnemyShotTime;
        if(enemyRangedAttack)nextEnemyShotTime+=enemyShotInterval;
        if(postureEnd>0 && timer+0.00001>=postureEnd){
            for(Melee& player:melee)player.resetPosture();
            for(Range& player:range)player.resetPosture();
            postureEnd=0;
        }
        moveCharacters(step);
        if(enemyWin())break;
        handleMelee(alliedAttack,enemyAttack);
        if(alliedRangedAttack || enemyRangedAttack)shootProjectiles(alliedRangedAttack,enemyRangedAttack);
        handleProjectiles(step);
        removeDefeated();
        collected+=collectRewards();
    }
    return collected;
}
float Lane::stopPlayer(float oldPosition,float newPosition,float enemyPosition,float distance){
    if(std::abs(enemyPosition-oldPosition)<=distance+0.001)return oldPosition;
    if(enemyPosition>oldPosition && enemyPosition-newPosition<distance){
        return std::max(oldPosition,enemyPosition-distance);
    }
    return newPosition;
}
float Lane::stopEnemy(float oldPosition,float newPosition,float playerPosition,float distance){
    if(std::abs(oldPosition-playerPosition)<=distance+0.001)return oldPosition;
    if(playerPosition<oldPosition && newPosition-playerPosition<distance){
        return std::min(oldPosition,playerPosition+distance);
    }
    return newPosition;
}
void Lane::moveCharacters(float time){
    for(Melee& unit:melee)unit.setBlocked(false);
    for(Range& unit:range)unit.setBlocked(false);
    for(::enemyUpper& unit:enemyUpper)unit.setBlocked(false);
    for(::enemyLower& unit:enemyLower)unit.setBlocked(false);
    for(::enemyMelee& unit:enemyMelee)unit.setBlocked(false);
    for(Melee& player:melee){
        if(player.getHealth()<=0)continue;
        float oldPosition=player.getPosition();
        float newPosition=std::min<float>(1000.0,oldPosition+45*time);
        for(::enemyUpper& enemy:enemyUpper){
            if(enemy.getHealth()>0)newPosition=stopPlayer(oldPosition,newPosition,enemy.getPosition(),36);
        }
        for(::enemyLower& enemy:enemyLower){
            if(enemy.getHealth()>0)newPosition=stopPlayer(oldPosition,newPosition,enemy.getPosition(),36);
        }
        for(::enemyMelee& enemy:enemyMelee){
            if(enemy.getHealth()>0)newPosition=stopPlayer(oldPosition,newPosition,enemy.getPosition(),36);
        }
        player.setPosition(newPosition);
    }
    for(Range& player:range){
        if(player.getHealth()<=0)continue;
        float oldPosition=player.getPosition();
        float newPosition=std::min<float>(1000.0,oldPosition+45*time);
        for(::enemyUpper& enemy:enemyUpper){
            if(enemy.getHealth()>0)newPosition=stopPlayer(oldPosition,newPosition,enemy.getPosition(),36);
        }
        for(::enemyLower& enemy:enemyLower){
            if(enemy.getHealth()>0)newPosition=stopPlayer(oldPosition,newPosition,enemy.getPosition(),36);
        }
        for(::enemyMelee& enemy:enemyMelee){
            if(enemy.getHealth()>0)newPosition=stopPlayer(oldPosition,newPosition,enemy.getPosition(),36);
        }
        player.setPosition(newPosition);
    }
    for(::enemyUpper& enemy:enemyUpper){
        if(enemy.getHealth()<=0)continue;
        float oldPosition=enemy.getPosition();
        float newPosition=std::max<float>(0.0,oldPosition-25*time);
        for(Melee& player:melee){
            if(player.getHealth()>0)newPosition=stopEnemy(oldPosition,newPosition,player.getPosition(),36);
        }
        for(Range& player:range){
            if(player.getHealth()>0)newPosition=stopEnemy(oldPosition,newPosition,player.getPosition(),36);
        }
        for(Defense& player:defense){
            if(player.getHealth()>0)newPosition=stopEnemy(oldPosition,newPosition,player.getPosition(),44);
        }
        enemy.setPosition(newPosition);
    }
    for(::enemyLower& enemy:enemyLower){
        if(enemy.getHealth()<=0)continue;
        float oldPosition=enemy.getPosition();
        float newPosition=std::max<float>(0.0,oldPosition-25*time);
        for(Melee& player:melee){
            if(player.getHealth()>0)newPosition=stopEnemy(oldPosition,newPosition,player.getPosition(),36);
        }
        for(Range& player:range){
            if(player.getHealth()>0)newPosition=stopEnemy(oldPosition,newPosition,player.getPosition(),36);
        }
        for(Defense& player:defense){
            if(player.getHealth()>0)newPosition=stopEnemy(oldPosition,newPosition,player.getPosition(),44);
        }
        enemy.setPosition(newPosition);
    }
    for(::enemyMelee& enemy:enemyMelee){
        if(enemy.getHealth()<=0)continue;
        float oldPosition=enemy.getPosition();
        float newPosition=std::max<float>(0.0,oldPosition-40*time);
        for(Melee& player:melee){
            if(player.getHealth()>0)newPosition=stopEnemy(oldPosition,newPosition,player.getPosition(),36);
        }
        for(Range& player:range){
            if(player.getHealth()>0)newPosition=stopEnemy(oldPosition,newPosition,player.getPosition(),36);
        }
        for(Defense& player:defense){
            if(player.getHealth()>0)newPosition=stopEnemy(oldPosition,newPosition,player.getPosition(),44);
        }
        enemy.setPosition(newPosition);
    }
    for(Melee& player:melee){
        if(player.getHealth()<=0)continue;
        for(::enemyUpper& enemy:enemyUpper){
            if(enemy.getHealth()>0 && std::abs(player.getPosition()-enemy.getPosition())<=36.01){
                player.setBlocked(true);
                enemy.setBlocked(true);
            }
        }
        for(::enemyLower& enemy:enemyLower){
            if(enemy.getHealth()>0 && std::abs(player.getPosition()-enemy.getPosition())<=36.01){
                player.setBlocked(true);
                enemy.setBlocked(true);
            }
        }
        for(::enemyMelee& enemy:enemyMelee){
            if(enemy.getHealth()>0 && std::abs(player.getPosition()-enemy.getPosition())<=36.01){
                player.setBlocked(true);
                enemy.setBlocked(true);
            }
        }
    }
    for(Range& player:range){
        if(player.getHealth()<=0)continue;
        for(::enemyUpper& enemy:enemyUpper){
            if(enemy.getHealth()>0 && std::abs(player.getPosition()-enemy.getPosition())<=36.01){
                player.setBlocked(true);
                enemy.setBlocked(true);
            }
        }
        for(::enemyLower& enemy:enemyLower){
            if(enemy.getHealth()>0 && std::abs(player.getPosition()-enemy.getPosition())<=36.01){
                player.setBlocked(true);
                enemy.setBlocked(true);
            }
        }
        for(::enemyMelee& enemy:enemyMelee){
            if(enemy.getHealth()>0 && std::abs(player.getPosition()-enemy.getPosition())<=36.01){
                player.setBlocked(true);
                enemy.setBlocked(true);
            }
        }
    }
    for(Defense& player:defense){
        if(player.getHealth()<=0)continue;
        for(::enemyUpper& enemy:enemyUpper){
            if(enemy.getHealth()>0 && std::abs(player.getPosition()-enemy.getPosition())<=44.01){
                enemy.setBlocked(true);
            }
        }
        for(::enemyLower& enemy:enemyLower){
            if(enemy.getHealth()>0 && std::abs(player.getPosition()-enemy.getPosition())<=44.01){
                enemy.setBlocked(true);
            }
        }
        for(::enemyMelee& enemy:enemyMelee){
            if(enemy.getHealth()>0 && std::abs(player.getPosition()-enemy.getPosition())<=44.01){
                enemy.setBlocked(true);
            }
        }
    }
}
void Lane::handleMelee(bool alliedAttack,bool enemyAttack){
    std::vector<int> meleeDamage(melee.size(),0);
    std::vector<int> rangeDamage(range.size(),0);
    std::vector<int> defenseDamage(defense.size(),0);
    std::vector<int> upperDamage(enemyUpper.size(),0);
    std::vector<int> lowerDamage(enemyLower.size(),0);
    std::vector<int> hardDamage(enemyMelee.size(),0);
    if(alliedAttack){
        for(Melee& player:melee){
            if(player.getHealth()<=0)continue;
            int targetType=-1;
            int targetIndex=-1;
            float closest=0;
            for(int i=0;i<int(enemyUpper.size());i++){
                if(enemyUpper[i].getHealth()<=0)continue;
                float position=enemyUpper[i].getPosition();
                if(std::abs(position-player.getPosition())>36.01)continue;
                if(targetIndex==-1 || position<closest){
                    targetType=0;
                    targetIndex=i;
                    closest=position;
                }
            }
            for(int i=0;i<int(enemyLower.size());i++){
                if(enemyLower[i].getHealth()<=0)continue;
                float position=enemyLower[i].getPosition();
                if(std::abs(position-player.getPosition())>36.01)continue;
                if(targetIndex==-1 || position<closest){
                    targetType=1;
                    targetIndex=i;
                    closest=position;
                }
            }
            for(int i=0;i<int(enemyMelee.size());i++){
                if(enemyMelee[i].getHealth()<=0)continue;
                float position=enemyMelee[i].getPosition();
                if(std::abs(position-player.getPosition())>36.01)continue;
                if(targetIndex==-1 || position<closest){
                    targetType=2;
                    targetIndex=i;
                    closest=position;
                }
            }
            if(targetType==0)upperDamage[targetIndex]+=player.getDamage();
            if(targetType==1)lowerDamage[targetIndex]+=player.getDamage();
            if(targetType==2)hardDamage[targetIndex]+=player.getDamage();
        }
    }
    if(enemyAttack){
        for(::enemyMelee& enemy:enemyMelee){
            if(enemy.getHealth()<=0)continue;
            int targetType=-1;
            int targetIndex=-1;
            float front=0;
            for(int i=0;i<int(melee.size());i++){
                if(melee[i].getHealth()<=0)continue;
                float position=melee[i].getPosition();
                if(std::abs(position-enemy.getPosition())>36.01)continue;
                if(targetIndex==-1 || position+18>front){
                    targetType=0;
                    targetIndex=i;
                    front=position+18;
                }
            }
            for(int i=0;i<int(range.size());i++){
                if(range[i].getHealth()<=0)continue;
                float position=range[i].getPosition();
                if(std::abs(position-enemy.getPosition())>36.01)continue;
                if(targetIndex==-1 || position+18>front){
                    targetType=1;
                    targetIndex=i;
                    front=position+18;
                }
            }
            for(int i=0;i<int(defense.size());i++){
                if(defense[i].getHealth()<=0)continue;
                float position=defense[i].getPosition();
                if(std::abs(position-enemy.getPosition())>44.01)continue;
                if(targetIndex==-1 || position+26>=front){
                    targetType=2;
                    targetIndex=i;
                    front=position+26;
                }
            }
            if(targetType==0)meleeDamage[targetIndex]+=enemy.getDamage();
            if(targetType==1)rangeDamage[targetIndex]+=enemy.getDamage();
            if(targetType==2)defenseDamage[targetIndex]+=enemy.getDamage();
        }
    }
    for(int i=0;i<int(melee.size());i++)melee[i].damage(meleeDamage[i]);
    for(int i=0;i<int(range.size());i++)range[i].damage(rangeDamage[i]);
    for(int i=0;i<int(defense.size());i++)defense[i].damage(defenseDamage[i]);
    for(int i=0;i<int(enemyUpper.size());i++)enemyUpper[i].damage(upperDamage[i]);
    for(int i=0;i<int(enemyLower.size());i++)enemyLower[i].damage(lowerDamage[i]);
    for(int i=0;i<int(enemyMelee.size());i++)enemyMelee[i].damage(hardDamage[i]);
}
void Lane::shootProjectiles(bool alliedAttack,bool enemyAttack){
    if(alliedAttack){
        for(Range& player:range){
            if(player.getHealth()>0)projectiles.emplace_back(player.getPosition(),260,player.getDamage(),false);
        }
    }
    if(!enemyAttack)return;

    for(Projectile& projectile:projectiles){
        if(projectile.isActive() && projectile.getVelocity()<0)return;
    }

    auto shootUpper=[&](std::vector<::enemyUpper>& enemies,int& nextShooter,bool high){
        int count=int(enemies.size());
        for(int offset=0;offset<count;++offset){
            int shooter=(nextShooter+offset)%count;
            ::enemyUpper& enemy=enemies[shooter];
            if(enemy.getHealth()<=0)continue;
            projectiles.emplace_back(enemy.getPosition(),-enemyProjectileSpeed,enemy.getDamage(),high);
            nextShooter=(shooter+1)%count;
            nextEnemyShotHigh=!high;
            return true;
        }
        return false;
    };
    auto shootLower=[&](std::vector<::enemyLower>& enemies,int& nextShooter,bool high){
        int count=int(enemies.size());
        for(int offset=0;offset<count;++offset){
            int shooter=(nextShooter+offset)%count;
            ::enemyLower& enemy=enemies[shooter];
            if(enemy.getHealth()<=0)continue;
            projectiles.emplace_back(enemy.getPosition(),-enemyProjectileSpeed,enemy.getDamage(),high);
            nextShooter=(shooter+1)%count;
            nextEnemyShotHigh=!high;
            return true;
        }
        return false;
    };
    if(nextEnemyShotHigh){
        if(!shootUpper(enemyUpper,nextUpperShooter,true))shootLower(enemyLower,nextLowerShooter,false);
    }else{
        if(!shootLower(enemyLower,nextLowerShooter,false))shootUpper(enemyUpper,nextUpperShooter,true);
    }
}
float Lane::shotDistance(float oldPosition,float newPosition,float targetPosition,float radius){
    float left=targetPosition-radius;
    float right=targetPosition+radius;
    if(std::max(oldPosition,newPosition)<left || std::min(oldPosition,newPosition)>right)return -1;
    if(newPosition>=oldPosition)return std::max<float>(0.0,left-oldPosition);
    return std::max<float>(0.0,oldPosition-right);
}
void Lane::handleProjectiles(float time){
    for(Projectile& projectile:projectiles){
        if(!projectile.isActive())continue;
        float previous=projectile.getPosition();
        projectile.update(time);
        float position=projectile.getPosition();
        int targetType=-1;
        int targetIndex=-1;
        float closest=0;
        if(projectile.getVelocity()>0){
            for(int i=0;i<int(enemyUpper.size());i++){
                if(enemyUpper[i].getHealth()<=0)continue;
                float distance=shotDistance(previous,position,enemyUpper[i].getPosition(),18);
                if(distance>=0 && (targetIndex==-1 || distance<closest)){
                    closest=distance;
                    targetType=0;
                    targetIndex=i;
                }
            }
            for(int i=0;i<int(enemyLower.size());i++){
                if(enemyLower[i].getHealth()<=0)continue;
                float distance=shotDistance(previous,position,enemyLower[i].getPosition(),18);
                if(distance>=0 && (targetIndex==-1 || distance<closest)){
                    closest=distance;
                    targetType=1;
                    targetIndex=i;
                }
            }
            for(int i=0;i<int(enemyMelee.size());i++){
                if(enemyMelee[i].getHealth()<=0)continue;
                float distance=shotDistance(previous,position,enemyMelee[i].getPosition(),18);
                if(distance>=0 && (targetIndex==-1 || distance<closest)){
                    closest=distance;
                    targetType=2;
                    targetIndex=i;
                }
            }
            if(targetType==0)enemyUpper[targetIndex].damage(projectile.getDamage());
            if(targetType==1)enemyLower[targetIndex].damage(projectile.getDamage());
            if(targetType==2)enemyMelee[targetIndex].damage(projectile.getDamage());
        }else{
            for(int i=0;i<int(melee.size());i++){
                if(melee[i].getHealth()<=0)continue;
                if(projectile.getHeight() && melee[i].getDucking())continue;
                if(!projectile.getHeight() && melee[i].getJumping())continue;
                float distance=shotDistance(previous,position,melee[i].getPosition(),18);
                if(distance>=0 && (targetIndex==-1 || distance<closest)){
                    closest=distance;
                    targetType=0;
                    targetIndex=i;
                }
            }
            for(int i=0;i<int(range.size());i++){
                if(range[i].getHealth()<=0)continue;
                if(projectile.getHeight() && range[i].getDucking())continue;
                if(!projectile.getHeight() && range[i].getJumping())continue;
                float distance=shotDistance(previous,position,range[i].getPosition(),18);
                if(distance>=0 && (targetIndex==-1 || distance<closest)){
                    closest=distance;
                    targetType=1;
                    targetIndex=i;
                }
            }
            for(int i=0;i<int(defense.size());i++){
                if(defense[i].getHealth()<=0)continue;
                float distance=shotDistance(previous,position,defense[i].getPosition(),26);
                if(distance>=0 && (targetIndex==-1 || distance<=closest)){
                    closest=distance;
                    targetType=2;
                    targetIndex=i;
                }
            }
            if(targetType==0)melee[targetIndex].damage(projectile.getDamage());
            if(targetType==1)range[targetIndex].damage(projectile.getDamage());
            if(targetType==2)defense[targetIndex].damage(projectile.getDamage());
        }
        if(targetIndex!=-1 || position<-60 || position>1060)projectile.deactivate();
    }
    for(int i=int(projectiles.size())-1;i>=0;i--){
        if(!projectiles[i].isActive())projectiles.erase(projectiles.begin()+i);
    }
}

void Lane::removeDefeated(){
    int meleeCount = melee.size();
    for(int i = meleeCount - 1; i >= 0; i--){
        if(melee[i].getHealth() <= 0 || melee[i].getPosition() >= 1000){
            melee.erase(melee.begin() + i);
        }
    }

    int rangeCount = range.size();
    for(int i = rangeCount - 1; i >= 0; i--){
        if(range[i].getHealth() <= 0 || range[i].getPosition() >= 1000){
            range.erase(range.begin() + i);
        }
    }

    int defenseCount = defense.size();
    for(int i = defenseCount - 1; i >= 0; i--){
        if(defense[i].getHealth() <= 0){
            defense.erase(defense.begin() + i);
        }
    }

    int upperCount = enemyUpper.size();
    for(int i = upperCount - 1; i >= 0; i--){
        if(enemyUpper[i].getHealth() <= 0){
            collectibles.emplace_back(enemyUpper[i].getPosition());
            enemyUpper.erase(enemyUpper.begin() + i);
        }
    }

    int lowerCount = enemyLower.size();
    for(int i = lowerCount - 1; i >= 0; i--){
        if(enemyLower[i].getHealth() <= 0){
            collectibles.emplace_back(enemyLower[i].getPosition());
            enemyLower.erase(enemyLower.begin() + i);
        }
    }

    int enemyMeleeCount = enemyMelee.size();
    for(int i = enemyMeleeCount - 1; i >= 0; i--){
        if(enemyMelee[i].getHealth() <= 0){
            collectibles.emplace_back(enemyMelee[i].getPosition());
            enemyMelee.erase(enemyMelee.begin() + i);
        }
    }
}

int Lane::collectRewards(){
    int collected=0;
    for(int i=int(collectibles.size())-1;i>=0;i--){
        float position=collectibles[i].getPosition();
        bool touched=false;
        for(Melee& player:melee){
            if(player.getHealth()>0 && std::abs(player.getPosition()-position)<=23)touched=true;
        }
        for(Range& player:range){
            if(player.getHealth()>0 && std::abs(player.getPosition()-position)<=23)touched=true;
        }
        for(Defense& player:defense){
            if(player.getHealth()>0 && std::abs(player.getPosition()-position)<=31)touched=true;
        }
        if(touched){
            collected+=collectibles[i].getValue();
            collectibles.erase(collectibles.begin()+i);
        }
    }
    return collected;
}
