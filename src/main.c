/*******************************************************************************************
*
* Raylib - LOW OVERHEAD (Direct OpenGL + No Thread Lag)
*
* 1. Renders using rlgl (Raw OpenGL) to skip Raylib function overhead.
* 2. Single-Threaded SoA (Structure of Arrays) for perfect cache usage.
* 3. Safe Spawning to prevent physics explosions at start.
*
********************************************************************************************/

#include "raylib.h"
#include "rlgl.h"  // Required for raw OpenGL commands
#include <math.h>
#include <stdlib.h>
#include <string.h>

// ----------------------------------------------------------------------------------
// CONFIG
// ----------------------------------------------------------------------------------
#define MAX_BALLS 200000 
#define SUB_STEPS 4     // 4 is stable. 8 is overkill for this density.

// ----------------------------------------------------------------------------------
// DATA (Aligned SoA)
// ----------------------------------------------------------------------------------
typedef struct SimState {
    float *x;
    float *y;
    float *vx;
    float *vy;
    unsigned char *r;
    unsigned char *g;
    unsigned char *b;
} SimState;

SimState sim;
int *gridHead = NULL;
int *ballNext = NULL;

int gridW, gridH; 
float cellSize, invCellSize;
int totalCells;
int ballCount = 0;

// Physics
const float RADIUS = 1.0f;
const float DIAMETER = 2.0f;
const float DIAMETER_SQ = 4.0f;
const float GRAVITY = 0.0f;

// ----------------------------------------------------------------------------------
// SETUP
// ----------------------------------------------------------------------------------


// ----------------------------------------------------------------------------------
// SETUP
// ----------------------------------------------------------------------------------
void InitSim(int width, int height) {
    sim.x  = aligned_alloc(64, MAX_BALLS * sizeof(float));
    sim.y  = aligned_alloc(64, MAX_BALLS * sizeof(float));
    sim.vx = aligned_alloc(64, MAX_BALLS * sizeof(float));
    sim.vy = aligned_alloc(64, MAX_BALLS * sizeof(float));
    sim.r  = malloc(MAX_BALLS);
    sim.g  = malloc(MAX_BALLS);
    sim.b  = malloc(MAX_BALLS);
    
    ballNext = aligned_alloc(64, MAX_BALLS * sizeof(int));

    // Optimized Grid Size
    cellSize = DIAMETER; 
    invCellSize = 1.0f / cellSize;
    
    // FIX: Extra padding (+4) handles edge cases where balls are pushed slightly out of bounds
    gridW = (int)(width * invCellSize) + 4;
    gridH = (int)(height * invCellSize) + 4;
    totalCells = gridW * gridH;
    
    gridHead = aligned_alloc(64, totalCells * sizeof(int));
}

// ----------------------------------------------------------------------------------
// PHYSICS (Single Threaded Pipeline)
// ----------------------------------------------------------------------------------
void StepPhysics(float dt, int w, int h) {
    int maxW = w - (int)RADIUS;
    int maxH = h - (int)RADIUS;

    // 1. INTEGRATION
    for (int i = 0; i < ballCount; i++) {
        sim.vy[i] += GRAVITY * dt;
        sim.x[i] += sim.vx[i] * dt;
        sim.y[i] += sim.vy[i] * dt;

        // Hard Bounds
        if (sim.x[i] < RADIUS) { sim.x[i] = RADIUS; sim.vx[i] *= -0.5f; }
        else if (sim.x[i] > maxW) { sim.x[i] = maxW; sim.vx[i] *= -0.5f; }
        
        if (sim.y[i] < RADIUS) { sim.y[i] = RADIUS; sim.vy[i] *= -0.5f; }
        else if (sim.y[i] > maxH) { sim.y[i] = maxH; sim.vy[i] *= -0.5f; }
        
        sim.vx[i] *= 0.995f; 
    }

    // 2. GRID BUILD
    memset(gridHead, -1, totalCells * sizeof(int));

    for (int i = 0; i < ballCount; i++) {
        // Offset by 2 for safety padding
        int cx = (int)(sim.x[i] * invCellSize) + 2;
        int cy = (int)(sim.y[i] * invCellSize) + 2;
        
        // FIX: STRICT CLAMP prevents Segfaults if physics explodes
        if (cx < 0) cx = 0; 
        else if (cx >= gridW - 1) cx = gridW - 2;
        
        if (cy < 0) cy = 0; 
        else if (cy >= gridH - 1) cy = gridH - 2;

        int cell = cy * gridW + cx;
        ballNext[i] = gridHead[cell];
        gridHead[cell] = i;
    }

    

    // 3. COLLISION
    for (int i = 0; i < ballCount; i++) {
        // Re-calculate local grid pos for collision (must match clamp above)
        int cx = (int)(sim.x[i] * invCellSize) + 2;
        int cy = (int)(sim.y[i] * invCellSize) + 2;

        if (cx < 0) cx = 0; else if (cx >= gridW - 1) cx = gridW - 2;
        if (cy < 0) cy = 0; else if (cy >= gridH - 1) cy = gridH - 2;

        int cell = cy * gridW + cx;

        // Standard 9-way check
        // Because of padding/clamping, these are now ALWAYS safe
        int neighbors[] = { 
            cell, cell+1, 
            cell+gridW-1, cell+gridW, cell+gridW+1 
        };

        for (int k = 0; k < 5; k++) {
            int nCell = neighbors[k];
            int j = gridHead[nCell];
            
            while (j != -1) {
                if (j > i) { 
                    float dx = sim.x[i] - sim.x[j];
                    float dy = sim.y[i] - sim.y[j];

                    // Optimization: Check sign bit first to avoid expensive float math?
                    // No, fabsf is fast enough.
                    if (fabsf(dx) < DIAMETER && fabsf(dy) < DIAMETER) {
                        float distSq = dx*dx + dy*dy;
                        if (distSq < DIAMETER_SQ && distSq > 0.0001f) {
                            float dist = sqrtf(distSq);
                            float overlap = 0.5f * (DIAMETER - dist);
                            
                            float nx = dx / dist;
                            float ny = dy / dist;
                            float ox = nx * overlap;
                            float oy = ny * overlap;
                            
                            sim.x[i] += ox; sim.y[i] += oy;
                            sim.x[j] -= ox; sim.y[j] -= oy;

                            float dvx = sim.vx[i] - sim.vx[j];
                            float dvy = sim.vy[i] - sim.vy[j];
                            float vn = dvx * nx + dvy * ny;
                            
                            if (vn < 0) {
                                float imp = -1.2f * vn * 0.5f;
                                float ix = nx * imp;
                                float iy = ny * imp;
                                sim.vx[i] += ix; sim.vy[i] += iy;
                                sim.vx[j] -= ix; sim.vy[j] -= iy;
                            }
                        }
                    }
                }
                j = ballNext[j];
            }
        }
    }
}


// ----------------------------------------------------------------------------------
// MAIN
// ----------------------------------------------------------------------------------
int main(void) {
    const int screenW = 1600;
    const int screenH = 900;
    
    InitSim(screenW, screenH);
    
    // Use VSYNC to keep frame times consistent
    SetConfigFlags(FLAG_VSYNC_HINT); 
    InitWindow(screenW, screenH, "Raylib - Raw OpenGL (Fastest Start)");

    // Pre-load texture info
    Image img = GenImageColor(8, 8, BLANK); 
    ImageDrawCircle(&img, 4, 4, 1, WHITE); 
    Texture2D tex = LoadTextureFromImage(img);
    UnloadImage(img);

    // Initial Safe Spawn
    // Spacing them out prevents the initial "explosion" lag
    int initial = 10000;
    int cols = 150;
    for (int i = 0; i < initial; i++) {
        sim.x[i] = 50 + (i % cols) * 8.0f;
        sim.y[i] = 50 + (i / cols) * 8.0f;
        sim.vx[i] = GetRandomValue(-20, 20);
        sim.vy[i] = GetRandomValue(-20, 20);
        sim.r[i] = (unsigned char)GetRandomValue(50, 255);
        sim.g[i] = (unsigned char)GetRandomValue(50, 255);
        sim.b[i] = 200;
    }
    ballCount = initial;

    while (!WindowShouldClose()) {
        
        if (IsMouseButtonDown(MOUSE_BUTTON_RIGHT)) {
            Vector2 mp = GetMousePosition();
            for(int k=0; k<100; k++) { 
                if(ballCount >= MAX_BALLS) break;
                sim.x[ballCount] = mp.x + GetRandomValue(-5,5);
                sim.y[ballCount] = mp.y + GetRandomValue(-5,5);
                sim.vx[ballCount] = GetRandomValue(-50, 50);
                sim.vy[ballCount] = GetRandomValue(-50, 50);
                sim.r[ballCount] = 255; sim.g[ballCount] = 100; sim.b[ballCount] = 100;
                ballCount++;
            }
        }

        if (IsMouseButtonPressed(MOUSE_BUTTON_MIDDLE)) {
            for(int i=0; i<ballCount; i++) sim.vy[i] -= 800;
        }

        float dt = GetFrameTime();
        if (dt > 0.032f) dt = 0.032f; // Clamp DT
        
        float stepDt = dt / SUB_STEPS;
        for (int s = 0; s < SUB_STEPS; s++) {
            StepPhysics(stepDt, screenW, screenH);
        }

        BeginDrawing();
        ClearBackground(RAYWHITE);
        
        // --- DIRECT OPENGL RENDERING ---
        // This bypasses Raylib's loop overhead.
        // We submit the raw vertex data directly to the GPU.
        
        rlSetTexture(tex.id);
        rlBegin(RL_QUADS);
        
        for (int i = 0; i < ballCount; i++) {
            // Unrolling pointers manually helps the compiler
            float px = sim.x[i] - 4;
            float py = sim.y[i] - 4;
            
            rlColor4ub(sim.r[i], sim.g[i], sim.b[i], 255);
            
            // Define Quad Vertices directly
            rlTexCoord2f(0.0f, 0.0f); rlVertex2f(px, py);
            rlTexCoord2f(0.0f, 1.0f); rlVertex2f(px, py + 8);
            rlTexCoord2f(1.0f, 1.0f); rlVertex2f(px + 8, py + 8);
            rlTexCoord2f(1.0f, 0.0f); rlVertex2f(px + 8, py);
        }
        
        rlEnd();
        rlSetTexture(0); // Unbind

        DrawFPS(10, 10);
        DrawText(TextFormat("Balls: %d", ballCount), 10, 30, 20, DARKGRAY);
        
        EndDrawing();
    }

    free(sim.x); free(sim.y); free(sim.vx); free(sim.vy);
    free(sim.r); free(sim.g); free(sim.b);
    free(gridHead); free(ballNext);
    UnloadTexture(tex);
    CloseWindow();
    return 0;
}