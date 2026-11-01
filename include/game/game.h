#pragma once
#include <random>
#include <vector>
#include "credits.h"
#include "lane.h"
class Game{
    public:
    Game(unsigned seed = 0);
    void startGame();
    void update(float time);
    void pauseGame();
    void resumeGame();
    void restartGame();
    void mainMenu();
    void selectLane(int laneIndex);
    // Player type: 0 melee, 1 ranged, 2 defense.
    bool placePlayer(int type);
    bool isUnlocked(int type);
    int getPrice(int type);
    int getMoney();
    int getWave();
    int getSpawned();
    int getWaveSize();
    int getEnemyCount();
    float getTime();
    float getCutsceneTime();
    int getPhase();
    Lane& getLane(int laneIndex);
    std::vector<int> getSelectedLanes();

    private:
    std::vector<Lane> lanes;
    float timer = 0;
    Credits credit;
    std::vector<int> selectedLane;
    int wave = 1;
    int enemiesSpawned = 0;
    // Phase: 0 menu, 1 cutscene, 2 playing, 3 paused, 4 won, 5 lost.
    int phase = 0;
    float accumulator = 0;
    float spawnTimer = 0;
    float cutsceneTimer = 0;
    // Enemy type: 0 upper ranged, 1 lower ranged, 2 hard melee.
    std::vector<int> waveOrder;
    std::mt19937 random;
    void resetSession();
    void prepareWave();
    void spawnEnemy();
    void step(float time);
};
