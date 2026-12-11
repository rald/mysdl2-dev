#include "gl2d.h"
#include <SDL.h>
#include <math.h>
#include <stdlib.h>
#include <string.h>

#ifndef M_PI
#define M_PI 3.14159265358979323846
#endif

#define AUDIO_SAMPLE_RATE 44100
#define AUDIO_CHANNELS    1
#define AUDIO_SAMPLES     512
#define MAX_ACTIVE_SFX    8

typedef struct {
    uint8_t r, g, b, a;
} RGBA;

static const RGBA SWEETIE16_PALETTE[SWEET_COUNT] = {
    { 0x1a, 0x1c, 0x2c, 0xff }, /* SWEET_LICORICE */
    { 0x5d, 0x27, 0x5d, 0xff }, /* SWEET_BLACKBERRY */
    { 0xb1, 0x3e, 0x53, 0xff }, /* SWEET_RASPBERRY */
    { 0xef, 0x7d, 0x57, 0xff }, /* SWEET_APRICOT */
    { 0xff, 0xcd, 0x75, 0xff }, /* SWEET_CARAMEL */
    { 0xa7, 0xf0, 0x70, 0xff }, /* SWEET_LIME_DROP */
    { 0x38, 0xb7, 0x64, 0xff }, /* SWEET_PISTACHIO */
    { 0x25, 0x71, 0x79, 0xff }, /* SWEET_SPEARMINT */
    { 0x29, 0x36, 0x6f, 0xff }, /* SWEET_BLUEBERRY */
    { 0x3b, 0x5d, 0xc9, 0xff }, /* SWEET_CONCORD */
    { 0x41, 0xa6, 0xf6, 0xff }, /* SWEET_COTTON_CANDY */
    { 0x73, 0xef, 0xf7, 0xff }, /* SWEET_MARSHMALLOW */
    { 0xf4, 0xf4, 0xf4, 0xff }, /* SWEET_VANILLA_CREAM */
    { 0x94, 0xb0, 0xc2, 0xff }, /* SWEET_COCONUT */
    { 0x56, 0x6c, 0x86, 0xff }, /* SWEET_CHAI */
    { 0x33, 0x3c, 0x57, 0xff }  /* SWEET_ESPRESSO */
};

/* Compact 5x7 glyph rows (each uint8_t holds 5 bits in bits 4..0, top row first) for ASCII 0..127 */
static const uint8_t ASCII_GLYPHS_5X7[128][7] = {
    /* 0x00 NUL */ { 0x1f, 0x11, 0x15, 0x11, 0x11, 0x11, 0x1f },
    /* 0x01 SOH */ { 0x1f, 0x15, 0x11, 0x1b, 0x11, 0x15, 0x1f },
    /* 0x02 STX */ { 0x1f, 0x11, 0x1d, 0x15, 0x17, 0x11, 0x1f },
    /* 0x03 ETX */ { 0x1f, 0x11, 0x1d, 0x13, 0x1d, 0x11, 0x1f },
    /* 0x04 EOT */ { 0x1f, 0x1b, 0x15, 0x11, 0x1b, 0x1b, 0x1f },
    /* 0x05 ENQ */ { 0x1f, 0x11, 0x1d, 0x13, 0x1d, 0x1d, 0x1f },
    /* 0x06 ACK */ { 0x1f, 0x19, 0x1d, 0x13, 0x11, 0x11, 0x1f },
    /* 0x07 BEL */ { 0x1f, 0x11, 0x1d, 0x1b, 0x17, 0x17, 0x1f },
    /* 0x08 BS  */ { 0x1f, 0x11, 0x11, 0x1e, 0x11, 0x11, 0x1f },
    /* 0x09 HT  */ { 0x1f, 0x11, 0x11, 0x11, 0x11, 0x11, 0x1f },
    /* 0x0A LF  */ { 0x1f, 0x1d, 0x1d, 0x1d, 0x1d, 0x11, 0x1f },
    /* 0x0B VT  */ { 0x1f, 0x11, 0x11, 0x11, 0x1b, 0x1b, 0x1f },
    /* 0x0C FF  */ { 0x1f, 0x11, 0x1d, 0x13, 0x1d, 0x1d, 0x1f },
    /* 0x0D CR  */ { 0x1f, 0x13, 0x15, 0x13, 0x15, 0x19, 0x1f },
    /* 0x0E SO  */ { 0x1f, 0x11, 0x15, 0x15, 0x15, 0x15, 0x1f },
    /* 0x0F SI  */ { 0x1f, 0x11, 0x1d, 0x13, 0x1d, 0x1d, 0x1f },
    /* 0x10 DLE */ { 0x1f, 0x13, 0x15, 0x15, 0x15, 0x13, 0x1f },
    /* 0x11 DC1 */ { 0x1f, 0x13, 0x15, 0x15, 0x15, 0x1d, 0x1f },
    /* 0x12 DC2 */ { 0x1f, 0x11, 0x1d, 0x11, 0x17, 0x11, 0x1f },
    /* 0x13 DC3 */ { 0x1f, 0x11, 0x1d, 0x13, 0x1d, 0x11, 0x1f },
    /* 0x14 DC4 */ { 0x1f, 0x15, 0x15, 0x11, 0x1d, 0x1d, 0x1f },
    /* 0x15 NAK */ { 0x1f, 0x11, 0x15, 0x15, 0x15, 0x15, 0x1f },
    /* 0x16 SYN */ { 0x1f, 0x15, 0x15, 0x15, 0x15, 0x1b, 0x1f },
    /* 0x17 ETB */ { 0x1f, 0x15, 0x15, 0x15, 0x15, 0x1f, 0x1f },
    /* 0x18 CAN */ { 0x1f, 0x15, 0x15, 0x1b, 0x15, 0x15, 0x1f },
    /* 0x19 EM  */ { 0x1f, 0x15, 0x15, 0x1b, 0x1b, 0x1b, 0x1f },
    /* 0x1A SUB */ { 0x1f, 0x11, 0x1d, 0x11, 0x17, 0x11, 0x1f },
    /* 0x1B ESC */ { 0x1f, 0x11, 0x1d, 0x13, 0x1d, 0x11, 0x1f },
    /* 0x1C FS  */ { 0x1f, 0x11, 0x1d, 0x13, 0x1d, 0x1d, 0x1f },
    /* 0x1D GS  */ { 0x1f, 0x11, 0x1d, 0x11, 0x1d, 0x1d, 0x1f },
    /* 0x1E RS  */ { 0x1f, 0x11, 0x1d, 0x13, 0x1d, 0x1d, 0x1f },
    /* 0x1F US  */ { 0x1f, 0x15, 0x15, 0x15, 0x15, 0x11, 0x1f },

    /* 0x20 ' ' */ { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 },
    /* 0x21 '!' */ { 0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04 },
    /* 0x22 '"' */ { 0x0a, 0x0a, 0x0a, 0x00, 0x00, 0x00, 0x00 },
    /* 0x23 '#' */ { 0x0a, 0x0a, 0x1f, 0x0a, 0x1f, 0x0a, 0x0a },
    /* 0x24 '$' */ { 0x04, 0x0f, 0x14, 0x0e, 0x05, 0x1e, 0x04 },
    /* 0x25 '%' */ { 0x18, 0x19, 0x02, 0x04, 0x08, 0x13, 0x03 },
    /* 0x26 '&' */ { 0x0c, 0x12, 0x14, 0x08, 0x15, 0x12, 0x0d },
    /* 0x27 '\''*/ { 0x0c, 0x04, 0x08, 0x00, 0x00, 0x00, 0x00 },
    /* 0x28 '(' */ { 0x02, 0x04, 0x08, 0x08, 0x08, 0x04, 0x02 },
    /* 0x29 ')' */ { 0x08, 0x04, 0x02, 0x02, 0x02, 0x04, 0x08 },
    /* 0x2A '*' */ { 0x00, 0x04, 0x15, 0x0e, 0x15, 0x04, 0x00 },
    /* 0x2B '+' */ { 0x00, 0x04, 0x04, 0x1f, 0x04, 0x04, 0x00 },
    /* 0x2C ',' */ { 0x00, 0x00, 0x00, 0x00, 0x00, 0x0c, 0x04, },
    /* 0x2D '-' */ { 0x00, 0x00, 0x00, 0x1f, 0x00, 0x00, 0x00 },
    /* 0x2E '.' */ { 0x00, 0x00, 0x00, 0x00, 0x00, 0x0c, 0x0c },
    /* 0x2F '/' */ { 0x00, 0x01, 0x02, 0x04, 0x08, 0x10, 0x00 },

    /* 0x30 '0' */ { 0x0e, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0e },
    /* 0x31 '1' */ { 0x04, 0x0c, 0x04, 0x04, 0x04, 0x04, 0x0e },
    /* 0x32 '2' */ { 0x0e, 0x11, 0x01, 0x06, 0x08, 0x10, 0x1f },
    /* 0x33 '3' */ { 0x1f, 0x02, 0x04, 0x02, 0x01, 0x11, 0x0e },
    /* 0x34 '4' */ { 0x02, 0x06, 0x0a, 0x12, 0x1f, 0x02, 0x02 },
    /* 0x35 '5' */ { 0x1f, 0x10, 0x1e, 0x01, 0x01, 0x11, 0x0e },
    /* 0x36 '6' */ { 0x06, 0x08, 0x10, 0x1e, 0x11, 0x11, 0x0e },
    /* 0x37 '7' */ { 0x1f, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08 },
    /* 0x38 '8' */ { 0x0e, 0x11, 0x11, 0x0e, 0x11, 0x11, 0x0e },
    /* 0x39 '9' */ { 0x0e, 0x11, 0x11, 0x0f, 0x01, 0x02, 0x0c },
    /* 0x3A ':' */ { 0x00, 0x0c, 0x0c, 0x00, 0x0c, 0x0c, 0x00 },
    /* 0x3B ';' */ { 0x00, 0x0c, 0x0c, 0x00, 0x0c, 0x04, 0x08 },
    /* 0x3C '<' */ { 0x02, 0x04, 0x08, 0x10, 0x08, 0x04, 0x02 },
    /* 0x3D '=' */ { 0x00, 0x00, 0x1f, 0x00, 0x1f, 0x00, 0x00 },
    /* 0x3E '>' */ { 0x08, 0x04, 0x02, 0x01, 0x02, 0x04, 0x08 },
    /* 0x3F '?' */ { 0x0e, 0x11, 0x01, 0x06, 0x04, 0x00, 0x04 },

    /* 0x40 '@' */ { 0x0e, 0x11, 0x01, 0x0d, 0x15, 0x15, 0x0e },
    /* 0x41 'A' */ { 0x0e, 0x11, 0x11, 0x1f, 0x11, 0x11, 0x11 },
    /* 0x42 'B' */ { 0x1e, 0x11, 0x11, 0x1e, 0x11, 0x11, 0x1e },
    /* 0x43 'C' */ { 0x0e, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0e },
    /* 0x44 'D' */ { 0x1e, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1e },
    /* 0x45 'E' */ { 0x1f, 0x10, 0x10, 0x1e, 0x10, 0x10, 0x1f },
    /* 0x46 'F' */ { 0x1f, 0x10, 0x10, 0x1e, 0x10, 0x10, 0x10 },
    /* 0x47 'G' */ { 0x0e, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0f },
    /* 0x48 'H' */ { 0x11, 0x11, 0x11, 0x1f, 0x11, 0x11, 0x11 },
    /* 0x49 'I' */ { 0x0e, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0e },
    /* 0x4A 'J' */ { 0x07, 0x02, 0x02, 0x02, 0x12, 0x12, 0x0c },
    /* 0x4B 'K' */ { 0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11 },
    /* 0x4C 'L' */ { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1f },
    /* 0x4D 'M' */ { 0x11, 0x1b, 0x15, 0x15, 0x11, 0x11, 0x11 },
    /* 0x4E 'N' */ { 0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11 },
    /* 0x4F 'O' */ { 0x0e, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0e },

    /* 0x50 'P' */ { 0x1e, 0x11, 0x11, 0x1e, 0x10, 0x10, 0x10 },
    /* 0x51 'Q' */ { 0x0e, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0d },
    /* 0x52 'R' */ { 0x1e, 0x11, 0x11, 0x1e, 0x14, 0x12, 0x11 },
    /* 0x53 'S' */ { 0x0f, 0x10, 0x10, 0x0e, 0x01, 0x01, 0x1e },
    /* 0x54 'T' */ { 0x1f, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04 },
    /* 0x55 'U' */ { 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0e },
    /* 0x56 'V' */ { 0x11, 0x11, 0x11, 0x11, 0x11, 0x0a, 0x04 },
    /* 0x57 'W' */ { 0x11, 0x11, 0x11, 0x15, 0x15, 0x1b, 0x11 },
    /* 0x58 'X' */ { 0x11, 0x11, 0x0a, 0x04, 0x0a, 0x11, 0x11 },
    /* 0x59 'Y' */ { 0x11, 0x11, 0x0a, 0x04, 0x04, 0x04, 0x04 },
    /* 0x5A 'Z' */ { 0x1f, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1f },
    /* 0x5B '[' */ { 0x1e, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1e },
    /* 0x5C '\\'*/ { 0x00, 0x10, 0x08, 0x04, 0x02, 0x01, 0x00 },
    /* 0x5D ']' */ { 0x0f, 0x01, 0x01, 0x01, 0x01, 0x01, 0x0f },
    /* 0x5E '^' */ { 0x04, 0x0a, 0x11, 0x00, 0x00, 0x00, 0x00 },
    /* 0x5F '_' */ { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x1f },

    /* 0x60 '`' */ { 0x08, 0x04, 0x02, 0x00, 0x00, 0x00, 0x00 },
    /* 0x61 'a' */ { 0x00, 0x00, 0x0e, 0x01, 0x0f, 0x11, 0x0f },
    /* 0x62 'b' */ { 0x10, 0x10, 0x1c, 0x12, 0x12, 0x12, 0x1c },
    /* 0x63 'c' */ { 0x00, 0x00, 0x0e, 0x10, 0x10, 0x11, 0x0e },
    /* 0x64 'd' */ { 0x01, 0x01, 0x07, 0x09, 0x09, 0x09, 0x07 },
    /* 0x65 'e' */ { 0x00, 0x00, 0x0e, 0x11, 0x1f, 0x10, 0x0e },
    /* 0x66 'f' */ { 0x06, 0x09, 0x08, 0x1c, 0x08, 0x08, 0x08 },
    /* 0x67 'g' */ { 0x00, 0x00, 0x0f, 0x11, 0x0f, 0x01, 0x0e },
    /* 0x68 'h' */ { 0x10, 0x10, 0x16, 0x19, 0x11, 0x11, 0x11 },
    /* 0x69 'i' */ { 0x04, 0x00, 0x0c, 0x04, 0x04, 0x04, 0x0e },
    /* 0x6A 'j' */ { 0x02, 0x00, 0x06, 0x02, 0x02, 0x12, 0x0c },
    /* 0x6B 'k' */ { 0x10, 0x10, 0x12, 0x14, 0x18, 0x14, 0x12 },
    /* 0x6C 'l' */ { 0x0c, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0e },
    /* 0x6D 'm' */ { 0x00, 0x00, 0x1a, 0x15, 0x15, 0x15, 0x15 },
    /* 0x6E 'n' */ { 0x00, 0x00, 0x16, 0x19, 0x11, 0x11, 0x11 },
    /* 0x6F 'o' */ { 0x00, 0x00, 0x0e, 0x11, 0x11, 0x11, 0x0e },

    /* 0x70 'p' */ { 0x00, 0x00, 0x1e, 0x11, 0x1e, 0x10, 0x10 },
    /* 0x71 'q' */ { 0x00, 0x00, 0x0f, 0x11, 0x0f, 0x01, 0x01 },
    /* 0x72 'r' */ { 0x00, 0x00, 0x16, 0x19, 0x10, 0x10, 0x10 },
    /* 0x73 's' */ { 0x00, 0x00, 0x0f, 0x10, 0x0e, 0x01, 0x1e },
    /* 0x74 't' */ { 0x08, 0x08, 0x1c, 0x08, 0x08, 0x09, 0x06 },
    /* 0x75 'u' */ { 0x00, 0x00, 0x11, 0x11, 0x11, 0x13, 0x0d },
    /* 0x76 'v' */ { 0x00, 0x00, 0x11, 0x11, 0x11, 0x0a, 0x04 },
    /* 0x77 'w' */ { 0x00, 0x00, 0x11, 0x11, 0x15, 0x15, 0x0a },
    /* 0x78 'x' */ { 0x00, 0x00, 0x11, 0x0a, 0x04, 0x0a, 0x11 },
    /* 0x79 'y' */ { 0x00, 0x00, 0x11, 0x11, 0x0f, 0x01, 0x0e },
    /* 0x7A 'z' */ { 0x00, 0x00, 0x1f, 0x02, 0x04, 0x08, 0x1f },
    /* 0x7B '{' */ { 0x06, 0x08, 0x08, 0x10, 0x08, 0x08, 0x06 },
    /* 0x7C '|' */ { 0x04, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04 },
    /* 0x7D '}' */ { 0x0c, 0x02, 0x02, 0x01, 0x02, 0x02, 0x0c },
    /* 0x7E '~' */ { 0x00, 0x08, 0x15, 0x02, 0x00, 0x00, 0x00 },
    /* 0x7F DEL */ { 0x1f, 0x15, 0x1f, 0x15, 0x1f, 0x15, 0x1f }
};

static const uint8_t *get_glyph(char ch) {
    uint8_t idx = (uint8_t)ch;
    if (idx >= 128) {
        return ASCII_GLYPHS_5X7['?'];
    }
    return ASCII_GLYPHS_5X7[idx];
}

typedef struct {
    bool active;
    glSoundEffect type;
    int pos;
    int total;
    double phase;
} ActiveSfx;

typedef struct {
    SDL_Window *window;
    SDL_Renderer *renderer;
    int width;
    int height;
    SweetColor current_color;
    bool quit_requested;

    int num_keys;
    uint8_t *prev_keys;
    const uint8_t *curr_keys;

    glMouseState mouse;
    bool prev_left;
    bool prev_right;

    SDL_AudioDeviceID audio_dev;
    bool audio_ready;
    bool music_playing;
    bool music_muted;
    int music_step;
    int step_pos;
    int step_samples;
    double lead_phase;
    double bass_phase;
    ActiveSfx sfx_slots[MAX_ACTIVE_SFX];

    /* Polyphonic Nokia Composer state */
    bool song_loaded;
    bool song_playing;
    glPolySong song;
    int song_step;
    int voice_event_idx[GL_MAX_MUSIC_VOICES];
    int voice_step_in_event[GL_MAX_MUSIC_VOICES];
    double voice_phase[GL_MAX_MUSIC_VOICES];
} gl2dContext;

static gl2dContext ctx = {0};

/* Upbeat pop/chiptune melody pattern (frequencies in Hz, 0 = rest) */
static const double LEAD_MELODY[16] = {
    523.25, 659.25, 783.99, 659.25,
    587.33, 698.46, 880.00, 698.46,
    659.25, 783.99, 1046.50, 783.99,
    587.33, 493.88, 523.25, 0.0
};

static const double BASS_LINE[16] = {
    130.81, 0.0, 196.00, 0.0,
    146.83, 0.0, 220.00, 0.0,
    164.81, 0.0, 196.00, 0.0,
    146.83, 123.47, 130.81, 0.0
};

static double synth_square(double phase, double duty) {
    double frac = phase - floor(phase);
    return (frac < duty) ? 1.0 : -1.0;
}

static double synth_triangle(double phase) {
    double frac = phase - floor(phase);
    return 4.0 * fabs(frac - 0.5) - 1.0;
}

static double synth_wave(glWaveType wave, double phase) {
    double frac = phase - floor(phase);
    switch (wave) {
        case GL_WAVE_SQUARE_25: return (frac < 0.25) ? 1.0 : -1.0;
        case GL_WAVE_SQUARE_50: return (frac < 0.50) ? 1.0 : -1.0;
        case GL_WAVE_TRIANGLE:  return 4.0 * fabs(frac - 0.5) - 1.0;
        case GL_WAVE_SAW_SOFT:  return (2.0 * frac - 1.0) * 0.7;
        default:                return (frac < 0.50) ? 1.0 : -1.0;
    }
}

static double note_to_freq(char note_char, char accidental, int octave) {
    int semitone = -1;
    switch (note_char) {
        case 'c': semitone = 0;  break;
        case 'd': semitone = 2;  break;
        case 'e': semitone = 4;  break;
        case 'f': semitone = 5;  break;
        case 'g': semitone = 7;  break;
        case 'a': semitone = 9;  break;
        case 'b': semitone = 11; break;
        default:  return 0.0;
    }

    if (accidental == '#') semitone += 1;
    else if (accidental == 'b') semitone -= 1;

    int midi = (octave + 1) * 12 + semitone;
    return 440.0 * pow(2.0, (midi - 69) / 12.0);
}

int glSongParseVoice(glMusicVoice *voice, const char *nokia_notation, glWaveType wave, float volume) {
    if (!voice || !nokia_notation) return 0;

    memset(voice, 0, sizeof(*voice));
    voice->wave = wave;
    voice->volume = volume;

    const char *p = nokia_notation;
    while (*p != '\0' && voice->event_count < GL_MAX_SONG_EVENTS) {
        while (*p == ' ' || *p == ',' || *p == '|') p++;
        if (*p == '\0') break;

        int denom = 4;
        if (*p >= '0' && *p <= '9') {
            denom = 0;
            while (*p >= '0' && *p <= '9') {
                denom = denom * 10 + (*p - '0');
                p++;
            }
            if (denom <= 0) denom = 4;
        }

        bool dotted = false;
        if (*p == '.') {
            dotted = true;
            p++;
        }

        char n = (*p >= 'A' && *p <= 'Z') ? (char)(*p - 'A' + 'a') : *p;
        if (n == '\0') break;
        p++;

        double freq = 0.0;
        if (n == 'p' || n == 'r' || n == '-') {
            freq = 0.0;
            if (*p >= '0' && *p <= '9') p++;
        } else {
            char acc = 0;
            if (*p == '#' || *p == 'b') {
                acc = *p;
                p++;
            }
            int oct = 4;
            if (*p >= '0' && *p <= '9') {
                oct = *p - '0';
                p++;
            }
            freq = note_to_freq(n, acc, oct);
        }

        int steps = 16 / denom;
        if (steps < 1) steps = 1;
        if (dotted) {
            steps = (steps * 3) / 2;
            if (steps < 1) steps = 1;
        }

        glNoteEvent *ev = &voice->events[voice->event_count++];
        ev->freq_hz = freq;
        ev->duration_steps = steps;
        ev->gate_steps = (steps > 1 && freq > 0.0) ? (steps - 1) : steps;
        if (ev->gate_steps < 1 && freq > 0.0) ev->gate_steps = 1;
    }

    return voice->event_count;
}

static void reset_song_positions_locked(void) {
    ctx.song_step = 0;
    ctx.step_pos = 0;
    for (int v = 0; v < GL_MAX_MUSIC_VOICES; v++) {
        ctx.voice_event_idx[v] = 0;
        ctx.voice_step_in_event[v] = 0;
        ctx.voice_phase[v] = 0.0;
    }
}

void glSongLoad(const glPolySong *song) {
    if (!song) return;
    if (ctx.audio_ready) {
        SDL_LockAudioDevice(ctx.audio_dev);
    }
    ctx.song = *song;
    if (ctx.song.bpm <= 0) ctx.song.bpm = 140;
    if (ctx.song.steps_per_beat <= 0) ctx.song.steps_per_beat = 4;
    ctx.song_loaded = true;
    reset_song_positions_locked();
    if (ctx.audio_ready) {
        SDL_UnlockAudioDevice(ctx.audio_dev);
    }
}

void glSongPlay(void) {
    if (!ctx.audio_ready || !ctx.song_loaded) return;
    SDL_LockAudioDevice(ctx.audio_dev);
    ctx.music_playing = false;
    ctx.song_playing = true;
    reset_song_positions_locked();
    SDL_UnlockAudioDevice(ctx.audio_dev);
    SDL_PauseAudioDevice(ctx.audio_dev, 0);
}

void glSongStop(void) {
    if (!ctx.audio_ready) {
        ctx.song_playing = false;
        return;
    }
    SDL_LockAudioDevice(ctx.audio_dev);
    ctx.song_playing = false;
    reset_song_positions_locked();
    SDL_UnlockAudioDevice(ctx.audio_dev);
}

bool glSongIsPlaying(void) {
    bool playing = false;
    if (!ctx.audio_ready) return ctx.song_playing;
    SDL_LockAudioDevice(ctx.audio_dev);
    playing = ctx.song_playing;
    SDL_UnlockAudioDevice(ctx.audio_dev);
    return playing;
}

int glSongGetStep(void) {
    int step = 0;
    if (!ctx.audio_ready) return ctx.song_step;
    SDL_LockAudioDevice(ctx.audio_dev);
    step = ctx.song_step;
    SDL_UnlockAudioDevice(ctx.audio_dev);
    return step;
}

static int sfx_length_samples(glSoundEffect sfx) {
    switch (sfx) {
        case GL_SFX_POP:    return (int)(AUDIO_SAMPLE_RATE * 0.09);
        case GL_SFX_SPAWN:  return (int)(AUDIO_SAMPLE_RATE * 0.10);
        case GL_SFX_CLEAR:  return (int)(AUDIO_SAMPLE_RATE * 0.15);
        case GL_SFX_BONUS:  return (int)(AUDIO_SAMPLE_RATE * 0.18);
        default:            return 0;
    }
}

static double eval_sfx_sample(ActiveSfx *s) {
    if (!s->active || s->total <= 0 || s->pos >= s->total) {
        s->active = false;
        return 0.0;
    }

    double t = (double)s->pos / (double)s->total;
    double env = 1.0 - t;
    double freq = 440.0;
    double wave = 0.0;

    if (s->type == GL_SFX_POP) {
        freq = 360.0 + 680.0 * t;
        wave = synth_square(s->phase, 0.25);
    } else if (s->type == GL_SFX_SPAWN) {
        freq = 280.0 + 420.0 * t;
        wave = synth_triangle(s->phase);
    } else if (s->type == GL_SFX_CLEAR) {
        freq = 540.0 - 340.0 * t;
        wave = synth_square(s->phase, 0.5);
    } else if (s->type == GL_SFX_BONUS) {
        freq = (t < 0.5) ? 587.33 : 880.00;
        wave = synth_square(s->phase, 0.5);
    }

    s->phase += freq / (double)AUDIO_SAMPLE_RATE;
    if (s->phase >= 1024.0) s->phase -= 1024.0;
    s->pos++;
    if (s->pos >= s->total) {
        s->active = false;
    }

    return wave * env * 0.22;
}

static void advance_poly_step_locked(void) {
    ctx.song_step++;
    bool any_active = false;

    for (int v = 0; v < GL_MAX_MUSIC_VOICES; v++) {
        glMusicVoice *voice = &ctx.song.voices[v];
        if (voice->event_count <= 0) continue;

        if (ctx.voice_event_idx[v] < voice->event_count) {
            ctx.voice_step_in_event[v]++;
            const glNoteEvent *ev = &voice->events[ctx.voice_event_idx[v]];
            if (ctx.voice_step_in_event[v] >= ev->duration_steps) {
                ctx.voice_step_in_event[v] = 0;
                ctx.voice_event_idx[v]++;
                if (ctx.voice_event_idx[v] >= voice->event_count) {
                    if (ctx.song.loop) {
                        ctx.voice_event_idx[v] = 0;
                    }
                }
            }
        }

        if (ctx.voice_event_idx[v] < voice->event_count) {
            any_active = true;
        }
    }

    if (!any_active && !ctx.song.loop) {
        ctx.song_playing = false;
        reset_song_positions_locked();
    }
}

static void audio_callback(void *userdata, uint8_t *stream, int len) {
    (void)userdata;
    int16_t *out = (int16_t *)stream;
    int num_samples = len / (int)sizeof(int16_t);

    for (int i = 0; i < num_samples; i++) {
        double mix = 0.0;

        if (ctx.song_playing && ctx.song_loaded) {
            int spb = (ctx.song.steps_per_beat > 0) ? ctx.song.steps_per_beat : 4;
            int bpm = (ctx.song.bpm > 0) ? ctx.song.bpm : 140;
            int step_len = (int)(AUDIO_SAMPLE_RATE * (60.0 / (double)bpm / (double)spb));
            if (step_len < 1) step_len = 1;

            for (int v = 0; v < GL_MAX_MUSIC_VOICES; v++) {
                const glMusicVoice *voice = &ctx.song.voices[v];
                if (voice->event_count <= 0) continue;
                int eidx = ctx.voice_event_idx[v];
                if (eidx < 0 || eidx >= voice->event_count) continue;

                const glNoteEvent *ev = &voice->events[eidx];
                int total_ev_samples = ev->duration_steps * step_len;
                int gate_samples = ev->gate_steps * step_len;
                int pos_in_ev = ctx.voice_step_in_event[v] * step_len + ctx.step_pos;

                if (ev->freq_hz > 0.0 && pos_in_ev < gate_samples) {
                    double local_t = (double)pos_in_ev / (double)(gate_samples > 0 ? gate_samples : 1);
                    double env = (local_t < 0.04) ? (local_t / 0.04) : (1.0 - 0.55 * local_t);
                    double w = synth_wave(voice->wave, ctx.voice_phase[v]);
                    if (!ctx.music_muted) {
                        mix += w * (double)voice->volume * env;
                    }
                    ctx.voice_phase[v] += ev->freq_hz / (double)AUDIO_SAMPLE_RATE;
                    if (ctx.voice_phase[v] >= 1024.0) ctx.voice_phase[v] -= 1024.0;
                }
                (void)total_ev_samples;
            }

            ctx.step_pos++;
            if (ctx.step_pos >= step_len) {
                ctx.step_pos = 0;
                advance_poly_step_locked();
            }
        } else if (ctx.music_playing) {
            if (ctx.step_samples < 1) {
                const double step_sec = 60.0 / 145.0 / 2.0;
                ctx.step_samples = (int)(AUDIO_SAMPLE_RATE * step_sec);
                if (ctx.step_samples < 1) ctx.step_samples = 1;
            }

            double t = (double)ctx.step_pos / (double)ctx.step_samples;
            double env = (t < 0.05) ? (t / 0.05) : (1.0 - 0.65 * t);
            double lead_freq = LEAD_MELODY[ctx.music_step % 16];
            double bass_freq = BASS_LINE[ctx.music_step % 16];

            if (lead_freq > 0.0) {
                if (!ctx.music_muted) {
                    mix += 0.10 * synth_square(ctx.lead_phase, 0.5) * env;
                }
                ctx.lead_phase += lead_freq / (double)AUDIO_SAMPLE_RATE;
                if (ctx.lead_phase >= 1024.0) ctx.lead_phase -= 1024.0;
            }
            if (bass_freq > 0.0) {
                if (!ctx.music_muted) {
                    mix += 0.14 * synth_triangle(ctx.bass_phase) * env;
                }
                ctx.bass_phase += bass_freq / (double)AUDIO_SAMPLE_RATE;
                if (ctx.bass_phase >= 1024.0) ctx.bass_phase -= 1024.0;
            }

            ctx.step_pos++;
            if (ctx.step_pos >= ctx.step_samples) {
                ctx.step_pos = 0;
                ctx.music_step = (ctx.music_step + 1) % 16;
            }
        }

        for (int s = 0; s < MAX_ACTIVE_SFX; s++) {
            if (ctx.sfx_slots[s].active) {
                double sfx_val = eval_sfx_sample(&ctx.sfx_slots[s]);
                if (!ctx.music_muted) {
                    mix += sfx_val;
                }
            }
        }

        if (mix > 1.0) mix = 1.0;
        if (mix < -1.0) mix = -1.0;
        out[i] = (int16_t)(mix * 32767.0);
    }
}

void glPlaySfx(glSoundEffect sfx) {
    if (!ctx.audio_ready || ctx.music_muted) {
        return;
    }
    int total = sfx_length_samples(sfx);
    if (total <= 0) return;

    SDL_LockAudioDevice(ctx.audio_dev);
    int slot = -1;
    for (int i = 0; i < MAX_ACTIVE_SFX; i++) {
        if (!ctx.sfx_slots[i].active) {
            slot = i;
            break;
        }
    }
    if (slot < 0) {
        slot = 0;
    }
    ctx.sfx_slots[slot].active = true;
    ctx.sfx_slots[slot].type = sfx;
    ctx.sfx_slots[slot].pos = 0;
    ctx.sfx_slots[slot].total = total;
    ctx.sfx_slots[slot].phase = 0.0;
    SDL_UnlockAudioDevice(ctx.audio_dev);
}

void glMusicStart(void) {
    if (!ctx.audio_ready) return;
    SDL_LockAudioDevice(ctx.audio_dev);
    ctx.song_playing = false;
    ctx.music_playing = true;
    SDL_UnlockAudioDevice(ctx.audio_dev);
    SDL_PauseAudioDevice(ctx.audio_dev, 0);
}

void glMusicStop(void) {
    if (!ctx.audio_ready) {
        ctx.music_playing = false;
        ctx.song_playing = false;
        return;
    }
    SDL_PauseAudioDevice(ctx.audio_dev, 1);
    SDL_LockAudioDevice(ctx.audio_dev);
    ctx.music_playing = false;
    ctx.song_playing = false;
    ctx.step_pos = 0;
    ctx.music_step = 0;
    reset_song_positions_locked();
    for (int i = 0; i < MAX_ACTIVE_SFX; i++) {
        ctx.sfx_slots[i].active = false;
    }
    SDL_UnlockAudioDevice(ctx.audio_dev);
}

void glMusicUpdate(void) {
    /* Audio generation runs directly inside audio_callback with low latency */
}

void glMusicSetMuted(bool muted) {
    if (!ctx.audio_ready) {
        ctx.music_muted = muted;
        return;
    }
    SDL_LockAudioDevice(ctx.audio_dev);
    ctx.music_muted = muted;
    SDL_UnlockAudioDevice(ctx.audio_dev);
}

bool glMusicIsMuted(void) {
    bool muted = false;
    if (!ctx.audio_ready) return ctx.music_muted;
    SDL_LockAudioDevice(ctx.audio_dev);
    muted = ctx.music_muted;
    SDL_UnlockAudioDevice(ctx.audio_dev);
    return muted;
}

static void init_audio(void) {
    SDL_AudioSpec want, have;
    SDL_zero(want);
    want.freq = AUDIO_SAMPLE_RATE;
    want.format = AUDIO_S16SYS;
    want.channels = AUDIO_CHANNELS;
    want.samples = AUDIO_SAMPLES;
    want.callback = audio_callback;
    want.userdata = NULL;

    ctx.audio_dev = SDL_OpenAudioDevice(NULL, 0, &want, &have, 0);
    if (ctx.audio_dev != 0) {
        ctx.audio_ready = true;
        ctx.music_playing = false;
        ctx.song_playing = false;
        ctx.song_loaded = false;
        ctx.music_muted = false;
        ctx.music_step = 0;
        ctx.step_pos = 0;
        ctx.step_samples = (int)(AUDIO_SAMPLE_RATE * (60.0 / 145.0 / 2.0));
        ctx.lead_phase = 0.0;
        ctx.bass_phase = 0.0;
        reset_song_positions_locked();
        memset(ctx.sfx_slots, 0, sizeof(ctx.sfx_slots));
    } else {
        ctx.audio_ready = false;
    }
}

static void close_audio(void) {
    if (ctx.audio_ready && ctx.audio_dev != 0) {
        SDL_PauseAudioDevice(ctx.audio_dev, 1);
        SDL_CloseAudioDevice(ctx.audio_dev);
    }
    ctx.audio_dev = 0;
    ctx.audio_ready = false;
    ctx.music_playing = false;
    ctx.song_playing = false;
}

static void apply_sdl_color(SweetColor color) {
    if (color < 0 || color >= SWEET_COUNT) {
        color = SWEET_VANILLA_CREAM;
    }
    RGBA c = SWEETIE16_PALETTE[color];
    SDL_SetRenderDrawColor(ctx.renderer, c.r, c.g, c.b, c.a);
}

bool glScreenInit(int width, int height, const char *title) {
    if (width <= 0 || height <= 0) {
        return false;
    }

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS | SDL_INIT_AUDIO) != 0) {
        return false;
    }

    ctx.window = SDL_CreateWindow(
        title ? title : "gl2d",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        width,
        height,
        SDL_WINDOW_SHOWN
    );
    if (!ctx.window) {
        SDL_Quit();
        return false;
    }

    ctx.renderer = SDL_CreateRenderer(
        ctx.window,
        -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );
    if (!ctx.renderer) {
        ctx.renderer = SDL_CreateRenderer(ctx.window, -1, SDL_RENDERER_SOFTWARE);
    }
    if (!ctx.renderer) {
        SDL_DestroyWindow(ctx.window);
        ctx.window = NULL;
        SDL_Quit();
        return false;
    }

    ctx.width = width;
    ctx.height = height;
    ctx.quit_requested = false;

    ctx.curr_keys = SDL_GetKeyboardState(&ctx.num_keys);
    ctx.prev_keys = (uint8_t *)calloc((size_t)ctx.num_keys, sizeof(uint8_t));
    if (!ctx.prev_keys) {
        glScreenClose();
        return false;
    }

    memset(&ctx.mouse, 0, sizeof(ctx.mouse));
    ctx.prev_left = false;
    ctx.prev_right = false;

    init_audio();
    glSetColor(SWEET_VANILLA_CREAM);
    return true;
}

void glScreenClose(void) {
    close_audio();

    free(ctx.prev_keys);
    ctx.prev_keys = NULL;
    ctx.num_keys = 0;

    if (ctx.renderer) {
        SDL_DestroyRenderer(ctx.renderer);
        ctx.renderer = NULL;
    }
    if (ctx.window) {
        SDL_DestroyWindow(ctx.window);
        ctx.window = NULL;
    }
    SDL_Quit();
}

bool glFrameBegin(SweetColor clear_color) {
    if (!ctx.renderer || ctx.quit_requested) {
        return false;
    }

    if (ctx.prev_keys && ctx.curr_keys && ctx.num_keys > 0) {
        memcpy(ctx.prev_keys, ctx.curr_keys, (size_t)ctx.num_keys * sizeof(uint8_t));
    }
    ctx.prev_left = ctx.mouse.left_down;
    ctx.prev_right = ctx.mouse.right_down;

    ctx.mouse.dx = 0;
    ctx.mouse.dy = 0;
    ctx.mouse.wheel = 0;

    SDL_Event ev;
    while (SDL_PollEvent(&ev)) {
        switch (ev.type) {
            case SDL_QUIT:
                ctx.quit_requested = true;
                break;
            case SDL_MOUSEMOTION:
                ctx.mouse.x = ev.motion.x;
                ctx.mouse.y = ev.motion.y;
                ctx.mouse.dx += ev.motion.xrel;
                ctx.mouse.dy += ev.motion.yrel;
                break;
            case SDL_MOUSEWHEEL:
                ctx.mouse.wheel += ev.wheel.y;
                break;
            default:
                break;
        }
    }

    ctx.curr_keys = SDL_GetKeyboardState(NULL);
    uint32_t buttons = SDL_GetMouseState(&ctx.mouse.x, &ctx.mouse.y);
    ctx.mouse.left_down  = (buttons & SDL_BUTTON(SDL_BUTTON_LEFT))  != 0;
    ctx.mouse.right_down = (buttons & SDL_BUTTON(SDL_BUTTON_RIGHT)) != 0;

    ctx.mouse.left_pressed   = ctx.mouse.left_down && !ctx.prev_left;
    ctx.mouse.right_pressed  = ctx.mouse.right_down && !ctx.prev_right;
    ctx.mouse.left_released  = !ctx.mouse.left_down && ctx.prev_left;
    ctx.mouse.right_released = !ctx.mouse.right_down && ctx.prev_right;

    if (ctx.quit_requested) {
        return false;
    }

    apply_sdl_color(clear_color);
    SDL_RenderClear(ctx.renderer);
    apply_sdl_color(ctx.current_color);
    return true;
}

void glFrameEnd(void) {
    if (ctx.renderer) {
        SDL_RenderPresent(ctx.renderer);
    }
}

void glDelayMs(uint32_t ms) {
    SDL_Delay(ms);
}

uint32_t glTicksMs(void) {
    return SDL_GetTicks();
}

void glSetColor(SweetColor color) {
    ctx.current_color = color;
    if (ctx.renderer) {
        apply_sdl_color(color);
    }
}

SweetColor glGetColor(void) {
    return ctx.current_color;
}

void glPset(int x, int y) {
    if (!ctx.renderer) return;
    SDL_RenderDrawPoint(ctx.renderer, x, y);
}

void glLine(int x0, int y0, int x1, int y1) {
    if (!ctx.renderer) return;
    SDL_RenderDrawLine(ctx.renderer, x0, y0, x1, y1);
}

void glRect(int x, int y, int w, int h) {
    if (!ctx.renderer || w <= 0 || h <= 0) return;
    SDL_Rect r = { x, y, w, h };
    SDL_RenderDrawRect(ctx.renderer, &r);
}

void glFillRect(int x, int y, int w, int h) {
    if (!ctx.renderer || w <= 0 || h <= 0) return;
    SDL_Rect r = { x, y, w, h };
    SDL_RenderFillRect(ctx.renderer, &r);
}

/* Midpoint circle algorithm using glPset */
void glCircle(int cx, int cy, int radius) {
    if (!ctx.renderer || radius < 0) return;
    if (radius == 0) {
        glPset(cx, cy);
        return;
    }

    int x = radius;
    int y = 0;
    int err = 1 - x;

    while (x >= y) {
        glPset(cx + x, cy + y);
        glPset(cx + y, cy + x);
        glPset(cx - y, cy + x);
        glPset(cx - x, cy + y);
        glPset(cx - x, cy - y);
        glPset(cx - y, cy - x);
        glPset(cx + y, cy - x);
        glPset(cx + x, cy - y);

        y++;
        if (err < 0) {
            err += 2 * y + 1;
        } else {
            x--;
            err += 2 * (y - x) + 1;
        }
    }
}

/* Horizontal scanline spans using glLine */
void glFillCircle(int cx, int cy, int radius) {
    if (!ctx.renderer || radius < 0) return;
    if (radius == 0) {
        glPset(cx, cy);
        return;
    }

    int x = radius;
    int y = 0;
    int err = 1 - x;

    while (x >= y) {
        glLine(cx - x, cy + y, cx + x, cy + y);
        glLine(cx - x, cy - y, cx + x, cy - y);
        glLine(cx - y, cy + x, cx + y, cy + x);
        glLine(cx - y, cy - x, cx + y, cy - x);

        y++;
        if (err < 0) {
            err += 2 * y + 1;
        } else {
            x--;
            err += 2 * (y - x) + 1;
        }
    }
}

void glPrint(int x, int y, const char *text, SweetColor color) {
    if (!ctx.renderer || !text) return;

    SweetColor saved = ctx.current_color;
    glSetColor(color);

    int cursor_x = x;
    int cursor_y = y;

    for (const char *p = text; *p != '\0'; p++) {
        if (*p == '\n') {
            cursor_x = x;
            cursor_y += 9;
            continue;
        }

        const uint8_t *glyph = get_glyph(*p);
        for (int row = 0; row < 7; row++) {
            uint8_t bits = glyph[row];
            for (int col = 0; col < 5; col++) {
                if (bits & (1u << (4 - col))) {
                    glPset(cursor_x + col, cursor_y + row);
                }
            }
        }
        cursor_x += 6; /* 5px glyph + 1px spacing */
    }

    glSetColor(saved);
}

bool glKeyDown(int scancode) {
    if (!ctx.curr_keys || scancode < 0 || scancode >= ctx.num_keys) {
        return false;
    }
    return ctx.curr_keys[scancode] != 0;
}

bool glKeyPressed(int scancode) {
    if (!ctx.curr_keys || !ctx.prev_keys || scancode < 0 || scancode >= ctx.num_keys) {
        return false;
    }
    return (ctx.curr_keys[scancode] != 0) && (ctx.prev_keys[scancode] == 0);
}

bool glKeyReleased(int scancode) {
    if (!ctx.curr_keys || !ctx.prev_keys || scancode < 0 || scancode >= ctx.num_keys) {
        return false;
    }
    return (ctx.curr_keys[scancode] == 0) && (ctx.prev_keys[scancode] != 0);
}

glMouseState glGetMouse(void) {
    return ctx.mouse;
}
