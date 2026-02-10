#include "Vector2d.h"
#include "stdint.h"
class Block {
    public:
        uint8_t type;
        uint16_t texture[256];//must be 16x16
        void (*onCollision)();
};
struct Chunk {
    Chunk *left, *right;
    uint8_t blocks[32][32];
    Vector2d position;
};
