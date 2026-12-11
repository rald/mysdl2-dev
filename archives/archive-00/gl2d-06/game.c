#include "gl2d.h"
#include <SDL_scancode.h>
#include <stdio.h>

#define SCREEN_W 640
#define SCREEN_H 480
#define MAX_POPS 24

typedef struct {
    int x;
    int y;
    int r;
    SweetColor color;
    bool active;
} CandyPop;

int main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    if (!glScreenInit(SCREEN_W, SCREEN_H, "gl2d Sweetie-16 Showcase")) {
        fprintf(stderr, "Failed to initialize gl2d screen.\n");
        return 1;
    }

    glMusicStart();

    int px = SCREEN_W / 2;
    int py = SCREEN_H / 2;
    int speed = 4;
    int score = 0;

    CandyPop pops[MAX_POPS] = {0};
    for (int i = 0; i < MAX_POPS; i++) {
        pops[i].x = 60 + ((i * 73) % (SCREEN_W - 120));
        pops[i].y = 70 + ((i * 59) % (SCREEN_H - 140));
        pops[i].r = 10 + (i % 8);
        pops[i].color = (SweetColor)(SWEET_RASPBERRY + (i % 9));
        pops[i].active = true;
    }

    while (glFrameBegin(SWEET_LICORICE)) {
        /* Keyboard movement */
        if (glKeyDown(SDL_SCANCODE_LEFT)  || glKeyDown(SDL_SCANCODE_A)) px -= speed;
        if (glKeyDown(SDL_SCANCODE_RIGHT) || glKeyDown(SDL_SCANCODE_D)) px += speed;
        if (glKeyDown(SDL_SCANCODE_UP)    || glKeyDown(SDL_SCANCODE_W)) py -= speed;
        if (glKeyDown(SDL_SCANCODE_DOWN)  || glKeyDown(SDL_SCANCODE_S)) py += speed;

        if (glKeyPressed(SDL_SCANCODE_SPACE)) {
            score += 10;
            glPlaySfx(GL_SFX_BONUS);
        }
        if (glKeyPressed(SDL_SCANCODE_M)) {
            glMusicSetMuted(!glMusicIsMuted());
        }
        if (glKeyPressed(SDL_SCANCODE_ESCAPE)) {
            break;
        }

        if (px < 20) px = 20;
        if (px > SCREEN_W - 20) px = SCREEN_W - 20;
        if (py < 45) py = 45;
        if (py > SCREEN_H - 45) py = SCREEN_H - 45;

        glMouseState mouse = glGetMouse();

        /* Left click spawns a new candy pop; right click clears pops */
        if (mouse.left_pressed) {
            for (int i = 0; i < MAX_POPS; i++) {
                if (!pops[i].active) {
                    pops[i].x = mouse.x;
                    pops[i].y = mouse.y;
                    pops[i].r = 12;
                    pops[i].color = (SweetColor)(SWEET_APRICOT + (score % 8));
                    pops[i].active = true;
                    glPlaySfx(GL_SFX_SPAWN);
                    break;
                }
            }
        }
        if (mouse.right_pressed) {
            bool any_cleared = false;
            for (int i = 0; i < MAX_POPS; i++) {
                if (pops[i].active) {
                    pops[i].active = false;
                    any_cleared = true;
                }
            }
            if (any_cleared) {
                glPlaySfx(GL_SFX_CLEAR);
            }
        }

        /* Background pixel stars via glPset */
        glSetColor(SWEET_CHAI);
        for (int s = 0; s < 80; s++) {
            int sx = (s * 97 + 19) % SCREEN_W;
            int sy = (s * 53 + 29) % SCREEN_H;
            glPset(sx, sy);
        }

        /* Arena frame using glRect and glFillRect */
        glSetColor(SWEET_ESPRESSO);
        glFillRect(12, 32, SCREEN_W - 24, SCREEN_H - 44);
        glSetColor(SWEET_COTTON_CANDY);
        glRect(12, 32, SCREEN_W - 24, SCREEN_H - 44);

        /* Candy targets via glFillCircle and glCircle */
        for (int i = 0; i < MAX_POPS; i++) {
            if (!pops[i].active) continue;

            int dx_p = px - pops[i].x;
            int dy_p = py - pops[i].y;
            int dist_sq = dx_p * dx_p + dy_p * dy_p;
            int hit_r = pops[i].r + 14;

            if (dist_sq <= hit_r * hit_r) {
                pops[i].active = false;
                score += 25;
                glPlaySfx(GL_SFX_POP);
                continue;
            }

            glSetColor(pops[i].color);
            glFillCircle(pops[i].x, pops[i].y, pops[i].r);
            glSetColor(SWEET_VANILLA_CREAM);
            glCircle(pops[i].x, pops[i].y, pops[i].r);

            /* Aim line from player to nearest active candy */
            glSetColor(SWEET_SPEARMINT);
            glLine(px, py, pops[i].x, pops[i].y);
        }

        /* Player marker */
        glSetColor(SWEET_CARAMEL);
        glFillCircle(px, py, 14);
        glSetColor(SWEET_LICORICE);
        glCircle(px, py, 14);
        glSetColor(SWEET_MARSHMALLOW);
        glPset(px, py);

        /* Crosshair at mouse position */
        glSetColor(SWEET_LIME_DROP);
        glCircle(mouse.x, mouse.y, 7);
        glLine(mouse.x - 11, mouse.y, mouse.x + 11, mouse.y);
        glLine(mouse.x, mouse.y - 11, mouse.x, mouse.y + 11);

        /* HUD text via glPrint */
        char hud[112];
        snprintf(
            hud,
            sizeof(hud),
            "SCORE:%d  MOUSE:%d,%d  AUDIO:%s",
            score,
            mouse.x,
            mouse.y,
            glMusicIsMuted() ? "MUTED" : "ON"
        );
        glPrint(16, 12, hud, SWEET_VANILLA_CREAM);
        glPrint(16, SCREEN_H - 22, "WASD/ARROWS:MOVE  LMB:ADD POP  RMB:CLEAR  M:MUTE  ESC:QUIT", SWEET_COCONUT);

        glFrameEnd();
    }

    glMusicStop();
    glScreenClose();
    return 0;
}
