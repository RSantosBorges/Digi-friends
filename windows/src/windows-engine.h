#ifndef DIGI_WINDOWS_ENGINE_H
#define DIGI_WINDOWS_ENGINE_H

#include <stdint.h>
#include "assets.h"

typedef struct {
    HWND win, caption;
    HDC dc;
    HBITMAP bmp, old;
    unsigned int *out;
    int id, x, y, dir, hidden, last, walking;
    int dragging, pressed, xOrigin, yOrigin, dragx, dragy;
    int ty, buttonY;
    RECT spriteBox, captionBox;
    wchar_t lineBuffer[384];
    DWORD startHop, dazed, pauseTo, until;
    const Phrase *offer;
    const wchar_t *line;
} Pet;

typedef struct {
    uint64_t random;
    DWORD tick, next_solo, next_meeting, next_beat;
    int paused, hidden, all_visible, unused_pairs;
    const Scene *scene;
    int attention, used_attention[8];
    int state, beat, left_pos[3], floor_pos, last_scene[8];
} DigiWin;

void digi_win_init(DigiWin *, uint64_t seed, DWORD tick);
int digi_win_future(const DigiWin *, DWORD when);
void digi_win_speech(const DigiWin *, Pet *, const wchar_t *, const Phrase *, DWORD, const wchar_t *);
void digi_win_solo(DigiWin *, Pet *, int jump, const Phrase *, int, const wchar_t *);
void digi_win_stop(DigiWin *, Pet pets[3]);
int digi_win_begin(DigiWin *, Pet pets[3], RECT, int mask, const Scene *, int);
int digi_win_pair(DigiWin *, const Pet pets[3]);
void digi_win_scene_tick(DigiWin *, Pet pets[3], const wchar_t *username);
void digi_win_walk(DigiWin *, Pet *, RECT);
void digi_win_drag(Pet *, RECT, int x, int y);
int digi_win_hop(DigiWin *, Pet *);
int digi_win_speaking(const DigiWin *, const Pet *);
int digi_win_portrait(const DigiWin *, const Pet *);
int digi_win_random(DigiWin *, int count);
void digi_win_rectangle(unsigned *, int x, int y, int w, int h, unsigned color, int radius);
void digi_win_sprite(unsigned *, const Sprite *, int top, int w, int h, int mirror);

#endif
