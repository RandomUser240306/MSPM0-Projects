#include "stdint.h"
#ifndef VECTOR_H
#define VECTOR_H
struct Vector2d {
  int32_t x, y;
  Vector2d();
  Vector2d(int32_t xLocal, int32_t yLocal);
  Vector2d operator+(const Vector2d& other);
  void operator+=(const Vector2d& other);
  Vector2d operator-(const Vector2d& other);
  Vector2d operator*(int& scale);
  uint32_t distance(Vector2d other); //uses taxicab distance to decrease computational load
  uint8_t operator==(const Vector2d& other);
};
#endif