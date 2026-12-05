
// Student Name: YOUR FULL NAME
// Student ID: YOUR STUDENT ID
// Section: YOUR SECTION
// Project: Rush Hour Taxi Game
//
// ============================================================
//  game.cpp  -  RUSH HOUR : Taxi Driving Game
//  Course     : Programming Fundamentals (CS07) - Semester Project
//
//  SINGLE FILE SUBMISSION
//  ----------------------
//  Every structure, class, function, algorithm and pixel of this
//  game lives in this one file.  It does NOT need util.cpp and it
//  does NOT need any image/asset file: the whole city is drawn
//  procedurally with the OpenGL primitives that ship with the
//  university framework (freeglut + OpenGL/GLU).
//
//  BUILD (Windows, MSYS2 UCRT64 toolchain from the starter kit)
//      g++ -g3 -Wall -static game.cpp -o game.exe ^
//          -lfreeglut -lopengl32 -lglu32 -lgdi32 -lwinmm -luser32
//
//  BUILD (Linux, same environment the starter Makefile uses)
//      g++ -g3 -Wall game.cpp -o game -lglut -lGL -lGLU -lm
//      ./game
//
//  The file is also safe to link next to the starter's util.cpp:
//  every helper below is declared 'static' (internal linkage), so
//  no symbol here can ever collide with a symbol in util.cpp.
// ============================================================

#ifndef FREEGLUT_STATIC
#define FREEGLUT_STATIC          /* static freeglut on Windows, ignored on Linux */
#endif

#include <GL/freeglut.h>         /* window, input, timer, bitmap fonts, GL/GLU */
#ifdef _WIN32
#include <windows.h>             /* only used once, to keep the window DPI exact */
#endif
#include <iostream>
#include <fstream>
#include <string>
#include <sstream>
#include <cmath>
#include <cstdlib>
#include <cstring>
#include <ctime>

using namespace std;

// ============================================================
//  1.  CONSTANTS  -  window / board geometry
// ============================================================

const int   WIN_W = 1020;                    // window width  (pixels)
const int   WIN_H = 840;                     // window height (pixels)

const int   GRID  = 20;                      // logical board is 20 x 20
const int   CELL  = 36;                      // pixels per cell
const int   BX    = 14;                      // board origin, bottom-left
const int   BY    = 54;
const int   BOARD_PX = GRID * CELL;          // 720

const int   HUD_TOP_Y = 776;                 // header strip
const int   HUD_TOP_H = 56;
const int   HUD_BAR_Y = 8;                   // bottom message strip
const int   HUD_BAR_H = 38;
const int   SIDE_X    = 742;                 // right sidebar
const int   SIDE_W    = 262;

const int   FRAME_MS = 16;                   // ~60 frames per second

// ----- gameplay tuning -------------------------------------
const float GAME_TIME            = 180.0f;   // three minutes
const int   WIN_SCORE            = 100;      // winning condition
const int   TARGET_BUILDINGS     = 140;      // 35% of 400 cells
const int   START_CARS           = 6;
const int   MAX_PASSENGERS       = 5;
const int   MIN_PASSENGERS       = 3;
const int   DELIVER_POINTS       = 10;
const int   OVERTAKE_POINTS      = 1;
const int   HIT_PERSON_POINTS    = -5;
const float START_TRAFFIC_SPEED  = 1.60f;    // cells per second
const float SPEED_PER_DROP       = 0.16f;
const float MAX_TRAFFIC_SPEED    = 3.20f;
const int   MAX_CAR_CAPACITY     = 48;

const char* HIGHSCORE_FILE = "highscores.txt";

// ============================================================
//  2.  COLOUR PALETTE
//  A small, hand picked cartoon palette (kept together so the
//  whole game can be re-skinned from one place).
// ============================================================

struct Col { float r, g, b; };

static float fclampLocal(float v) { return v < 0.0f ? 0.0f : (v > 1.0f ? 1.0f : v); }
static Col mkCol(float r, float g, float b) { Col c; c.r = r; c.g = g; c.b = b; return c; }
static Col shade(Col c, float f)  { return mkCol(fclampLocal(c.r * f), fclampLocal(c.g * f), fclampLocal(c.b * f)); }

// ---- ink / outlines / UI -----------------------------------
const Col C_INK        = { 0.055f, 0.065f, 0.090f };
const Col C_OUTLINE    = { 0.115f, 0.130f, 0.165f };
const Col C_UI_BG      = { 0.075f, 0.090f, 0.120f };
const Col C_UI_BG2     = { 0.105f, 0.125f, 0.165f };
const Col C_UI_PANEL   = { 0.130f, 0.155f, 0.205f };
const Col C_UI_PANEL2  = { 0.165f, 0.195f, 0.255f };
const Col C_UI_EDGE    = { 0.245f, 0.295f, 0.380f };
const Col C_UI_EDGE_L  = { 0.360f, 0.430f, 0.540f };
const Col C_WHITE      = { 0.965f, 0.970f, 0.980f };
const Col C_MUTED      = { 0.620f, 0.670f, 0.750f };
const Col C_DIM        = { 0.420f, 0.470f, 0.550f };
const Col C_ACCENT     = { 0.988f, 0.780f, 0.196f };
const Col C_ACCENT_D   = { 0.820f, 0.590f, 0.090f };
const Col C_GREEN_UI   = { 0.400f, 0.870f, 0.470f };
const Col C_RED_UI     = { 0.930f, 0.350f, 0.330f };
const Col C_BLUE_UI    = { 0.380f, 0.680f, 0.960f };

// ---- city --------------------------------------------------
const Col C_ASPHALT    = { 0.298f, 0.315f, 0.372f };
const Col C_ASPHALT_D  = { 0.255f, 0.272f, 0.328f };
const Col C_ASPHALT_L  = { 0.352f, 0.372f, 0.430f };
const Col C_LANE       = { 0.960f, 0.966f, 0.980f };
const Col C_CURB       = { 0.712f, 0.716f, 0.740f };
const Col C_CURB_D     = { 0.560f, 0.565f, 0.600f };
const Col C_SIDEWALK   = { 0.808f, 0.788f, 0.748f };
const Col C_SIDEWALK_D = { 0.706f, 0.686f, 0.648f };
const Col C_BRICK      = { 0.735f, 0.445f, 0.350f };
const Col C_BRICK_D    = { 0.635f, 0.365f, 0.290f };
const Col C_GRASS      = { 0.408f, 0.735f, 0.328f };
const Col C_GRASS_D    = { 0.300f, 0.612f, 0.252f };
const Col C_WINDOW     = { 0.620f, 0.850f, 0.950f };
const Col C_WINDOW_D   = { 0.430f, 0.680f, 0.830f };
const Col C_GLASS      = { 0.480f, 0.720f, 0.860f };
const Col C_WOOD       = { 0.720f, 0.505f, 0.300f };
const Col C_METAL      = { 0.560f, 0.600f, 0.660f };
const Col C_TREE_DARK  = { 0.128f, 0.400f, 0.202f };
const Col C_TREE_MID   = { 0.222f, 0.588f, 0.268f };
const Col C_TREE_LIGHT = { 0.402f, 0.782f, 0.352f };
const Col C_TRUNK      = { 0.455f, 0.300f, 0.195f };
const Col C_SHADOW     = { 0.030f, 0.045f, 0.070f };

// building palettes: 0 shop-brick 1 cream 2 office 3 restaurant 4 park 5 plaza
const Col BLD_BODY[6] = {
    { 0.822f, 0.502f, 0.372f },
    { 0.912f, 0.822f, 0.640f },
    { 0.572f, 0.702f, 0.838f },
    { 0.862f, 0.420f, 0.368f },
    { 0.438f, 0.748f, 0.372f },
    { 0.782f, 0.748f, 0.700f }
};
const Col BLD_ROOF[6] = {
    { 0.688f, 0.398f, 0.288f },
    { 0.798f, 0.712f, 0.542f },
    { 0.470f, 0.592f, 0.728f },
    { 0.728f, 0.330f, 0.292f },
    { 0.360f, 0.628f, 0.318f },
    { 0.672f, 0.640f, 0.592f }
};

// traffic body colours (never red / never yellow, per the spec)
const Col CAR_COLORS[6] = {
    { 0.330f, 0.620f, 0.900f },   // blue
    { 0.400f, 0.760f, 0.520f },   // green
    { 0.920f, 0.930f, 0.945f },   // white
    { 0.950f, 0.600f, 0.200f },   // orange
    { 0.660f, 0.520f, 0.860f },   // purple
    { 0.300f, 0.800f, 0.850f }    // cyan
};

// passenger shirt colours
const Col SHIRT_COLORS[6] = {
    { 0.880f, 0.330f, 0.380f }, { 0.280f, 0.560f, 0.860f },
    { 0.320f, 0.700f, 0.500f }, { 0.900f, 0.620f, 0.220f },
    { 0.620f, 0.420f, 0.820f }, { 0.930f, 0.470f, 0.560f }
};
const Col C_SKIN = { 0.965f, 0.800f, 0.665f };

// ============================================================
//  3.  SMALL MATH / STRING HELPERS
// ============================================================

static int   imin(int a, int b) { return a < b ? a : b; }
static int   imax(int a, int b) { return a > b ? a : b; }
static int   iabs(int v)        { return v < 0 ? -v : v; }
static float fclamp(float v, float lo, float hi) { return v < lo ? lo : (v > hi ? hi : v); }
static float lerpF(float a, float b, float t)    { return a + (b - a) * t; }
static float rad(float deg)     { return deg * 3.14159265358979f / 180.0f; }

static int randInt(int lo, int hi) {              // inclusive on both ends
    if (hi <= lo) return lo;
    return lo + (rand() % (hi - lo + 1));
}
static float randF() { return (float)rand() / (float)RAND_MAX; }

static string num2str(int n) { ostringstream o; o << n; return o.str(); }
static string num2str2(float v) {                 // one decimal place
    ostringstream o;
    o.precision(1);
    o << fixed << v;
    return o.str();
}
static string clockStr(float seconds) {           // 2:59 style
    if (seconds < 0.0f) seconds = 0.0f;
    int total = (int)(seconds + 0.999f);
    int m = total / 60, s = total % 60;
    string out = num2str(m) + ":";
    if (s < 10) out += "0";
    out += num2str(s);
    return out;
}

// deterministic per-cell pseudo random value (keeps road speckles stable)
static unsigned int hash2(int a, int b) {
    unsigned int h = (unsigned int)(a * 73856093) ^ (unsigned int)(b * 19349663);
    h ^= h >> 13; h *= 1274126177u; h ^= h >> 16;
    return h;
}

// ============================================================
//  4.  GRAPHICS LAYER
//  Wraps the framework's OpenGL primitives in reusable routines.
//  Everything is immediate mode (glBegin/glEnd) exactly like the
//  starter code, only organised so the city can be composed.
// ============================================================

static void setCol(Col c)              { glColor3f(c.r, c.g, c.b); }
static void setColA(Col c, float a)    { glColor4f(c.r, c.g, c.b, a); }

// ---------- rectangles ----------
static void fillRect(float x, float y, float w, float h, Col c) {
    if (w <= 0.0f || h <= 0.0f) return;
    setCol(c);
    glBegin(GL_QUADS);
    glVertex2f(x, y);         glVertex2f(x + w, y);
    glVertex2f(x + w, y + h); glVertex2f(x, y + h);
    glEnd();
}

static void fillRectA(float x, float y, float w, float h, Col c, float a) {
    if (w <= 0.0f || h <= 0.0f || a <= 0.0f) return;
    setColA(c, a);
    glBegin(GL_QUADS);
    glVertex2f(x, y);         glVertex2f(x + w, y);
    glVertex2f(x + w, y + h); glVertex2f(x, y + h);
    glEnd();
}

static void strokeRect(float x, float y, float w, float h, Col c, float t) {
    fillRect(x, y, w, t, c);
    fillRect(x, y + h - t, w, t, c);
    fillRect(x, y + t, t, h - 2 * t, c);
    fillRect(x + w - t, y + t, t, h - 2 * t, c);
}

// ---------- rounded rectangles ----------
// Emits a convex rounded-rect outline (call inside glBegin/glEnd).
static void pathRoundRect(float x, float y, float w, float h, float r) {
    if (r < 0.5f) {
        glVertex2f(x, y);         glVertex2f(x + w, y);
        glVertex2f(x + w, y + h); glVertex2f(x, y + h);
        return;
    }
    if (r > w * 0.5f) r = w * 0.5f;
    if (r > h * 0.5f) r = h * 0.5f;
    const int SEG = 5;
    float cx[4] = { x + r,     x + w - r, x + w - r, x + r     };
    float cy[4] = { y + r,     y + r,     y + h - r, y + h - r };
    float a0[4] = { 180.0f,    270.0f,    0.0f,      90.0f     };
    for (int k = 0; k < 4; ++k) {
        for (int i = 0; i <= SEG; ++i) {
            float a = rad(a0[k] + 90.0f * (float)i / (float)SEG);
            glVertex2f(cx[k] + cosf(a) * r, cy[k] + sinf(a) * r);
        }
    }
}

static void fillRoundRect(float x, float y, float w, float h, float r, Col c) {
    if (w <= 0.0f || h <= 0.0f) return;
    setCol(c);
    glBegin(GL_POLYGON);
    pathRoundRect(x, y, w, h, r);
    glEnd();
}

static void fillRoundRectA(float x, float y, float w, float h, float r, Col c, float a) {
    if (w <= 0.0f || h <= 0.0f || a <= 0.0f) return;
    setColA(c, a);
    glBegin(GL_POLYGON);
    pathRoundRect(x, y, w, h, r);
    glEnd();
}

static void strokeRoundRect(float x, float y, float w, float h, float r, Col c, float t) {
    setCol(c);
    glLineWidth(t);
    glBegin(GL_LINE_LOOP);
    pathRoundRect(x, y, w, h, r);
    glEnd();
}

// ---------- circles ----------
static void fillCircle(float cx, float cy, float r, Col c, float a = 1.0f) {
    if (r <= 0.0f) return;
    setColA(c, a);
    int seg = (r < 8.0f) ? 16 : (r < 20.0f ? 24 : 32);
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= seg; ++i) {
        float ang = rad(360.0f * (float)i / (float)seg);
        glVertex2f(cx + cosf(ang) * r, cy + sinf(ang) * r);
    }
    glEnd();
}

static void circleOutline(float cx, float cy, float r, Col c, float t) {
    setCol(c);
    glLineWidth(t);
    glBegin(GL_LINE_LOOP);
    for (int i = 0; i < 28; ++i) {
        float ang = rad(360.0f * (float)i / 28.0f);
        glVertex2f(cx + cosf(ang) * r, cy + sinf(ang) * r);
    }
    glEnd();
}

static void ringGlow(float cx, float cy, float r, float thick, Col c, float a) {
    if (a <= 0.0f) return;
    setColA(c, a);
    const int S = 44;
    glBegin(GL_TRIANGLE_STRIP);
    for (int i = 0; i <= S; ++i) {
        float ang = rad(360.0f * (float)i / (float)S);
        float ca = cosf(ang), sa = sinf(ang);
        glVertex2f(cx + ca * r, cy + sa * r);
        glVertex2f(cx + ca * (r + thick), cy + sa * (r + thick));
    }
    glEnd();
}

static void ellipse(float cx, float cy, float rx, float ry, Col c, float a) {
    setColA(c, a);
    const int S = 22;
    glBegin(GL_TRIANGLE_FAN);
    glVertex2f(cx, cy);
    for (int i = 0; i <= S; ++i) {
        float ang = rad(360.0f * (float)i / (float)S);
        glVertex2f(cx + cosf(ang) * rx, cy + sinf(ang) * ry);
    }
    glEnd();
}

// ---------- lines / triangles / polygons ----------
static void linePx(float x1, float y1, float x2, float y2, float t, Col c) {
    setCol(c);
    glLineWidth(t);
    glBegin(GL_LINES);
    glVertex2f(x1, y1);
    glVertex2f(x2, y2);
    glEnd();
}

static void fillTri(float x1, float y1, float x2, float y2, float x3, float y3, Col c) {
    setCol(c);
    glBegin(GL_TRIANGLES);
    glVertex2f(x1, y1); glVertex2f(x2, y2); glVertex2f(x3, y3);
    glEnd();
}

// ---------- text ----------
static void* fontFor(int size) {
    if (size >= 22) return GLUT_BITMAP_TIMES_ROMAN_24;
    if (size >= 17) return GLUT_BITMAP_HELVETICA_18;
    if (size >= 12) return GLUT_BITMAP_HELVETICA_12;
    return GLUT_BITMAP_HELVETICA_10;
}

static int stringWidth(const string& s, int size) {
    void* f = fontFor(size);
    int w = 0;
    for (unsigned int i = 0; i < s.size(); ++i) w += glutBitmapWidth(f, s[i]);
    return w;
}

// align: 0 = left, 1 = centre, 2 = right   (x is the anchor)
static void textPx(float x, float y, const string& s, int size, Col c, int align = 0) {
    if (s.empty()) return;
    void* f = fontFor(size);
    float tx = x;
    if (align == 1)      tx = x - stringWidth(s, size) * 0.5f;
    else if (align == 2) tx = x - (float)stringWidth(s, size);

    glPushMatrix();
    glLoadIdentity();
    glColor3f(c.r, c.g, c.b);
    glRasterPos3f(tx, y, 1.0f);
    for (unsigned int i = 0; i < s.size(); ++i) glutBitmapCharacter(f, s[i]);
    glPopMatrix();
}

// quick shadowed headline used by the menus
static void titleText(float x, float y, const string& s, int size, Col c, int align = 1) {
    textPx(x + 1.5f, y - 2.0f, s, size, mkCol(0.03f, 0.04f, 0.06f), align);
    textPx(x, y, s, size, c, align);
}

// ---------- reusable UI pieces ----------
static void panel(float x, float y, float w, float h, float r) {
    fillRoundRectA(x + 2, y - 3, w, h, r, C_SHADOW, 0.30f);
    fillRoundRect(x, y, w, h, r, C_UI_PANEL);
    strokeRoundRect(x, y, w, h, r, C_UI_EDGE, 1.2f);
    fillRoundRectA(x + 1, y + h - 1.5f, w - 2, 1.2f, 1.0f, C_UI_EDGE_L, 0.55f);
}

static void keyCap(float x, float y, float w, float h, const string& label) {
    fillRoundRect(x, y, w, h, 4.0f, C_UI_PANEL2);
    strokeRoundRect(x, y, w, h, 4.0f, C_UI_EDGE_L, 1.0f);
    textPx(x + w * 0.5f, y + h * 0.5f - 4.0f, label, 12, C_WHITE, 1);
}

static void progressBar(float x, float y, float w, float h, float t, Col fill) {
    fillRoundRect(x, y, w, h, h * 0.5f, C_UI_BG);
    if (t > 0.001f) fillRoundRect(x, y, w * fclamp(t, 0.0f, 1.0f), h, h * 0.5f, fill);
    strokeRoundRect(x, y, w, h, h * 0.5f, C_UI_EDGE, 1.0f);
}

// ============================================================
//  5.  GAME DATA TYPES
// ============================================================

enum Screen {
    SCR_MENU, SCR_NAME, SCR_COLOR, SCR_LEADER, SCR_HELP,
    SCR_PLAY, SCR_PAUSE, SCR_WIN, SCR_OVER
};

enum TaxiColor { TAXI_YELLOW, TAXI_RED };

enum Terrain { T_ROAD = 0, T_BUILDING = 1 };
enum Obstacle { OB_NONE = 0, OB_TREE, OB_BOX, OB_CONE };

// what the taxi would hit if it entered a cell (Part 6 collision table)
enum HitKind {
    HIT_NONE = 0,
    HIT_BUILDING,   // solid city block: blocks, no points
    HIT_TREE,       // obstacle: -4 yellow / -2 red
    HIT_BOX,        // obstacle: -4 yellow / -2 red
    HIT_CONE,       // obstacle: -4 yellow / -2 red
    HIT_CAR,        // traffic:  -2 yellow / -3 red
    HIT_PERSON      // pedestrian: -5
};

// four logical directions: 0 = up, 1 = right, 2 = down, 3 = left
const int DIR_R[4] = { -1, 0, 1,  0 };
const int DIR_C[4] = {  0, 1, 0, -1 };

// One rectangular piece of city.  Buildings are generated as bars and
// then decomposed into rectangles so each piece can be drawn as one
// detailed block (roof, windows, awnings, garden, ...).
struct Block {
    int r, c, w, h;      // top-left cell + size in cells
    int style;           // 0 shop, 1 house, 2 office, 3 restaurant, 4 park, 5 plaza
};

// Part 8: passenger lifecycle.  A slot that holds nobody is DELIVERED,
// so a delivered customer can never be picked up or drawn again.
enum PassState { PS_WAITING, PS_ONBOARD, PS_DELIVERED };

struct Passenger {
    int  id;             // unique customer id (never reused, Part 1)
    int  row, col;       // waiting position
    int  dRow, dCol;     // destination, assigned at pickup (-1 = not yet)
    PassState state;     // waiting / picked up / delivered
    int  shirt;          // shirt colour index
    float phase;         // animation offset so they do not bob in sync
};

// Part 2: what a traffic car is doing right now
enum CarState { CAR_CRUISE, CAR_TURN, CAR_WAIT, CAR_TURNAROUND };

struct Car {
    int   id;              // unique vehicle id (Part 5 overtake tracking)
    int   row, col;        // logical cell (the cell it has claimed)
    int   prevRow, prevCol;  // cell it visually came from
    int   dir;             // 0..3 current heading
    int   state;           // CarState: cruise / turn / wait / turnaround
    float timer;           // independent movement clock, counted in steps
    float accum;           // 0..1 interpolation towards row/col
    float speedMul;        // per-car speed personality (0.85 .. 1.15)
    float lastMoveT;       // runTime of the last cell change (moving proof)
    float waitT;           // seconds spent blocked, used to re-route
    float otLock;          // overtake cooldown so one event pays once
    bool  otBehind;        // taxi was behind / level with this car last check
    int   color;           // index into CAR_COLORS
};

struct Taxi {
    int   row, col;
    int   prevRow, prevCol;
    int   dir;               // facing
    float anim;              // 1 -> 0 interpolation from prev to current
    TaxiColor color;
    float cooldown;          // seconds until the next accepted step
    bool  carrying;
    int   passIdx;           // index of the onboard passenger
    bool  autoMode;
};

struct Leader {
    char name[24];
    int  score;
};

struct Game {
    Screen screen;

    // ---- player identity ----
    char      name[20];
    int       nameLen;
    TaxiColor selColor;
    bool      selRandom;
    int       menuSel;           // Part 1: keyboard-highlighted menu card
    int       menuHover;         // Part 1: mouse-hovered menu card (-1 none)

    // ---- world (heap allocated) ----
    unsigned char* terrain;      // GRID*GRID, T_ROAD / T_BUILDING
    unsigned char* obs;          // GRID*GRID, Obstacle value
    Block*         blocks;       // GRID*GRID slots max
    int            blockCount;

    Car*  cars;                  // dynamic array, grows during the game
    int   carCount;
    int   carCap;
    int   nextCarId;             // monotonic vehicle id source
    int   trafficLevel;          // Part 6: deliveries / 2 milestone counter

    Passenger pass[MAX_PASSENGERS];
    int       passCount;
    int       nextPassId;      // monotonic customer id source

    Leader board[5];             // Part 4: arrays of exactly five entries
    int    boardCount;

    Taxi taxi;

    // ---- score / clock ----
    int   score;
    int   deliveries;
    int   overtakes;
    int   hits;
    float timeLeft;
    float trafficSpeed;
    bool  won;

    // ---- feel ----
    float bumpLock;              // no repeated penalty for a moment
    float shake;                 // screen shake timer
    float hitFlash;              // red ring flash around the taxi after a bump
    float popT;                  // floating score-deduction popup life
    int   popPts;                // points shown by the popup
    float popX, popY;            // world position of the popup
    float toastT;                // message life
    char  toast[80];
    float autoTimer;             // auto-drive re-plan timer
    int   autoPath[GRID * GRID]; // Part 1/7: reconstructed BFS route (cell ids)
    int   autoPathLen;           // number of cells in the route (0 = none)
    int   autoPathAt;            // index of the cell the taxi occupies now
    int   autoGoalR, autoGoalC;  // current target: pickup stand / destination
    int   autoTargetId;          // customer id the route services (-1 = none)
    bool  autoCarry;             // carrying flag when the route was planned
    float autoFailT;             // rate limit for the "no route" message
    float autoStuckT;            // seconds AUTO has been unable to advance
    float destPulse;
    float runTime;               // total elapsed time of the current game
    int   winRank;               // leaderboard position (-1 = did not place)
};

static Game g;

// ============================================================
//  6.  BOARD ACCESS HELPERS
// ============================================================

static int idx(int r, int c) { return r * GRID + c; }
static bool inBounds(int r, int c) { return r >= 0 && r < GRID && c >= 0 && c < GRID; }
static bool isRoad(int r, int c)   { return inBounds(r, c) && g.terrain[idx(r, c)] == T_ROAD; }

// pixel helpers: row 0 is the TOP row of the board
static float cellX(int c)  { return (float)(BX + c * CELL); }
static float cellY(int r)  { return (float)(BY + (GRID - 1 - r) * CELL); }
static float cellCX(int c) { return (float)(BX + c * CELL) + CELL * 0.5f; }
static float cellCY(int r) { return (float)(BY + (GRID - 1 - r) * CELL) + CELL * 0.5f; }

// ============================================================
//  7.  MEMORY MANAGEMENT
//  Every allocation is owned here and released by freeWorld(),
//  so restarting a game can never leak.
// ============================================================

static void allocWorld() {
    g.terrain = new unsigned char[GRID * GRID];
    g.obs     = new unsigned char[GRID * GRID];
    g.blocks  = new Block[GRID * GRID];

    for (int i = 0; i < GRID * GRID; ++i) {
        g.terrain[i] = T_ROAD;
        g.obs[i]     = OB_NONE;
    }
    g.blockCount = 0;

    g.carCap   = 10;
    g.cars     = new Car[g.carCap];
    g.carCount = 0;
    g.nextCarId = 0;

    for (int i = 0; i < MAX_PASSENGERS; ++i) {
        g.pass[i].state = PS_DELIVERED;
        g.pass[i].id    = 0;
    }
    g.passCount  = 0;
    g.nextPassId = 0;
}

static void freeWorld() {
    delete[] g.terrain;  g.terrain = NULL;
    delete[] g.obs;      g.obs     = NULL;
    delete[] g.blocks;   g.blocks  = NULL;
    delete[] g.cars;     g.cars    = NULL;
    g.blockCount = 0;
    g.carCount   = 0;
    g.carCap     = 0;
    g.passCount  = 0;
}

// Grow the traffic array (classic capacity doubling on the heap).
static void growCarArray() {
    if (g.carCount < g.carCap) return;
    int newCap = g.carCap * 2;
    if (newCap > MAX_CAR_CAPACITY) newCap = MAX_CAR_CAPACITY;
    if (newCap <= g.carCap) return;

    Car* bigger = new Car[newCap];
    for (int i = 0; i < g.carCount; ++i) bigger[i] = g.cars[i];
    delete[] g.cars;
    g.cars   = bigger;
    g.carCap = newCap;
}

// ============================================================
//  8.  SEARCH UTILITIES  (breadth first search)
//  distField() returns a heap array of GRID*GRID distances from
//  (sr, sc) over drivable cells.  The caller owns / deletes it.
// ============================================================

static int carAt(int r, int c) {
    for (int i = 0; i < g.carCount; ++i)
        if (g.cars[i].row == r && g.cars[i].col == c) return i;
    return -1;
}

static int passengerAt(int r, int c) {
    for (int i = 0; i < MAX_PASSENGERS; ++i)
        if (g.pass[i].state == PS_WAITING &&
            g.pass[i].row == r && g.pass[i].col == c) return i;
    return -1;
}

// Part 1/8: only WAITING customers count as "on the map".
static bool isWaiting(const Passenger& p) { return p.state == PS_WAITING; }

static int waitingCount() {
    int n = 0;
    for (int i = 0; i < MAX_PASSENGERS; ++i)
        if (isWaiting(g.pass[i])) ++n;
    return n;
}

static int* distField(int sr, int sc, bool blockObs, bool blockCars) {
    int* dist  = new int[GRID * GRID];
    int* queue = new int[GRID * GRID];
    for (int i = 0; i < GRID * GRID; ++i) dist[i] = -1;

    if (!inBounds(sr, sc) || !isRoad(sr, sc)) {
        delete[] queue;
        return dist;
    }

    int head = 0, tail = 0;
    dist[idx(sr, sc)] = 0;
    queue[tail++] = idx(sr, sc);

    while (head < tail) {
        int cur = queue[head++];
        int r = cur / GRID, c = cur % GRID;
        for (int d = 0; d < 4; ++d) {
            int nr = r + DIR_R[d], nc = c + DIR_C[d];
            if (!inBounds(nr, nc)) continue;
            int ni = idx(nr, nc);
            if (dist[ni] != -1)          continue;
            if (g.terrain[ni] != T_ROAD) continue;
            if (blockObs && g.obs[ni] != OB_NONE) continue;
            if (blockCars && carAt(nr, nc) >= 0)  continue;
            dist[ni] = dist[cur] + 1;
            queue[tail++] = ni;
        }
    }
    delete[] queue;
    return dist;
}

static bool reachable(int sr, int sc, int tr, int tc, bool blockObs) {
    int* d = distField(sr, sc, blockObs, false);
    bool ok = (d[idx(tr, tc)] >= 0);
    delete[] d;
    return ok;
}

// ---- Part 1/2: genuine BFS shortest path ----------------------
// Queue + visited array + parent array, four-directional expansion
// over the REAL terrain / occupancy.  On success outPath holds the
// reconstructed route (outPath[0] = start, outPath[len-1] = target)
// and the function returns true; otherwise it returns false.
// Pure logic: no rendering and no movement happens here.
static bool findPath(int sr, int sc, int tr, int tc,
                     bool blockCars, bool blockPeds,
                     int* outPath, int& outLen) {
    outLen = 0;
    if (!inBounds(sr, sc) || !inBounds(tr, tc)) return false;
    if (!isRoad(sr, sc) || !isRoad(tr, tc))     return false;

    int  queue[GRID * GRID];
    int  parent[GRID * GRID];
    bool visited[GRID * GRID];
    for (int i = 0; i < GRID * GRID; ++i) { parent[i] = -1; visited[i] = false; }

    int head = 0, tail = 0;
    int si = idx(sr, sc), ti = idx(tr, tc);
    visited[si] = true;
    queue[tail++] = si;
    bool found = (si == ti);

    while (head < tail && !found) {
        int cur = queue[head++];
        int r = cur / GRID, c = cur % GRID;
        for (int d = 0; d < 4; ++d) {                 // UP / DOWN / LEFT / RIGHT
            int nr = r + DIR_R[d], nc = c + DIR_C[d];
            if (!inBounds(nr, nc)) continue;          // never off the board
            int ni = idx(nr, nc);
            if (visited[ni])                  continue;
            if (g.terrain[ni] != T_ROAD)      continue;   // buildings
            if (g.obs[ni] != OB_NONE)         continue;   // trees / boxes
            if (blockCars && carAt(nr, nc) >= 0) continue; // occupied traffic
            if (blockPeds && ni != ti && passengerAt(nr, nc) >= 0) continue;
            visited[ni] = true;
            parent[ni]  = cur;
            queue[tail++] = ni;
            if (ni == ti) { found = true; break; }
        }
    }
    if (!found) return false;

    int rev[GRID * GRID];                            // walk parents backwards
    int n = 0;
    for (int cur = ti; cur != -1; cur = parent[cur]) rev[n++] = cur;
    for (int i = 0; i < n; ++i) outPath[i] = rev[n - 1 - i];
    outLen = n;
    return true;
}

// Part 6: may the taxi step onto this cell right now?
static bool cellFreeForTaxi(int r, int c) {
    if (!inBounds(r, c))             return false;
    if (!isRoad(r, c))               return false;
    if (g.obs[idx(r, c)] != OB_NONE) return false;
    if (carAt(r, c) >= 0)            return false;
    if (passengerAt(r, c) >= 0)      return false;
    return true;
}

// ============================================================
//  9.  BOARD GENERATION
//  65% roads / 35% buildings, buildings placed as city blocks,
//  a road ring on the border and a carved BFS corridor that makes
//  sure all four corners are always reachable.
// ============================================================

static int countBuildings() {
    int n = 0;
    for (int i = 0; i < GRID * GRID; ++i) if (g.terrain[i] == T_BUILDING) ++n;
    return n;
}

// Clear a Manhattan corridor from (sr,sc) towards the board corner so the
// cell is definitely connected.  Uses a BFS distance field that ignores
// walls, then walks "downhill" towards (0,0), turning buildings into road.
static void carveCorridor(int sr, int sc) {
    int* dist = new int[GRID * GRID];
    int* q    = new int[GRID * GRID];
    for (int i = 0; i < GRID * GRID; ++i) dist[i] = -1;
    dist[idx(0, 0)] = 0;
    int head = 0, tail = 0;
    q[tail++] = idx(0, 0);
    while (head < tail) {
        int cur = q[head++];
        int r = cur / GRID, c = cur % GRID;
        for (int d = 0; d < 4; ++d) {
            int nr = r + DIR_R[d], nc = c + DIR_C[d];
            if (!inBounds(nr, nc)) continue;
            int ni = idx(nr, nc);
            if (dist[ni] != -1) continue;
            dist[ni] = dist[cur] + 1;
            q[tail++] = ni;
        }
    }

    int r = sr, c = sc, guard = 0;
    while (!(r == 0 && c == 0) && guard++ < 400) {
        g.terrain[idx(r, c)] = T_ROAD;
        g.obs[idx(r, c)]     = OB_NONE;
        int best = dist[idx(r, c)], br = r, bc = c;
        for (int d = 0; d < 4; ++d) {
            int nr = r + DIR_R[d], nc = c + DIR_C[d];
            if (!inBounds(nr, nc)) continue;
            if (dist[idx(nr, nc)] == best - 1) { br = nr; bc = nc; break; }
        }
        if (br == r && bc == c) break;
        r = br; c = bc;
    }
    g.terrain[idx(0, 0)] = T_ROAD;
    delete[] dist;
    delete[] q;
}

static void ensureCornersReachable() {
    int corners[4][2] = { {0,0}, {0,GRID-1}, {GRID-1,0}, {GRID-1,GRID-1} };
    for (int k = 0; k < 4; ++k) {
        if (!reachable(0, 0, corners[k][0], corners[k][1], false))
            carveCorridor(corners[k][0], corners[k][1]);
    }
}

// Decompose the building cells into tidy rectangles (greedy).
static void buildBlocks() {
    unsigned char* used = new unsigned char[GRID * GRID];
    for (int i = 0; i < GRID * GRID; ++i) used[i] = 0;
    g.blockCount = 0;

    for (int r = 0; r < GRID; ++r) {
        for (int c = 0; c < GRID; ++c) {
            int i = idx(r, c);
            if (g.terrain[i] != T_BUILDING || used[i]) continue;

            int w = 1;
            while (c + w < GRID && g.terrain[idx(r, c + w)] == T_BUILDING &&
                   !used[idx(r, c + w)]) ++w;

            int h = 1;
            bool canGrow = true;
            while (r + h < GRID && canGrow) {
                for (int k = 0; k < w; ++k) {
                    int ni = idx(r + h, c + k);
                    if (g.terrain[ni] != T_BUILDING || used[ni]) { canGrow = false; break; }
                }
                if (canGrow) ++h;
            }

            for (int rr = r; rr < r + h; ++rr)
                for (int cc = c; cc < c + w; ++cc) used[idx(rr, cc)] = 1;

            if (g.blockCount < GRID * GRID) {
                Block b;
                b.r = r; b.c = c; b.w = w; b.h = h;
                b.style = (int)(hash2(r * 3 + 1, c * 5 + 2) % 6u);
                g.blocks[g.blockCount++] = b;
            }
        }
    }
    delete[] used;
}

static int countReachableRoad(int sr, int sc, bool blockObs) {
    int* d = distField(sr, sc, blockObs, false);
    int n = 0;
    for (int i = 0; i < GRID * GRID; ++i)
        if (d[i] >= 0) ++n;
    delete[] d;
    return n;
}

static void ensureAllRoadsConnected() {
    for (int pass = 0; pass < GRID * GRID; ++pass) {
        int* d = distField(0, 0, false, false);
        int isoR = -1, isoC = -1;
        for (int r = 0; r < GRID && isoR < 0; ++r) {
            for (int c = 0; c < GRID; ++c) {
                if (g.terrain[idx(r, c)] == T_ROAD && d[idx(r, c)] < 0) {
                    isoR = r;
                    isoC = c;
                    break;
                }
            }
        }
        delete[] d;
        if (isoR < 0) break;
        carveCorridor(isoR, isoC);
    }
}

// Trees, crates and cones: logical obstacles that the taxi may never
// enter, exactly like the buildings.  Each placement is validated so it
// can never cut the board into disconnected pieces.
static void placeObstacles() {
    int want   = randInt(9, 13);
    int placed = 0, tries = 0;
    int baseReach = countReachableRoad(0, 0, true);
    while (placed < want && tries < 500) {
        ++tries;
        int r = randInt(0, GRID - 1);
        int c = randInt(0, GRID - 1);
        int i = idx(r, c);
        if (g.terrain[i] != T_ROAD) continue;
        if (g.obs[i] != OB_NONE)    continue;
        if (r == 0 && c == 0)       continue;          // taxi spawn
        if (iabs(r - 0) + iabs(c - 0) <= 1) continue;  // keep the spawn open

        g.obs[i] = (unsigned char)randInt(1, 3);
        int newReach = countReachableRoad(0, 0, true);
        if (newReach != baseReach - 1) { g.obs[i] = OB_NONE; continue; }

        bool cornersOk = true;
        int corners[4][2] = { {0,0}, {0,GRID-1}, {GRID-1,0}, {GRID-1,GRID-1} };
        for (int k = 0; k < 4 && cornersOk; ++k)
            if (!reachable(0, 0, corners[k][0], corners[k][1], true)) cornersOk = false;
        if (!cornersOk) { g.obs[i] = OB_NONE; continue; }

        baseReach = newReach;
        ++placed;
    }
}

static void generateFallbackBoard() {
    for (int i = 0; i < GRID * GRID; ++i) {
        g.terrain[i] = T_ROAD;
        g.obs[i]     = OB_NONE;
    }
    // Deterministic 35% city-block grid (140 building cells) with clear avenues
    int built = 0;
    for (int r = 1; r < GRID - 1 && built < TARGET_BUILDINGS; r += 3) {
        for (int c = 1; c < GRID - 1 && built < TARGET_BUILDINGS; c += 3) {
            for (int dr = 0; dr < 2 && r + dr < GRID - 1 && built < TARGET_BUILDINGS; ++dr) {
                for (int dc = 0; dc < 2 && c + dc < GRID - 1 && built < TARGET_BUILDINGS; ++dc) {
                    g.terrain[idx(r + dr, c + dc)] = T_BUILDING;
                    ++built;
                }
            }
        }
    }
    ensureCornersReachable();
    ensureAllRoadsConnected();
}

static void generateBoard() {
    bool valid = false;
    for (int attempt = 0; attempt < 40; ++attempt) {
        for (int i = 0; i < GRID * GRID; ++i) {
            g.terrain[i] = T_ROAD;
            g.obs[i]     = OB_NONE;
        }

        int built = 0, guard = 0;
        while (built < TARGET_BUILDINGS && guard < 6000) {
            ++guard;
            int len = randInt(2, 5);
            bool horizontal = (randInt(0, 99) < 55);

            int r = randInt(1, GRID - 2);
            int c = randInt(1, GRID - 2);
            if (horizontal) { if (c + len > GRID - 1) continue; }
            else            { if (r + len > GRID - 1) continue; }

            int fresh = 0;
            for (int k = 0; k < len; ++k) {
                int rr = horizontal ? r : r + k;
                int cc = horizontal ? c + k : c;
                if (g.terrain[idx(rr, cc)] == T_ROAD) ++fresh;
            }
            if (fresh == 0) continue;
            if (built + fresh > TARGET_BUILDINGS + 8) continue;

            for (int k = 0; k < len; ++k) {
                int rr = horizontal ? r : r + k;
                int cc = horizontal ? c + k : c;
                g.terrain[idx(rr, cc)] = T_BUILDING;
            }
            built += fresh;
        }

        // the border ring always stays road, and the taxi spawn stays clear
        for (int k = 0; k < GRID; ++k) {
            g.terrain[idx(0, k)]      = T_ROAD;
            g.terrain[idx(GRID - 1, k)] = T_ROAD;
            g.terrain[idx(k, 0)]      = T_ROAD;
            g.terrain[idx(k, GRID - 1)] = T_ROAD;
        }
        g.terrain[idx(0, 0)] = T_ROAD;
        g.terrain[idx(0, 1)] = T_ROAD;
        g.terrain[idx(1, 0)] = T_ROAD;

        ensureCornersReachable();
        ensureAllRoadsConnected();

        int nb = countBuildings();
        if (nb >= TARGET_BUILDINGS - 12 && nb <= TARGET_BUILDINGS + 12) {
            valid = true;
            break;
        }
    }
    if (!valid) generateFallbackBoard();

    buildBlocks();
    placeObstacles();
}

// ============================================================
//  10.  FEEDBACK HELPERS
// ============================================================

static void finishGame(bool won);      // defined with the game lifecycle

static void showToast(const string& msg) {
    strncpy(g.toast, msg.c_str(), sizeof(g.toast) - 1);
    g.toast[sizeof(g.toast) - 1] = '\0';
    g.toastT = 2.4f;
}

static void addScore(int pts) { g.score += pts; }

// penalties depend on the chosen taxi (spec: red vs yellow)
static int obstaclePenalty() { return (g.taxi.color == TAXI_YELLOW) ? -4 : -2; }
static int carPenalty()      { return (g.taxi.color == TAXI_YELLOW) ? -2 : -3; }
static float taxiStepTime()  { return (g.taxi.color == TAXI_YELLOW) ? 0.105f : 0.145f; }

// ---- Part 6: what is in the target cell? -------------------
// Pure query: it never mutates state, so both the manual driver and
// the AUTO planner can ask "is this cell safe?" before committing.
static HitKind checkCollision(int r, int c) {
    if (!inBounds(r, c))                 return HIT_BUILDING;
    int i = idx(r, c);
    if (g.terrain[i] == T_BUILDING)      return HIT_BUILDING;
    if (g.obs[i] == OB_TREE)             return HIT_TREE;
    if (g.obs[i] == OB_BOX)              return HIT_BOX;
    if (g.obs[i] == OB_CONE)             return HIT_CONE;
    if (carAt(r, c) >= 0)                return HIT_CAR;
    if (passengerAt(r, c) >= 0)          return HIT_PERSON;
    return HIT_NONE;
}

// ---- Part 6: apply the exact assignment penalty ------------
// Returns true only when a penalty was actually booked, so callers
// know whether the collision "happened" (bumpLock suppresses repeats).
static bool applyCollisionPenalty(HitKind kind) {
    int pts = 0;
    const char* msg = "";
    switch (kind) {
    case HIT_TREE:
    case HIT_BOX:
    case HIT_CONE:  pts = obstaclePenalty();  msg = "HIT OBSTACLE";     break;
    case HIT_CAR:   pts = carPenalty();       msg = "HIT A CAR";        break;
    case HIT_PERSON:pts = HIT_PERSON_POINTS;  msg = "HIT A PEDESTRIAN"; break;
    default: return false;
    }
    if (g.bumpLock > 0.0f) return false;      // one event, one deduction

    addScore(pts);
    if (kind == HIT_PERSON) ++g.hits;
    g.bumpLock = 0.80f;
    g.shake    = 0.26f;
    g.hitFlash = 0.45f;
    g.popT     = 0.90f;
    g.popPts   = pts;
    g.popX     = cellCX(g.taxi.col);
    g.popY     = cellCY(g.taxi.row);
    showToast(string(msg) + "  " + num2str(pts));
    return true;
}

// ---- Part 6/8: clear every transient collision effect ------
static void resetCollisionState() {
    g.bumpLock = 0.0f;
    g.shake    = 0.0f;
    g.hitFlash = 0.0f;
    g.popT     = 0.0f;
    g.popPts   = 0;
}

static int directionFromDelta(int dr, int dc) {
    if (dr < 0) return 0;
    if (dc > 0) return 1;
    if (dr > 0) return 2;
    return 3;
}

// ============================================================
//  11.  PASSENGERS
// ============================================================

static int countReachableForTaxi(int sr, int sc, bool blockPeds) {
    int* dist  = new int[GRID * GRID];
    int* queue = new int[GRID * GRID];
    for (int i = 0; i < GRID * GRID; ++i) dist[i] = -1;
    if (!inBounds(sr, sc) || !isRoad(sr, sc)) {
        delete[] dist;
        delete[] queue;
        return 0;
    }
    int head = 0, tail = 0, count = 1;
    dist[idx(sr, sc)] = 0;
    queue[tail++] = idx(sr, sc);
    while (head < tail) {
        int cur = queue[head++];
        int r = cur / GRID, c = cur % GRID;
        for (int d = 0; d < 4; ++d) {
            int nr = r + DIR_R[d], nc = c + DIR_C[d];
            if (!inBounds(nr, nc)) continue;
            int ni = idx(nr, nc);
            if (dist[ni] != -1) continue;
            if (g.terrain[ni] != T_ROAD) continue;
            if (g.obs[ni] != OB_NONE) continue;
            if (blockPeds && passengerAt(nr, nc) >= 0) continue;
            dist[ni] = dist[cur] + 1;
            queue[tail++] = ni;
            ++count;
        }
    }
    delete[] dist;
    delete[] queue;
    return count;
}

static bool cellFreeForPedestrian(int r, int c) {
    if (!isRoad(r, c))                     return false;
    if (g.obs[idx(r, c)] != OB_NONE)       return false;
    if (carAt(r, c) >= 0)                  return false;
    if (g.taxi.row == r && g.taxi.col == c) return false;
    if (passengerAt(r, c) >= 0)            return false;
    if (g.taxi.carrying && g.taxi.passIdx >= 0) {
        const Passenger& ap = g.pass[g.taxi.passIdx];
        if (ap.dRow == r && ap.dCol == c)  return false;
    }
    return true;
}

static void spawnPassenger(int i) {
    Passenger* p = &g.pass[i];
    p->state = PS_DELIVERED;             // slot is empty while we place them
    p->id    = ++g.nextPassId;           // fresh identity: never a reused customer
    p->dRow  = -1;                       // destination is chosen at pickup
    p->dCol  = -1;

    int baseReach = countReachableForTaxi(g.taxi.row, g.taxi.col, true);

    // ---- waiting position: random, but only on a free road cell that keeps the city connected ----
    bool found = false;
    for (int tries = 0; tries < 600 && !found; ++tries) {
        int r = randInt(0, GRID - 1);
        int c = randInt(0, GRID - 1);
        if (!cellFreeForPedestrian(r, c)) continue;
        if (iabs(r - g.taxi.row) + iabs(c - g.taxi.col) < 3) continue;
        p->row = r; p->col = c; p->state = PS_WAITING;
        if (countReachableForTaxi(g.taxi.row, g.taxi.col, true) == baseReach - 1) {
            found = true;
        } else {
            p->state = PS_DELIVERED;
        }
    }
    if (!found) {                       // fallback: any free cell preserving connectivity
        for (int r = 0; r < GRID && !found; ++r) {
            for (int c = 0; c < GRID && !found; ++c) {
                if (!cellFreeForPedestrian(r, c)) continue;
                p->row = r; p->col = c; p->state = PS_WAITING;
                if (countReachableForTaxi(g.taxi.row, g.taxi.col, true) == baseReach - 1) {
                    found = true;
                } else {
                    p->state = PS_DELIVERED;
                }
            }
        }
    }
    if (!found) {                       // last resort: any free road cell
        for (int r = 0; r < GRID && !found; ++r)
            for (int c = 0; c < GRID && !found; ++c)
                if (cellFreeForPedestrian(r, c)) { p->row = r; p->col = c; found = true; }
    }
    if (!found) { p->state = PS_DELIVERED; return; }   // no free cell: stay empty

    p->shirt  = randInt(0, 5);
    p->phase  = randF() * 6.28318f;
    p->state  = PS_WAITING;
}

// ---- Part 4: random destination, chosen when the customer boards ----
// Uses the real board: road only, no obstacle, no car or pedestrian standing there,
// different from the pickup cell and reachable through the road network.
static void generateDestination(Passenger& p) {
    p.dRow = p.row;
    p.dCol = p.col;
    int* d = distField(p.row, p.col, true, false);
    bool destOk = false;
    for (int tries = 0; tries < 800 && !destOk; ++tries) {
        int r = randInt(0, GRID - 1);
        int c = randInt(0, GRID - 1);
        if (r == p.row && c == p.col) continue;
        if (!isRoad(r, c))              continue;
        if (g.obs[idx(r, c)] != OB_NONE) continue;
        if (carAt(r, c) >= 0)           continue;       // no vehicle parked there
        if (passengerAt(r, c) >= 0)     continue;       // no waiting pedestrian there
        if (d[idx(r, c)] < 0)           continue;       // must be reachable
        if (iabs(r - p.row) + iabs(c - p.col) < 4) continue;
        p.dRow = r; p.dCol = c; destOk = true;
    }
    if (!destOk) {                                     // fall back to the farthest clear cell
        int best = -1, br = p.row, bc = p.col;
        for (int r = 0; r < GRID; ++r) {
            for (int c = 0; c < GRID; ++c) {
                if (r == p.row && c == p.col) continue;
                if (passengerAt(r, c) >= 0) continue;
                if (d[idx(r, c)] > best) { best = d[idx(r, c)]; br = r; bc = c; }
            }
        }
        p.dRow = br; p.dCol = bc;
    }
    delete[] d;
}

// ---- Part 1/6: keep 3..5 customers waiting at all times ----------
// Boarding one temporarily removes a waiting sprite, so top the queue
// back up from the empty (DELIVERED) slots.
static void maintainPassengerQueue() {
    for (int guard = 0; guard < MAX_PASSENGERS; ++guard) {
        if (waitingCount() >= MIN_PASSENGERS) break;
        int slot = -1;
        for (int i = 0; i < MAX_PASSENGERS; ++i)
            if (g.pass[i].state == PS_DELIVERED) { slot = i; break; }
        if (slot < 0) break;               // all five slots busy: nothing to add
        spawnPassenger(slot);
    }
    g.passCount = waitingCount();
}

static void initPassengers() {
    for (int i = 0; i < MAX_PASSENGERS; ++i) {
        g.pass[i].state = PS_DELIVERED;
        g.pass[i].id    = 0;
    }
    g.passCount = randInt(MIN_PASSENGERS, MAX_PASSENGERS);
    for (int i = 0; i < g.passCount; ++i) spawnPassenger(i);
    maintainPassengerQueue();
}

// ============================================================
//  12.  TRAFFIC
// ============================================================

static void spawnCar() {
    if (g.carCount >= MAX_CAR_CAPACITY) return;
    growCarArray();
    if (g.carCount >= g.carCap) return;

    for (int tries = 0; tries < 400; ++tries) {
        int r = randInt(0, GRID - 1);
        int c = randInt(0, GRID - 1);
        if (!isRoad(r, c))               continue;
        if (g.obs[idx(r, c)] != OB_NONE) continue;
        if (carAt(r, c) >= 0)            continue;
        if (passengerAt(r, c) >= 0)      continue;      // Part 7: never on a customer
        if (r == g.taxi.row && c == g.taxi.col) continue;
        if (iabs(r - g.taxi.row) + iabs(c - g.taxi.col) < 3) continue;

        // Part 7: the car must start with a usable heading on the road network
        int options[4], n = 0;
        for (int k = 0; k < 4; ++k) {
            int nr = r + DIR_R[k], nc = c + DIR_C[k];
            if (isRoad(nr, nc) && g.obs[idx(nr, nc)] == OB_NONE) options[n++] = k;
        }
        if (n == 0) continue;

        Car* car = &g.cars[g.carCount];
        car->id       = ++g.nextCarId;
        car->row = car->prevRow = r;
        car->col = car->prevCol = c;
        car->dir      = options[randInt(0, n - 1)];
        car->state    = CAR_CRUISE;
        car->timer    = randF();                  // desynchronise the fleet
        car->accum    = 0.0f;
        car->speedMul = 0.85f + randF() * 0.30f;  // Part 3: different speeds
        car->lastMoveT = g.runTime;
        car->waitT    = 0.0f;
        car->otLock   = 0.0f;
        car->otBehind = false;
        car->color    = randInt(0, 5);
        ++g.carCount;
        return;
    }
}

static bool carCanEnter(const Car* car, int d) {
    int nr = car->row + DIR_R[d];
    int nc = car->col + DIR_C[d];
    if (!inBounds(nr, nc))             return false;   // Part 1: stay on the board
    if (!isRoad(nr, nc))               return false;   // never into a building
    if (g.obs[idx(nr, nc)] != OB_NONE) return false;   // never into tree / box
    if (carAt(nr, nc) >= 0)            return false;   // never overlap
    if (g.taxi.row == nr && g.taxi.col == nc) return false;  // never drive into the taxi
    return true;
}

// Pick a new heading: keep going straight most of the time, otherwise
// turn at the intersection.  Reversing is the last resort (a safe
// turn-around in a dead end) so the traffic keeps flowing.
static int carPickDir(const Car* car) {
    if (car->waitT < 1.5f && carCanEnter(car, car->dir) && randInt(0, 99) < 72)
        return car->dir;

    int options[4], n = 0;
    for (int k = 0; k < 4; ++k) if (carCanEnter(car, k)) options[n++] = k;
    if (n == 0) return -1;

    int back = (car->dir + 2) % 4;
    int forwardish[4], m = 0;
    for (int i = 0; i < n; ++i) if (options[i] != back) forwardish[m++] = options[i];
    if (m == 0) return options[0];        // dead end: turn around safely
    return forwardish[randInt(0, m - 1)];
}

static void carAdvance(Car* car) {
    int d = carPickDir(car);
    if (d < 0) {                          // fully boxed in: wait, retry next tick
        car->state = CAR_WAIT;
        car->accum = 0.0f;
        return;
    }
    car->state = (d == car->dir) ? CAR_CRUISE
               : (d == (car->dir + 2) % 4) ? CAR_TURNAROUND : CAR_TURN;
    car->waitT = 0.0f;
    car->lastMoveT = g.runTime;
    car->prevRow = car->row;
    car->prevCol = car->col;
    car->dir = d;
    car->row += DIR_R[d];
    car->col += DIR_C[d];
}

// Part 3: every car owns its timer; nothing here blocks the game loop.
static void updateCars(float dt) {
    for (Car* p = g.cars; p < g.cars + g.carCount; ++p) {
        if (p->otLock > 0.0f) p->otLock -= dt;
        float speed = g.trafficSpeed * p->speedMul;
        p->timer += speed * dt;
        int guard = 0;
        bool moved = false;
        while (p->timer >= 1.0f && guard++ < 4) {
            p->timer -= 1.0f;
            int before = p->row * GRID + p->col;
            carAdvance(p);
            if (p->row * GRID + p->col != before) moved = true;
        }
        if (p->timer < 0.0f) p->timer = 0.0f;
        if (!moved) p->waitT += dt;         // blocked: remember it, then re-route
        p->accum = p->timer;                // smooth slide between cells
    }
}

// ============================================================
//  13.  TAXI MOVEMENT, PICKUP, DELIVERY, OVERTAKING
// ============================================================

// ---- Part 5: a genuine overtake -------------------------------
// The taxi must travel in the SAME direction as a MOVING car, stay in
// the same / neighbouring lane, and change its relative progress from
// behind (or level with) the car to strictly ahead of it.  The previous
// relative position is remembered per vehicle id in Car::otBehind, and
// Car::otLock stops one pass from paying twice.
static void checkOvertake(int pr, int pc, int nr, int nc) {
    int d = g.taxi.dir;
    int ar = DIR_R[d], ac = DIR_C[d];         // progress axis
    int lr = -ac,      lc = ar;               // lateral axis
    for (Car* p = g.cars; p < g.cars + g.carCount; ++p) {
        if (p->otLock > 0.0f) { p->otBehind = false; continue; }
        bool sameDir  = (p->dir == d);
        bool moving   = (g.runTime - p->lastMoveT) < 1.2f && p->state != CAR_WAIT;
        int  relNow   = (p->row - nr) * ar + (p->col - nc) * ac;
        int  relBefore= (p->row - pr) * ar + (p->col - pc) * ac;
        int  latNow   = iabs((p->row - nr) * lr + (p->col - nc) * lc);
        if (!sameDir || !moving || latNow > 1) { p->otBehind = false; continue; }
        if (p->otBehind && relBefore >= 0 && relNow < 0) {   // behind -> ahead
            p->otBehind = false;
            p->otLock   = 3.0f;
            ++g.overtakes;
            addScore(OVERTAKE_POINTS);
            showToast("OVERTAKE  +" + num2str(OVERTAKE_POINTS));
            return;
        }
        p->otBehind = (relNow >= 0);          // remember previous relative pos
    }
}

// ---- Part 4/8: one discrete grid step, smoothly animated ----
static void movePlayer(int dr, int dc) {
    if (g.screen != SCR_PLAY) return;
    if (g.taxi.cooldown > 0.0f) return;

    g.taxi.dir = directionFromDelta(dr, dc);

    int nr = g.taxi.row + dr;
    int nc = g.taxi.col + dc;
    if (!inBounds(nr, nc)) {                  // Part 4: never leave the board
        g.taxi.cooldown = 0.10f;
        showToast("EDGE OF THE CITY");
        return;
    }

    HitKind kind = checkCollision(nr, nc);
    if (kind == HIT_BUILDING) {               // solid block: block, no points
        g.taxi.cooldown = 0.16f;
        g.shake = 0.09f;
        showToast("BUILDINGS ARE NOT DRIVABLE");
        return;
    }
    if (kind == HIT_TREE || kind == HIT_BOX || kind == HIT_CONE || kind == HIT_CAR) {
        applyCollisionPenalty(kind);          // blocks + exact penalty
        g.taxi.cooldown = 0.22f;
        return;
    }
    if (kind == HIT_PERSON) {
        if (applyCollisionPenalty(kind))      // -5, then they flee & respawn
            spawnPassenger(passengerAt(nr, nc));
    }

    g.taxi.prevRow = g.taxi.row;
    g.taxi.prevCol = g.taxi.col;
    g.taxi.row = nr;
    g.taxi.col = nc;
    g.taxi.anim = 1.0f;
    g.taxi.cooldown = taxiStepTime();
    checkOvertake(g.taxi.prevRow, g.taxi.prevCol, nr, nc);
}

// ---- Part 5/8: non-blocking, time-based movement clock ------
static void updatePlayerAnimation(float dt) {
    if (g.taxi.cooldown > 0.0f) {
        g.taxi.cooldown -= dt;
        if (g.taxi.cooldown < 0.0f) g.taxi.cooldown = 0.0f;
    }
    if (g.taxi.anim > 0.0f) {
        float step = taxiStepTime();
        g.taxi.anim -= dt / (step > 0.01f ? step : 0.01f);
        if (g.taxi.anim < 0.0f) g.taxi.anim = 0.0f;
    }
}

static void updateTaxi(float dt) { updatePlayerAnimation(dt); }

static void actionKey() {
    if (g.screen != SCR_PLAY) return;

    // ---- carrying: SPACE only delivers on the exact destination cell ----
    if (g.taxi.carrying) {
        Passenger& p = g.pass[g.taxi.passIdx];
        if (g.taxi.row == p.dRow && g.taxi.col == p.dCol) {
            int slot = g.taxi.passIdx;
            p.state = PS_DELIVERED;            // Part 8: this customer is done
            addScore(DELIVER_POINTS);          // Part 7: exactly +10, once
            ++g.deliveries;
            g.taxi.carrying = false;
            g.taxi.passIdx  = -1;
            showToast("PASSENGER DELIVERED  +" + num2str(DELIVER_POINTS));
            g.popT   = 0.90f;                  // floating +10 over the taxi
            g.popPts = DELIVER_POINTS;
            g.popX   = cellCX(g.taxi.col);
            g.popY   = cellCY(g.taxi.row);

            // Part 6: one difficulty step per TWO-delivery milestone,
            // triggered once (level compare), never per frame.
            int level = g.deliveries / 2;
            if (level > g.trafficLevel) {
                g.trafficLevel = level;
                spawnCar();
                g.trafficSpeed = fclamp(g.trafficSpeed + SPEED_PER_DROP, 0.0f, MAX_TRAFFIC_SPEED);
                showToast("MORE TRAFFIC - THE CITY IS GETTING BUSY!");
            }
            spawnPassenger(slot);                  // a new customer appears
            maintainPassengerQueue();
            if (g.score >= WIN_SCORE) finishGame(true);
        } else {
            showToast("WRONG DESTINATION - FOLLOW THE GREEN MARKER");
        }
        return;
    }

    // ---- empty cab: SPACE boards a customer exactly one cell away ----
    int best = -1, bestD = 99;
    for (int i = 0; i < MAX_PASSENGERS; ++i) {
        Passenger& p = g.pass[i];
        if (!isWaiting(p)) continue;
        int d = iabs(p.row - g.taxi.row) + iabs(p.col - g.taxi.col);
        if (d == 1 && d < bestD) { best = i; bestD = d; }   // cardinal adjacency
    }
    if (best >= 0) {
        g.pass[best].state = PS_ONBOARD;       // Part 8: cannot be picked twice
        generateDestination(g.pass[best]);     // Part 4: destination at pickup
        g.taxi.carrying = true;
        g.taxi.passIdx  = best;
        maintainPassengerQueue();              // keep 3..5 waiting on the map
        showToast("PASSENGER ON BOARD - DROP THEM AT THE GREEN MARKER");
    } else {
        showToast("NO PEDESTRIAN NEXT TO THE TAXI");
    }
}

// ============================================================
//  14.  AUTO MODE  (BFS shortest path)
// ============================================================

static int distanceToTargetCell() {
    if (g.taxi.carrying) {
        Passenger& p = g.pass[g.taxi.passIdx];
        return iabs(p.dRow - g.taxi.row) + iabs(p.dCol - g.taxi.col);
    }
    int best = 9999;
    for (int i = 0; i < MAX_PASSENGERS; ++i) {
        if (!isWaiting(g.pass[i])) continue;
        int d = iabs(g.pass[i].row - g.taxi.row) + iabs(g.pass[i].col - g.taxi.col);
        if (d < best) best = d;
    }
    return best;
}

// Part 4/5: choose a goal and reconstruct a BFS route towards it.
// Empty cab  -> the cheapest reachable PICKUP STAND (a free cell exactly
//               one cardinal step from a waiting customer, never the
//               customer's own cell).
// Carrying   -> the exact assigned destination cell.
// Only plans; autoStep() below performs the validated movement.
static void autoPlan() {
    g.autoPathLen = 0;
    g.autoPathAt  = 0;
    g.autoTargetId = -1;

    int gr = -1, gc = -1;
    int tmp[GRID * GRID], tmpLen = 0;

    if (g.taxi.carrying) {
        Passenger& p = g.pass[g.taxi.passIdx];
        gr = p.dRow; gc = p.dCol;
        g.autoTargetId = p.id;
        // Prefer a route that is clear of traffic right now.  If traffic
        // jams every corridor, fall back to the static shortest route:
        // autoStep() validates each cell before entering it and waits /
        // re-plans while a car sits on the way (Part 6).
        if (!findPath(g.taxi.row, g.taxi.col, gr, gc, true, true, tmp, tmpLen) &&
            !findPath(g.taxi.row, g.taxi.col, gr, gc, false, true, tmp, tmpLen))
            gr = -1;
        else {
            for (int t = 0; t < tmpLen; ++t) g.autoPath[t] = tmp[t];
            g.autoPathLen = tmpLen;
        }
    } else {
        // Two passes: first try stands reachable without crossing traffic,
        // then (only if none) allow routes that traffic currently occupies.
        for (int pass = 0; pass < 2 && g.autoPathLen == 0; ++pass) {
            bool blockCars = (pass == 0);
            int bestLen = 99999;
            for (int i = 0; i < MAX_PASSENGERS; ++i) {
                Passenger& p = g.pass[i];
                if (!isWaiting(p)) continue;
                for (int k = 0; k < 4; ++k) {          // four pickup stands
                    int sr = p.row + DIR_R[k], sc = p.col + DIR_C[k];
                    if (!cellFreeForTaxi(sr, sc)) continue;
                    if (!findPath(g.taxi.row, g.taxi.col, sr, sc,
                                  blockCars, true, tmp, tmpLen))
                        continue;
                    if (tmpLen < bestLen) {            // shortest reachable route
                        bestLen = tmpLen;
                        gr = sr; gc = sc;
                        g.autoTargetId = p.id;
                        for (int t = 0; t < tmpLen; ++t) g.autoPath[t] = tmp[t];
                        g.autoPathLen = tmpLen;
                    }
                }
            }
        }
    }

    if (gr < 0) {                                      // Part 6: no valid path
        if (g.autoFailT <= 0.0f) {
            g.autoFailT = 2.5f;
            showToast("NO VALID ROUTE - PRESS A FOR MANUAL MODE");
        }
        return;
    }
    g.autoGoalR = gr;
    g.autoGoalC = gc;
    g.autoCarry = g.taxi.carrying;
}

// Part 6/8: one validated AUTO step.  Re-plans whenever the stored route
// is stale or the next cell got blocked by traffic / an obstacle.
static void autoNoteStuck() {
    g.autoStuckT += 0.06f;                             // one AUTO tick
    if (g.autoStuckT > 5.0f && g.autoFailT <= 0.0f) {
        g.autoFailT = 2.5f;
        showToast("ROUTE BLOCKED BY TRAFFIC - PRESS A FOR MANUAL MODE");
    }
}

static void autoStep() {
    if (g.screen != SCR_PLAY || g.taxi.cooldown > 0.0f) return;

    // already in position? pick up / deliver through the normal action
    if (g.taxi.carrying) {
        Passenger& p = g.pass[g.taxi.passIdx];
        if (g.taxi.row == p.dRow && g.taxi.col == p.dCol) {
            actionKey();
            g.autoPathLen = 0;                         // Part 7: clear route
            g.autoStuckT  = 0.0f;
            return;
        }
    } else {
        for (int i = 0; i < MAX_PASSENGERS; ++i) {
            Passenger& p = g.pass[i];
            if (isWaiting(p) &&
                iabs(p.row - g.taxi.row) + iabs(p.col - g.taxi.col) == 1) {
                actionKey();                           // adjacent, never on top
                g.autoPathLen = 0;
                g.autoStuckT  = 0.0f;
                return;
            }
        }
    }

    // stale route? (mode switch, manual nudge, pickup, lost customer)
    bool stale = (g.autoPathLen == 0) || (g.autoCarry != g.taxi.carrying) ||
                 (g.autoPath[g.autoPathAt] != idx(g.taxi.row, g.taxi.col));
    if (!stale && !g.taxi.carrying) {
        bool ok = false;
        for (int i = 0; i < MAX_PASSENGERS; ++i) {
            Passenger& p = g.pass[i];
            if (isWaiting(p) && p.id == g.autoTargetId &&
                iabs(p.row - g.autoGoalR) + iabs(p.col - g.autoGoalC) == 1)
                ok = true;
        }
        if (!ok) stale = true;
    }
    if (stale) autoPlan();
    if (g.autoPathLen == 0 || g.autoPathAt >= g.autoPathLen - 1) {
        autoNoteStuck();
        return;
    }

    // Part 6: validate the next cell before committing to the step
    int ni = g.autoPath[g.autoPathAt + 1];
    int nr = ni / GRID, nc = ni % GRID;
    if (!cellFreeForTaxi(nr, nc)) {
        autoPlan();                                    // recalculate around it
        if (g.autoPathLen == 0 || g.autoPathAt >= g.autoPathLen - 1) {
            autoNoteStuck();
            return;
        }
        ni = g.autoPath[g.autoPathAt + 1];
        nr = ni / GRID; nc = ni % GRID;
        if (!cellFreeForTaxi(nr, nc)) {                // wait: traffic moves on
            autoNoteStuck();
            // Break head-on / dead-end deadlocks by stepping aside after 0.5s
            if (g.autoStuckT >= 0.5f && carAt(nr, nc) >= 0) {
                for (int k = 0; k < 4; ++k) {
                    int yr = g.taxi.row + DIR_R[k], yc = g.taxi.col + DIR_C[k];
                    if (yr == nr && yc == nc) continue;
                    if (!cellFreeForTaxi(yr, yc)) continue;
                    movePlayer(DIR_R[k], DIR_C[k]);
                    g.autoPathLen = 0;
                    g.autoStuckT  = 0.0f;
                    break;
                }
            }
            return;
        }
    }

    int pr = g.taxi.row, pc = g.taxi.col;
    movePlayer(nr - pr, nc - pc);                      // same rules as manual
    if (g.taxi.row == nr && g.taxi.col == nc) {
        ++g.autoPathAt;
        g.autoStuckT = 0.0f;
    } else {
        autoNoteStuck();                               // bump / cooldown refused
    }
}

// Part 3/8: MANUAL <-> AUTO, from the keyboard or the HUD button.
static void toggleAuto() {
    g.taxi.autoMode = !g.taxi.autoMode;
    g.autoTimer   = 0.0f;
    g.autoPathLen = 0;                                 // stop / restart cleanly
    g.autoPathAt  = 0;
    g.autoStuckT  = 0.0f;
    if (g.taxi.autoMode) autoPlan();                   // route from current cell
    showToast(g.taxi.autoMode ? "AUTO DRIVE ENGAGED - BFS ROUTING"
                              : "MANUAL CONTROL RESTORED");
}

// ============================================================
//  15.  LEADERBOARD  (file handling)
// ============================================================

static void initLeaderboard() {
    for (int i = 0; i < 5; ++i) {
        g.board[i].name[0] = '\0';
        g.board[i].score   = 0;
    }
    g.boardCount = 0;
}

static void loadLeaderboard() {
    initLeaderboard();
    ifstream in(HIGHSCORE_FILE);
    if (!in.is_open()) return;                    // first run: empty board

    string line;
    while (getline(in, line)) {
        if (line.empty()) continue;
        istringstream iss(line);
        string nm;
        int sc;
        if (!(iss >> nm >> sc)) continue;          // skip corrupt lines
        if (sc < 0) continue;

        if (g.boardCount < 5) {
            int i = g.boardCount;
            while (i > 0 && g.board[i - 1].score < sc) {
                g.board[i] = g.board[i - 1];
                --i;
            }
            strncpy(g.board[i].name, nm.c_str(), 23);
            g.board[i].name[23] = '\0';
            g.board[i].score = sc;
            ++g.boardCount;
        } else if (sc > g.board[4].score) {
            int i = 4;
            while (i > 0 && g.board[i - 1].score < sc) {
                g.board[i] = g.board[i - 1];
                --i;
            }
            strncpy(g.board[i].name, nm.c_str(), 23);
            g.board[i].name[23] = '\0';
            g.board[i].score = sc;
        }
    }
    in.close();
}

static void saveLeaderboard() {
    ofstream out(HIGHSCORE_FILE);
    if (!out.is_open()) return;
    for (int i = 0; i < g.boardCount; ++i)
        out << g.board[i].name << " " << g.board[i].score << "\n";
    out.close();
}

// returns the 1-based rank of the new entry, or 0 when it did not place
static int submitScore(const char* nm, int sc) {
    bool placed = false;
    if (g.boardCount < 5) {
        int i = g.boardCount;
        while (i > 0 && g.board[i - 1].score < sc) { g.board[i] = g.board[i - 1]; --i; }
        strncpy(g.board[i].name, nm, 23);
        g.board[i].name[23] = '\0';
        g.board[i].score = sc;
        ++g.boardCount;
        placed = true;
    } else if (sc > g.board[4].score) {
        int i = 4;
        while (i > 0 && g.board[i - 1].score < sc) { g.board[i] = g.board[i - 1]; --i; }
        strncpy(g.board[i].name, nm, 23);
        g.board[i].name[23] = '\0';
        g.board[i].score = sc;
        placed = true;
    }
    if (!placed) return 0;
    saveLeaderboard();

    for (int i = 0; i < g.boardCount; ++i)
        if (g.board[i].score == sc && strcmp(g.board[i].name, nm) == 0) return i + 1;
    return 0;
}

// ============================================================
//  16.  GAME LIFECYCLE
// ============================================================

// ---- Part 3/8: put a fresh, drivable taxi on the board ------
static void initializePlayer() {
    // guarantee the top-left spawn is an open road cell with no obstacle
    g.terrain[idx(0, 0)] = T_ROAD;
    g.obs[idx(0, 0)]     = OB_NONE;

    g.taxi.row      = 0;
    g.taxi.col      = 0;
    g.taxi.prevRow  = 0;
    g.taxi.prevCol  = 0;
    g.taxi.dir      = 1;                 // facing right (into the city)
    g.taxi.anim     = 0.0f;              // no interpolation pending
    g.taxi.cooldown = 0.0f;              // movement timer ready
    g.taxi.carrying = false;
    g.taxi.passIdx  = -1;
    g.taxi.autoMode = false;
    g.taxi.color    = g.selColor;
    resetCollisionState();               // collision state clean
}

static void startNewGame() {
    freeWorld();
    allocWorld();
    generateBoard();

    initializePlayer();

    g.score       = 0;
    g.deliveries  = 0;
    g.overtakes   = 0;
    g.hits        = 0;
    g.timeLeft    = GAME_TIME;
    g.trafficSpeed = START_TRAFFIC_SPEED;
    g.trafficLevel = 0;
    g.won         = false;
    g.bumpLock    = 0.0f;
    g.shake       = 0.0f;
    g.toastT      = 0.0f;
    g.toast[0]    = '\0';
    g.autoTimer   = 0.0f;
    g.autoPathLen = 0;
    g.autoPathAt  = 0;
    g.autoTargetId = -1;
    g.autoFailT   = 0.0f;
    g.autoStuckT  = 0.0f;
    g.destPulse   = 0.0f;
    g.runTime     = 0.0f;
    g.winRank     = -1;

    for (int i = 0; i < START_CARS; ++i) spawnCar();
    initPassengers();

    g.screen = SCR_PLAY;
    showToast("GO! COLLECT THE FIRST PASSENGER");
}

static void finishGame(bool won) {
    // Part 11: the end screen renders every frame, but the result is
    // submitted to highscores.txt exactly once per game.
    if (g.screen == SCR_WIN || g.screen == SCR_OVER) return;
    g.won    = won;
    g.screen = won ? SCR_WIN : SCR_OVER;
    g.winRank = submitScore(g.name, g.score);
}

static void updateGame(float dt) {
    if (g.screen != SCR_PLAY) return;

    g.runTime  += dt;
    g.timeLeft -= dt;

    if (g.bumpLock > 0.0f) { g.bumpLock -= dt; if (g.bumpLock < 0.0f) g.bumpLock = 0.0f; }
    if (g.shake > 0.0f)    { g.shake -= dt;    if (g.shake < 0.0f) g.shake = 0.0f; }
    if (g.hitFlash > 0.0f) { g.hitFlash -= dt; if (g.hitFlash < 0.0f) g.hitFlash = 0.0f; }
    if (g.popT > 0.0f)     { g.popT -= dt;     if (g.popT < 0.0f) g.popT = 0.0f; }
    if (g.toastT > 0.0f)   { g.toastT -= dt;   if (g.toastT < 0.0f) g.toastT = 0.0f; }

    updateTaxi(dt);
    updateCars(dt);
    maintainPassengerQueue();          // Part 1: always 3..5 waiting customers

    if (g.autoFailT > 0.0f) g.autoFailT -= dt;
    if (g.taxi.autoMode) {
        g.autoTimer -= dt;
        if (g.autoTimer <= 0.0f) {
            g.autoTimer = 0.06f;
            autoStep();
        }
    }
    if (g.screen != SCR_PLAY) return;

    // Part 6: any scoring path (delivery, overtake) can reach the target
    if (g.score >= WIN_SCORE) {
        finishGame(true);
        return;
    }

    if (g.timeLeft <= 0.0f) {
        g.timeLeft = 0.0f;
        finishGame(g.score >= WIN_SCORE);
    }
}

// ============================================================
//  17.  CITY RENDERING
//  Everything below paints the world with the same primitives the
//  starter framework provides; no textures or asset files needed.
// ============================================================

// ----- road surface -----------------------------------------
static void drawRoadTexture() {
    for (int r = 0; r < GRID; ++r) {
        for (int c = 0; c < GRID; ++c) {
            if (g.terrain[idx(r, c)] != T_ROAD) continue;
            float x = cellX(c), y = cellY(r);
            unsigned int h = hash2(r, c);
            for (int k = 0; k < 3; ++k) {
                float ox = 3.0f + (float)((h >> (k * 5)) % 26);
                float oy = 3.0f + (float)((h >> (k * 7 + 3)) % 26);
                float sz = ((h >> (k * 3)) & 1) ? 3.0f : 2.0f;
                fillRectA(x + ox, y + oy, sz, sz, (k == 1) ? C_ASPHALT_L : C_ASPHALT_D, 0.45f);
            }
        }
    }
}

// zebra crossing: stripes are drawn as bars inside the given band
static void zebraBand(float x, float y, float w, float h, bool verticalBars) {
    const int N = 4;
    if (verticalBars) {
        float bar = w / (float)(N * 2 - 1);
        for (int i = 0; i < N; ++i) fillRect(x + i * 2 * bar, y, bar, h, C_LANE);
    } else {
        float bar = h / (float)(N * 2 - 1);
        for (int i = 0; i < N; ++i) fillRect(x, y + i * 2 * bar, w, bar, C_LANE);
    }
}

// a four way crossroads - the box where the two streets overlap
static bool isJunction(int r, int c) {
    return isRoad(r, c) && isRoad(r, c - 1) && isRoad(r, c + 1) &&
           isRoad(r - 1, c) && isRoad(r + 1, c);
}

static void drawRoadMarkings(float t) {
    (void)t;
    for (int r = 0; r < GRID; ++r) {
        for (int c = 0; c < GRID; ++c) {
            if (g.terrain[idx(r, c)] != T_ROAD) continue;

            bool L = isRoad(r, c - 1), R = isRoad(r, c + 1);
            bool U = isRoad(r - 1, c), D = isRoad(r + 1, c);
            float x = cellX(c), y = cellY(r);
            float cx = cellCX(c), cy = cellCY(r);

            int open = (L ? 1 : 0) + (R ? 1 : 0) + (U ? 1 : 0) + (D ? 1 : 0);

            if (isJunction(r, c)) {
                // ---- crossroads box: kept clean, occasional manhole ----
                if (hash2(r, c) % 5 == 0) {
                    fillCircle(cx, cy, 3.6f, C_ASPHALT_D, 0.85f);
                    circleOutline(cx, cy, 3.6f, C_ASPHALT_L, 0.9f);
                }
            } else if (L && R) {
                // ---- horizontal street ----
                // a ladder crossing sits on the block just before a junction
                bool cross = ((r % 2 == 0) &&
                              ((isJunction(r, c + 1) && ((c + 1) % 2 == 0)) ||
                               (isJunction(r, c - 1) && ((c - 1) % 2 == 0))));
                if (cross) {
                    zebraBand(x, y + 2.0f, CELL, CELL - 4.0f, false);
                } else {
                    if (c % 2 == 0) fillRect(x + 3, cy - 1.1f, 13, 2.2f, C_LANE);
                    else            fillRect(x + 20, cy - 1.1f, 12, 2.2f, C_LANE);
                }
                fillRectA(x, y, CELL, 1.2f, C_CURB_D, 0.22f);
                fillRectA(x, y + CELL - 1.2f, CELL, 1.2f, C_CURB_D, 0.22f);
            } else if (U && D) {
                // ---- vertical street ----
                bool cross = ((c % 2 == 0) &&
                              ((isJunction(r + 1, c) && ((r + 1) % 2 == 0)) ||
                               (isJunction(r - 1, c) && ((r - 1) % 2 == 0))));
                if (cross) {
                    zebraBand(x + 2.0f, y, CELL - 4.0f, CELL, true);
                } else {
                    if (r % 2 == 0) fillRect(cx - 1.1f, y + 3, 2.2f, 13, C_LANE);
                    else            fillRect(cx - 1.1f, y + 20, 2.2f, 12, C_LANE);
                }
                fillRectA(x, y, 1.2f, CELL, C_CURB_D, 0.22f);
                fillRectA(x + CELL - 1.2f, y, 1.2f, CELL, C_CURB_D, 0.22f);
            } else if (open >= 3) {
                // ---- T junction: one short stop line ----
                if (!D) fillRect(x + 8.0f, y + 4.0f, CELL - 16.0f, 2.0f, C_LANE);
                else if (!U) fillRect(x + 8.0f, y + CELL - 6.0f, CELL - 16.0f, 2.0f, C_LANE);
                else if (!L) fillRect(x + 4.0f, y + 8.0f, 2.0f, CELL - 16.0f, C_LANE);
                else         fillRect(x + CELL - 6.0f, y + 8.0f, 2.0f, CELL - 16.0f, C_LANE);
            } else {
                // ---- dead end / corner ----
                fillCircle(cx, cy, 2.0f, C_ASPHALT_D, 0.7f);
            }
        }
    }
}

// ----- curbs between asphalt and buildings ------------------
static void drawCurbs() {
    for (int r = 0; r < GRID; ++r) {
        for (int c = 0; c < GRID; ++c) {
            if (g.terrain[idx(r, c)] != T_ROAD) continue;
            float x = cellX(c), y = cellY(r);

            if (!isRoad(r, c - 1)) { fillRect(x, y, 3.0f, CELL, C_CURB); fillRect(x + 3.0f, y, 1.2f, CELL, C_CURB_D); }
            if (!isRoad(r, c + 1)) { fillRect(x + CELL - 3.0f, y, 3.0f, CELL, C_CURB); fillRect(x + CELL - 4.2f, y, 1.2f, CELL, C_CURB_D); }
            if (!isRoad(r - 1, c)) { fillRect(x, y + CELL - 3.0f, CELL, 3.0f, C_CURB); fillRect(x, y + CELL - 4.2f, CELL, 1.2f, C_CURB_D); }
            if (!isRoad(r + 1, c)) { fillRect(x, y, CELL, 3.0f, C_CURB); fillRect(x, y + 3.0f, CELL, 1.2f, C_CURB_D); }
        }
    }
}

// ----- buildings -------------------------------------------
static void blockRect(const Block& b, float* x, float* y, float* w, float* h) {
    *x = cellX(b.c);
    *y = cellY(b.r + b.h - 1);
    *w = (float)(b.w * CELL);
    *h = (float)(b.h * CELL);
}

static void drawBlockShadow(const Block& b) {
    float x, y, w, h;
    blockRect(b, &x, &y, &w, &h);
    fillRoundRectA(x + 4.0f, y - 6.0f, w - 1.0f, h - 1.0f, 4.0f, C_SHADOW, 0.34f);
}

static void drawBlockBody(const Block& b, float t) {
    float x, y, w, h;
    blockRect(b, &x, &y, &w, &h);
    int style = b.style;

    // ----- pavement / terrace plate -----
    fillRect(x, y, w, h, C_SIDEWALK);
    for (float px = x + 4.0f; px < x + w - 2.0f; px += 6.0f)
        fillRectA(px, y + 1.5f, 1.0f, h - 3.0f, C_SIDEWALK_D, 0.45f);
    for (float py = y + 4.0f; py < y + h - 2.0f; py += 6.0f)
        fillRectA(x + 1.5f, py, w - 3.0f, 1.0f, C_SIDEWALK_D, 0.30f);
    strokeRect(x, y, w, h, C_CURB_D, 1.2f);

    float ix = x + 4.0f, iy = y + 4.0f, iw = w - 8.0f, ih = h - 8.0f;
    if (iw < 8.0f || ih < 8.0f) return;

    // ----- park / garden block -----
    if (style == 4) {
        fillRect(ix, iy, iw, ih, C_GRASS);
        for (float py = iy + 3.0f; py < iy + ih; py += 7.0f)
            fillRectA(ix, py, iw, 1.4f, C_GRASS_D, 0.35f);
        int bushes = imax(2, (b.w * b.h) / 2);
        for (int i = 0; i < bushes; ++i) {
            unsigned int hh = hash2(b.r * 41 + i * 3, b.c * 23 + i * 7);
            float bx = ix + 5.0f + (float)(hh % 997) / 997.0f * (iw - 10.0f);
            float by = iy + 5.0f + (float)((hh >> 9) % 991) / 991.0f * (ih - 10.0f);
            float rr = 3.4f + (float)((hh >> 5) % 3);
            fillCircle(bx + 1.0f, by - 1.5f, rr, C_SHADOW, 0.22f);
            fillCircle(bx, by, rr, C_TREE_DARK);
            fillCircle(bx, by + 0.8f, rr - 1.0f, C_TREE_MID);
            fillCircle(bx - 1.0f, by + 1.6f, rr * 0.45f, C_TREE_LIGHT);
        }
        strokeRect(ix, iy, iw, ih, C_GRASS_D, 1.0f);
        return;
    }

    Col body = BLD_BODY[style];
    Col roof = BLD_ROOF[style];

    // ----- south facade (fake height) -----
    float facade = imin(9.0f, ih * 0.30f);
    fillRect(ix, iy, iw, facade, shade(body, 0.74f));
    // shop windows / doors on the facade
    int shopN = imax(1, (int)(iw / 16.0f));
    for (int i = 0; i < shopN; ++i) {
        float sw = iw / (float)shopN;
        float wx = ix + i * sw + 3.0f;
        float ww = sw - 6.0f;
        if (ww < 3.0f) ww = 3.0f;
        fillRect(wx, iy + 1.8f, ww, facade - 3.6f, C_WINDOW_D);
        fillRectA(wx, iy + facade - 2.0f, ww, 1.4f, C_WHITE, 0.25f);
    }

    // ----- roof -----
    float ry = iy + facade;
    float rh = ih - facade;
    fillRect(ix, ry, iw, rh, roof);
    fillRectA(ix, ry + rh - 2.0f, iw, 2.0f, shade(roof, 1.28f), 0.55f);
    strokeRect(ix, ry, iw, rh, shade(roof, 0.70f), 1.2f);

    // roof tiles / skylights
    if (iw > 22.0f && rh > 14.0f) {
        int cols = imin(5, imax(1, (int)(iw / 15.0f)));
        int rows = imin(4, imax(1, (int)(rh / 13.0f)));
        float cw = iw / (float)(cols + 1);
        float chh = rh / (float)(rows + 1);
        for (int j = 0; j < rows; ++j) {
            for (int i = 0; i < cols; ++i) {
                unsigned int hh = hash2(b.r * 13 + j * 5 + 1, b.c * 19 + i * 7 + 2);
                if (hh % 5 == 0) continue;                     // some empty roof space
                float wx = ix + cw * 0.55f + cw * i + 1.5f;
                float wy = ry + chh * 0.55f + chh * j + 1.5f;
                float ww = imin(cw * 0.45f, 8.0f);
                float wh = imin(chh * 0.45f, 7.0f);
                if (ww < 2.5f || wh < 2.5f) continue;
                fillRect(wx, wy, ww, wh, C_WINDOW_D);
                fillRect(wx, wy, ww * 0.55f, wh, C_WINDOW);
                fillRectA(wx, wy + wh, ww, 1.0f, C_SHADOW, 0.25f);
            }
        }
    }

    // ----- roof props (AC unit) -----
    if (iw > 26.0f && rh > 20.0f) {
        float ax = ix + iw - 12.0f;
        float ay = ry + 5.0f;
        fillRect(ax, ay, 7.0f, 7.0f, C_METAL);
        strokeRect(ax, ay, 7.0f, 7.0f, shade(C_METAL, 0.65f), 1.0f);
        fillRectA(ax + 1.5f, ay + 1.5f, 4.0f, 4.0f, shade(C_METAL, 0.82f), 1.0f);
    }

    // ----- awning for shops and restaurants -----
    if (style == 0 || style == 3) {
        int stripes = imax(3, (int)(iw / 9.0f));
        float sw = iw / (float)stripes;
        for (int i = 0; i < stripes; ++i) {
            Col ac = (i % 2 == 0) ? mkCol(0.90f, 0.32f, 0.32f) : mkCol(0.96f, 0.94f, 0.90f);
            fillRect(ix + i * sw, iy + facade - 3.4f, sw, 3.4f, ac);
        }
        fillRectA(ix, iy + facade - 3.9f, iw, 0.9f, C_OUTLINE, 0.55f);
    }
    (void)t;
}

// ----- trees / crates / cones (logical obstacles) -----------
static void drawObstacle(int r, int c, float t) {
    unsigned char o = g.obs[idx(r, c)];
    if (o == OB_NONE) return;

    float cx = cellCX(c), cy = cellCY(r);
    float bob = sinf(t * 1.8f + (float)(r + c)) * 0.9f;

    if (o == OB_TREE) {
        ellipse(cx + 2.5f, cy - 9.0f, 11.0f, 5.0f, C_SHADOW, 0.22f);
        fillRect(cx - 2.2f, cy - 8.0f, 4.4f, 11.0f, C_TRUNK);
        fillRectA(cx - 2.2f, cy - 8.0f, 1.6f, 11.0f, shade(C_TRUNK, 1.25f), 0.5f);
        fillCircle(cx, cy + 4.0f + bob, 11.0f, C_TREE_DARK);
        fillCircle(cx, cy + 4.5f + bob, 9.2f, C_TREE_MID);
        fillCircle(cx - 3.2f, cy + 7.0f + bob, 4.6f, C_TREE_LIGHT);
        fillCircle(cx + 3.4f, cy + 2.0f + bob, 3.6f, C_TREE_LIGHT);
        fillCircle(cx + 5.0f, cy + 8.0f + bob, 2.2f, C_TREE_LIGHT);
    } else if (o == OB_BOX) {
        ellipse(cx + 2.0f, cy - 9.0f, 10.0f, 4.5f, C_SHADOW, 0.22f);
        fillRect(cx - 9.0f, cy - 8.0f, 18.0f, 15.0f, C_WOOD);
        fillRectA(cx - 9.0f, cy - 8.0f, 18.0f, 4.5f, shade(C_WOOD, 1.16f), 1.0f);
        strokeRect(cx - 9.0f, cy - 8.0f, 18.0f, 15.0f, shade(C_WOOD, 0.62f), 1.2f);
        linePx(cx - 8.0f, cy + 6.0f, cx + 8.0f, cy - 6.5f, 1.4f, shade(C_WOOD, 0.70f));
        linePx(cx + 8.0f, cy + 6.0f, cx - 8.0f, cy - 6.5f, 1.4f, shade(C_WOOD, 0.70f));
    } else {
        // traffic cone
        ellipse(cx + 1.5f, cy - 9.0f, 8.0f, 3.6f, C_SHADOW, 0.22f);
        fillRect(cx - 8.0f, cy - 9.0f, 16.0f, 3.5f, shade(C_ACCENT_D, 0.85f));
        fillTri(cx - 7.0f, cy - 6.0f, cx + 7.0f, cy - 6.0f, cx, cy + 8.0f, mkCol(0.95f, 0.45f, 0.18f));
        fillRect(cx - 4.4f, cy - 1.0f, 8.8f, 2.6f, C_WHITE);
        fillRectA(cx - 1.2f, cy + 1.0f, 2.4f, 7.0f, mkCol(0.85f, 0.36f, 0.14f), 0.85f);
    }
}

// ----- pedestrians -----------------------------------------
static void drawPedestrian(float cx, float cy, int shirt, float phase, float t) {
    float bob = sinf(t * 2.6f + phase) * 1.1f;
    Col shirtCol = SHIRT_COLORS[shirt % 6];

    ellipse(cx + 1.5f, cy - 10.0f, 8.0f, 3.4f, C_SHADOW, 0.24f);

    // legs
    fillRect(cx - 4.0f, cy - 11.0f + bob, 3.0f, 7.0f, mkCol(0.24f, 0.26f, 0.34f));
    fillRect(cx + 1.0f, cy - 11.0f + bob, 3.0f, 7.0f, mkCol(0.28f, 0.30f, 0.38f));

    // body
    fillRoundRect(cx - 5.0f, cy - 5.0f + bob, 10.0f, 9.0f, 3.0f, shirtCol);
    strokeRoundRect(cx - 5.0f, cy - 5.0f + bob, 10.0f, 9.0f, 3.0f, shade(shirtCol, 0.65f), 1.0f);

    // hailing arm
    linePx(cx + 4.0f, cy - 1.0f + bob, cx + 9.0f, cy + 5.0f + bob, 2.4f, shade(shirtCol, 0.88f));
    fillCircle(cx + 9.6f, cy + 6.0f + bob, 1.8f, C_SKIN);

    // head
    fillCircle(cx + 0.2f, cy + 6.0f + bob, 4.6f, C_SKIN);
    fillCircle(cx + 0.2f, cy + 7.4f + bob, 4.0f, mkCol(0.28f, 0.22f, 0.18f), 1.0f);
    fillCircle(cx + 0.2f, cy + 6.0f + bob, 4.0f, C_SKIN, 1.0f);
    fillRectA(cx + 1.6f, cy + 6.0f + bob, 2.2f, 1.4f, C_INK, 0.65f);

    // suitcase
    fillRoundRect(cx - 12.0f, cy - 8.0f + bob, 6.0f, 6.0f, 1.4f, mkCol(0.62f, 0.42f, 0.26f));
    strokeRoundRect(cx - 12.0f, cy - 8.0f + bob, 6.0f, 6.0f, 1.4f, mkCol(0.38f, 0.24f, 0.14f), 1.0f);
    linePx(cx - 10.4f, cy - 2.0f + bob, cx - 10.4f, cy - 0.4f + bob, 1.4f, mkCol(0.38f, 0.24f, 0.14f));
}

// ----- vehicles --------------------------------------------
static float dirAngle(int d) {
    if (d == 0) return 90.0f;      // up
    if (d == 1) return 0.0f;       // right
    if (d == 2) return -90.0f;     // down
    return 180.0f;                 // left
}

// Draws a car pointing to +x, centred on the origin (local space).
static void drawCarLocal(Col body, bool isTaxi, float t) {
    const float L = 29.0f;
    const float W = 19.0f;
    Col roof = shade(body, 0.86f);
    Col outline = shade(body, 0.46f);

    // wheels
    Col tyre = mkCol(0.12f, 0.13f, 0.16f);
    fillRoundRect(-10.0f, -W * 0.5f - 1.6f, 7.0f, 3.6f, 1.4f, tyre);
    fillRoundRect(-10.0f,  W * 0.5f - 2.0f, 7.0f, 3.6f, 1.4f, tyre);
    fillRoundRect(  3.0f, -W * 0.5f - 1.6f, 7.0f, 3.6f, 1.4f, tyre);
    fillRoundRect(  3.0f,  W * 0.5f - 2.0f, 7.0f, 3.6f, 1.4f, tyre);

    // body
    fillRoundRect(-L * 0.5f, -W * 0.5f, L, W, 5.0f, body);
    strokeRoundRect(-L * 0.5f, -W * 0.5f, L, W, 5.0f, outline, 1.3f);

    // bonnet + boot shading
    fillRectA(-L * 0.5f + 2.0f, -W * 0.5f + 1.6f, 6.0f, W - 3.2f, shade(body, 0.94f), 0.9f);
    fillRectA( L * 0.5f - 8.0f, -W * 0.5f + 1.6f, 6.0f, W - 3.2f, shade(body, 0.94f), 0.9f);

    // cabin + windscreen (taxis get dark tinted glass, traffic keeps clear glass)
    Col glass = isTaxi ? mkCol(0.150f, 0.190f, 0.260f) : C_GLASS;
    fillRoundRect(-4.0f, -W * 0.5f + 3.0f, 11.0f, W - 6.0f, 3.4f, roof);
    fillRect(-3.0f, -W * 0.5f + 4.2f, 3.2f, W - 8.4f, glass);
    fillRect( 3.2f, -W * 0.5f + 4.2f, 2.6f, W - 8.4f, glass);

    if (isTaxi) {
        // chequer band along both flanks
        for (int i = 0; i < 6; ++i) {
            Col cc = (i % 2 == 0) ? mkCol(0.10f, 0.10f, 0.12f) : mkCol(0.97f, 0.97f, 0.97f);
            fillRect(-11.0f + i * 3.6f, -W * 0.5f + 0.9f, 2.4f, 2.6f, cc);
            fillRect(-11.0f + i * 3.6f,  W * 0.5f - 3.5f, 2.4f, 2.6f, cc);
        }
        // roof sign
        fillRoundRect(-4.6f, -4.4f, 6.6f, 8.8f, 1.8f, mkCol(0.12f, 0.12f, 0.14f));
        fillRoundRect(-3.8f, -3.6f, 5.0f, 7.2f, 1.2f, C_ACCENT);
        fillRect(-2.8f, -1.6f, 3.0f, 1.1f, mkCol(0.10f, 0.10f, 0.12f));
        fillRect(-2.8f,  0.8f, 3.0f, 1.1f, mkCol(0.10f, 0.10f, 0.12f));
        // headlight tick
        fillCircle(L * 0.5f - 1.2f, 0.0f, 2.2f, C_ACCENT, 0.55f + 0.25f * sinf(t * 8.0f));
    }

    // head / tail lights
    fillRect(L * 0.5f - 3.2f, -W * 0.5f + 2.4f, 2.4f, 3.4f, mkCol(1.0f, 0.96f, 0.72f));
    fillRect(L * 0.5f - 3.2f,  W * 0.5f - 5.8f, 2.4f, 3.4f, mkCol(1.0f, 0.96f, 0.72f));
    fillRect(-L * 0.5f + 0.8f, -W * 0.5f + 2.6f, 2.2f, 2.8f, mkCol(0.88f, 0.22f, 0.22f));
    fillRect(-L * 0.5f + 0.8f,  W * 0.5f - 5.4f, 2.2f, 2.8f, mkCol(0.88f, 0.22f, 0.22f));
}

static void drawVehicle(float cx, float cy, int dir, Col body, bool isTaxi, float t) {
    bool vertical = (dir == 0 || dir == 2);
    float rx = vertical ? 8.5f : 15.5f;
    float ry = vertical ? 15.5f : 8.5f;
    ellipse(cx + 2.5f, cy - 3.5f, rx, ry, C_SHADOW, 0.30f);

    glPushMatrix();
    glTranslatef(cx, cy, 0.0f);
    glRotatef(dirAngle(dir), 0.0f, 0.0f, 1.0f);
    drawCarLocal(body, isTaxi, t);
    glPopMatrix();
}

// ----- destination marker ---------------------------------
static void drawDestination(float cx, float cy, float t) {
    float pulse = 0.5f + 0.5f * sinf(t * 3.0f);

    fillCircle(cx, cy, 16.0f, C_GREEN_UI, 0.09f + 0.05f * pulse);
    ringGlow(cx, cy, 11.0f + 6.0f * pulse, 2.0f, C_GREEN_UI, 0.60f - 0.34f * pulse);
    ringGlow(cx, cy, 8.5f, 2.4f, C_GREEN_UI, 0.92f);

    fillCircle(cx, cy + 1.5f, 5.6f, C_GREEN_UI);
    fillCircle(cx, cy + 1.5f, 2.8f, C_UI_BG);

    float ay = cy + 17.0f + sinf(t * 4.0f) * 2.2f;
    fillTri(cx - 6.0f, ay, cx + 6.0f, ay, cx, ay - 8.0f, C_GREEN_UI);
    fillTri(cx - 3.4f, ay - 0.6f, cx + 3.4f, ay - 0.6f, cx, ay - 5.0f, mkCol(0.85f, 1.0f, 0.86f));
}

// ----- scatter decoration on pavements (never on roads) ----
static void drawBlockDecor(const Block& b, float t) {
    if (b.style == 4) return;                       // parks already have bushes
    float x, y, w, h;
    blockRect(b, &x, &y, &w, &h);
    if (w < 40.0f || h < 40.0f) return;

    unsigned int hh = hash2(b.r * 7 + 3, b.c * 11 + 5);
    // street lamp on the pavement edge
    if (hh % 3 == 0) {
        float lx = x + 4.0f;
        float ly = y + h - 4.0f;
        ellipse(lx + 1.0f, ly - 2.0f, 4.0f, 1.8f, C_SHADOW, 0.28f);
        fillRect(lx - 0.8f, ly - 1.0f, 1.6f, 7.0f, C_METAL);
        fillCircle(lx, ly + 6.5f, 2.2f, mkCol(1.0f, 0.94f, 0.70f));
    }
    // bench
    if (hh % 4 == 1) {
        float bx = x + w - 14.0f;
        float by = y + 4.0f;
        fillRect(bx, by, 9.0f, 3.0f, C_WOOD);
        fillRect(bx, by + 2.6f, 9.0f, 1.2f, shade(C_WOOD, 0.72f));
    }
    (void)t;
}

// ============================================================
//  18.  SCENE COMPOSITION
// ============================================================

static void drawBoard() {
    // frame + drop shadow
    fillRoundRectA(BX + 6.0f, BY - 8.0f, (float)BOARD_PX, (float)BOARD_PX, 9.0f, C_SHADOW, 0.40f);
    fillRoundRect((float)BX - 5.0f, (float)BY - 5.0f,
                  (float)BOARD_PX + 10.0f, (float)BOARD_PX + 10.0f, 8.0f, C_CURB_D);
    fillRect((float)BX, (float)BY, (float)BOARD_PX, (float)BOARD_PX, C_ASPHALT);

    drawRoadTexture();
    drawRoadMarkings(g.destPulse);
    drawCurbs();

    // all shadows first so no shadow ever lands on a neighbouring roof
    for (int i = 0; i < g.blockCount; ++i) drawBlockShadow(g.blocks[i]);
    for (int i = 0; i < g.blockCount; ++i) {
        drawBlockBody(g.blocks[i], g.destPulse);
        drawBlockDecor(g.blocks[i], g.destPulse);
    }

    for (int r = 0; r < GRID; ++r)
        for (int c = 0; c < GRID; ++c)
            drawObstacle(r, c, g.destPulse);
}

// ---- Part 7/8: draw the player's taxi + collision feedback --
static void renderPlayer() {
    float tx = cellCX(g.taxi.col);
    float ty = cellCY(g.taxi.row);
    if (g.taxi.anim > 0.0f) {                 // smooth glide between cells
        tx = lerpF(tx, cellCX(g.taxi.prevCol), g.taxi.anim);
        ty = lerpF(ty, cellCY(g.taxi.prevRow), g.taxi.anim);
    }
    Col body = (g.taxi.color == TAXI_YELLOW) ? C_ACCENT : mkCol(0.900f, 0.255f, 0.255f);

    if (g.taxi.autoMode)
        ringGlow(tx, ty, 17.0f, 1.8f, C_BLUE_UI, 0.30f + 0.22f * sinf(g.destPulse * 5.0f));

    // brief red impact ring right after a collision (non-blocking)
    if (g.hitFlash > 0.0f) {
        float a = g.hitFlash / 0.45f;
        ringGlow(tx, ty, 20.0f + 6.0f * (1.0f - a), 3.0f, C_RED_UI, 0.60f * a);
    }

    drawVehicle(tx, ty + sinf(g.destPulse * 7.0f) * 0.35f, g.taxi.dir, body, true, g.destPulse);

    // floating score-deduction popup rising off the impact point
    if (g.popT > 0.0f) {
        float k = 1.0f - g.popT / 0.90f;
        float py = g.popY + 20.0f + k * 24.0f;
        Col pc = (g.popPts < 0) ? C_RED_UI : C_GREEN_UI;
        textPx(g.popX + 1.0f, py - 1.0f, num2str(g.popPts), 15, C_SHADOW, 1);
        textPx(g.popX, py, num2str(g.popPts), 15, pc, 1);
    }
}

static void drawActors() {
    // ---- destination marker ----
    if (g.taxi.carrying && g.taxi.passIdx >= 0) {
        Passenger& p = g.pass[g.taxi.passIdx];
        drawDestination(cellCX(p.dCol), cellCY(p.dRow), g.destPulse);
    }

    // ---- waiting pedestrians ----
    int nearIdx = -1;
    for (int i = 0; i < MAX_PASSENGERS; ++i) {
        Passenger& p = g.pass[i];
        if (!isWaiting(p)) continue;
        // Part 2: a soft pulsing halo marks every waiting customer
        ringGlow(cellCX(p.col), cellCY(p.row) - 4.0f, 11.0f, 1.3f, C_ACCENT,
                 0.14f + 0.10f * (0.5f + 0.5f * sinf(g.destPulse * 2.2f + p.phase)));
        drawPedestrian(cellCX(p.col), cellCY(p.row), p.shirt, p.phase, g.destPulse);
        if (!g.taxi.carrying &&
            iabs(p.row - g.taxi.row) + iabs(p.col - g.taxi.col) == 1) nearIdx = i;
    }

    // ---- traffic ----
    for (Car* p = g.cars; p < g.cars + g.carCount; ++p) {
        float k = fclamp(p->accum, 0.0f, 1.0f);
        float px = lerpF(cellCX(p->prevCol), cellCX(p->col), k);
        float py = lerpF(cellCY(p->prevRow), cellCY(p->row), k);
        drawVehicle(px, py, p->dir, CAR_COLORS[p->color % 6], false, g.destPulse);
    }

    // ---- the player's taxi ----
    renderPlayer();

    // ---- "press space" bubble over the nearest customer ----
    if (nearIdx >= 0) {
        Passenger& p = g.pass[nearIdx];
        float bx2 = cellCX(p.col);
        float by2 = cellCY(p.row) + 22.0f + sinf(g.destPulse * 3.4f) * 1.6f;
        fillRoundRectA(bx2 - 24.0f, by2, 48.0f, 15.0f, 6.0f, C_WHITE, 0.94f);
        strokeRoundRect(bx2 - 24.0f, by2, 48.0f, 15.0f, 6.0f, C_OUTLINE, 1.0f);
        fillTri(bx2 - 4.0f, by2, bx2 + 4.0f, by2, bx2, by2 - 5.0f, C_WHITE);
        textPx(bx2, by2 + 4.2f, "SPACE", 10, C_OUTLINE, 1);
    }
}

// ============================================================
//  19.  HUD
// ============================================================

static void drawTopHud() {
    panel(8.0f, (float)HUD_TOP_Y, 996.0f, (float)HUD_TOP_H, 10.0f);

    // taxi badge
    glPushMatrix();
    glTranslatef(38.0f, (float)HUD_TOP_Y + 27.0f, 0.0f);
    glScalef(0.72f, 0.72f, 1.0f);
    drawCarLocal(C_ACCENT, true, g.destPulse);
    glPopMatrix();

    textPx(62.0f, (float)HUD_TOP_Y + 31.0f, "RUSH HOUR", 18, C_WHITE);
    textPx(62.0f, (float)HUD_TOP_Y + 15.0f, "TAXI DRIVING GAME", 10, C_MUTED);

    // ---- countdown pill ----
    float pillX = 452.0f, pillW = 116.0f;
    bool urgent = (g.timeLeft <= 30.0f);
    fillRoundRect(pillX, (float)HUD_TOP_Y + 10.0f, pillW, 36.0f, 18.0f, C_UI_BG);
    strokeRoundRect(pillX, (float)HUD_TOP_Y + 10.0f, pillW, 36.0f, 18.0f,
                    urgent ? C_RED_UI : C_UI_EDGE, 1.4f);
    if (urgent) ringGlow(pillX + pillW * 0.5f, (float)HUD_TOP_Y + 28.0f, 22.0f, 1.4f, C_RED_UI,
                         0.20f + 0.20f * sinf(g.destPulse * 6.0f));
    textPx(pillX + 8.0f, (float)HUD_TOP_Y + 24.0f, "TIME", 10, C_MUTED);
    textPx(pillX + pillW - 12.0f, (float)HUD_TOP_Y + 34.0f, clockStr(g.timeLeft), 18,
           urgent ? C_RED_UI : C_WHITE, 2);

    // ---- score ----
    textPx(792.0f, (float)HUD_TOP_Y + 38.0f, "SCORE", 10, C_MUTED);
    textPx(992.0f, (float)HUD_TOP_Y + 38.0f, num2str(g.score), 18,
           g.score >= WIN_SCORE ? C_GREEN_UI : C_ACCENT, 2);
    progressBar(792.0f, (float)HUD_TOP_Y + 14.0f, 200.0f, 7.0f,
                (float)g.score / (float)WIN_SCORE, C_ACCENT);
    textPx(792.0f, (float)HUD_TOP_Y + 26.0f, "WIN AT 100", 10, C_DIM);
}

static void hudRow(float x, float y, float w, const string& label, const string& value, Col vc) {
    textPx(x, y, label, 12, C_MUTED);
    textPx(x + w, y, value, 12, vc, 2);
}

static void drawSideHud() {
    const float x = (float)SIDE_X;
    const float w = (float)SIDE_W;

    // ---------- mission panel ----------
    panel(x, 560.0f, w, 204.0f, 10.0f);
    textPx(x + 14.0f, 738.0f, "MISSION", 12, C_ACCENT);
    fillRectA(x + 14.0f, 730.0f, w - 28.0f, 1.0f, C_UI_EDGE, 0.9f);

    if (g.taxi.autoMode) {
        // Part 7: mode, current target, destination and remaining steps
        fillCircle(x + 22.0f, 706.0f, 6.0f, mkCol(0.30f, 0.80f, 0.85f));
        textPx(x + 36.0f, 702.0f, "AUTO MODE ACTIVE", 12, C_WHITE);

        string target = "SEARCHING";
        if (g.taxi.carrying && g.taxi.passIdx >= 0)
            target = "DELIVER #" + num2str(g.pass[g.taxi.passIdx].id);
        else if (g.autoTargetId >= 0)
            target = "PICKUP #" + num2str(g.autoTargetId);
        hudRow(x + 14.0f, 674.0f, w - 28.0f, "TARGET", target, C_BLUE_UI);

        string dest = "SET AT PICKUP";
        if (g.taxi.carrying && g.taxi.passIdx >= 0) {
            Passenger& p = g.pass[g.taxi.passIdx];
            dest = "(" + num2str(p.dRow) + "," + num2str(p.dCol) + ")";
        }
        hudRow(x + 14.0f, 652.0f, w - 28.0f, "DESTINATION", dest, C_GREEN_UI);

        int steps = (g.autoPathLen > 0) ? (g.autoPathLen - 1 - g.autoPathAt) : 0;
        hudRow(x + 14.0f, 630.0f, w - 28.0f, "PATH STEPS", num2str(steps), C_WHITE);
        hudRow(x + 14.0f, 608.0f, w - 28.0f, "ABOARD",
               g.taxi.carrying ? "YES" : "NO", g.taxi.carrying ? C_GREEN_UI : C_MUTED);
        hudRow(x + 14.0f, 586.0f, w - 28.0f, "WAITING",
               num2str(waitingCount()) + " PEOPLE", C_WHITE);
    } else if (g.taxi.carrying && g.taxi.passIdx >= 0) {
        Passenger& p = g.pass[g.taxi.passIdx];
        fillCircle(x + 22.0f, 706.0f, 6.0f, C_GREEN_UI);
        textPx(x + 36.0f, 702.0f, "DELIVER PASSENGER", 12, C_WHITE);

        int dist = iabs(p.dRow - g.taxi.row) + iabs(p.dCol - g.taxi.col);
        hudRow(x + 14.0f, 674.0f, w - 28.0f, "DESTINATION",
               "(" + num2str(p.dRow) + "," + num2str(p.dCol) + ")", C_GREEN_UI);
        hudRow(x + 14.0f, 652.0f, w - 28.0f, "DISTANCE", num2str(dist) + " CELLS", C_WHITE);
        hudRow(x + 14.0f, 630.0f, w - 28.0f, "FARE", "+" + num2str(DELIVER_POINTS) + " PTS", C_ACCENT);
        hudRow(x + 14.0f, 608.0f, w - 28.0f, "ABOARD", "YES - ID #" + num2str(p.id), C_GREEN_UI);
        hudRow(x + 14.0f, 586.0f, w - 28.0f, "WAITING", num2str(waitingCount()) + " PEOPLE", C_WHITE);
    } else {
        fillCircle(x + 22.0f, 706.0f, 6.0f, C_ACCENT);
        textPx(x + 36.0f, 702.0f, "FIND A PASSENGER", 12, C_WHITE);

        int waiting = 0;
        for (int i = 0; i < MAX_PASSENGERS; ++i)
            if (isWaiting(g.pass[i])) ++waiting;

        hudRow(x + 14.0f, 674.0f, w - 28.0f, "WAITING", num2str(waiting) + " PEOPLE", C_WHITE);
        hudRow(x + 14.0f, 652.0f, w - 28.0f, "PICK UP", "SPACE KEY", C_ACCENT);
        hudRow(x + 14.0f, 630.0f, w - 28.0f, "NEAREST CAB",
               num2str(distanceToTargetCell()) + " CELLS", C_WHITE);
        hudRow(x + 14.0f, 608.0f, w - 28.0f, "ABOARD", "NO", C_MUTED);
        textPx(x + 14.0f, 586.0f, "Stop beside a pedestrian, press SPACE.", 10, C_DIM);
    }

    // ---------- run stats ----------
    panel(x, 362.0f, w, 186.0f, 10.0f);
    textPx(x + 14.0f, 526.0f, "RUN STATS", 12, C_ACCENT);
    fillRectA(x + 14.0f, 518.0f, w - 28.0f, 1.0f, C_UI_EDGE, 0.9f);

    hudRow(x + 14.0f, 496.0f, w - 28.0f, "DELIVERIES", num2str(g.deliveries), C_WHITE);
    hudRow(x + 14.0f, 474.0f, w - 28.0f, "OVERTAKES", num2str(g.overtakes), C_WHITE);
    hudRow(x + 14.0f, 452.0f, w - 28.0f, "TRAFFIC CARS", num2str(g.carCount), C_WHITE);
    hudRow(x + 14.0f, 430.0f, w - 28.0f, "MODE", g.taxi.autoMode ? "AUTO" : "MANUAL",
           g.taxi.autoMode ? C_BLUE_UI : C_MUTED);

    float sp = (g.trafficSpeed - START_TRAFFIC_SPEED) / (MAX_TRAFFIC_SPEED - START_TRAFFIC_SPEED);
    textPx(x + 14.0f, 406.0f, "DIFFICULTY LV " + num2str(g.trafficLevel)
           + " - SPEED " + num2str((int)(sp * 100.0f + 0.5f)) + "%", 10, C_MUTED);
    progressBar(x + 14.0f, 388.0f, w - 28.0f, 7.0f, sp, C_RED_UI);
    textPx(x + 14.0f, 372.0f, num2str2(g.trafficSpeed) + " cells/sec", 10, C_DIM);

    // ---------- controls ----------
    panel(x, 54.0f, w, 300.0f, 10.0f);
    textPx(x + 14.0f, 336.0f, "CONTROLS", 12, C_ACCENT);
    fillRectA(x + 14.0f, 328.0f, w - 28.0f, 1.0f, C_UI_EDGE, 0.9f);

    keyCap(x + 14.0f, 298.0f, 56.0f, 20.0f, "ARROWS");
    textPx(x + 80.0f, 304.0f, "Drive the taxi", 12, C_MUTED);

    keyCap(x + 14.0f, 270.0f, 56.0f, 20.0f, "SPACE");
    textPx(x + 80.0f, 276.0f, "Pick up / drop off", 12, C_MUTED);

    keyCap(x + 14.0f, 242.0f, 56.0f, 20.0f, "A");
    textPx(x + 80.0f, 248.0f, "Toggle AUTO drive", 12, C_MUTED);

    keyCap(x + 14.0f, 214.0f, 56.0f, 20.0f, "P");
    textPx(x + 80.0f, 220.0f, "Pause the game", 12, C_MUTED);

    keyCap(x + 14.0f, 186.0f, 56.0f, 20.0f, "ESC");
    textPx(x + 80.0f, 192.0f, "Back to the menu", 12, C_MUTED);

    // taxi identity card
    fillRoundRect(x + 14.0f, 74.0f, w - 28.0f, 96.0f, 8.0f, C_UI_BG);
    strokeRoundRect(x + 14.0f, 74.0f, w - 28.0f, 96.0f, 8.0f, C_UI_EDGE, 1.0f);

    glPushMatrix();
    glTranslatef(x + 50.0f, 122.0f, 0.0f);
    glScalef(0.86f, 0.86f, 1.0f);
    drawCarLocal((g.taxi.color == TAXI_YELLOW) ? C_ACCENT : mkCol(0.90f, 0.26f, 0.26f), true, g.destPulse);
    glPopMatrix();

    textPx(x + 82.0f, 146.0f, g.name[0] ? g.name : "DRIVER", 12, C_WHITE);
    textPx(x + 82.0f, 128.0f, (g.taxi.color == TAXI_YELLOW) ? "YELLOW TAXI" : "RED TAXI", 12, C_ACCENT);
    textPx(x + 82.0f, 110.0f, (g.taxi.color == TAXI_YELLOW) ? "FAST + CHEAP TO HIT" : "SLOW + TOUGH",
           10, C_DIM);
    textPx(x + 82.0f, 94.0f, "HITS: " + num2str(g.hits), 10, C_DIM);
}

static void drawBottomHud() {
    panel(8.0f, (float)HUD_BAR_Y, 996.0f, (float)HUD_BAR_H, 9.0f);

    string msg;
    Col mc = C_MUTED;
    if (g.toastT > 0.0f) {
        msg = g.toast;
        mc  = C_WHITE;
        if (strstr(g.toast, "HIT") != 0) mc = C_RED_UI;
        else if (strstr(g.toast, "OVERTAKE") != 0 || strstr(g.toast, "DELIVERED") != 0) mc = C_GREEN_UI;
    } else {
        if (g.taxi.autoMode) msg = "AUTO DRIVE ENGAGED - the taxi is finding its own route";
        else if (g.taxi.carrying) msg = "Follow the green marker and press SPACE at the destination";
        else msg = "Use the arrow keys to reach a waiting pedestrian, then press SPACE";
    }
    textPx(24.0f, (float)HUD_BAR_Y + 14.0f, msg, 12, mc);

    // Part 8: visible pause button beside the AUTO pill (P key works too)
    fillRoundRectA(640.0f, (float)HUD_BAR_Y + 6.0f, 110.0f, (float)HUD_BAR_H - 12.0f,
                   8.0f, C_UI_BG2, 0.60f);
    strokeRoundRect(640.0f, (float)HUD_BAR_Y + 6.0f, 110.0f, (float)HUD_BAR_H - 12.0f,
                    8.0f, C_UI_EDGE, 1.5f);
    textPx(695.0f, (float)HUD_BAR_Y + 14.0f, "PAUSE [P]", 11, C_MUTED, 1);

    // Part 3: the AUTO pill is a real click-able button (A key works too)
    fillRoundRectA(760.0f, (float)HUD_BAR_Y + 6.0f, 236.0f, (float)HUD_BAR_H - 12.0f,
                   8.0f, g.taxi.autoMode ? C_BLUE_UI : C_UI_BG2,
                   g.taxi.autoMode ? 0.30f : 0.60f);
    strokeRoundRect(760.0f, (float)HUD_BAR_Y + 6.0f, 236.0f, (float)HUD_BAR_H - 12.0f,
                    8.0f, g.taxi.autoMode ? C_BLUE_UI : C_UI_EDGE, 1.5f);
    string label = g.taxi.autoMode ? "AUTO: ON   [A] / CLICK" : "AUTO: OFF  [A] / CLICK";
    textPx(878.0f, (float)HUD_BAR_Y + 14.0f, label, 11,
           g.taxi.autoMode ? C_BLUE_UI : C_MUTED, 1);
}

// Part 7: subtle cyan glow along the remaining BFS route.  Painted
// UNDER the actors so the taxi, traffic and customers stay readable.
static void drawAutoPath() {
    if (!g.taxi.autoMode || g.autoPathLen < 2) return;
    float pulse = 0.5f + 0.5f * sinf(g.destPulse * 3.0f);
    Col cyan = mkCol(0.30f, 0.80f, 0.85f);
    for (int pass = 0; pass < 2; ++pass) {
        glLineWidth(pass == 0 ? 5.0f : 1.6f);
        glColor4f(cyan.r, cyan.g, cyan.b,
                  pass == 0 ? 0.10f + 0.05f * pulse : 0.35f + 0.20f * pulse);
        glBegin(GL_LINE_STRIP);
        for (int i = g.autoPathAt; i < g.autoPathLen; ++i)
            glVertex2f(cellCX(g.autoPath[i] % GRID), cellCY(g.autoPath[i] / GRID));
        glEnd();
    }
    glLineWidth(1.0f);
    for (int i = g.autoPathAt + 1; i < g.autoPathLen; ++i)
        fillCircle(cellCX(g.autoPath[i] % GRID), cellCY(g.autoPath[i] / GRID),
                   2.2f, cyan, 0.35f + 0.20f * pulse);
    glColor4f(1.0f, 1.0f, 1.0f, 1.0f);
}

static void drawScene() {
    fillRect(0.0f, 0.0f, (float)WIN_W, (float)WIN_H, C_UI_BG);
    fillRectA(0.0f, (float)HUD_TOP_Y - 6.0f, (float)WIN_W, 6.0f, C_UI_BG2, 0.8f);

    float sx = 0.0f, sy = 0.0f;
    if (g.shake > 0.0f) {
        float amp = g.shake * 9.0f;
        sx = (randF() - 0.5f) * amp;
        sy = (randF() - 0.5f) * amp;
    }

    glPushMatrix();
    glTranslatef(sx, sy, 0.0f);
    drawBoard();
    drawAutoPath();
    drawActors();
    glPopMatrix();

    drawTopHud();
    drawSideHud();
    drawBottomHud();
}

// ============================================================
//  20.  MENU / SCREEN ART
// ============================================================

const float MENU_CARD_Y = 352.0f;
const float MENU_CARD_W = 200.0f;
const float MENU_CARD_H = 96.0f;
static float menuCardX(int i) { return 86.0f + (float)i * 216.0f; }

// Part 1/3: one transition table for keys, arrows and mouse clicks
static void menuActivate(int i) {
    g.menuSel = i;
    if (i == 0)      g.screen = SCR_COLOR;
    else if (i == 1) { loadLeaderboard(); g.screen = SCR_LEADER; }
    else if (i == 2) g.screen = SCR_HELP;
    else             { freeWorld(); exit(0); }
}

static void drawCityBackdrop() {
    // ---- dusk sky: deep indigo overhead, warmer towards the horizon ----
    for (int i = 0; i < 96; ++i) {
        float t = (float)i / 95.0f;                     // 0 = bottom, 1 = top
        fillRect(0.0f, t * (float)WIN_H, (float)WIN_W, (float)WIN_H / 95.0f + 1.0f,
                 mkCol(lerpF(0.150f, 0.048f, t),
                       lerpF(0.128f, 0.060f, t),
                       lerpF(0.196f, 0.106f, t)));
    }

    // warm haze rising off the street lights
    for (int i = 0; i < 6; ++i) {
        float a = 0.055f * (1.0f - (float)i / 6.0f);
        fillRectA(0.0f, 26.0f + (float)i * 16.0f, (float)WIN_W, 16.0f,
                  mkCol(0.96f, 0.64f, 0.40f), a);
    }

    // ---- colourful skyline ----
    for (int i = 0; i < 32; ++i) {
        unsigned int h = hash2(i, 11);
        float bw = 28.0f + (float)(h % 26);
        float bx = (float)i * 34.0f - 14.0f;
        float bh = 66.0f + (float)((h >> 5) % 150);
        fillRectA(bx + 3.0f, 26.0f, bw, bh, C_SHADOW, 0.30f);

        Col body = shade(BLD_ROOF[(int)((h >> 3) % 6)], 0.55f);
        fillRect(bx, 24.0f, bw, bh, body);
        fillRectA(bx, 24.0f + bh - 3.0f, bw, 3.0f, C_WHITE, 0.07f);

        for (float wy = 32.0f; wy < 24.0f + bh - 9.0f; wy += 11.0f) {
            for (float wx = 4.0f; wx < bw - 6.0f; wx += 9.0f) {
                unsigned int wh = hash2((int)(bx + wx), (int)wy);
                if (wh % 3 != 0) continue;
                Col wc = (wh % 5 == 0) ? mkCol(0.55f, 0.86f, 0.96f)
                                       : mkCol(0.99f, 0.87f, 0.48f);
                fillRectA(bx + wx, wy, 3.6f, 4.6f, wc, 0.58f);
            }
        }
    }

    // street at the very bottom
    fillRect(0.0f, 0.0f, (float)WIN_W, 24.0f, C_ASPHALT);
    for (float x = 0.0f; x < (float)WIN_W; x += 26.0f) fillRect(x, 10.0f, 14.0f, 3.0f, C_LANE);
    fillRectA(0.0f, 24.0f, (float)WIN_W, 2.0f, C_CURB, 0.9f);
}

static void drawMenu() {
    drawCityBackdrop();

    titleText(510.0f, 716.0f, "RUSH HOUR", 24, C_ACCENT);
    textPx(510.0f, 690.0f, "TAXI DRIVING GAME   -   20 x 20 CITY", 12, C_MUTED, 1);

    const char* labels[4] = { "NEW GAME", "LEADERBOARD", "HOW TO PLAY", "EXIT" };
    const char* subs[4]   = { "Start a new shift", "Top five drivers", "Rules and scoring", "Leave the city" };

    for (int i = 0; i < 4; ++i) {
        float x = menuCardX(i);
        bool  hot = (i == g.menuHover || i == g.menuSel);
        fillRoundRectA(x + 3.0f, MENU_CARD_Y - 4.0f, MENU_CARD_W, MENU_CARD_H, 10.0f, C_SHADOW, 0.35f);
        fillRoundRect(x, MENU_CARD_Y, MENU_CARD_W, MENU_CARD_H, 10.0f,
                      hot ? C_UI_PANEL2 : C_UI_PANEL);
        strokeRoundRect(x, MENU_CARD_Y, MENU_CARD_W, MENU_CARD_H, 10.0f,
                        hot ? C_ACCENT : C_UI_EDGE, hot ? 1.8f : 1.2f);
        if (hot) ringGlow(x + MENU_CARD_W * 0.5f, MENU_CARD_Y + MENU_CARD_H * 0.5f,
                          MENU_CARD_W * 0.52f, 1.2f, C_ACCENT, 0.10f);
        keyCap(x + 14.0f, MENU_CARD_Y + 14.0f, 26.0f, 22.0f, num2str(i + 1));
        textPx(x + MENU_CARD_W * 0.5f, MENU_CARD_Y + 62.0f, labels[i], 18,
               hot ? C_ACCENT : C_WHITE, 1);
        textPx(x + MENU_CARD_W * 0.5f, MENU_CARD_Y + 40.0f, subs[i], 10, C_MUTED, 1);
    }

    // two taxis waiting for the light
    glPushMatrix();
    glTranslatef(150.0f, 250.0f, 0.0f);
    glScalef(1.7f, 1.7f, 1.0f);
    drawCarLocal(C_ACCENT, true, g.destPulse);
    glPopMatrix();

    glPushMatrix();
    glTranslatef(870.0f, 250.0f, 0.0f);
    glScalef(1.7f, 1.7f, 1.0f);
    drawCarLocal(mkCol(0.900f, 0.255f, 0.255f), true, g.destPulse);
    glPopMatrix();

    textPx(510.0f, 330.0f, "CLICK A CARD   -   KEYS 1-4   -   ARROWS + ENTER", 10, C_DIM, 1);
    textPx(510.0f, 300.0f, "ARROW KEYS DRIVE   -   SPACE PICKS UP AND DROPS OFF   -   A = AUTO",
           10, C_DIM, 1);
    textPx(510.0f, 56.0f, "PROGRAMMING FUNDAMENTALS (CS07)  -  SEMESTER PROJECT", 10, C_DIM, 1);
    textPx(510.0f, 40.0f, "SINGLE FILE BUILD  -  game.cpp", 10, C_DIM, 1);
}

static void drawNameScreen() {
    drawCityBackdrop();
    panel(250.0f, 300.0f, 520.0f, 300.0f, 12.0f);

    titleText(510.0f, 556.0f, "DRIVER NAME", 22, C_ACCENT);
    string taxiTag = string("TAXI: ") + (g.selColor == TAXI_YELLOW ? "YELLOW" : "RED")
                   + (g.selRandom ? " (RANDOM)" : "");
    textPx(510.0f, 532.0f, taxiTag + "  -  saved with your high score", 10, C_MUTED, 1);

    fillRoundRect(290.0f, 452.0f, 440.0f, 58.0f, 9.0f, C_UI_BG);
    strokeRoundRect(290.0f, 452.0f, 440.0f, 58.0f, 9.0f, C_UI_EDGE_L, 1.3f);

    string shown(g.name);
    textPx(312.0f, 472.0f, shown.empty() ? string("TYPE HERE") : shown, 22,
           shown.empty() ? C_DIM : C_WHITE);

    bool caret = (((int)(g.destPulse * 2.0f)) % 2 == 0);
    if (caret) {
        float wpx = shown.empty() ? 0.0f : (float)stringWidth(shown, 22);
        fillRect(314.0f + wpx, 466.0f, 2.4f, 26.0f, C_ACCENT);
    }

    textPx(510.0f, 424.0f, "A-Z   0-9   BACKSPACE   ENTER TO CONTINUE", 10, C_DIM, 1);
    textPx(510.0f, 330.0f, "ESC  -  back to taxi selection", 10, C_DIM, 1);
}

static void colorCard(float x, float y, float w, float h, const string& key,
                      const string& title, const string& tag, const string& stat, Col body) {
    fillRoundRectA(x + 3.0f, y - 5.0f, w, h, 12.0f, C_SHADOW, 0.35f);
    fillRoundRect(x, y, w, h, 12.0f, C_UI_PANEL);
    strokeRoundRect(x, y, w, h, 12.0f, C_UI_EDGE, 1.3f);
    fillRoundRectA(x + 6.0f, y + 6.0f, w - 12.0f, h - 12.0f, 9.0f, shade(body, 0.45f), 0.30f);

    keyCap(x + 14.0f, y + h - 38.0f, 26.0f, 24.0f, key);

    glPushMatrix();
    glTranslatef(x + w * 0.5f, y + h * 0.52f, 0.0f);
    glScalef(1.95f, 1.95f, 1.0f);
    drawCarLocal(body, true, g.destPulse);
    glPopMatrix();

    textPx(x + w * 0.5f, y + h - 30.0f, title, 18, body, 1);
    textPx(x + w * 0.5f, y + 40.0f, tag, 10, C_WHITE, 1);
    textPx(x + w * 0.5f, y + 22.0f, stat, 10, C_MUTED, 1);
}

static void drawColorScreen() {
    drawCityBackdrop();
    titleText(510.0f, 700.0f, "CHOOSE YOUR TAXI", 24, C_ACCENT);
    textPx(510.0f, 674.0f, "the yellow cab is faster - the red cab takes smaller penalties", 10, C_MUTED, 1);

    colorCard(240.0f, 380.0f, 250.0f, 260.0f, "1", "YELLOW", "FASTER", "OBSTACLE -4   CAR -2", C_ACCENT);
    colorCard(530.0f, 380.0f, 250.0f, 260.0f, "2", "RED", "TOUGHER", "OBSTACLE -2   CAR -3",
              mkCol(0.900f, 0.255f, 0.255f));

    textPx(510.0f, 350.0f, "PRESS   R   FOR A RANDOM TAXI", 12, C_BLUE_UI, 1);
    textPx(510.0f, 316.0f, "ESC  -  back to the menu", 10, C_DIM, 1);
}

static void drawLeaderScreen() {
    drawCityBackdrop();
    panel(240.0f, 296.0f, 540.0f, 404.0f, 12.0f);

    titleText(510.0f, 656.0f, "HIGH SCORES", 22, C_ACCENT);
    textPx(510.0f, 632.0f, "the five best taxi drivers of the city", 10, C_MUTED, 1);

    if (g.boardCount == 0) {
        textPx(510.0f, 502.0f, "NO SCORES YET", 18, C_MUTED, 1);
        textPx(510.0f, 476.0f, "play your first shift to appear here", 10, C_DIM, 1);
    } else {
        for (int i = 0; i < g.boardCount; ++i) {
            float ry = 574.0f - (float)i * 58.0f;
            Col rowBg = (i % 2 == 0) ? C_UI_BG2 : C_UI_PANEL2;
            fillRoundRect(268.0f, ry, 484.0f, 48.0f, 8.0f, rowBg);

            // Part 4: highlight the entry the current player just set
            bool isNew = (g.winRank > 0 && i == g.winRank - 1 &&
                          strcmp(g.board[i].name, g.name) == 0);
            if (isNew) strokeRoundRect(268.0f, ry, 484.0f, 48.0f, 8.0f, C_GREEN_UI, 1.6f);

            // rank medal
            Col medal = (i == 0) ? C_ACCENT : (i == 1) ? mkCol(0.80f, 0.82f, 0.88f)
                      : (i == 2) ? mkCol(0.80f, 0.58f, 0.35f) : C_UI_EDGE;
            fillCircle(296.0f, ry + 24.0f, 14.0f, medal);
            textPx(296.0f, ry + 19.0f, num2str(i + 1), 12, C_UI_BG, 1);

            textPx(326.0f, ry + 19.0f, g.board[i].name, 18, isNew ? C_GREEN_UI : C_WHITE);
            textPx(730.0f, ry + 19.0f, num2str(g.board[i].score), 18, C_ACCENT, 2);
            textPx(730.0f, ry + 5.0f, isNew ? "new entry" : "points", 10,
                   isNew ? C_GREEN_UI : C_DIM, 2);
        }
    }

    textPx(510.0f, 322.0f, "ENTER  -  back to the menu", 10, C_DIM, 1);
}

static void drawHelpScreen() {
    drawCityBackdrop();
    panel(200.0f, 120.0f, 620.0f, 610.0f, 12.0f);

    titleText(510.0f, 700.0f, "HOW TO PLAY", 22, C_ACCENT);
    fillRectA(226.0f, 686.0f, 568.0f, 1.0f, C_UI_EDGE, 0.9f);

    // ---- controls ----
    textPx(226.0f, 664.0f, "CONTROLS", 12, C_ACCENT);
    const char* drive[5] = {
        "ARROW KEYS  -  move the taxi one block at a time.",
        "SPACE  -  pick up a pedestrian standing next to you.",
        "SPACE  -  again at the green marker to deliver them.",
        "A  -  toggle AUTO drive: BFS finds the shortest path.",
        "P  -  pause / resume: the whole city freezes."
    };
    float y = 640.0f;
    for (int i = 0; i < 5; ++i) {
        fillCircle(238.0f, y + 4.0f, 3.0f, C_ACCENT);
        textPx(250.0f, y, drive[i], 12, C_WHITE);
        y -= 24.0f;
    }

    // ---- scoring ----
    y -= 12.0f;
    textPx(226.0f, y, "SCORING", 12, C_ACCENT);
    fillRectA(226.0f, y - 8.0f, 568.0f, 1.0f, C_UI_EDGE, 0.9f);
    y -= 24.0f;
    textPx(240.0f, y, "Deliver a passenger", 12, C_MUTED);
    textPx(700.0f, y, "+10", 12, C_GREEN_UI, 2);
    y -= 24.0f;
    textPx(240.0f, y, "Overtake a moving car", 12, C_MUTED);
    textPx(700.0f, y, "+1", 12, C_GREEN_UI, 2);
    y -= 24.0f;
    textPx(240.0f, y, "Hit a pedestrian", 12, C_MUTED);
    textPx(700.0f, y, "-5", 12, C_RED_UI, 2);
    y -= 24.0f;
    textPx(240.0f, y, "Hit an obstacle  (yellow / red)", 12, C_MUTED);
    textPx(700.0f, y, "-4 / -2", 12, C_RED_UI, 2);
    y -= 24.0f;
    textPx(240.0f, y, "Hit another car  (yellow / red)", 12, C_MUTED);
    textPx(700.0f, y, "-2 / -3", 12, C_RED_UI, 2);

    // ---- objective ----
    y -= 32.0f;
    textPx(226.0f, y, "OBJECTIVE", 12, C_ACCENT);
    fillRectA(226.0f, y - 8.0f, 568.0f, 1.0f, C_UI_EDGE, 0.9f);
    y -= 24.0f;
    textPx(240.0f, y, "Score 100 points before the 3 minute shift ends.", 12, C_WHITE);
    y -= 22.0f;
    textPx(240.0f, y, "Every 2 deliveries the traffic gets bigger and faster.", 12, C_MUTED);
    y -= 22.0f;
    textPx(240.0f, y, "Buildings, trees and boxes always block the taxi.", 12, C_MUTED);

    // ---- bonus ----
    y -= 32.0f;
    textPx(226.0f, y, "BONUS FEATURES", 12, C_ACCENT);
    fillRectA(226.0f, y - 8.0f, 568.0f, 1.0f, C_UI_EDGE, 0.9f);
    y -= 24.0f;
    textPx(240.0f, y, "AUTO drive follows the BFS shortest path around traffic.", 12, C_MUTED);
    y -= 22.0f;
    textPx(240.0f, y, "Every shift is a fresh 20 x 20 cartoon city.", 12, C_MUTED);
    y -= 22.0f;
    textPx(240.0f, y, "The top five scores are saved to highscores.txt.", 12, C_MUTED);

    textPx(510.0f, 126.0f, "ENTER  -  back to the menu", 10, C_DIM, 1);
}

// Part 8: clickable pause choices (P / R / M keys work as well)
const float PAUSE_BTN_X = 360.0f, PAUSE_BTN_W = 300.0f, PAUSE_BTN_H = 26.0f;
const float PAUSE_RESUME_Y = 424.0f, PAUSE_RESTART_Y = 392.0f, PAUSE_MENU_Y = 360.0f;

static void drawPauseOverlay() {
    fillRectA(0.0f, 0.0f, (float)WIN_W, (float)WIN_H, C_INK, 0.62f);
    panel(320.0f, 300.0f, 380.0f, 250.0f, 12.0f);

    titleText(510.0f, 500.0f, "PAUSED", 22, C_ACCENT);
    textPx(510.0f, 474.0f, "the city waits for you", 10, C_MUTED, 1);

    fillRoundRect(PAUSE_BTN_X, PAUSE_RESUME_Y, PAUSE_BTN_W, PAUSE_BTN_H, 7.0f, C_UI_PANEL2);
    strokeRoundRect(PAUSE_BTN_X, PAUSE_RESUME_Y, PAUSE_BTN_W, PAUSE_BTN_H, 7.0f, C_ACCENT, 1.4f);
    textPx(510.0f, PAUSE_RESUME_Y + 8.0f, "RESUME  [P]", 12, C_ACCENT, 1);

    fillRoundRect(PAUSE_BTN_X, PAUSE_RESTART_Y, PAUSE_BTN_W, PAUSE_BTN_H, 7.0f, C_UI_BG2);
    strokeRoundRect(PAUSE_BTN_X, PAUSE_RESTART_Y, PAUSE_BTN_W, PAUSE_BTN_H, 7.0f, C_UI_EDGE, 1.1f);
    textPx(510.0f, PAUSE_RESTART_Y + 8.0f, "RESTART SHIFT  [R]", 12, C_WHITE, 1);

    fillRoundRect(PAUSE_BTN_X, PAUSE_MENU_Y, PAUSE_BTN_W, PAUSE_BTN_H, 7.0f, C_UI_BG2);
    strokeRoundRect(PAUSE_BTN_X, PAUSE_MENU_Y, PAUSE_BTN_W, PAUSE_BTN_H, 7.0f, C_UI_EDGE, 1.1f);
    textPx(510.0f, PAUSE_MENU_Y + 8.0f, "MAIN MENU  [M]", 12, C_MUTED, 1);

    textPx(510.0f, 330.0f, "score so far: " + num2str(g.score), 12, C_ACCENT, 1);
}

// Part 9/10: clickable end-screen buttons (R / ENTER keys work as well)
const float OVER_BTN_Y = 210.0f, OVER_BTN_H = 34.0f;
const float OVER_AGAIN_X = 300.0f, OVER_MENU_X = 520.0f, OVER_BTN_W = 200.0f;

static void drawOverScreen() {
    fillRectA(0.0f, 0.0f, (float)WIN_W, (float)WIN_H, C_INK, 0.72f);
    panel(250.0f, 170.0f, 520.0f, 500.0f, 14.0f);

    if (g.won) {
        titleText(510.0f, 620.0f, "CONGRATULATIONS!", 24, C_GREEN_UI);
        textPx(510.0f, 594.0f, "you beat the 100 point target", 10, C_MUTED, 1);
    } else {
        titleText(510.0f, 620.0f, "GAME OVER", 24, C_RED_UI);
        textPx(510.0f, 594.0f, "the three minute shift is over", 10, C_MUTED, 1);
    }

    // score board
    fillRoundRect(300.0f, 500.0f, 420.0f, 76.0f, 10.0f, C_UI_BG);
    textPx(318.0f, 540.0f, "FINAL SCORE", 10, C_MUTED);
    textPx(700.0f, 526.0f, num2str(g.score), 22, g.score >= WIN_SCORE ? C_GREEN_UI : C_ACCENT, 2);

    hudRow(320.0f, 466.0f, 380.0f, "Driver", g.name[0] ? g.name : "PLAYER", C_WHITE);
    hudRow(320.0f, 442.0f, 380.0f, "Total playing time", clockStr(g.runTime), C_WHITE);
    hudRow(320.0f, 418.0f, 380.0f, "Passengers delivered", num2str(g.deliveries), C_WHITE);
    hudRow(320.0f, 394.0f, 380.0f, "Overtakes", num2str(g.overtakes), C_WHITE);
    hudRow(320.0f, 370.0f, 380.0f, "Pedestrians hit", num2str(g.hits), C_WHITE);
    hudRow(320.0f, 346.0f, 380.0f, "Taxi", (g.taxi.color == TAXI_YELLOW) ? "YELLOW" : "RED", C_ACCENT);

    if (g.winRank > 0) {
        fillRoundRect(300.0f, 296.0f, 420.0f, 34.0f, 8.0f, C_UI_PANEL2);
        strokeRoundRect(300.0f, 296.0f, 420.0f, 34.0f, 8.0f, C_GREEN_UI, 1.3f);
        textPx(510.0f, 307.0f, "NEW HIGH SCORE  -  RANK #" + num2str(g.winRank), 12, C_GREEN_UI, 1);
    } else {
        textPx(510.0f, 307.0f, "not enough for the top five this time", 10, C_DIM, 1);
    }

    fillRoundRect(OVER_AGAIN_X, OVER_BTN_Y, OVER_BTN_W, OVER_BTN_H, 8.0f, C_UI_PANEL2);
    strokeRoundRect(OVER_AGAIN_X, OVER_BTN_Y, OVER_BTN_W, OVER_BTN_H, 8.0f, C_ACCENT, 1.4f);
    textPx(OVER_AGAIN_X + OVER_BTN_W * 0.5f, OVER_BTN_Y + 11.0f,
           g.won ? "PLAY AGAIN  [R]" : "TRY AGAIN  [R]", 11, C_ACCENT, 1);

    fillRoundRect(OVER_MENU_X, OVER_BTN_Y, OVER_BTN_W, OVER_BTN_H, 8.0f, C_UI_BG2);
    strokeRoundRect(OVER_MENU_X, OVER_BTN_Y, OVER_BTN_W, OVER_BTN_H, 8.0f, C_UI_EDGE, 1.1f);
    textPx(OVER_MENU_X + OVER_BTN_W * 0.5f, OVER_BTN_Y + 11.0f, "MAIN MENU  [ENTER]", 11, C_MUTED, 1);
}

// ============================================================
//  21.  FRAMEWORK CALLBACKS
//  Same function names and signatures as the university starter
//  code, so the library keeps calling into the right places.
// ============================================================

void SetCanvasSize(int width, int height) {
    glMatrixMode(GL_PROJECTION);
    glLoadIdentity();
    glOrtho(0, width, 0, height, -1, 1);   // (0,0) bottom-left, 1 unit = 1 pixel
    glMatrixMode(GL_MODELVIEW);
    glLoadIdentity();
}

static int gLastTick = 0;

static void beginPlay() {
    if (g.nameLen <= 0) {
        strncpy(g.name, "PLAYER", sizeof(g.name) - 1);
        g.name[sizeof(g.name) - 1] = '\0';
        g.nameLen = 6;
    }
    startNewGame();
}

void GameDisplay() {
    glClearColor(0.075f, 0.090f, 0.120f, 1.0f);
    glClear(GL_COLOR_BUFFER_BIT);

    glDisable(GL_DEPTH_TEST);
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    switch (g.screen) {
    case SCR_MENU:   drawMenu();          break;
    case SCR_NAME:   drawNameScreen();    break;
    case SCR_COLOR:  drawColorScreen();   break;
    case SCR_LEADER: drawLeaderScreen();  break;
    case SCR_HELP:   drawHelpScreen();    break;
    case SCR_PLAY:   drawScene();         break;
    case SCR_PAUSE:  drawScene(); drawPauseOverlay(); break;
    case SCR_WIN:
    case SCR_OVER:   drawScene(); drawOverScreen();   break;
    }

    glutSwapBuffers();
}

// ---- Part 4/8: translate an arrow key into one grid step ----
static void handlePlayerInput(int key) {
    if (g.screen != SCR_PLAY) return;
    if (key != GLUT_KEY_UP && key != GLUT_KEY_DOWN &&
        key != GLUT_KEY_LEFT && key != GLUT_KEY_RIGHT) return;

    if (g.taxi.autoMode) {                 // manual input takes over
        g.taxi.autoMode = false;
        showToast("AUTO DRIVE OFF");
    }
    if (key == GLUT_KEY_UP)         movePlayer(-1, 0);
    else if (key == GLUT_KEY_DOWN)  movePlayer( 1, 0);
    else if (key == GLUT_KEY_LEFT)  movePlayer( 0, -1);
    else                            movePlayer( 0,  1);
}

void NonPrintableKeys(int key, int x, int y) {
    (void)x; (void)y;
    if (g.screen == SCR_MENU) {              // Part 1: arrow-key selection
        if (key == GLUT_KEY_LEFT)       g.menuSel = (g.menuSel + 3) % 4;
        else if (key == GLUT_KEY_RIGHT) g.menuSel = (g.menuSel + 1) % 4;
    } else {
        handlePlayerInput(key);
    }
    glutPostRedisplay();
}

void PrintableKeys(unsigned char key, int x, int y) {
    (void)x; (void)y;

    switch (g.screen) {
    case SCR_MENU:
        if (key == '1')                      menuActivate(0);
        else if (key == '2')                 menuActivate(1);
        else if (key == '3')                 menuActivate(2);
        else if (key == '4' || key == 27)    menuActivate(3);
        else if (key == 13)                  menuActivate(g.menuSel);
        break;

    case SCR_NAME:
        if (key == 13) {                     // ENTER
            beginPlay();
        } else if (key == 8 || key == 127) { // BACKSPACE / DEL
            if (g.nameLen > 0) {
                --g.nameLen;
                g.name[g.nameLen] = '\0';
            }
        } else if (key == 27) {
            g.screen = SCR_COLOR;
        } else if ((key >= 'A' && key <= 'Z') || (key >= 'a' && key <= 'z') ||
                   (key >= '0' && key <= '9')) {
            if (g.nameLen < 12) {
                g.name[g.nameLen++] = (char)key;
                g.name[g.nameLen]   = '\0';
            }
        }
        break;

    case SCR_COLOR:
        if (key == '1')                            { g.selColor = TAXI_YELLOW; g.selRandom = false; g.screen = SCR_NAME; }
        else if (key == '2')                       { g.selColor = TAXI_RED;    g.selRandom = false; g.screen = SCR_NAME; }
        else if (key == '3' || key == 'r' || key == 'R') {
            g.selRandom = true;
            g.selColor = (randInt(0, 1) == 0) ? TAXI_YELLOW : TAXI_RED;
            g.screen = SCR_NAME;
        }
        else if (key == 27)                        g.screen = SCR_MENU;
        break;

    case SCR_LEADER:
    case SCR_HELP:
        if (key == 13 || key == 27) g.screen = SCR_MENU;
        break;

    case SCR_PLAY:
        if (key == ' ') {
            actionKey();
        } else if (key == 'a' || key == 'A') {
            toggleAuto();
        } else if (key == 'p' || key == 'P') {
            g.screen = SCR_PAUSE;
        } else if (key == 27) {
            g.screen = SCR_MENU;
        }
        break;

    case SCR_PAUSE:
        if (key == 'p' || key == 'P' || key == 27 || key == 13) g.screen = SCR_PLAY;
        else if (key == 'r' || key == 'R') beginPlay();
        else if (key == 'm' || key == 'M') g.screen = SCR_MENU;
        break;

    case SCR_WIN:
    case SCR_OVER:
        if (key == 13 || key == 27)             g.screen = SCR_MENU;
        else if (key == 'r' || key == 'R')      beginPlay();
        break;
    }

    glutPostRedisplay();
}

void Timer(int unused) {
    (void)unused;

    int now = glutGet(GLUT_ELAPSED_TIME);
    if (gLastTick == 0) gLastTick = now;
    float dt = (float)(now - gLastTick) / 1000.0f;
    gLastTick = now;
    if (dt < 0.0f)  dt = 0.0f;
    if (dt > 0.25f) dt = 0.25f;               // clamp after window drags

    g.destPulse += dt;                        // shared animation clock
    if (g.screen == SCR_PLAY) updateGame(dt);

    glutTimerFunc(FRAME_MS, Timer, 0);        // schedule the next frame
    glutPostRedisplay();
}

void MouseMoved(int x, int y) {
    // Part 1: hover feedback on the menu cards
    if (g.screen != SCR_MENU) return;
    float mx = (float)x;
    float my = (float)(WIN_H - y);
    g.menuHover = -1;
    for (int i = 0; i < 4; ++i) {
        float cxp = menuCardX(i);
        if (mx >= cxp && mx <= cxp + MENU_CARD_W &&
            my >= MENU_CARD_Y && my <= MENU_CARD_Y + MENU_CARD_H)
            g.menuHover = i;
    }
}

void MousePressedAndMoved(int x, int y) {
    (void)x; (void)y;
}

void MouseClicked(int button, int state, int x, int y) {
    if (button == GLUT_LEFT_BUTTON && state == GLUT_DOWN) {
        float mx = (float)x;
        float my = (float)(WIN_H - y);        // mouse y is measured from the top

        if (g.screen == SCR_MENU) {
            for (int i = 0; i < 4; ++i) {
                float cxp = menuCardX(i);
                if (mx >= cxp && mx <= cxp + MENU_CARD_W &&
                    my >= MENU_CARD_Y && my <= MENU_CARD_Y + MENU_CARD_H)
                    menuActivate(i);
            }
        } else if (g.screen == SCR_NAME) {
            beginPlay();
        } else if (g.screen == SCR_COLOR) {
            if (my >= 380.0f && my <= 640.0f) {
                if (mx >= 240.0f && mx <= 490.0f)      { g.selColor = TAXI_YELLOW; g.selRandom = false; g.screen = SCR_NAME; }
                else if (mx >= 530.0f && mx <= 780.0f) { g.selColor = TAXI_RED;    g.selRandom = false; g.screen = SCR_NAME; }
            } else if (mx >= 360.0f && mx <= 660.0f && my >= 336.0f && my <= 368.0f) {
                g.selRandom = true;
                g.selColor = (randInt(0, 1) == 0) ? TAXI_YELLOW : TAXI_RED;
                g.screen = SCR_NAME;
            }
        } else if (g.screen == SCR_LEADER || g.screen == SCR_HELP) {
            g.screen = SCR_MENU;
        } else if (g.screen == SCR_WIN || g.screen == SCR_OVER) {
            // Part 9/10: PLAY AGAIN / TRY AGAIN and MAIN MENU buttons
            if (my >= OVER_BTN_Y && my <= OVER_BTN_Y + OVER_BTN_H) {
                if (mx >= OVER_AGAIN_X && mx <= OVER_AGAIN_X + OVER_BTN_W) beginPlay();
                else if (mx >= OVER_MENU_X && mx <= OVER_MENU_X + OVER_BTN_W) g.screen = SCR_MENU;
            }
        } else if (g.screen == SCR_PAUSE) {
            // Part 8: resume / restart / menu buttons
            if (mx >= PAUSE_BTN_X && mx <= PAUSE_BTN_X + PAUSE_BTN_W) {
                if (my >= PAUSE_RESUME_Y && my <= PAUSE_RESUME_Y + PAUSE_BTN_H)
                    g.screen = SCR_PLAY;
                else if (my >= PAUSE_RESTART_Y && my <= PAUSE_RESTART_Y + PAUSE_BTN_H)
                    beginPlay();
                else if (my >= PAUSE_MENU_Y && my <= PAUSE_MENU_Y + PAUSE_BTN_H)
                    g.screen = SCR_MENU;
            }
        } else if (g.screen == SCR_PLAY) {
            // Part 8: the PAUSE pill in the bottom bar is a real button
            if (mx >= 640.0f && mx <= 750.0f &&
                my >= (float)HUD_BAR_Y + 6.0f &&
                my <= (float)HUD_BAR_Y + (float)HUD_BAR_H - 6.0f)
                g.screen = SCR_PAUSE;
            // Part 3: the AUTO pill in the bottom bar is a real button
            else if (mx >= 760.0f && mx <= 996.0f &&
                my >= (float)HUD_BAR_Y + 6.0f &&
                my <= (float)HUD_BAR_Y + (float)HUD_BAR_H - 6.0f)
                toggleAuto();
        }
    }
    glutPostRedisplay();
}

// ============================================================
//  22.  MAIN
// ============================================================
int main(int argc, char* argv[]) {

    int windowWidth  = WIN_W;
    int windowHeight = WIN_H;

    srand((unsigned int)time(0));              // seed the random number generator
    atexit(freeWorld);                         // guarantee heap cleanup on exit

#ifdef _WIN32
    // Without this, Windows display scaling would blow the 1020x840 layout up
    // by 150% and push the bottom of the board off the screen.
    SetProcessDPIAware();
#endif

    // ---- one time set up of the persistent data ----
    initLeaderboard();                         // board[5] lives inside Game
    loadLeaderboard();

    g.name[0] = '\0';
    g.nameLen = 0;
    g.selColor  = TAXI_YELLOW;
    g.selRandom = false;
    g.menuSel   = 0;
    g.menuHover = -1;
    g.screen    = SCR_MENU;

    g.terrain   = NULL;
    g.obs       = NULL;
    g.blocks    = NULL;
    g.cars      = NULL;
    g.carCount  = 0;
    g.carCap    = 0;
    g.blockCount = 0;
    g.passCount = 0;

    g.score       = 0;
    g.deliveries  = 0;
    g.overtakes   = 0;
    g.hits        = 0;
    g.timeLeft    = GAME_TIME;
    g.trafficSpeed = START_TRAFFIC_SPEED;
    g.trafficLevel = 0;
    g.won         = false;
    g.winRank     = -1;
    g.bumpLock    = 0.0f;
    g.shake       = 0.0f;
    g.toastT      = 0.0f;
    g.toast[0]    = '\0';
    g.autoTimer   = 0.0f;
    g.autoPathLen = 0;
    g.autoPathAt  = 0;
    g.autoTargetId = -1;
    g.autoFailT   = 0.0f;
    g.autoStuckT  = 0.0f;
    g.destPulse   = 0.0f;
    g.runTime     = 0.0f;

    g.taxi.row = 0; g.taxi.col = 0;
    g.taxi.prevRow = 0; g.taxi.prevCol = 0;
    g.taxi.dir = 1;
    g.taxi.anim = 0.0f;
    g.taxi.cooldown = 0.0f;
    g.taxi.carrying = false;
    g.taxi.passIdx = -1;
    g.taxi.autoMode = false;
    g.taxi.color = TAXI_YELLOW;

    glutInit(&argc, argv);
    glutInitDisplayMode(GLUT_DOUBLE | GLUT_RGBA);
    glutInitWindowPosition(50, 50);
    glutInitWindowSize(windowWidth, windowHeight);
    glutCreateWindow("Rush Hour - Taxi Driving Game");
    SetCanvasSize(windowWidth, windowHeight);

    glutDisplayFunc(GameDisplay);
    glutSpecialFunc(NonPrintableKeys);
    glutKeyboardFunc(PrintableKeys);
    glutMouseFunc(MouseClicked);
    glutPassiveMotionFunc(MouseMoved);
    glutMotionFunc(MousePressedAndMoved);
    glutTimerFunc(FRAME_MS, Timer, 0);

    glutMainLoop();                            // never returns

    freeWorld();
    return 0;
}

