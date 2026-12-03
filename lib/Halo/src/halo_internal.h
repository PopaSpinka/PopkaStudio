// Внутреннее устройство Halo: то, что общая половина (рисование, элементы, навигация) и порт платы дают друг другу.
// Своё у порта — в его папке (ports/README.md). Скетчу не нужно.
#pragma once

#include "Halo.h"

// Касание, которым разбудили: его зовёт порт, живёт оно в общей половине
void hu_swallow_touch();  // касание, которое разбудило: не нажатие, пока палец не отпустят (halo_ui.cpp)
void hu_cancel_touch();   // a palm (the port): the touch it began is no press — no tap, let go without speed

// ---------- Интерфейс (halo_ui.cpp) ----------
void hu_begin();  // пружины по умолчанию, команды искусственного пальца
// Элементы, которые рисует эта задача дальше, — только внутри круга (r 0 — снова везде). Навигация: верхний экран в
// переходе (halo_nav.cpp)
void hu_item_clip(float cx, float cy, float r);
// Момент, в котором брать настоящий палец для готовящегося кадра (мкс, часы платы): движок ставит его перед update —
// на одном и том же расстоянии до показа кадра, чтобы шаг под пальцем был ровным (halo_frame.cpp)
extern uint32_t hf_finger_t;

// Профайлер по видам элементов (halo_ui.cpp пишет, halo_frame.cpp печатает по команде prof)
#define HP_PARTS 11  // 0..8 — виды HaloItem, 9 — чёрный фон пачки, 10 — остальное в draw
#define HP_CLEAR 9
extern volatile bool hp_on;
extern uint32_t hp_cyc[2][HP_PARTS];
