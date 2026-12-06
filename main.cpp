#include "raylib.h"
#include <iostream>

using namespace std;
int main() {

    InitWindow(0, 0, "Dragon Ball: SEECS");
    SetTargetFPS(60);

    while(!WindowShouldClose()) {
        BeginDrawing();
        
        ClearBackground(RAYWHITE);
        DrawText("Dragon Ball SEECS", 400, 250, 20, DARKBLUE);
        DrawText("Press esc to exit", 400, 350, 20, DARKBLUE);


        EndDrawing();
    }
    CloseWindow();
    return 0;
}