#include "gl2d.h"
#include <SDL_scancode.h>
#include <stdio.h>
#include <string.h>

#define SCREEN_W 640
#define SCREEN_H 480
#define MAX_POPS 24
#define MAX_SEQ_LEN 128

typedef struct {
    int x;
    int y;
    int r;
    SweetColor color;
    bool active;
} CandyPop;

static const char *PRESET_LEADS[3] = {
    "8e5 8g5 8a5 8g5 8e5 8d5 8c5 8d5 8e5 8g5 4a5 8g5 8e5 4d5 4p",
    "16c5 16e5 16g5 16c6 8b5 8g5 16a5 16g5 16e5 16d5 8c5 8d5 4e5 4p",
    "8g4 8c5 8e5 8g5 8f5 8d5 8b4 8d5 8e5 8c5 8a4 8c5 4d5 4g4 4p"
};

static const char *PRESET_HARMONY[3] = {
    "16c5 16e5 16g5 16e5 16c5 16e5 16g5 16e5 16d5 16f5 16a5 16f5 16b4 16d5 16g5 16d5",
    "8e4 8g4 8c5 8e5 8d5 8b4 8c5 8g4 8f4 8a4 8e4 8g4 4g4 4p",
    "16e4 16g4 16c5 16g4 16d4 16f4 16b4 16f4 16c4 16e4 16a4 16e4 8b3 8d4 4g3 4p"
};

static const char *PRESET_BASS[3] = {
    "4c3 4g3 4a2 4e3 4f2 4c3 4g2 4d3",
    "4c3 4c3 4g2 4g2 4a2 4a2 4e2 4g2",
    "4c3 4e3 4g3 4e3 4f2 4a2 4c3 4g2"
};

static const char *SAMPLE_TOKENS[10] = {
    "8c5", "8d5", "8e5", "8f5", "8g5", "8a5", "8b5", "8c6", "4p", "16#f5"
};

static void append_token(char *buf, size_t cap, const char *tok) {
    size_t len = strlen(buf);
    size_t tlen = strlen(tok);
    size_t need = (len > 0 ? 1 : 0) + tlen;
    if (len + need + 1 >= cap) return;
    if (len > 0) {
        buf[len++] = ' ';
        buf[len] = '\0';
    }
    memcpy(buf + len, tok, tlen + 1);
}

static void rebuild_and_play_song(
    int bpm,
    int preset_idx,
    int active_voice,
    char voices_str[GL_MAX_MUSIC_VOICES][MAX_SEQ_LEN]
) {
    (void)preset_idx;
    (void)active_voice;

    glPolySong song;
    memset(&song, 0, sizeof(song));
    song.bpm = bpm;
    song.steps_per_beat = 4;
    song.loop = true;

    glSongParseVoice(&song.voices[0], voices_str[0], GL_WAVE_SQUARE_25, 0.11f);
    glSongParseVoice(&song.voices[1], voices_str[1], GL_WAVE_SQUARE_50, 0.06f);
    glSongParseVoice(&song.voices[2], voices_str[2], GL_WAVE_TRIANGLE,  0.16f);
    glSongParseVoice(&song.voices[3], "4p 4p 4p 4p",    GL_WAVE_SAW_SOFT,  0.05f);

    glSongLoad(&song);
    glSongPlay();
}

int main(int argc, char *argv[]) {
    (void)argc;
    (void)argv;

    if (!glScreenInit(SCREEN_W, SCREEN_H, "gl2d Sweetie-16 + Nokia Poly Composer")) {
        fprintf(stderr, "Failed to initialize gl2d screen.\n");
        return 1;
    }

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

    bool composer_open = false;
    int bpm = 150;
    int preset_idx = 0;
    int active_voice = 0;
    int token_idx = 0;

    char voices_str[GL_MAX_MUSIC_VOICES][MAX_SEQ_LEN];
    memset(voices_str, 0, sizeof(voices_str));
    snprintf(voices_str[0], MAX_SEQ_LEN, "%s", PRESET_LEADS[0]);
    snprintf(voices_str[1], MAX_SEQ_LEN, "%s", PRESET_HARMONY[0]);
    snprintf(voices_str[2], MAX_SEQ_LEN, "%s", PRESET_BASS[0]);

    rebuild_and_play_song(bpm, preset_idx, active_voice, voices_str);

    while (glFrameBegin(SWEET_LICORICE)) {
        if (glKeyPressed(SDL_SCANCODE_TAB)) {
            composer_open = !composer_open;
        }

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

        if (composer_open) {
            if (glKeyPressed(SDL_SCANCODE_1)) active_voice = 0;
            if (glKeyPressed(SDL_SCANCODE_2)) active_voice = 1;
            if (glKeyPressed(SDL_SCANCODE_3)) active_voice = 2;

            if (glKeyPressed(SDL_SCANCODE_MINUS)) {
                bpm -= 10;
                if (bpm < 60) bpm = 60;
                rebuild_and_play_song(bpm, preset_idx, active_voice, voices_str);
            }
            if (glKeyPressed(SDL_SCANCODE_EQUALS)) {
                bpm += 10;
                if (bpm > 240) bpm = 240;
                rebuild_and_play_song(bpm, preset_idx, active_voice, voices_str);
            }
            if (glKeyPressed(SDL_SCANCODE_P)) {
                preset_idx = (preset_idx + 1) % 3;
                snprintf(voices_str[0], MAX_SEQ_LEN, "%s", PRESET_LEADS[preset_idx]);
                snprintf(voices_str[1], MAX_SEQ_LEN, "%s", PRESET_HARMONY[preset_idx]);
                snprintf(voices_str[2], MAX_SEQ_LEN, "%s", PRESET_BASS[preset_idx]);
                rebuild_and_play_song(bpm, preset_idx, active_voice, voices_str);
            }
            if (glKeyPressed(SDL_SCANCODE_Q)) {
                token_idx = (token_idx + 9) % 10;
            }
            if (glKeyPressed(SDL_SCANCODE_E)) {
                token_idx = (token_idx + 1) % 10;
            }
            if (glKeyPressed(SDL_SCANCODE_RETURN)) {
                append_token(voices_str[active_voice], MAX_SEQ_LEN, SAMPLE_TOKENS[token_idx]);
                rebuild_and_play_song(bpm, preset_idx, active_voice, voices_str);
            }
            if (glKeyPressed(SDL_SCANCODE_BACKSPACE)) {
                size_t len = strlen(voices_str[active_voice]);
                while (len > 0 && voices_str[active_voice][len - 1] != ' ') {
                    len--;
                }
                if (len > 0 && voices_str[active_voice][len - 1] == ' ') {
                    len--;
                }
                voices_str[active_voice][len] = '\0';
                rebuild_and_play_song(bpm, preset_idx, active_voice, voices_str);
            }
            if (glKeyPressed(SDL_SCANCODE_R)) {
                voices_str[active_voice][0] = '\0';
                rebuild_and_play_song(bpm, preset_idx, active_voice, voices_str);
            }
        }

        if (px < 20) px = 20;
        if (px > SCREEN_W - 20) px = SCREEN_W - 20;
        if (py < 45) py = 45;
        if (py > SCREEN_H - 45) py = SCREEN_H - 45;

        glMouseState mouse = glGetMouse();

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
        char hud[128];
        snprintf(
            hud,
            sizeof(hud),
            "SCORE:%d  BPM:%d  STEP:%d  AUDIO:%s",
            score,
            bpm,
            glSongGetStep(),
            glMusicIsMuted() ? "MUTED" : "ON"
        );
        glPrint(16, 12, hud, SWEET_VANILLA_CREAM);
        glPrint(16, SCREEN_H - 22, "TAB:NOKIA COMPOSER  WASD:MOVE  LMB:POP  RMB:CLEAR  M:MUTE", SWEET_COCONUT);

        if (composer_open) {
            glSetColor(SWEET_LICORICE);
            glFillRect(24, 48, SCREEN_W - 48, 220);
            glSetColor(SWEET_CARAMEL);
            glRect(24, 48, SCREEN_W - 48, 220);

            char header[112];
            snprintf(
                header,
                sizeof(header),
                "NOKIA POLY COMPOSER  PRESET:%d  VOICE:%d  TOKEN:%s",
                preset_idx + 1,
                active_voice + 1,
                SAMPLE_TOKENS[token_idx]
            );
            glPrint(34, 58, header, SWEET_LIME_DROP);

            for (int v = 0; v < 3; v++) {
                char row_buf[140];
                snprintf(row_buf, sizeof(row_buf), "V%d: %s", v + 1, voices_str[v]);
                SweetColor c = (v == active_voice) ? SWEET_MARSHMALLOW : SWEET_COCONUT;
                glPrint(34, 78 + v * 36, row_buf, c);
            }

            glPrint(34, 198, "1/2/3:VOICE  Q/E:NOTE  ENTER:ADD  BKSP:DEL  R:CLEAR", SWEET_VANILLA_CREAM);
            glPrint(34, 214, "-/+:BPM  P:NEXT PRESET  TAB:HIDE COMPOSER", SWEET_COTTON_CANDY);
        }

        glFrameEnd();
    }

    glMusicStop();
    glScreenClose();
    return 0;
}
