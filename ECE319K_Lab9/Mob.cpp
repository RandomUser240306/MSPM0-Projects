#include "Vector2d.h"
#include "Inventory.h"
#include "pictures.c"
#include "Mob.h"
Mob::Mob(int32_t hp, const uint16_t(*sprite)[256], const uint8_t(*alpha)[256], uint8_t spriteFrames, Vector2d location) {
    this->hp = hp;
    this->sprite = sprite;
    this->alpha = alpha;
    this->spriteFrames = spriteFrames;
    this->location = location;
}
Mob::Mob() {
    Mob(0, Valvano_Attack, Valvano_Attack_alpha, 0, Vector2d(0,0));
}
Player::Player(Vector2d location): Mob(160, Valvano_Walk, Valvano_Walk_alpha, VALVANO_WALK_FRAMES, location) {}
Orc::Orc(Vector2d location): Mob(75, Orc_Walk, Orc_Walk_alpha, ORC_WALK_FRAMES, location) {}
Guard::Guard(Vector2d location): Mob(150, Guard_sprite, Guard_alpha, GUARD_FRAMES, location) {}
StrongGuard::StrongGuard(Vector2d location): Mob(500, Big_Guard, Big_Guard_alpha, BIG_GUARD_FRAMES, location) {}