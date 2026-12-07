#pragma once
#include <cstdint>
#include <cstring>
#include <cstdio>
#include <cstdlib>
#include <cmath>
#define HIGH 1
#define LOW 0
#define INPUT 0
#define OUTPUT 1
#define A0 14
extern unsigned long simTime; extern int simKnob; extern int simButton; extern bool simDelayed;
inline unsigned long millis() { return simTime; }
inline unsigned long micros() { return simTime * 1000 + 123; }
inline void delay(unsigned long ms) { simTime += ms; simDelayed = true; }
inline void yield() {}
inline int analogRead(int) { return simKnob; }
inline int digitalRead(int) { return simButton; }
inline void digitalWrite(int, int) {}
inline void pinMode(int, int) {}
inline void tone(int, unsigned int, unsigned long = 0) {}
inline void noTone(int) {}
inline long random(long hi) { return std::rand() % hi; }
inline long random(long lo, long hi) { return lo + std::rand() % (hi - lo); }
inline void randomSeed(unsigned long) { std::srand(7); }
inline long map(long x, long a, long b, long c, long d) { return (x - a) * (d - c) / (b - a) + c; }
#define constrain(x, lo, hi) ((x) < (lo) ? (lo) : ((x) > (hi) ? (hi) : (x)))
template <class T, class U> auto min(const T& a, const U& b) -> decltype(a < b ? a : b) { return a < b ? a : b; }
template <class T, class U> auto max(const T& a, const U& b) -> decltype(a > b ? a : b) { return a > b ? a : b; }
using std::abs; using std::lroundf; using std::sqrtf;
