//copied from my old robotics code (7110A-code on github)
#include "stdint.h"
#include "Vector2d.h"
Vector2d::Vector2d() {
    x=0;
    y=0;
}
Vector2d::Vector2d(int32_t xLocal, int32_t yLocal) {
    x = xLocal;
    y = yLocal;
}
Vector2d Vector2d::operator+(const Vector2d& other) {
    return {this->x+other.x, this->y+other.y};
}
void Vector2d::operator+=(const Vector2d& other) {
    this->x+=other.x;
    this->y+=other.y;
}
Vector2d Vector2d::operator-(const Vector2d& other) {
    return {this->x-other.x, this->y-other.y};
}
Vector2d Vector2d::operator*(int& scale) {
    return {this->x*scale, this->y*scale};
}
uint32_t Vector2d::distance(Vector2d other) { //uses taxicab distance to decrease computational load
    Vector2d diff = (*this)-other;
    if(diff.x<0) diff.x = -diff.x;
    if(diff.y<0) diff.y = -diff.y;
    return diff.x+diff.y;
}
uint8_t Vector2d::operator==(const Vector2d& other) {
    return (this->x==other.x && this->y==other.y);
}