#include "game/game.h"
#include <algorithm>
#include <cmath>

Game::Game(unsigned seed) : credit(30), random(seed ? seed : std::random_device{}()) {
    for (int i = 0; i < 3; ++i)
        lanes.emplace_back(i);
    prepareWave();
}
void Game::resetSession() {
    lanes.clear();
    for (int i = 0; i < 3; ++i)
        lanes.emplace_back(i);
    credit = Credits(30);
    selectedLane.clear();
    wave = 1;
    enemiesSpawned = 0;
    timer = 0;
    accumulator = 0;
    spawnTimer = 0;
    cutsceneTimer = 0;
    prepareWave();
}
void Game::startGame() {
    resetSession();
    phase = 1;
}
void Game::restartGame() {
    startGame();
}
void Game::mainMenu() {
    resetSession();
    phase = 0;
}
void Game::pauseGame() {
    if (phase == 2) {
        phase = 3;
        accumulator = 0;
    }
}
void Game::resumeGame() {
    if (phase == 3) {
        phase = 2;
        accumulator = 0;
    }
}
void Game::selectLane(int laneIndex) {
    if (phase != 2 || laneIndex < 0 || laneIndex >= int(lanes.size()))
        return;
    auto found = std::find(selectedLane.begin(), selectedLane.end(), laneIndex);
    if (found == selectedLane.end())
        selectedLane.push_back(laneIndex);
    else
        selectedLane.erase(found);
}
int Game::getPrice(int type) {
    if (type == 0)
        return 10;
    if (type == 1)
        return 20;
    if (type == 2)
        return 30;
    return 0;
}
bool Game::isUnlocked(int type) {
    if (type == 0)
        return credit.getMoney() >= 10;
    if (type == 1)
        return credit.getMoney() >= 20;
    if (type == 2)
        return credit.getMoney() >= 30;
    return false;
}
bool Game::placePlayer(int type) {
    if (phase != 2 || selectedLane.empty() || !isUnlocked(type))
        return false;
    int total = getPrice(type) * int(selectedLane.size());
    if (total <= 0 || total > credit.getMoney())
        return false;
    if (!credit.spendMoney(total))
        return false;
    for (int index : selectedLane) {
        if (type == 0) {
            Melee player;
            player.setPosition(0);
            lanes[index].addMelee(player);
        }
        if (type == 1) {
            Range player;
            player.setPosition(0);
            lanes[index].addRange(player);
        }
    }
    return true;
}

bool Game::placeDefense(int laneIndex, float position) {
    if (phase != 2 || laneIndex < 0 || laneIndex >= int(lanes.size())) {
        return false;
    }
    if (position < 0 || position > 1000) {
        return false;
    }
    if (!credit.spendMoney(getPrice(2))) {
        return false;
    }

    Defense player;
    player.setPosition(position);
    lanes[laneIndex].addDefense(player);
    return true;
}

void Game::prepareWave() {
    waveOrder.clear();
    int upper;
    int lower;
    int hard = 0;
    if (wave == 1) {
        upper = 3;
        lower = 0;
    } else if (wave == 2) {
        upper = 3;
        lower = 2;
    } else {
        upper = 4;
        lower = 3;
    }
    if (wave == 3) {
        hard = 3;
    }
    waveOrder.insert(waveOrder.end(), upper, 0);
    waveOrder.insert(waveOrder.end(), lower, 1);
    waveOrder.insert(waveOrder.end(), hard, 2);
    std::shuffle(waveOrder.begin(), waveOrder.end(), random);
    enemiesSpawned = 0;
    spawnTimer = 0;
}
void Game::spawnEnemy() {
    if (enemiesSpawned >= int(waveOrder.size()))
        return;
    Lane& lane = lanes[std::uniform_int_distribution<int>(0, 2)(random)];
    int type = waveOrder[enemiesSpawned++];
    if (type == 0) {
        enemyUpper enemy;
        enemy.setPosition(1000);
        lane.addEnemyUpper(enemy);
    }
    if (type == 1) {
        enemyLower enemy;
        enemy.setPosition(1000);
        lane.addEnemyLower(enemy);
    }
    if (type == 2) {
        enemyMelee enemy;
        enemy.setPosition(1000);
        lane.addEnemyMelee(enemy);
    }
}
void Game::step(float time) {
    for (Lane& lane : lanes)
        if (lane.enemyWin()) {
            phase = 5;
            return;
        }
    timer += time;
    spawnTimer += time;
    if (enemiesSpawned < int(waveOrder.size()) && spawnTimer >= 6) {
        spawnTimer -= 6;
        spawnEnemy();
    }
    for (Lane& lane : lanes) {
        int collected = lane.update(time);
        if (lane.enemyWin()) {
            phase = 5;
            return;
        }
        credit.addMoney(collected);
    }
    if (enemiesSpawned == int(waveOrder.size()) && getEnemyCount() == 0) {
        if (wave == 3) {
            phase = 4;
            return;
        }
        ++wave;
        prepareWave();
        spawnEnemy();
    }
}
void Game::update(float time) {
    const double frameTime = 1.0 / 60;
    const float maxFrameTime = 0.25;
    const float cutsceneDuration = 15;

    if (time <= 0) {
        return;
    }
    if (time > maxFrameTime) {
        time = maxFrameTime;
    }

    if (phase == 1) {
        cutsceneTimer += time;
        if (cutsceneTimer >= cutsceneDuration) {
            cutsceneTimer = cutsceneDuration;
            phase = 2;
            spawnEnemy();
        }
        return;
    }
    if (phase != 2) {
        return;
    }

    accumulator += time;
    while (accumulator >= frameTime && phase == 2) {
        accumulator -= frameTime;
        step(frameTime);
    }
}

int Game::getMoney() {
    return credit.getMoney();
}

int Game::getWave() {
    return wave;
}

int Game::getSpawned() {
    return enemiesSpawned;
}

int Game::getWaveSize() {
    return int(waveOrder.size());
}

int Game::getEnemyCount() {
    int count = 0;
    for (Lane& lane : lanes)
        count += lane.getEnemyCount();
    return count;
}

float Game::getTime() {
    return timer;
}

float Game::getCutsceneTime() {
    return cutsceneTimer;
}

int Game::getPhase() {
    return phase;
}

Lane& Game::getLane(int laneIndex) {
    return lanes.at(laneIndex);
}

std::vector<int> Game::getSelectedLanes() {
    return selectedLane;
}
