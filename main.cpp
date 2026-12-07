#include "raylib.h"
#include <iostream>
#include <ctime>

using namespace std;


//function to generate random float;
float GetRandomFloat(float min, float max) {
    float scale = static_cast<float>(GetRandomValue(0, 1000000)) / 1000000.0f;
    return min + scale * (max - min);
}

class Player {
  private:
    Vector2 position;
    int radiusX = 15;
    int radiusY = 25;
    int speed = 350;     //400 px per second

  public:
    Player() {
        position = {20, static_cast<float>(GetScreenHeight()/2)};   //to place the player in the middle
    }
    void update() {
        float dt = GetFrameTime();   //get the time duration from the last frame in seconds
        if (IsKeyDown(KEY_W) && (position.y - speed*dt - radiusY - 1) > 0)  position.y -= speed * dt;
        if (IsKeyDown(KEY_S) && (position.y + speed*dt + radiusY + 1) < GetScreenHeight()) position.y += speed * dt;
        if (IsKeyDown(KEY_A) && (position.x - speed*dt - radiusX - 1) > 0) position.x -= speed * dt;
        if (IsKeyDown(KEY_D) && (position.x + speed*dt + radiusX + 1) < GetScreenWidth()) position.x += speed * dt;
    }
    void draw() {
        DrawEllipseV(position, radiusX, radiusY, RED);
    }
};

class Enemy{
  private:
    Vector2 position;
    Vector2 size = {20, 40};
    float speed;
    bool isActive;

  public:
    Enemy() {  // empty constructor needed for array 
        position = {GetScreenWidth() + 25, GetRandomValue(1, GetScreenHeight() - 20)};
        isActive = false;
    }
    void initialize(float speedVal) {
        speed = speedVal;
        position = {GetScreenWidth() + 25, GetRandomValue(1, GetScreenHeight() - 20)};
        isActive = true;
    }
    void update() {
        float dt = GetFrameTime();
        position.x -= speed * dt;  //change this later as well
        if (position.x < -30) isActive = false;
    }
    void draw() {
        DrawRectangleV(position, size, BLUE);
    }
    bool getIsActive() {
        return isActive;
    }
};

class EnemyManager {
    private:
        Enemy enemyPool[30];
        float maxSpawnTime = 1.75;
        float minSpawnTime = 0.5;
        float maxSpeed = 1000;
        float minSpeed = 400;
        float accumulatedTime = 0;
    public:
        void spawn() {
            accumulatedTime += GetFrameTime();
            float spawnTime = GetRandomFloat(minSpawnTime, maxSpawnTime);
            while (accumulatedTime >= spawnTime) {
                for(int i =0; i < 30; ++i) {
                    if (!enemyPool[i].getIsActive()) {
                        enemyPool[i].initialize(GetRandomValue(minSpeed, maxSpeed));
                        break;
                    }
                }
                accumulatedTime -= spawnTime;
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


int main() {
    InitWindow(0, 0, "Dragon Ball: SEECS");
    SetTargetFPS(60);

    SetRandomSeed(time(0)); // seed is fixed for development. will change it later

    Player player;
    EnemyManager enemies;
    
    while(!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(RAYWHITE);
        
       
        enemies.spawn();
        player.update();
        enemies.update();
        DrawText("Dragon Ball SEECS", GetScreenWidth()/2 - 100, 0, 20, DARKBLUE);
        player.draw();
        enemies.draw();
        EndDrawing();
    }
    CloseWindow();
    return 0;
}