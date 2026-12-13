#include "game.h"
#include "shader.h"
#include <cstdlib>
#include <cmath>

static const Vec3 LEVEL_COLOR[6] = {
    {0.50f, 0.50f, 0.55f}, // unused (index 0)
    {0.55f, 0.57f, 0.62f}, // lvl1 gray
    {0.25f, 0.55f, 0.95f}, // lvl2 blue
    {0.25f, 0.85f, 0.45f}, // lvl3 green
    {0.65f, 0.35f, 0.95f}, // lvl4 purple
    {0.95f, 0.75f, 0.15f}, // lvl5 gold
};

static float frand() { return (float)rand() / (float)RAND_MAX; }

static Vec3 StationGridPos(int index) {
    int col = index % 4;
    int row = index / 4;
    float x = -3.6f + col * 2.4f;
    float z = -1.5f - row * 2.6f;
    return Vec3(x, 0.0f, z);
}

static const Vec3 ENTRANCE_POS(0.0f, 0.0f, 3.5f);

void Game::Init() {
    glGenBuffers(1, &vbo);

    static const char* VS = R"(
        attribute vec3 a_position;
        attribute vec3 a_color;
        uniform mat4 u_mvp;
        varying vec3 v_color;
        void main() {
            gl_Position = u_mvp * vec4(a_position, 1.0);
            v_color = a_color;
        }
    )";
    static const char* FS = R"(
        precision mediump float;
        varying vec3 v_color;
        void main() {
            gl_FragColor = vec4(v_color, 1.0);
        }
    )";
    program = CreateProgram(VS, FS);
    u_mvp = glGetUniformLocation(program, "u_mvp");

    money = 500;
    placeLevel = 1;
    UnlockStationsForLevel();
}

int Game::MaxStations() const { return 8; }

void Game::UnlockStationsForLevel() {
    int desired = placeLevel + 2;
    if (desired > MaxStations()) desired = MaxStations();
    while ((int)stations.size() < desired) {
        Station st;
        st.pos = StationGridPos((int)stations.size());
        stations.push_back(st);
    }
}

void Game::Resize(int w, int h) {
    screenW = w; screenH = h;
    float aspect = (float)w / (float)h;
    proj = Mat4::perspective(45.0f * 3.14159265f / 180.0f, aspect, 0.1f, 100.0f);
    view = Mat4::lookAt(Vec3(0.0f, 7.5f, 9.0f), Vec3(0.0f, 0.0f, -0.5f), Vec3(0.0f, 1.0f, 0.0f));
}

long Game::StationUpgradeCost(int idx) const {
    int lvl = stations[idx].level;
    return 60L * lvl * lvl + 40L;
}

long Game::PlaceUpgradeCost() const {
    return 300L * placeLevel * placeLevel + 200L;
}

void Game::TrySpawnCustomer() {
    for (auto& s : stations) {
        if (s.state == StationState::EMPTY) {
            s.state = StationState::WALKING_IN;
            s.customerPos = ENTRANCE_POS;
            return;
        }
    }
}

void Game::TrySpawnDirt(float dt) {
    dirtTimer -= dt;
    if (dirtTimer <= 0.0f) {
        if ((int)dirts.size() < 14) {
            Dirt d;
            d.x = -4.0f + frand() * 8.0f;
            d.z = -6.0f + frand() * 9.0f;
            dirts.push_back(d);
        }
        dirtTimer = 3.0f + frand() * 4.0f;
    }
}

void Game::Update(float dt) {
    spawnTimer -= dt;
    if (spawnTimer <= 0.0f) {
        float cleanliness = clampf(1.0f - (float)dirts.size() / 12.0f, 0.15f, 1.0f);
        float interval = 6.0f / (0.6f + placeLevel * 0.35f);
        interval *= (1.6f - cleanliness * 0.6f);
        if (interval < 1.5f) interval = 1.5f;
        TrySpawnCustomer();
        spawnTimer = interval;
    }
    TrySpawnDirt(dt);

    for (auto& s : stations) {
        if (s.state == StationState::WALKING_IN) {
            Vec3 dir = s.pos - s.customerPos;
            float dist = std::sqrt(dir.x * dir.x + dir.z * dir.z);
            if (dist < 0.08f) {
                s.state = StationState::USING;
                s.timer = 0.0f;
                s.useDuration = fmaxf(2.0f, 6.0f - s.level * 0.6f);
            } else {
                float speed = 2.2f;
                float t = fminf(1.0f, speed * dt / dist);
                s.customerPos = lerp(s.customerPos, s.pos, t);
            }
        } else if (s.state == StationState::USING) {
            s.timer += dt;
            if (s.timer >= s.useDuration) {
                s.state = StationState::DONE;
                s.pendingMoney = 20 + s.level * 15;
            }
        }
    }
}

void Game::UpgradeStation(int idx) {
    long cost = StationUpgradeCost(idx);
    Station& s = stations[idx];
    if (s.level < 5 && money >= cost) {
        money -= cost;
        s.level++;
    }
}

void Game::UpgradePlace() {
    long cost = PlaceUpgradeCost();
    if (placeLevel < 6 && money >= cost) {
        money -= cost;
        placeLevel++;
        UnlockStationsForLevel();
    }
}

void Game::CollectStation(int idx) {
    Station& s = stations[idx];
    money += s.pendingMoney;
    s.pendingMoney = 0;
    s.state = StationState::EMPTY;
}

void Game::CleanDirt(int idx) {
    money += 2;
    dirts.erase(dirts.begin() + idx);
}

static bool ProjectPoint(const Mat4& mvp, const Vec3& p, float sw, float sh, float& outX, float& outY) {
    float x = mvp.m[0] * p.x + mvp.m[4] * p.y + mvp.m[8]  * p.z + mvp.m[12];
    float y = mvp.m[1] * p.x + mvp.m[5] * p.y + mvp.m[9]  * p.z + mvp.m[13];
    float w = mvp.m[3] * p.x + mvp.m[7] * p.y + mvp.m[11] * p.z + mvp.m[15];
    if (w <= 0.0001f) return false;
    outX = ((x / w) * 0.5f + 0.5f) * sw;
    outY = (1.0f - ((y / w) * 0.5f + 0.5f)) * sh;
    return true;
}

bool Game::WorldToScreen(const Vec3& world, float& sx, float& sy) {
    Mat4 mvp = Mat4::multiply(proj, view);
    return ProjectPoint(mvp, world, (float)screenW, (float)screenH, sx, sy);
}

void Game::OnTouchDown(float x, float y) {
    float btnW = 230.0f, btnH = 80.0f;
    float btnX = screenW - btnW - 20.0f, btnY = 20.0f;
    if (x >= btnX && x <= btnX + btnW && y >= btnY && y <= btnY + btnH) {
        UpgradePlace();
        return;
    }

    for (int i = (int)dirts.size() - 1; i >= 0; i--) {
        float sx, sy;
        if (WorldToScreen(Vec3(dirts[i].x, 0.05f, dirts[i].z), sx, sy)) {
            float d = std::sqrt((sx - x) * (sx - x) + (sy - y) * (sy - y));
            if (d < 50.0f) { CleanDirt(i); return; }
        }
    }

    for (int i = 0; i < (int)stations.size(); i++) {
        float sx, sy;
        Vec3 hit = stations[i].pos + Vec3(0.0f, 0.9f, 0.0f);
        if (WorldToScreen(hit, sx, sy)) {
            float d = std::sqrt((sx - x) * (sx - x) + (sy - y) * (sy - y));
            if (d < 90.0f) {
                if (stations[i].state == StationState::DONE) CollectStation(i);
                else UpgradeStation(i);
                return;
            }
        }
    }
}

void Game::BuildScene() {
    sceneVerts.clear();

    AddFloorQuad(sceneVerts, 0.0f, -2.0f, 12.0f, 14.0f, 0.0f, Vec3(0.22f, 0.24f, 0.28f));
    AddBox(sceneVerts, Vec3(0.0f, 1.5f, -6.9f), Vec3(12.0f, 3.0f, 0.2f), Vec3(0.30f, 0.32f, 0.38f));   // back wall
    AddBox(sceneVerts, Vec3(-5.9f, 1.5f, -2.0f), Vec3(0.2f, 3.0f, 14.0f), Vec3(0.27f, 0.29f, 0.34f));  // left wall
    AddFloorQuad(sceneVerts, 0.0f, 4.0f, 2.0f, 1.0f, 0.01f, Vec3(0.45f, 0.35f, 0.15f));                // entrance mat

    for (auto& d : dirts) {
        AddBox(sceneVerts, Vec3(d.x, 0.03f, d.z), Vec3(0.3f, 0.03f, 0.3f), Vec3(0.28f, 0.2f, 0.08f));
    }

    for (auto& s : stations) {
        AddBox(sceneVerts, s.pos + Vec3(0, 0.3f, 0), Vec3(1.3f, 0.6f, 0.8f), Vec3(0.42f, 0.30f, 0.18f)); // desk
        AddBox(sceneVerts, s.pos + Vec3(0, 0.8f, -0.25f), Vec3(0.55f, 0.45f, 0.08f), LEVEL_COLOR[s.level]); // monitor

        if (s.state == StationState::DONE) {
            AddBox(sceneVerts, s.pos + Vec3(0, 1.5f, 0), Vec3(0.25f, 0.25f, 0.25f), Vec3(1.0f, 0.85f, 0.1f)); // collect glow
        }

        if (s.state == StationState::WALKING_IN || s.state == StationState::USING) {
            Vec3 cp = s.customerPos;
            AddBox(sceneVerts, cp + Vec3(0, 0.5f, 0.5f), Vec3(0.35f, 0.6f, 0.3f), Vec3(0.3f, 0.5f, 0.8f));  // body
            AddBox(sceneVerts, cp + Vec3(0, 0.95f, 0.5f), Vec3(0.28f, 0.28f, 0.28f), Vec3(0.85f, 0.7f, 0.55f)); // head
        }
    }
}

void Game::BuildHud() {
    hudVerts.clear();

    AddRect2D(hudVerts, 0, 0, (float)screenW, 90, Vec3(0.08f, 0.08f, 0.1f));
    AddNumber2D(hudVerts, money, 260, 18, 54, Vec3(0.95f, 0.85f, 0.2f));

    for (int i = 0; i < placeLevel; i++) {
        AddRect2D(hudVerts, 300 + i * 26, 32, 18, 26, Vec3(0.3f, 0.75f, 0.95f));
    }

    float cleanliness = clampf(1.0f - (float)dirts.size() / 12.0f, 0.0f, 1.0f);
    Vec3 cleanColor = cleanliness > 0.6f ? Vec3(0.3f, 0.85f, 0.3f)
                     : (cleanliness > 0.3f ? Vec3(0.9f, 0.8f, 0.2f) : Vec3(0.9f, 0.25f, 0.25f));
    AddRect2D(hudVerts, 20, screenH - 40.0f, 200, 20, Vec3(0.15f, 0.15f, 0.17f));
    AddRect2D(hudVerts, 20, screenH - 40.0f, 200 * cleanliness, 20, cleanColor);

    float btnW = 230.0f, btnH = 80.0f;
    float btnX = screenW - btnW - 20.0f, btnY = 20.0f;
    bool afford = money >= PlaceUpgradeCost();
    AddRect2D(hudVerts, btnX, btnY, btnW, btnH, afford ? Vec3(0.2f, 0.45f, 0.85f) : Vec3(0.25f, 0.25f, 0.28f));
    AddNumber2D(hudVerts, PlaceUpgradeCost(), btnX + btnW - 15, btnY + 14, 36, Vec3(1, 1, 1));
}

static void UploadAndDraw(GLuint vbo, GLint u_mvp, const Mat4& mvp, const VertexList& verts) {
    if (verts.empty()) return;
    glBindBuffer(GL_ARRAY_BUFFER, vbo);
    glBufferData(GL_ARRAY_BUFFER, verts.size() * sizeof(Vertex), verts.data(), GL_DYNAMIC_DRAW);
    glEnableVertexAttribArray(0);
    glEnableVertexAttribArray(1);
    glVertexAttribPointer(0, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)0);
    glVertexAttribPointer(1, 3, GL_FLOAT, GL_FALSE, sizeof(Vertex), (void*)(sizeof(float) * 3));
    glUniformMatrix4fv(u_mvp, 1, GL_FALSE, mvp.m);
    glDrawArrays(GL_TRIANGLES, 0, (GLsizei)verts.size());
}

void Game::Render() {
    glViewport(0, 0, screenW, screenH);
    glClearColor(0.05f, 0.05f, 0.08f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);
    glUseProgram(program);

    BuildScene();
    glEnable(GL_DEPTH_TEST);
    Mat4 mvp3d = Mat4::multiply(proj, view);
    UploadAndDraw(vbo, u_mvp, mvp3d, sceneVerts);

    BuildHud();
    glDisable(GL_DEPTH_TEST);
    Mat4 mvpHud = Mat4::ortho(0, (float)screenW, (float)screenH, 0, -1, 1);
    UploadAndDraw(vbo, u_mvp, mvpHud, hudVerts);
}
