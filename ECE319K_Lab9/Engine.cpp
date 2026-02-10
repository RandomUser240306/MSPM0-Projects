#include "Vector2d.h"
#include "Map.h"
#include "Mob.h"
#include "Inventory.h"
#include "stddef.h"
extern "C" {
    #include "../iPod/ST7735_SDC.h"
    #include "../iPod/ff.h"
    #include "../iPod/diskio.h"
}
#include "textures.h"
#include "Engine.h"

//big brain time
namespace Engine {
    static FATFS g_sFatFs;
    FIL Data;
    DIR Directory;
    FILINFO info;
    FRESULT MountFresult;
    FRESULT Fresult;
    DRESULT Result;
    DSTATUS InitStatus;
    unsigned char buffer[1024];
    #define MAXBLOCKS 100

    #define BUFSIZE8 1024
    uint8_t Buf[BUFSIZE8];
    uint8_t Buf2[BUFSIZE8];
    uint32_t Count8;
    uint8_t *front8; // buffer being output to DAC
    uint8_t *back8;  // buffer being loaded from SDC
    int flag8; // 1 means need data into back
    UINT successfulreads, successfulwrites;
    Chunk currentChunks[5];
    uint32_t score;
    uint32_t blocksRendered;
    uint8_t needsRender;
    int8_t hurtCooldown;
    //Player john;
    Mob mobs[10];
    void diskError(char *errtype, int32_t code, int32_t block){
        ST7735_FillScreen(ST7735_BLACK);
        ST7735_DrawString(0, 0, "Err: ", ST7735_Color565(255, 0, 0));
        ST7735_DrawString(5, 0, errtype, ST7735_Color565(255, 0, 0));
        ST7735_DrawString(0, 1, "Code:", ST7735_Color565(255, 0, 0));
        ST7735_SetCursor(6, 1);
        ST7735_SetTextColor(ST7735_Color565(255, 0, 0));
        ST7735_OutUDec(code);
        ST7735_DrawString(0, 2, "Block:", ST7735_Color565(255, 0, 0));
        ST7735_SetCursor(7, 2);
        ST7735_OutUDec(block);
        while(1){};
    }

    void init(/*Vector2d initialPos*/) {
        currentChunks[0].position = Vector2d(0,0);
        currentChunks[1].position = Vector2d(512,0);
        currentChunks[2].position = Vector2d(1024,0);
        score = 0;
        InitStatus = disk_initialize(0);  // initialize disk
        ST7735_InitR(INITR_REDTAB);   // SPI HiLetgo ST7735R
        ST7735_FillScreen(ST7735_BLACK);
        ST7735_SetCursor(0, 0);
        if(InitStatus) diskError("disk_initialize", InitStatus, 0);
        ST7735_SetCursor(0, 1);
        ST7735_OutString("Mounting\n");
        MountFresult = f_mount(&g_sFatFs, "", 1);
        if(MountFresult){
            ST7735_DrawString(0, 0, "f_mount error", ST7735_Color565(0, 0, 255));
            while(1){};
        }
        back8 = Buf;
        //needsRender = 1;
        //john = Player(initialPos);
    }

    //world modification
    uint8_t &getBlock(Vector2d position) {
        if(position.x<0 || position.x>2560 || position.y<0 || position.y>512) return currentChunks[0].blocks[31][0];
        return currentChunks[(currentChunks[0].position.x + position.x)>>9].blocks[position.y>>4][(position.x&0x1FF)/16];
    }
    void placeBlock(Player* player) {
        Vector2d looking;
        switch(player->direction & 0b110) {
            case UP:
                looking = Vector2d(5,-2);
                break;
            case DOWN:
                looking = Vector2d(5,18);
                break;
            case NEUTRAL:
                switch(player->direction & 0b1) {
                    case LEFT:
                        looking = Vector2d(-2,5);
                        break;
                    case RIGHT:
                        looking = Vector2d(18,5);
                        break;
                }
                break;
        }
        uint8_t &block = getBlock(player->location + looking);
        if(block == 0 && player->inventory[player->selectedSlot].count>0) {
            block = player->inventory[player->selectedSlot].item.info;
            player->inventory[player->selectedSlot].count--;
            //needsRender = 1;
        }
    }
    void breakBlock(Player* player) {
        Vector2d looking;
        switch(player->direction & 0b110) {
            case UP:
                looking = Vector2d(5,-2);
                break;
            case DOWN:
                looking = Vector2d(5,18);
                break;
            case NEUTRAL:
                switch(player->direction & 0b1) {
                    case LEFT:
                        looking = Vector2d(-2,5);
                        break;
                    case RIGHT:
                        looking = Vector2d(18,5);
                        break;
                }
                break;
        }
        uint8_t &block = getBlock(player->location + looking);
        if(block!=0) {
            for(int i=0; i<9; i++) {
                if(player->inventory[i].item.info==block) {
                    player->inventory[i].count++;
                    block = 0;
                    return;
                }
            }
            for(int i=0; i<9; i++) {
                if(player->inventory[i].count==0) {
                    player->inventory[i] = ItemStack(BlockItem(block), 1);
                    block = 0;
                    break;
                }
            }
            //needsRender = 1;
            
        }
    }
    uint8_t attack(Player* player, uint16_t damage) {
        //todo: check for overlap between mob's attackbox and other mobs' hitboxes, then hp-=damage those mobs
        Vector2d playerFist;
        if(((player->direction)&0b1)==LEFT) playerFist = player->location + Vector2d(0, 5);
        else playerFist = player->location + Vector2d(16, 5);
        for(int i=0; i<10; i++) {
            if(mobs[i].hp>0) {
                if(playerFist.distance(mobs[i].location + Vector2d(8,8)) < 16) {
                    score+=damage;
                    mobs[i].hp-=damage;
                    mobs[i].velocity.x += player->velocity.x*2;
                    mobs[i].velocity.y -= 20;
                    return 1;
                }
            }
        }
        return 0;
    }
    //mobs
    void generateOrc(Vector2d location) {
        for(int i=0; i<10; i++) {
            if(mobs[i].hp<=0)  {
                mobs[i] = Orc(location);
                return;
            }
        }
    }
    void generateGuard(Vector2d location) {
        for(int i=0; i<10; i++) {
            if(mobs[i].hp<=0)  {
                mobs[i] = Guard(location);
                return;
            }
        }
    }
    void generateStrongGuard(Vector2d location) {
        for(int i=0; i<10; i++) {
            if(mobs[i].hp<=0)  {
                mobs[i] = StrongGuard(location);
                return;
            }
        }
    }
    void followPlayer(Mob* mob, Player* player) {
        if(mob->velocity.y==0) {
            Vector2d diff = player->location-mob->location;
            if(diff.x<0) mob->velocity.x = -3;
            if(diff.x>0) mob->velocity.x = 3;
            if(hurtCooldown<=0) {
                if(player->location.distance(mob->location) < 5) {
                    player->hp -= 15;
                    hurtCooldown = 20;
                } 
            } else {
                hurtCooldown--;
            }
        }
    }
    void updatePhysics(Mob* mob) {
        // uint8_t lowerLeftGround = getBlock(mob->location + Vector2d(16, 17));
        // uint8_t lowerLeft = getBlock(mob->location + Vector2d(16, 15));
        // uint8_t upperLeft = getBlock(mob->location + Vector2d(16,0));
        // uint8_t lowerRightGround = getBlock(mob->location + Vector2d(32,17));
        // uint8_t lowerRight = getBlock(mob->location + Vector2d(32,15));
        // uint8_t upperRight = getBlock(mob->location + Vector2d(32,0));
        // if((lowerLeftGround || lowerRightGround) && (mob->velocity.y>=0)) mob->velocity.y = 0;
        // else mob->velocity.y += 4;
        // if((upperLeft || lowerLeft) && (mob->velocity.x<0)) mob->velocity.x = 0;
        // if((upperRight || lowerRight) && (mob->velocity.x>0)) mob->velocity.x = 0;
        mob->location+=mob->velocity;
        mob->velocity.y+=4;
        uint8_t lowerLeft = getBlock(mob->location + Vector2d(0, 15));
        uint8_t upperLeft = getBlock(mob->location + Vector2d(0,0));
        uint8_t lowerRight = getBlock(mob->location + Vector2d(15,15));
        uint8_t upperRight = getBlock(mob->location + Vector2d(15,0));

        if((lowerLeft!=0 && lowerRight!=0) || (upperLeft!=0 && upperRight!=0)) {
            if(mob->velocity.y>0) {
                while((lowerLeft!=0 && lowerRight!=0)) {
                    mob->location.y--;
                    lowerLeft = getBlock(mob->location + Vector2d(0, 15));
                    lowerRight = getBlock(mob->location + Vector2d(15,15));
                }
            } else {
                while((upperLeft!=0 && upperRight!=0)) {
                    mob->location.y++;
                    upperLeft = getBlock(mob->location + Vector2d(0,0));
                    upperRight = getBlock(mob->location + Vector2d(15,0));
                }
            }
            mob->velocity.y=0;
        }
        while(upperRight != 0) {
            mob->location.x--;
            upperRight = getBlock(mob->location + Vector2d(15,0));
        }
        while(upperLeft != 0) {
            mob->location.x++;
            upperLeft = getBlock(mob->location + Vector2d(0,0));
        }
        if(mob->location.y<-32) mob->location.y = 0;
        
    }
    void updateMobs(Player* player) {
        for(int i=0; i<10; i++) {
            if(mobs[i].hp>0) {
                updatePhysics(&mobs[i]);
                followPlayer(&mobs[i], player);
            }
        }
    }

    //rendering
    void renderChunk(Chunk chunk, Vector2d center) {//center is {64,80} from corner of screen
        Vector2d startPos = chunk.position-(center-Vector2d(80,64));
        //if(startPos.x<-512 || startPos.x>160) return;
        for(int j=31; j>=0; j--) {
            for(int i=0; i<32; i++) {
                Vector2d blockPos = Vector2d(startPos.x+(i<<4), startPos.y+(j<<4)+15);
                //if(blockPos.x>-16 && blockPos.x<160 && blockPos.y>=0 && blockPos.y<144) {
                    ST7735_DrawBitmap(blockPos.x, blockPos.y, blockTextures[chunk.blocks[j][i]], 16, 16);
                    blocksRendered++;
                //}
            }
        }
    }
    void renderScreen(Player* player) {
        Vector2d posOffset = (player->location - Vector2d(80,64));
        for(int i=0; i<9; i++) {
            if(player->inventory[i].count>0) {
                ST7735_DrawBitmap(16*i+8, 15, player->inventory[i].item.texture, 16, 16);
            } else {
                for(int x=16*i+8; x<16*i+24; x++) {
                    ST7735_DrawFastVLine(x, 0, 16, ST7735_Color565(0x56,0x34,0x14));
                }
            }
            if(i==player->selectedSlot) {
                ST7735_DrawFastVLine(8+16*i, 0, 16, ST7735_YELLOW);
                ST7735_DrawFastVLine(23+16*i, 0, 16, ST7735_YELLOW);
                ST7735_DrawFastHLine(8+16*i, 0, 16, ST7735_YELLOW);
                ST7735_DrawFastHLine(8+16*i, 15, 16, ST7735_YELLOW);
            }
        }
        for(int i=0; i<8; i++) {
                ST7735_DrawFastVLine(i, 0, 16, ST7735_Color565(0x56,0x34,0x14));
        }
        for(int i=152; i<160; i++) {
                ST7735_DrawFastVLine(i, 0, 16, ST7735_Color565(0x56,0x34,0x14));
        }
        for(int i=0; i<player->hp; i++) {
            ST7735_DrawFastVLine(i, 16, 4, ST7735_RED);
        }
        for(int i=player->hp; i<160; i++) {
            ST7735_DrawFastVLine(i, 16, 4, ST7735_Color565(100,100,100));
        }
        setAddrWindow(0, 20, 159, 127);
        int32_t maxJ = posOffset.y+128;
        int32_t maxI = posOffset.x+160;
        for(int32_t j=posOffset.y+20; j<maxJ; j++) {
            for(int32_t i=posOffset.x; i<maxI; i++) {
                uint16_t pixel;
                if(j<0 || j>511 || i<0 || j>1535) pixel = 0xFD2D;
                else {
                    int8_t playerX = j-posOffset.y-64;
                    int8_t playerY = i-posOffset.x-80;
                    if(playerX>=0 && playerX<=16 && playerY>=0 && playerY<=16) {
                        uint16_t playerPixelIndex = ((player->direction)&0x1)==LEFT ? (255-((((j-posOffset.y-64)&0xF)<<4) - ((i-posOffset.x-80)&0xF) + 15)) : (255-((((j-posOffset.y-64)&0xF)<<4) - (15-((i-posOffset.x-80)&0xF)) + 15));
                        if(player->alpha[player->spriteIndex][playerPixelIndex] != 0) {
                            pixel = player->sprite[player->spriteIndex][playerPixelIndex];
                        } else {
                            uint8_t block = currentChunks[(currentChunks[0].position.x + i)>>9].blocks[j>>4][(i&0x1FF)>>4];
                            pixel = blockTextures[block][255-((((j)&0xF)<<4) - ((i)&0xF) + 15)];
                        }
                    } else {
                        uint8_t block = currentChunks[(currentChunks[0].position.x + i)>>9].blocks[j>>4][(i&0x1FF)>>4];
                        pixel = blockTextures[block][255-((((j)&0xF)<<4) - ((i)&0xF) + 15)];
                    }   
                }
                
                

                
                
                
                                                  // send the top 8 bits
                TFT_OutData((uint8_t)(pixel >> 8));
                                        // send the bottom 8 bits
                TFT_OutData((uint8_t)pixel);
            }
        }
        if(player->velocity.x!=0) {
            player->spriteIndex = (player->spriteIndex+2)%player->spriteFrames;
        }
    }
    void renderTerrain(Vector2d position) {//don't ask me to explain this, it's too optimized to make sense
        //if(needsRender) {
            renderChunk(currentChunks[0], position);
            renderChunk(currentChunks[1], position);
            renderChunk(currentChunks[2], position);
            //needsRender = 0;
        //}
        // Vector2d posOffset = (position-Vector2d(80,64));
        // setAddrWindow(0, 0, 159, 127);
        // uint32_t maxJ = posOffset.y+128;
        // uint32_t maxI = posOffset.x+160;
        // for(int j=posOffset.y; j<maxJ; j++) {
        //     for(int i=posOffset.x; i<maxI; i++) {
        //         uint8_t block = currentChunks[(currentChunks[0].position.x + i)>>9].blocks[j>>4][(i&0x1FF)>>4];
        //         if(block>1) block = 0;
        //         uint16_t pixel = blockTextures[block][(((j)&0xF)<<4) - ((i)&0xF) + 15];
                
        //                                           // send the top 8 bits
        //         TFT_OutData((uint8_t)(pixel >> 8));
        //                                 // send the bottom 8 bits
        //         TFT_OutData((uint8_t)pixel);
        //     }
        // }
    }
    void renderMob(Mob* mob, Vector2d playerPos) {
        Vector2d startPos = mob->location-(playerPos-Vector2d(80,64));
        if(mob->velocity.x<=0) ST7735_DrawBitmapWithTransparency(startPos.x, startPos.y, mob->sprite[mob->spriteIndex], mob->alpha[mob->spriteIndex], 16, 16);
        else ST7735_DrawFlippedBitmapWithTransparency(startPos.x, startPos.y, mob->sprite[mob->spriteIndex], mob->alpha[mob->spriteIndex], 16, 16);
        if(mob->velocity.x != 0 && mob->velocity.y==0) mob->spriteIndex = (mob->spriteIndex + 2)%(mob->spriteFrames);
    }
    void renderMobs(Vector2d playerPos) {
        for(int i=0; i<10; i++) {
            if(mobs[i].hp>0) {
                renderMob(&mobs[i], playerPos);
            }
        }
    }
    void renderPlayer(Player* player) {
        if(player->velocity.x<=0) ST7735_DrawBitmapWithTransparency(80, 64, player->sprite[player->spriteIndex], player->alpha[player->spriteIndex], 16, 16);
        else ST7735_DrawFlippedBitmapWithTransparency(80, 64, player->sprite[player->spriteIndex], player->alpha[player->spriteIndex], 16, 16);
        
        if(player->velocity.x != 0 && player->velocity.y==0) player->spriteIndex = (player->spriteIndex + 2)%7;
        for(int i=0; i<9; i++) {
            if(player->inventory[i].count>0) {
                ST7735_DrawBitmap(16*i+8, 15, player->inventory[i].item.texture, 16, 16);
            }
            if(i==player->selectedSlot) {
                ST7735_DrawFastVLine(8+16*i, 0, 16, ST7735_YELLOW);
                ST7735_DrawFastVLine(23+16*i, 0, 16, ST7735_YELLOW);
                ST7735_DrawFastHLine(8+16*i, 0, 16, ST7735_YELLOW);
                ST7735_DrawFastHLine(8+16*i, 15, 16, ST7735_YELLOW);
            }
        }
    }

    //SD card read/write
    void saveChunks(uint8_t file) {
        //ST7735_DrawString(0,5, "saving", ST7735_BLACK);
        char fileName[13] = "gamedat_.bin";
        fileName[7] = file+0x30;
        Fresult = f_open(&Data, fileName, FA_CREATE_ALWAYS | FA_WRITE);
        //Fresult = f_open(&Data, "gamedata.bin", FA_CREATE_ALWAYS | FA_WRITE);
        successfulwrites = 0;
        for(int i=0; i<5; i++) {
            for(int j=0; j<32; j++) {
                for(int k=0; k<32; k++) {
                    Buf[32*j+k] = currentChunks[i].blocks[j][k];
                }
            }
            Fresult = f_write(&Data, Buf, BUFSIZE8, &successfulwrites);
        }
        f_close(&Data);
    }
    void loadChunks(uint8_t file) {
        //ST7735_DrawString(0,5, "loading", ST7735_BLACK);
        char fileName[13] = "gamedat_.bin";
        fileName[7] = file+0x30;
        Fresult = f_open(&Data, fileName, FA_OPEN_ALWAYS | FA_READ);
            //Fresult = f_open(&Data, "gamedata.bin", FA_OPEN_ALWAYS | FA_READ);
        successfulreads = 0;
        for(int i=0; i<5; i++) {
            Fresult = f_read(&Data, Buf, BUFSIZE8, &successfulreads);
            for(int j=0; j<32; j++) {
                for(int k=0; k<32; k++) {
                    currentChunks[i].blocks[j][k] = Buf[32*j+k];
                }
            }
        }
        f_close(&Data);
    }
}
