//deals with coordinating game logic (e.g. handling collision, executing attacks, breaking blocks, placing blocks)
#include "Vector2d.h"
#include "Mob.h"
#include "Map.h"
#ifndef ENGINE_H
#define ENGINE_H
//bit 0 is horizontal (left or right)
//bits 2-1 are vertical (up, down, or neither)
#define LEFT 0
#define RIGHT 1
#define UP 0b010
#define DOWN 0b100
#define NEUTRAL 0b000
namespace Engine {
    extern Chunk currentChunks[5];
    extern uint32_t score;
    void init();
    void placeBlock(Player* player);
    void breakBlock(Player* player);
    void generateOrc(Vector2d location);
    void generateGuard(Vector2d location);
    void generateStrongGuard(Vector2d location);
    uint8_t attack(Player* player, uint16_t damage);
    void followPlayer(Mob* mob, Player* player);
    void updateMobs(Player* player);
    void updatePhysics(Mob* mob);
    void renderScreen(Player* player);
    void renderTerrain(Vector2d position);
    void renderChunk(Chunk chunk);
    void renderMob(Mob* mob, Vector2d playerPos);
    void renderMobs(Vector2d playerPos);
    void renderPlayer(Player* player);
    void saveChunks(uint8_t file);
    void loadChunks(uint8_t file);
}
#endif