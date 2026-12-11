#include "gl2d.h"
#include <SDL.h>
#include <stdlib.h>
#include <string.h>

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

/* Compact 5x7 glyph rows (each uint8_t holds 5 bits in bits 4..0, top row first) */
static const uint8_t GLYPH_SPACE[7] = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x00 };
static const uint8_t GLYPH_EXCL[7]  = { 0x04, 0x04, 0x04, 0x04, 0x04, 0x00, 0x04 };
static const uint8_t GLYPH_COMMA[7] = { 0x00, 0x00, 0x00, 0x00, 0x04, 0x04, 0x08 };
static const uint8_t GLYPH_PLUS[7]  = { 0x00, 0x04, 0x04, 0x1f, 0x04, 0x04, 0x00 };
static const uint8_t GLYPH_MINUS[7] = { 0x00, 0x00, 0x00, 0x1f, 0x00, 0x00, 0x00 };
static const uint8_t GLYPH_DOT[7]   = { 0x00, 0x00, 0x00, 0x00, 0x00, 0x00, 0x04 };
static const uint8_t GLYPH_SLASH[7] = { 0x01, 0x02, 0x02, 0x04, 0x08, 0x08, 0x10 };
static const uint8_t GLYPH_COLON[7] = { 0x00, 0x04, 0x04, 0x00, 0x04, 0x04, 0x00 };
static const uint8_t GLYPH_EQ[7]    = { 0x00, 0x00, 0x1f, 0x00, 0x1f, 0x00, 0x00 };
static const uint8_t GLYPH_QUEST[7] = { 0x0e, 0x11, 0x01, 0x02, 0x04, 0x00, 0x04 };

static const uint8_t GLYPH_0[7] = { 0x0e, 0x11, 0x13, 0x15, 0x19, 0x11, 0x0e };
static const uint8_t GLYPH_1[7] = { 0x04, 0x0c, 0x04, 0x04, 0x04, 0x04, 0x0e };
static const uint8_t GLYPH_2[7] = { 0x0e, 0x11, 0x01, 0x06, 0x08, 0x10, 0x1f };
static const uint8_t GLYPH_3[7] = { 0x1e, 0x01, 0x01, 0x0e, 0x01, 0x01, 0x1e };
static const uint8_t GLYPH_4[7] = { 0x02, 0x06, 0x0a, 0x12, 0x1f, 0x02, 0x02 };
static const uint8_t GLYPH_5[7] = { 0x1f, 0x10, 0x1e, 0x01, 0x01, 0x11, 0x0e };
static const uint8_t GLYPH_6[7] = { 0x06, 0x08, 0x10, 0x1e, 0x11, 0x11, 0x0e };
static const uint8_t GLYPH_7[7] = { 0x1f, 0x01, 0x02, 0x04, 0x08, 0x08, 0x08 };
static const uint8_t GLYPH_8[7] = { 0x0e, 0x11, 0x11, 0x0e, 0x11, 0x11, 0x0e };
static const uint8_t GLYPH_9[7] = { 0x0e, 0x11, 0x11, 0x0f, 0x01, 0x02, 0x0c };

static const uint8_t GLYPH_A[7] = { 0x0e, 0x11, 0x11, 0x1f, 0x11, 0x11, 0x11 };
static const uint8_t GLYPH_B[7] = { 0x1e, 0x11, 0x11, 0x1e, 0x11, 0x11, 0x1e };
static const uint8_t GLYPH_C[7] = { 0x0e, 0x11, 0x10, 0x10, 0x10, 0x11, 0x0e };
static const uint8_t GLYPH_D[7] = { 0x1c, 0x12, 0x11, 0x11, 0x11, 0x12, 0x1c };
static const uint8_t GLYPH_E[7] = { 0x1f, 0x10, 0x10, 0x1e, 0x10, 0x10, 0x1f };
static const uint8_t GLYPH_F[7] = { 0x1f, 0x10, 0x10, 0x1e, 0x10, 0x10, 0x10 };
static const uint8_t GLYPH_G[7] = { 0x0e, 0x11, 0x10, 0x17, 0x11, 0x11, 0x0f };
static const uint8_t GLYPH_H[7] = { 0x11, 0x11, 0x11, 0x1f, 0x11, 0x11, 0x11 };
static const uint8_t GLYPH_I[7] = { 0x0e, 0x04, 0x04, 0x04, 0x04, 0x04, 0x0e };
static const uint8_t GLYPH_J[7] = { 0x07, 0x02, 0x02, 0x02, 0x12, 0x12, 0x0c };
static const uint8_t GLYPH_K[7] = { 0x11, 0x12, 0x14, 0x18, 0x14, 0x12, 0x11 };
static const uint8_t GLYPH_L[7] = { 0x10, 0x10, 0x10, 0x10, 0x10, 0x10, 0x1f };
static const uint8_t GLYPH_M[7] = { 0x11, 0x1b, 0x15, 0x15, 0x11, 0x11, 0x11 };
static const uint8_t GLYPH_N[7] = { 0x11, 0x19, 0x15, 0x13, 0x11, 0x11, 0x11 };
static const uint8_t GLYPH_O[7] = { 0x0e, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0e };
static const uint8_t GLYPH_P[7] = { 0x1e, 0x11, 0x11, 0x1e, 0x10, 0x10, 0x10 };
static const uint8_t GLYPH_Q[7] = { 0x0e, 0x11, 0x11, 0x11, 0x15, 0x12, 0x0d };
static const uint8_t GLYPH_R[7] = { 0x1e, 0x11, 0x11, 0x1e, 0x14, 0x12, 0x11 };
static const uint8_t GLYPH_S[7] = { 0x0f, 0x10, 0x10, 0x0e, 0x01, 0x01, 0x1e };
static const uint8_t GLYPH_T[7] = { 0x1f, 0x04, 0x04, 0x04, 0x04, 0x04, 0x04 };
static const uint8_t GLYPH_U[7] = { 0x11, 0x11, 0x11, 0x11, 0x11, 0x11, 0x0e };
static const uint8_t GLYPH_V[7] = { 0x11, 0x11, 0x11, 0x11, 0x11, 0x0a, 0x04 };
static const uint8_t GLYPH_W[7] = { 0x11, 0x11, 0x11, 0x15, 0x15, 0x1b, 0x11 };
static const uint8_t GLYPH_X[7] = { 0x11, 0x11, 0x0a, 0x04, 0x0a, 0x11, 0x11 };
static const uint8_t GLYPH_Y[7] = { 0x11, 0x11, 0x0a, 0x04, 0x04, 0x04, 0x04 };
static const uint8_t GLYPH_Z[7] = { 0x1f, 0x01, 0x02, 0x04, 0x08, 0x10, 0x1f };

static const uint8_t *get_glyph(char ch) {
    if (ch >= 'a' && ch <= 'z') {
        ch = (char)(ch - 'a' + 'A');
    }
    switch (ch) {
        case ' ': return GLYPH_SPACE;
        case '!': return GLYPH_EXCL;
        case ',': return GLYPH_COMMA;
        case '+': return GLYPH_PLUS;
        case '-': return GLYPH_MINUS;
        case '.': return GLYPH_DOT;
        case '/': return GLYPH_SLASH;
        case ':': return GLYPH_COLON;
        case '=': return GLYPH_EQ;
        case '?': return GLYPH_QUEST;

        case '0': return GLYPH_0;
        case '1': return GLYPH_1;
        case '2': return GLYPH_2;
        case '3': return GLYPH_3;
        case '4': return GLYPH_4;
        case '5': return GLYPH_5;
        case '6': return GLYPH_6;
        case '7': return GLYPH_7;
        case '8': return GLYPH_8;
        case '9': return GLYPH_9;

        case 'A': return GLYPH_A;
        case 'B': return GLYPH_B;
        case 'C': return GLYPH_C;
        case 'D': return GLYPH_D;
        case 'E': return GLYPH_E;
        case 'F': return GLYPH_F;
        case 'G': return GLYPH_G;
        case 'H': return GLYPH_H;
        case 'I': return GLYPH_I;
        case 'J': return GLYPH_J;
        case 'K': return GLYPH_K;
        case 'L': return GLYPH_L;
        case 'M': return GLYPH_M;
        case 'N': return GLYPH_N;
        case 'O': return GLYPH_O;
        case 'P': return GLYPH_P;
        case 'Q': return GLYPH_Q;
        case 'R': return GLYPH_R;
        case 'S': return GLYPH_S;
        case 'T': return GLYPH_T;
        case 'U': return GLYPH_U;
        case 'V': return GLYPH_V;
        case 'W': return GLYPH_W;
        case 'X': return GLYPH_X;
        case 'Y': return GLYPH_Y;
        case 'Z': return GLYPH_Z;
        default:  return GLYPH_QUEST;
    }
}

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
} gl2dContext;

static gl2dContext ctx = {0};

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

    if (SDL_Init(SDL_INIT_VIDEO | SDL_INIT_EVENTS) != 0) {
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

    glSetColor(SWEET_VANILLA_CREAM);
    return true;
}

void glScreenClose(void) {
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
