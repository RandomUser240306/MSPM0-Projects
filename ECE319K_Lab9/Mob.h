#include "Vector2d.h"
#include "stdint.h"
#include "Inventory.h"
#ifndef MOB_H
#define MOB_H
class Mob {
    public: 
        int32_t hp;
        const uint16_t(*sprite)[256];
        const uint8_t(*alpha)[256];
        uint8_t spriteIndex;
        uint8_t spriteFrames;
        Vector2d location;
        Vector2d velocity;
        Mob(int32_t hp, const uint16_t(*sprite)[256], const uint8_t(*alpha)[256], uint8_t spriteFrames, Vector2d location);
        Mob();
        uint8_t direction;
};
class Player : public Mob {
    public:
        ItemStack inventory[9];
        uint8_t selectedSlot; //selected slot in inventory
        Player(Vector2d location);
};
class Orc : public Mob {
    public:
        Orc(Vector2d location);
};
class Guard : public Mob {
    public: 
        Guard(Vector2d location);
};
class StrongGuard : public Mob {
    public:
        StrongGuard(Vector2d location);
};
#endif