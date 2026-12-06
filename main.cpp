#include "raylib.h"
#include <iostream>
#include <ctime>

using namespace std;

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
    void move() {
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
    int speed = 550;

  public:
    Enemy() {
        position = {GetScreenWidth() + 25 ,GetRandomValue(1, GetScreenHeight() - 1)};
    }
    void move() {
        float dt = GetFrameTime();
        if (position.x > -50) position.x -= speed * dt;
    }
    void draw() {
        DrawRectangleV(position, size, BLUE);
    }
};

int main() {
    InitWindow(0, 0, "Dragon Ball: SEECS");
    SetTargetFPS(60);

    SetRandomSeed(time(0)); // seed is fixed for development. will change it later
    float timeAccumulated = 0;

    Player player;
    Enemy enemies[200];
    int i = -1;
    
    while(!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(RAYWHITE);
        
        timeAccumulated += GetFrameTime();
        if (i == -1 || timeAccumulated > 1) {
            i = (i + 1) % 200;
            timeAccumulated -= 1;
        }
        for (int j =0; j <= i; ++j)
            enemies[j].move();
        player.move();
        DrawText("Dragon Ball SEECS", GetScreenWidth()/2 - 100, 0, 20, DARKBLUE);
        player.draw();
        for (int j =0; j <= i; ++j)
            enemies[j].draw();
        EndDrawing();
    }
    CloseWindow();
    return 0;
}