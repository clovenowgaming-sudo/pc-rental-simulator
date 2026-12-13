#pragma once
#include <vector>
#include <GLES2/gl2.h>
#include "mathutil.h"
#include "model.h"

enum class StationState { EMPTY, WALKING_IN, USING, DONE };

struct Station {
    Vec3 pos;
    int level = 1;              // 1..5
    StationState state = StationState::EMPTY;
    float timer = 0.0f;
    float useDuration = 6.0f;
    Vec3 customerPos;
    long pendingMoney = 0;
};

struct Dirt {
    float x, z;
};

class Game {
public:
    void Init();
    void Resize(int width, int height);
    void Update(float dt);
    void Render();
    void OnTouchDown(float x, float y);

private:
    std::vector<Station> stations;
    std::vector<Dirt> dirts;
    int placeLevel = 1;
    long money = 500;
    float spawnTimer = 1.0f;
    float dirtTimer = 2.0f;

    int screenW = 1280, screenH = 720;

    GLuint program = 0;
    GLuint vbo = 0;
    GLint u_mvp = -1;

    Mat4 proj, view;
    VertexList sceneVerts, hudVerts;

    void BuildScene();
    void BuildHud();
    void UnlockStationsForLevel();
    void TrySpawnCustomer();
    void TrySpawnDirt(float dt);
    void UpgradePlace();
    void UpgradeStation(int idx);
    void CollectStation(int idx);
    void CleanDirt(int idx);

    bool WorldToScreen(const Vec3& world, float& sx, float& sy);
    long StationUpgradeCost(int idx) const;
    long PlaceUpgradeCost() const;
    int MaxStations() const;
};
