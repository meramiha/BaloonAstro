#include "raylib.h"
#include "raymath.h"

#define WINDOW_WIDTH 800
#define WINDOW_HEIGHT 600




int main(void) {
    InitWindow(WINDOW_WIDTH, WINDOW_HEIGHT, "main");
        
    while (!WindowShouldClose()) {
        BeginDrawing();
        
        // TODO
        
        EndDrawing();
    }
    CloseWindow();
    return 0;
}
