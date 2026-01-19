#include <stdio.h>
#include <stdint.h>
#include <stdlib.h>

#include "raylib.h"


#include "physac/physac.h"

struct bodies {
    float* x;
    float* y;
    uint32_t length;//length is the max # of bodies
    uint32_t count;//count is the current # of bodies
    uint32_t radius;
    uint32_t padding;//not sure if this is needed
};

int main(void) {
    const int screenWidth = 800;
    const int screenHeight = 450;

    InitWindow(screenWidth, screenHeight, "raylib [core] example - basic window");

    InitPhysics();

    SetPhysicsGravity(0, 1);



    struct bodies bodies;
    bodies.length = 8;
    bodies.x = malloc(sizeof(float)*bodies.length);
    bodies.y = malloc(sizeof(float)*bodies.length);
    bodies.count = 0;
    bodies.radius = 10;

    PhysicsBody floor = CreatePhysicsBodyRectangle((Vector2){ screenWidth/2, screenHeight }, 500, 100, 10);
    floor->enabled = false; // Disable body state to convert it to static (no dynamics, but collisions)


    // Main game loop
    while (!WindowShouldClose())    // Detect window close button or ESC key
    {
        // Update
        //----------------------------------------------------------------------------------
        // TODO: Update your variables here
        //----------------------------------------------------------------------------------

        PhysicsBody ball;
        if (IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) {
            for (int i = 0; i < 10; i++) {
                Vector2 cursor = GetMousePosition();
                ball = CreatePhysicsBodyCircle(cursor, 10.0f, 1.0f);
                bodies.x[bodies.count] = ball->position.x;
                bodies.y[bodies.count] = ball->position.y;
                bodies.count++;
                if (bodies.count == bodies.length) {
                    
                    printf("bodies length: %i\n", bodies.length);
                    bodies.x = realloc(bodies.x, sizeof(float)*(bodies.length + 8));
                    bodies.y = realloc(bodies.y, sizeof(float)*(bodies.length + 8));
                    bodies.length += 8;
                }
            }
        }

        // Draw
        //----------------------------------------------------------------------------------

        BeginDrawing();

            ClearBackground(RAYWHITE);

            DrawText("Congrats! You created your first window!", 190, 200, 20, LIGHTGRAY);
            
            DrawText(TextFormat("FPS: %i", GetFPS()), 10, 10, 20, DARKGRAY);

            DrawText(TextFormat("num bodies: %i", GetPhysicsBodiesCount()), 10, 30, 20, DARKGRAY);

            DrawRectangleV(floor->position, (Vector2) {screenWidth/2, screenHeight}, MAROON);

            
            for (int i = 1; i < GetPhysicsBodiesCount(); i++) {
                Vector2 pos = { .x = bodies.x[i], .y = bodies.y[i] };
                // DrawCircleV(pos, bodies.radius, MAROON);
                DrawCircleV(GetPhysicsBody(i)->position, bodies.radius, MAROON);
            }
        EndDrawing();
        //----------------------------------------------------------------------------------
    }

    
    ClosePhysics();
    // De-Initialization
    //--------------------------------------------------------------------------------------
    CloseWindow();        // Close window and OpenGL context
    //--------------------------------------------------------------------------------------


    return 0;
}