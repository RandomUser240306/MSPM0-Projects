#include "stdint.h"
#ifndef INVENTORY_H
#define INVENTORY_H
class Player;
class Item {
    public:
        const uint16_t (*texture);//must be 8x8
        void onUse(Player* player);
        uint32_t info;
        Item(const uint16_t (*texture));
        Item();
};
class ItemStack {//minecraft type thingy
    public:
        Item item;
        uint8_t count;
        ItemStack(Item item, uint8_t count);
        ItemStack();
};
class BlockItem : public Item {
    public:
        uint8_t type;
        BlockItem(uint8_t type);
        void onUse(Player* player);
};
class Weapon : public Item {
    public:
        uint16_t damage;
        Weapon(uint16_t damage, const uint16_t (*texture));
        void onUse(Player* player);
};

#endif