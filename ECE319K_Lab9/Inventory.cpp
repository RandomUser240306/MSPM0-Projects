#include "textures.h"
#include "Engine.h"
#include "stddef.h"
Item::Item() {
    this->texture = NULL;
}
Item::Item(const uint16_t (*texture)) {
    this->texture = texture;
}
#define NULLITEM Item()
ItemStack::ItemStack() {
    this->item = NULLITEM;
    this->count = 0;
}
ItemStack::ItemStack(Item item, uint8_t count) {
            this->item = item;
            this->count = count;
}
BlockItem::BlockItem(uint8_t type) {
            this->type = type;
            this->info = type;
            texture = blockTextures[type];
        }
        
void BlockItem::onUse(Player* player) {
           // Engine::placeBlock(player);
        }
Weapon::Weapon(uint16_t damage, const uint16_t (*texture)) {
            this->texture = texture;
            this->damage = damage;
            this->info = damage;
        }
void Weapon::onUse(Player* player) {
            Engine::attack(player, damage);
        }