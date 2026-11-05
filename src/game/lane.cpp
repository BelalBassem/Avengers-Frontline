#include "game/lane.h"
#include <algorithm>
#include <cmath>

const double postureDuration = 1;
const double enemyShotInterval = 4;
const double laneShotStagger = 0.6;
const double frameTime = 1.0 / 60;
const double alliedMeleeInterval = 0.8;
const double enemyMeleeInterval = 1;
const double alliedShotInterval = 1.6;

const float enemyProjectileSpeed = 150;
const float alliedProjectileSpeed = 260;
const float playerSpeed = 45;
const float rangedEnemySpeed = 25;
const float meleeEnemySpeed = 40;
const float laneEnd = 1000;

const float unitRadius = 18;
const float defenseRadius = 26;
const float unitContactDistance = unitRadius + unitRadius;
const float defenseContactDistance = unitRadius + defenseRadius;
const double contactTolerance = 0.01;
const double unitContactLimit = unitContactDistance + contactTolerance;
const double defenseContactLimit = defenseContactDistance + contactTolerance;

Lane::Lane(int index) {
    this->index = index;
    nextEnemyShotTime = 2 + index * laneShotStagger;
}

void Lane::addMelee(Melee melee) {
    this->melee.push_back(melee);
}

void Lane::addRange(Range range) {
    this->range.push_back(range);
}

void Lane::addDefense(Defense defense) {
    this->defense.push_back(defense);
}

void Lane::addEnemyUpper(::enemyUpper enemy) {
    enemyUpper.push_back(enemy);
}

void Lane::addEnemyLower(::enemyLower enemy) {
    enemyLower.push_back(enemy);
}

void Lane::addEnemyMelee(::enemyMelee enemy) {
    enemyMelee.push_back(enemy);
}

void Lane::addProjectile(Projectile projectile) {
    projectiles.push_back(projectile);
}

void Lane::addCollectible(Collectible collectible) {
    collectibles.push_back(collectible);
}

void Lane::jumpPlayers() {
    for (int i = 0; i < melee.size(); i++) {
        melee[i].jump();
    }
    for (int i = 0; i < range.size(); i++) {
        range[i].jump();
    }
    postureEnd = timer + postureDuration;
}

void Lane::duckPlayers() {
    for (int i = 0; i < melee.size(); i++) {
        melee[i].duck();
    }
    for (int i = 0; i < range.size(); i++) {
        range[i].duck();
    }
    postureEnd = timer + postureDuration;
}

int Lane::getEnemyCount() {
    int count = 0;
    for (int i = 0; i < enemyUpper.size(); i++) {
        if (enemyUpper[i].getHealth() > 0) {
            count += 1;
        }
    }
    for (int i = 0; i < enemyLower.size(); i++) {
        if (enemyLower[i].getHealth() > 0) {
            count += 1;
        }
    }
    for (int i = 0; i < enemyMelee.size(); i++) {
        if (enemyMelee[i].getHealth() > 0) {
            count += 1;
        }
    }
    return count;
}

bool Lane::enemyWin() {
    for (int i = 0; i < enemyUpper.size(); i++) {
        if (enemyUpper[i].getHealth() > 0 && enemyUpper[i].getPosition() <= 0) {
            breached = true;
        }
    }
    for (int i = 0; i < enemyLower.size(); i++) {
        if (enemyLower[i].getHealth() > 0 && enemyLower[i].getPosition() <= 0) {
            breached = true;
        }
    }
    for (int i = 0; i < enemyMelee.size(); i++) {
        if (enemyMelee[i].getHealth() > 0 && enemyMelee[i].getPosition() <= 0) {
            breached = true;
        }
    }
    return breached;
}

int Lane::update(float time) {
    if (time <= 0 || enemyWin()) {
        return 0;
    }
    int collected = 0;
    while (time > 0 && !enemyWin()) {
        float step = frameTime;
        if (time < step) {
            step = time;
        }
        time -= step;
        double previous = timer;
        timer += step;

        int previousAlliedAttack = int(previous / alliedMeleeInterval);
        int currentAlliedAttack = int(timer / alliedMeleeInterval);
        int previousEnemyAttack = int(previous / enemyMeleeInterval);
        int currentEnemyAttack = int(timer / enemyMeleeInterval);
        int previousAlliedShot = int(previous / alliedShotInterval);
        int currentAlliedShot = int(timer / alliedShotInterval);
        bool alliedAttack = previous == 0 || currentAlliedAttack > previousAlliedAttack;
        bool enemyAttack = previous == 0 || currentEnemyAttack > previousEnemyAttack;
        bool alliedRangedAttack = currentAlliedShot > previousAlliedShot;
        bool enemyRangedAttack = timer >= nextEnemyShotTime;
        if (enemyRangedAttack) {
            nextEnemyShotTime += enemyShotInterval;
        }

        if (postureEnd > 0 && timer >= postureEnd) {
            for (Melee& player : melee) {
                player.resetPosture();
            }
            for (Range& player : range) {
                player.resetPosture();
            }
            postureEnd = 0;
        }

        moveCharacters(step);
        if (enemyWin()) {
            break;
        }
        handleMelee(alliedAttack, enemyAttack);
        if (alliedRangedAttack || enemyRangedAttack) {
            shootProjectiles(alliedRangedAttack, enemyRangedAttack);
        }
        handleProjectiles(step);
        removeDefeated();
        collected += collectRewards();
    }
    return collected;
}

float Lane::stopPlayer(float oldPosition, float newPosition, float enemyPosition, float distance) {
    if (std::abs(enemyPosition - oldPosition) <= distance)
        return oldPosition;
    if (enemyPosition > oldPosition && enemyPosition - newPosition < distance) {
        return std::max(oldPosition, enemyPosition - distance);
    }
    return newPosition;
}
float Lane::stopEnemy(float oldPosition, float newPosition, float playerPosition, float distance) {
    if (std::abs(oldPosition - playerPosition) <= distance)
        return oldPosition;
    if (playerPosition < oldPosition && newPosition - playerPosition < distance)
        return std::min(oldPosition, playerPosition + distance);
    return newPosition;
}

void Lane::moveCharacters(float time) {
    for (Melee& unit : melee) {
        unit.setBlocked(false);
    }
    for (Range& unit : range) {
        unit.setBlocked(false);
    }
    for (::enemyUpper& unit : enemyUpper) {
        unit.setBlocked(false);
    }
    for (::enemyLower& unit : enemyLower) {
        unit.setBlocked(false);
    }
    for (::enemyMelee& unit : enemyMelee) {
        unit.setBlocked(false);
    }

    for (Melee& player : melee) {
        if (player.getHealth() <= 0) {
            continue;
        }
        float oldPosition = player.getPosition();
        float newPosition = oldPosition + playerSpeed * time;
        if (newPosition > laneEnd) {
            newPosition = laneEnd;
        }
        for (::enemyUpper& enemy : enemyUpper) {
            if (enemy.getHealth() > 0) {
                newPosition = stopPlayer(oldPosition, newPosition, enemy.getPosition(), unitContactDistance);
            }
        }
        for (::enemyLower& enemy : enemyLower) {
            if (enemy.getHealth() > 0) {
                newPosition = stopPlayer(oldPosition, newPosition, enemy.getPosition(), unitContactDistance);
            }
        }
        for (::enemyMelee& enemy : enemyMelee) {
            if (enemy.getHealth() > 0) {
                newPosition = stopPlayer(oldPosition, newPosition, enemy.getPosition(), unitContactDistance);
            }
        }
        player.setPosition(newPosition);
    }
    for (Range& player : range) {
        if (player.getHealth() <= 0) {
            continue;
        }
        float oldPosition = player.getPosition();
        float newPosition = oldPosition + playerSpeed * time;
        if (newPosition > laneEnd) {
            newPosition = laneEnd;
        }
        for (::enemyUpper& enemy : enemyUpper) {
            if (enemy.getHealth() > 0) {
                newPosition = stopPlayer(oldPosition, newPosition, enemy.getPosition(), unitContactDistance);
            }
        }
        for (::enemyLower& enemy : enemyLower) {
            if (enemy.getHealth() > 0) {
                newPosition = stopPlayer(oldPosition, newPosition, enemy.getPosition(), unitContactDistance);
            }
        }
        for (::enemyMelee& enemy : enemyMelee) {
            if (enemy.getHealth() > 0) {
                newPosition = stopPlayer(oldPosition, newPosition, enemy.getPosition(), unitContactDistance);
            }
        }
        player.setPosition(newPosition);
    }

    for (::enemyUpper& enemy : enemyUpper) {
        if (enemy.getHealth() <= 0) {
            continue;
        }
        float oldPosition = enemy.getPosition();
        float newPosition = oldPosition - rangedEnemySpeed * time;
        if (newPosition < 0) {
            newPosition = 0;
        }
        for (Melee& player : melee) {
            if (player.getHealth() > 0) {
                newPosition = stopEnemy(oldPosition, newPosition, player.getPosition(), unitContactDistance);
            }
        }
        for (Range& player : range) {
            if (player.getHealth() > 0) {
                newPosition = stopEnemy(oldPosition, newPosition, player.getPosition(), unitContactDistance);
            }
        }
        for (Defense& player : defense) {
            if (player.getHealth() > 0) {
                newPosition = stopEnemy(oldPosition, newPosition, player.getPosition(), defenseContactDistance);
            }
        }
        enemy.setPosition(newPosition);
    }
    for (::enemyLower& enemy : enemyLower) {
        if (enemy.getHealth() <= 0) {
            continue;
        }
        float oldPosition = enemy.getPosition();
        float newPosition = oldPosition - rangedEnemySpeed * time;
        if (newPosition < 0) {
            newPosition = 0;
        }
        for (Melee& player : melee) {
            if (player.getHealth() > 0) {
                newPosition = stopEnemy(oldPosition, newPosition, player.getPosition(), unitContactDistance);
            }
        }
        for (Range& player : range) {
            if (player.getHealth() > 0) {
                newPosition = stopEnemy(oldPosition, newPosition, player.getPosition(), unitContactDistance);
            }
        }
        for (Defense& player : defense) {
            if (player.getHealth() > 0) {
                newPosition = stopEnemy(oldPosition, newPosition, player.getPosition(), defenseContactDistance);
            }
        }
        enemy.setPosition(newPosition);
    }
    for (::enemyMelee& enemy : enemyMelee) {
        if (enemy.getHealth() <= 0) {
            continue;
        }
        float oldPosition = enemy.getPosition();
        float newPosition = oldPosition - meleeEnemySpeed * time;
        if (newPosition < 0) {
            newPosition = 0;
        }
        for (Melee& player : melee) {
            if (player.getHealth() > 0) {
                newPosition = stopEnemy(oldPosition, newPosition, player.getPosition(), unitContactDistance);
            }
        }
        for (Range& player : range) {
            if (player.getHealth() > 0) {
                newPosition = stopEnemy(oldPosition, newPosition, player.getPosition(), unitContactDistance);
            }
        }
        for (Defense& player : defense) {
            if (player.getHealth() > 0) {
                newPosition = stopEnemy(oldPosition, newPosition, player.getPosition(), defenseContactDistance);
            }
        }
        enemy.setPosition(newPosition);
    }

    for (Melee& player : melee) {
        if (player.getHealth() <= 0) {
            continue;
        }
        for (::enemyUpper& enemy : enemyUpper) {
            if (enemy.getHealth() <= 0) {
                continue;
            }
            float distance = std::abs(player.getPosition() - enemy.getPosition());
            if (distance <= unitContactLimit) {
                player.setBlocked(true);
                enemy.setBlocked(true);
            }
        }
        for (::enemyLower& enemy : enemyLower) {
            if (enemy.getHealth() <= 0) {
                continue;
            }
            float distance = std::abs(player.getPosition() - enemy.getPosition());
            if (distance <= unitContactLimit) {
                player.setBlocked(true);
                enemy.setBlocked(true);
            }
        }
        for (::enemyMelee& enemy : enemyMelee) {
            if (enemy.getHealth() <= 0) {
                continue;
            }
            float distance = std::abs(player.getPosition() - enemy.getPosition());
            if (distance <= unitContactLimit) {
                player.setBlocked(true);
                enemy.setBlocked(true);
            }
        }
    }
    for (Range& player : range) {
        if (player.getHealth() <= 0) {
            continue;
        }
        for (::enemyUpper& enemy : enemyUpper) {
            if (enemy.getHealth() <= 0) {
                continue;
            }
            float distance = std::abs(player.getPosition() - enemy.getPosition());
            if (distance <= unitContactLimit) {
                player.setBlocked(true);
                enemy.setBlocked(true);
            }
        }
        for (::enemyLower& enemy : enemyLower) {
            if (enemy.getHealth() <= 0) {
                continue;
            }
            float distance = std::abs(player.getPosition() - enemy.getPosition());
            if (distance <= unitContactLimit) {
                player.setBlocked(true);
                enemy.setBlocked(true);
            }
        }
        for (::enemyMelee& enemy : enemyMelee) {
            if (enemy.getHealth() <= 0) {
                continue;
            }
            float distance = std::abs(player.getPosition() - enemy.getPosition());
            if (distance <= unitContactLimit) {
                player.setBlocked(true);
                enemy.setBlocked(true);
            }
        }
    }
    for (Defense& player : defense) {
        if (player.getHealth() <= 0) {
            continue;
        }
        for (::enemyUpper& enemy : enemyUpper) {
            if (enemy.getHealth() <= 0) {
                continue;
            }
            float distance = std::abs(player.getPosition() - enemy.getPosition());
            if (distance <= defenseContactLimit) {
                enemy.setBlocked(true);
            }
        }
        for (::enemyLower& enemy : enemyLower) {
            if (enemy.getHealth() <= 0) {
                continue;
            }
            float distance = std::abs(player.getPosition() - enemy.getPosition());
            if (distance <= defenseContactLimit) {
                enemy.setBlocked(true);
            }
        }
        for (::enemyMelee& enemy : enemyMelee) {
            if (enemy.getHealth() <= 0) {
                continue;
            }
            float distance = std::abs(player.getPosition() - enemy.getPosition());
            if (distance <= defenseContactLimit) {
                enemy.setBlocked(true);
            }
        }
    }
}

void Lane::handleMelee(bool alliedAttack, bool enemyAttack) {
    std::vector<int> meleeDamage(melee.size(), 0);
    std::vector<int> rangeDamage(range.size(), 0);
    std::vector<int> defenseDamage(defense.size(), 0);
    std::vector<int> upperDamage(enemyUpper.size(), 0);
    std::vector<int> lowerDamage(enemyLower.size(), 0);
    std::vector<int> enemyMeleeDamage(enemyMelee.size(), 0);
    if (alliedAttack) {
        for (Melee& player : melee) {
            if (player.getHealth() <= 0) {
                continue;
            }
            int targetType = -1;
            int targetIndex = -1;
            float targetPosition = 0;
            for (int i = 0; i < int(enemyUpper.size()); i++) {
                ::enemyUpper& target = enemyUpper[i];
                if (target.getHealth() <= 0) {
                    continue;
                }
                float position = target.getPosition();
                if (std::abs(position - player.getPosition()) > unitContactLimit) {
                    continue;
                }
                if (targetIndex == -1 || position < targetPosition) {
                    targetType = 0;
                    targetIndex = i;
                    targetPosition = position;
                }
            }
            for (int i = 0; i < int(enemyLower.size()); i++) {
                ::enemyLower& target = enemyLower[i];
                if (target.getHealth() <= 0) {
                    continue;
                }
                float position = target.getPosition();
                if (std::abs(position - player.getPosition()) > unitContactLimit) {
                    continue;
                }
                if (targetIndex == -1 || position < targetPosition) {
                    targetType = 1;
                    targetIndex = i;
                    targetPosition = position;
                }
            }
            for (int i = 0; i < int(enemyMelee.size()); i++) {
                ::enemyMelee& target = enemyMelee[i];
                if (target.getHealth() <= 0) {
                    continue;
                }
                float position = target.getPosition();
                if (std::abs(position - player.getPosition()) > unitContactLimit) {
                    continue;
                }
                if (targetIndex == -1 || position < targetPosition) {
                    targetType = 2;
                    targetIndex = i;
                    targetPosition = position;
                }
            }
            if (targetType == 0) {
                upperDamage[targetIndex] += player.getDamage();
            } else if (targetType == 1) {
                lowerDamage[targetIndex] += player.getDamage();
            } else if (targetType == 2) {
                enemyMeleeDamage[targetIndex] += player.getDamage();
            }
        }
    }
    if (enemyAttack) {
        for (::enemyMelee& enemy : enemyMelee) {
            if (enemy.getHealth() <= 0) {
                continue;
            }
            int targetType = -1;
            int targetIndex = -1;
            float targetRightEdge = 0;
            for (int i = 0; i < int(melee.size()); i++) {
                Melee& target = melee[i];
                if (target.getHealth() <= 0) {
                    continue;
                }
                float position = target.getPosition();
                if (std::abs(position - enemy.getPosition()) > unitContactLimit) {
                    continue;
                }
                if (targetIndex == -1 || position + unitRadius > targetRightEdge) {
                    targetType = 0;
                    targetIndex = i;
                    targetRightEdge = position + unitRadius;
                }
            }
            for (int i = 0; i < int(range.size()); i++) {
                Range& target = range[i];
                if (target.getHealth() <= 0) {
                    continue;
                }
                float position = target.getPosition();
                if (std::abs(position - enemy.getPosition()) > unitContactLimit) {
                    continue;
                }
                if (targetIndex == -1 || position + unitRadius > targetRightEdge) {
                    targetType = 1;
                    targetIndex = i;
                    targetRightEdge = position + unitRadius;
                }
            }
            for (int i = 0; i < int(defense.size()); i++) {
                Defense& target = defense[i];
                if (target.getHealth() <= 0) {
                    continue;
                }
                float position = target.getPosition();
                if (std::abs(position - enemy.getPosition()) > defenseContactLimit) {
                    continue;
                }
                if (targetIndex == -1 || position + defenseRadius >= targetRightEdge) {
                    targetType = 2;
                    targetIndex = i;
                    targetRightEdge = position + defenseRadius;
                }
            }
            if (targetType == 0) {
                meleeDamage[targetIndex] += enemy.getDamage();
            } else if (targetType == 1) {
                rangeDamage[targetIndex] += enemy.getDamage();
            } else if (targetType == 2) {
                defenseDamage[targetIndex] += enemy.getDamage();
            }
        }
    }
    for (int i = 0; i < int(melee.size()); i++) {
        melee[i].damage(meleeDamage[i]);
    }
    for (int i = 0; i < int(range.size()); i++) {
        range[i].damage(rangeDamage[i]);
    }
    for (int i = 0; i < int(defense.size()); i++) {
        defense[i].damage(defenseDamage[i]);
    }
    for (int i = 0; i < int(enemyUpper.size()); i++) {
        enemyUpper[i].damage(upperDamage[i]);
    }
    for (int i = 0; i < int(enemyLower.size()); i++) {
        enemyLower[i].damage(lowerDamage[i]);
    }
    for (int i = 0; i < int(enemyMelee.size()); i++) {
        enemyMelee[i].damage(enemyMeleeDamage[i]);
    }
}

void Lane::shootProjectiles(bool alliedAttack, bool enemyAttack) {
    if (alliedAttack) {
        for (Range& player : range) {
            if (player.getHealth() > 0) {
                projectiles.emplace_back(player.getPosition(), alliedProjectileSpeed, player.getDamage(), false);
            }
        }
    }
    if (!enemyAttack) {
        return;
    }
    for (Projectile& projectile : projectiles) {
        if (projectile.isActive() && projectile.getVelocity() < 0) {
            return;
        }
    }

    int upperShooter = -1;
    int lowerShooter = -1;
    int upperCount = int(enemyUpper.size());
    int lowerCount = int(enemyLower.size());
    for (int offset = 0; offset < upperCount; offset++) {
        int index = (nextUpperShooter + offset) % upperCount;
        if (enemyUpper[index].getHealth() > 0) {
            upperShooter = index;
            break;
        }
    }
    for (int offset = 0; offset < lowerCount; offset++) {
        int index = (nextLowerShooter + offset) % lowerCount;
        if (enemyLower[index].getHealth() > 0) {
            lowerShooter = index;
            break;
        }
    }

    bool shootHigh = nextEnemyShotHigh;
    if (upperShooter == -1) {
        shootHigh = false;
    } else if (lowerShooter == -1) {
        shootHigh = true;
    }

    if (shootHigh && upperShooter != -1) {
        ::enemyUpper& enemy = enemyUpper[upperShooter];
        projectiles.emplace_back(enemy.getPosition(), -enemyProjectileSpeed, enemy.getDamage(), true);
        nextUpperShooter = upperShooter + 1;
        if (nextUpperShooter == upperCount) {
            nextUpperShooter = 0;
        }
        nextEnemyShotHigh = false;
    } else if (lowerShooter != -1) {
        ::enemyLower& enemy = enemyLower[lowerShooter];
        projectiles.emplace_back(enemy.getPosition(), -enemyProjectileSpeed, enemy.getDamage(), false);
        nextLowerShooter = lowerShooter + 1;
        if (nextLowerShooter == lowerCount) {
            nextLowerShooter = 0;
        }
        nextEnemyShotHigh = true;
    }
}

float Lane::shotDistance(float oldPosition, float newPosition, float targetPosition, float radius) {
    float left = targetPosition - radius;
    float right = targetPosition + radius;

    if (oldPosition >= left && oldPosition <= right) {
        return 0;
    }

    if (newPosition >= oldPosition) {
        if (oldPosition > right || newPosition < left) {
            return -1;
        }
        return left - oldPosition;
    } else {
        if (oldPosition < left || newPosition > right) {
            return -1;
        }
        return oldPosition - right;
    }
}

void Lane::handleProjectiles(float time) {
    const float projectileMargin = 60;

    for (Projectile& projectile : projectiles) {
        if (!projectile.isActive()) {
            continue;
        }
        float oldPosition = projectile.getPosition();
        projectile.update(time);
        float position = projectile.getPosition();
        int projectileDamage = projectile.getDamage();
        int targetType = -1;
        int targetIndex = -1;
        float closestHitDistance = 0;
        if (projectile.getVelocity() > 0) {
            for (int i = 0; i < int(enemyUpper.size()); i++) {
                ::enemyUpper& enemy = enemyUpper[i];
                if (enemy.getHealth() <= 0) {
                    continue;
                }
                float distance = shotDistance(oldPosition, position, enemy.getPosition(), unitRadius);
                if (distance >= 0 && (targetIndex == -1 || distance < closestHitDistance)) {
                    closestHitDistance = distance;
                    targetType = 0;
                    targetIndex = i;
                }
            }
            for (int i = 0; i < int(enemyLower.size()); i++) {
                ::enemyLower& enemy = enemyLower[i];
                if (enemy.getHealth() <= 0) {
                    continue;
                }
                float distance = shotDistance(oldPosition, position, enemy.getPosition(), unitRadius);
                if (distance >= 0 && (targetIndex == -1 || distance < closestHitDistance)) {
                    closestHitDistance = distance;
                    targetType = 1;
                    targetIndex = i;
                }
            }
            for (int i = 0; i < int(enemyMelee.size()); i++) {
                ::enemyMelee& enemy = enemyMelee[i];
                if (enemy.getHealth() <= 0) {
                    continue;
                }
                float distance = shotDistance(oldPosition, position, enemy.getPosition(), unitRadius);
                if (distance >= 0 && (targetIndex == -1 || distance < closestHitDistance)) {
                    closestHitDistance = distance;
                    targetType = 2;
                    targetIndex = i;
                }
            }
            if (targetType == 0) {
                enemyUpper[targetIndex].damage(projectileDamage);
            } else if (targetType == 1) {
                enemyLower[targetIndex].damage(projectileDamage);
            } else if (targetType == 2) {
                enemyMelee[targetIndex].damage(projectileDamage);
            }
        } else {
            for (int i = 0; i < int(melee.size()); i++) {
                Melee& player = melee[i];
                if (player.getHealth() <= 0) {
                    continue;
                }
                if (projectile.getHeight() && player.getDucking()) {
                    continue;
                }
                if (!projectile.getHeight() && player.getJumping()) {
                    continue;
                }
                float distance = shotDistance(oldPosition, position, player.getPosition(), unitRadius);
                if (distance >= 0 && (targetIndex == -1 || distance < closestHitDistance)) {
                    closestHitDistance = distance;
                    targetType = 0;
                    targetIndex = i;
                }
            }
            for (int i = 0; i < int(range.size()); i++) {
                Range& player = range[i];
                if (player.getHealth() <= 0) {
                    continue;
                }
                if (projectile.getHeight() && player.getDucking()) {
                    continue;
                }
                if (!projectile.getHeight() && player.getJumping()) {
                    continue;
                }
                float distance = shotDistance(oldPosition, position, player.getPosition(), unitRadius);
                if (distance >= 0 && (targetIndex == -1 || distance < closestHitDistance)) {
                    closestHitDistance = distance;
                    targetType = 1;
                    targetIndex = i;
                }
            }
            for (int i = 0; i < int(defense.size()); i++) {
                Defense& player = defense[i];
                if (player.getHealth() <= 0) {
                    continue;
                }
                float distance = shotDistance(oldPosition, position, player.getPosition(), defenseRadius);
                if (distance >= 0 && (targetIndex == -1 || distance <= closestHitDistance)) {
                    closestHitDistance = distance;
                    targetType = 2;
                    targetIndex = i;
                }
            }
            if (targetType == 0) {
                melee[targetIndex].damage(projectileDamage);
            } else if (targetType == 1) {
                range[targetIndex].damage(projectileDamage);
            } else if (targetType == 2) {
                defense[targetIndex].damage(projectileDamage);
            }
        }
        if (targetIndex != -1 || position < -projectileMargin || position > laneEnd + projectileMargin) {
            projectile.deactivate();
        }
    }
    for (int i = int(projectiles.size()) - 1; i >= 0; i--) {
        if (!projectiles[i].isActive()) {
            projectiles.erase(projectiles.begin() + i);
        }
    }
}

void Lane::removeDefeated() {
    int meleeCount = melee.size();
    for (int i = meleeCount - 1; i >= 0; i--) {
        if (melee[i].getHealth() <= 0 || melee[i].getPosition() >= 1000) {
            melee.erase(melee.begin() + i);
        }
    }

    int rangeCount = range.size();
    for (int i = rangeCount - 1; i >= 0; i--) {
        if (range[i].getHealth() <= 0 || range[i].getPosition() >= 1000) {
            range.erase(range.begin() + i);
        }
    }

    int defenseCount = defense.size();
    for (int i = defenseCount - 1; i >= 0; i--) {
        if (defense[i].getHealth() <= 0) {
            defense.erase(defense.begin() + i);
        }
    }

    int upperCount = enemyUpper.size();
    for (int i = upperCount - 1; i >= 0; i--) {
        if (enemyUpper[i].getHealth() <= 0) {
            collectibles.emplace_back(enemyUpper[i].getPosition());
            enemyUpper.erase(enemyUpper.begin() + i);
        }
    }

    int lowerCount = enemyLower.size();
    for (int i = lowerCount - 1; i >= 0; i--) {
        if (enemyLower[i].getHealth() <= 0) {
            collectibles.emplace_back(enemyLower[i].getPosition());
            enemyLower.erase(enemyLower.begin() + i);
        }
    }

    int enemyMeleeCount = enemyMelee.size();
    for (int i = enemyMeleeCount - 1; i >= 0; i--) {
        if (enemyMelee[i].getHealth() <= 0) {
            collectibles.emplace_back(enemyMelee[i].getPosition());
            enemyMelee.erase(enemyMelee.begin() + i);
        }
    }
}

int Lane::collectRewards() {
    int collected = 0;
    for (int i = int(collectibles.size()) - 1; i >= 0; i--) {
        float position = collectibles[i].getPosition();
        bool touched = false;
        for (Melee& player : melee) {
            if (player.getHealth() > 0 && std::abs(player.getPosition() - position) <= 23)
                touched = true;
        }
        for (Range& player : range) {
            if (player.getHealth() > 0 && std::abs(player.getPosition() - position) <= 23)
                touched = true;
        }
        for (Defense& player : defense) {
            if (player.getHealth() > 0 && std::abs(player.getPosition() - position) <= 31)
                touched = true;
        }
        if (touched) {
            collected += collectibles[i].getValue();
            collectibles.erase(collectibles.begin() + i);
        }
    }
    return collected;
}
