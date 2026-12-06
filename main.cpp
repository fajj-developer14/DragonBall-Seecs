#include "raylib.h"
#include <iostream>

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

int main() {
    InitWindow(0, 0, "Dragon Ball: SEECS");
    SetTargetFPS(60);

    Player player;
    
    while(!WindowShouldClose()) {
        BeginDrawing();
        ClearBackground(RAYWHITE);

        DrawText("Dragon Ball SEECS", GetScreenWidth()/2 - 100, 0, 20, DARKBLUE);
        player.move();
        player.draw();

        EndDrawing();
    }
    CloseWindow();
    return 0;
}