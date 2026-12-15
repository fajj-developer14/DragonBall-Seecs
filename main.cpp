#include "raylib.h"
#include <iostream>
#include <ctime>
#include <assert.h>

using namespace std;

struct Circle {
    Vector2 centre;
    float radius;
};

//function to generate random float;
float GetRandomFloat(float min, float max) {
    float scale = static_cast<float>(GetRandomValue(0, 1000000)) / 1000000.0f;
    return min + scale * (max - min);
}

enum AttackType {deathBeam, kamehameha, spiritBall};

struct enemyAttackConfig {
    AttackType attackType;
    float speed;
    int width;
    int height;
    int radius;
    int damage;
};

struct enemyConfig {
    AttackType attackType;
    Vector2 position;
    int width;
    int height;
    int health;
    int attackNum;
    float cooldown;
    bool isActive;
};

class PlayerAttack 
{
    private:
        Vector2 position;
        int radius;
        float speed;
        int damage;
        bool isActive = false;
    public:
        void initialize(Vector2 pos, int r, float speedVal, int damageVal) {
            position = pos;
            radius = r;
            speed = speedVal;
            damage = damageVal;
            isActive = true;
        }
        bool getIsActive() {
            return isActive;
        }
        void update() {
            position.x += speed * GetFrameTime();
            if (position.x > GetScreenWidth() + 50) isActive = false;
        }
        void draw() {
            DrawCircleV(position, radius, ORANGE);
        }
        Circle getCircularHitbox() {
            return Circle{position, radius};
        }
};


class Player {
  private:
    Vector2 position;
    int radiusX = 15;
    int radiusY = 35;
    int speed = 400;     //400 px per second
    float coolDown = 1.5;
    float timer = 0;
    int attackDamage = 30;
    float attackSpeed = 500;
    int attackRadius = 20;
    PlayerAttack attackPool[10];


  public:
    Player() {
        position = {radiusX+10, static_cast<float>(GetScreenHeight()/2)};   //to place the player in the middle
    }
    void attack() {
        for (int i = 0; i < 10; ++i) {
            if (!attackPool[i].getIsActive()) {
                attackPool[i].initialize({position.x+radiusX+10, position.y}, attackRadius, attackSpeed, attackDamage);
                break;
            }
        }
    }
    void update() {
        float dt = GetFrameTime();   //get the time duration from the last frame in seconds
        timer += dt;
        if (IsKeyDown(KEY_W) && (position.y - speed*dt - radiusY - 1) > 0)  position.y -= speed * dt;
        if (IsKeyDown(KEY_S) && (position.y + speed*dt + radiusY + 1) < GetScreenHeight()) position.y += speed * dt;
        // if (IsKeyDown(KEY_A) && (position.x - speed*dt - radiusX - 1) > 0) position.x -= speed * dt;
        // if (IsKeyDown(KEY_D) && (position.x + speed*dt + radiusX + 1) < GetScreenWidth()) position.x += speed * dt;
        while (IsKeyDown(KEY_ENTER) && timer > coolDown)
        {
            attack();
            timer -= coolDown;
        }
        for (int i =0; i < 10; ++i) {
            if (attackPool[i].getIsActive()) {
                attackPool[i].update();
            }
        }
    }
    void draw() {
        DrawEllipseV(position, radiusX, radiusY, RED);
        for (int i =0; i < 10; ++i) {
            if (attackPool[i].getIsActive()) {
                attackPool[i].draw();
            }
        }
    }
};


class EnemyAttack{
  private:
    Vector2 position;
    enemyAttackConfig config;
    bool isActive;
  public:
    EnemyAttack() {  // empty constructor needed for array 
        isActive = false;
    }
    void initialize(enemyAttackConfig c, Vector2 pos) {
        config = c;
        position = pos;
        isActive = false;
    }
    void activate() {
        isActive = true;
    }
    void update() {
        float dt = GetFrameTime();
        position.x -= config.speed * dt;  //change this later as well
        if (position.x < -100) isActive = false;
    }
    void draw() {
        if (config.attackType == spiritBall) {
            DrawCircleV(position, config.radius, RED);
        }
        else {
            DrawRectangle(position.x, position.y, config.width, config.height, BLUE);
        }
    }
    bool getIsActive() {
        return isActive;
    }
    AttackType getAttackType() {
        return config.attackType;
    }
    Rectangle getRectangularHitbox() {
        assert(config.attackType != spiritBall);
        return Rectangle{position.x, position.y, config.width, config.height};
    }
    Circle getCircularHitbox() {
        assert(config.attackType == spiritBall);
        return Circle{position, config.radius};
    }
};

class EnemyAttackManager {
    private:
        enemyAttackConfig dBeam = {deathBeam, 2000, 200, 25, -1, 30};
        enemyAttackConfig kamehamehaWave = {kamehameha, 1500, 150, 25, -1, 20 };
        enemyAttackConfig spiritB = {spiritBall, 1000, -1, -1, 25, 15 };
        enemyAttackConfig configs[3] = {dBeam, kamehamehaWave, spiritB};
        EnemyAttack enemyPool[30];

    public:
        bool checkCollisionOfAttacks(EnemyAttack& attack1, EnemyAttack& attack2) {
            if(attack1.getAttackType() == spiritBall) {
                Circle circle1 = attack1.getCircularHitbox();
                if (attack2.getAttackType() == spiritBall) {
                    Circle circle2 = attack2.getCircularHitbox();
                    return CheckCollisionCircles(circle1.centre, circle1.radius , circle2.centre, circle2.radius);
                }
            return CheckCollisionCircleRec(circle1.centre, circle1.radius, attack2.getRectangularHitbox());    
            } 
            else if (attack2.getAttackType() == spiritBall) {
                    Circle circle2 = attack2.getCircularHitbox();
                    return CheckCollisionCircleRec(circle2.centre, circle2.radius, attack1.getRectangularHitbox());
                }
            return CheckCollisionRecs(attack1.getRectangularHitbox(), attack2.getRectangularHitbox());
        }

        void spawn(AttackType attackType, int numOfAttacks) {
            int count = 0;
            Vector2 position;
            for(int i = 0; i < 30 && count < numOfAttacks; ++i) {
                bool isUnique = true;
                if (!enemyPool[i].getIsActive()) {
                    position = {GetScreenWidth() + 25, GetRandomValue(1, GetScreenHeight() - 20)};
                    enemyPool[i].initialize(configs[attackType], position);

                    for (int j = 0; j < 30; ++j) {
                        if (enemyPool[j].getIsActive() && checkCollisionOfAttacks(enemyPool[i], enemyPool[j])) {
                            isUnique = false;
                            break;
                        }
                    }
                    if (isUnique) {
                        enemyPool[i].activate();
                        ++count;
                    }
                }
            }
        }
        void update() {
            for(int i = 0; i < 30; ++i) {
                if (enemyPool[i].getIsActive()) {
                    enemyPool[i].update();
                }
            }
        }
        void draw() {
            for(int i = 0; i < 30; ++i) {
                if (enemyPool[i].getIsActive()) {
                    enemyPool[i].draw();
                }
            }
        }
};

class Enemy 
{
    private:
        enemyConfig config;
        float timer;
        bool isActive;
    public:
        Enemy(enemyConfig c) : config(c) {
            timer = 0;
            isActive = true;
        }
        void Attack(EnemyAttackManager &attackManager) {
            attackManager.spawn(config.attackType, config.attackNum);
        }
        void update(EnemyAttackManager &attackManager) {
            timer += GetFrameTime();
            while (timer > config.cooldown) {
                Attack(attackManager);
                timer -= config.cooldown;
            }
        }
        bool getIsActive() {
            return isActive;
        }
        void draw() {
            Vector2 size = {config.width, config.height};
            Vector2 pos = {config.position.x - config.width / 2.0f, config.position.y - config.height / 2.0f};
            DrawRectangleV(pos, size, GREEN);
        }
};

class EnemyManager
{
    private:
        enemyConfig friezaConfig = {deathBeam, {GetScreenWidth()-70, GetScreenHeight() * 0.20f}, 40, 100, 200, 2, 4.0};
        enemyConfig cellConfig = {kamehameha, {GetScreenWidth()-70, GetScreenHeight() * 0.50f}, 40, 100, 100, 1, 0.5};
        enemyConfig buuConfig = {spiritBall, {GetScreenWidth()-70, GetScreenHeight() * 0.80f}, 40, 100, 150, 4, 1.3};
        EnemyAttackManager& attackManager;
        Enemy enemies[3] = {Enemy(friezaConfig), Enemy(cellConfig), Enemy(buuConfig)};

    public:
        EnemyManager(EnemyAttackManager& e) : attackManager(e) {}
        void update() {
            for (int i = 0; i < 3; ++i) {
                if (enemies[i].getIsActive()) {
                    enemies[i].update(attackManager);
                }
            }
            attackManager.update();
        }
        void draw() {
            for (int i = 0; i < 3; ++i) {
                if (enemies[i].getIsActive()) {
                    enemies[i].draw();
                }
            }
            attackManager.draw();
        }       
};


int main() {
    InitWindow(0, 0, "Dragon Ball: SEECS");
    SetTargetFPS(60);

    SetRandomSeed(time(0)); // seed is fixed for development. will change it later

    Player player;
    EnemyAttackManager attackManager;
    EnemyManager enemies(attackManager);
    
    while(!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(RAYWHITE);
         
        enemies.update();
        player.update();
        DrawText("Dragon Ball SEECS", GetScreenWidth()/2 - 100, 0, 20, DARKBLUE);
        player.draw();
        enemies.draw();
        EndDrawing();
    }
    CloseWindow();
    return 0;
}