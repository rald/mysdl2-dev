#ifndef GL2D_H
#define GL2D_H

#include <stdbool.h>
#include <stdint.h>

#define GL_MAX_MUSIC_VOICES 4
#define GL_MAX_SONG_EVENTS  128

typedef enum {
    SWEET_LICORICE = 0,     /* #1a1c2c */
    SWEET_BLACKBERRY,       /* #5d275d */
    SWEET_RASPBERRY,        /* #b13e53 */
    SWEET_APRICOT,          /* #ef7d57 */
    SWEET_CARAMEL,          /* #ffcd75 */
    SWEET_LIME_DROP,        /* #a7f070 */
    SWEET_PISTACHIO,        /* #38b764 */
    SWEET_SPEARMINT,        /* #257179 */
    SWEET_BLUEBERRY,        /* #29366f */
    SWEET_CONCORD,          /* #3b5dc9 */
    SWEET_COTTON_CANDY,     /* #41a6f6 */
    SWEET_MARSHMALLOW,      /* #73eff7 */
    SWEET_VANILLA_CREAM,    /* #f4f4f4 */
    SWEET_COCONUT,          /* #94b0c2 */
    SWEET_CHAI,             /* #566c86 */
    SWEET_ESPRESSO,         /* #333c57 */
    SWEET_COUNT
} SweetColor;

typedef enum {
    GL_SFX_POP = 0,
    GL_SFX_SPAWN,
    GL_SFX_CLEAR,
    GL_SFX_BONUS,
    GL_SFX_COUNT
} glSoundEffect;

typedef enum {
    GL_WAVE_SQUARE_25 = 0,
    GL_WAVE_SQUARE_50,
    GL_WAVE_TRIANGLE,
    GL_WAVE_SAW_SOFT
} glWaveType;

typedef struct {
    double freq_hz;       /* 0.0 = rest */
    int duration_steps;   /* length in subdivision steps */
    int gate_steps;       /* active sounding steps before articulation gap */
} glNoteEvent;

typedef struct {
    glWaveType wave;
    float volume;
    int event_count;
    glNoteEvent events[GL_MAX_SONG_EVENTS];
} glMusicVoice;

typedef struct {
    int bpm;
    int steps_per_beat;   /* 4 = 16th-note grid */
    bool loop;
    glMusicVoice voices[GL_MAX_MUSIC_VOICES];
} glPolySong;

typedef struct {
    int x;
    int y;
    int dx;
    int dy;
    bool left_down;
    bool right_down;
    bool left_pressed;
    bool right_pressed;
    bool left_released;
    bool right_released;
    int wheel;
} glMouseState;

/* Lifecycle & frame control */
bool glScreenInit(int width, int height, const char *title);
void glScreenClose(void);
bool glFrameBegin(SweetColor clear_color);
void glFrameEnd(void);
void glDelayMs(uint32_t ms);
uint32_t glTicksMs(void);

/* Palette & drawing primitives */
void glSetColor(SweetColor color);
SweetColor glGetColor(void);
void glPset(int x, int y);
void glLine(int x0, int y0, int x1, int y1);
void glRect(int x, int y, int w, int h);
void glFillRect(int x, int y, int w, int h);
void glCircle(int cx, int cy, int radius);
void glFillCircle(int cx, int cy, int radius);

/* Built-in 5x7 bitmap text */
void glPrint(int x, int y, const char *text, SweetColor color);

/* Input handling (SDL_Scancode values for glKeyDown / glKeyPressed) */
bool glKeyDown(int scancode);
bool glKeyPressed(int scancode);
bool glKeyReleased(int scancode);
glMouseState glGetMouse(void);

/* Procedural audio (SFX & looping chiptune BGM) */
void glPlaySfx(glSoundEffect sfx);
void glMusicStart(void);
void glMusicStop(void);
void glMusicUpdate(void);
void glMusicSetMuted(bool muted);
bool glMusicIsMuted(void);

/* Nokia-style polyphonic composer & tracker API */
int  glSongParseVoice(glMusicVoice *voice, const char *nokia_notation, glWaveType wave, float volume);
void glSongLoad(const glPolySong *song);
void glSongPlay(void);
void glSongStop(void);
bool glSongIsPlaying(void);
int  glSongGetStep(void);

#endif /* GL2D_H */
