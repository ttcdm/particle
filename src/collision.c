#include "collision.h"

#include <stdio.h>

void check_collision(Vector2 c1, Vector2 c2, float r1, float r2) {
    if (c1.x < c2.x + r2 && c1.x + r1 > c2.x && c1.y < c2.y + r2 && c1.y + r1 > c2.y) {
        printf("collision\n");
    }
}