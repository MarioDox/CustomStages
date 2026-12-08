#pragma once

#include <StaticAssert.h>
#include <types.h>

struct grGarbageDumpTrashDataEntry {
    float power;
    float reactionEffect;
    float reactionAdd;
    float size;
    float offsetX;
    float offsetY;
    float offsetZ;
    int sndLevel;
    int sndAttr;
    float GFXScaleMult;
    int impactSnd;
};

struct stGarbageDumpData {
    float towerHealthMin;                           //2800
    float towerHealthMax;                           //3200
    float towerSideAreaLeft;                        //-92
    float towerSideAreaRight;                       //92
    float damageWindow;                             //30
    float damageCooldown;                           //30
    float shakeAnimDuration;                        //30
    float shakeAnimPostDuration;                    //90
    float damageMinSpeedRequirement;                //3
    float damageImpactBase;                         //300
    float speedToDamageMult;                        //380
    int maxDrops;                                   //3
    float dropSpawnXLeft;                           //-70
    float dropSpawnXRight;                          //70
    float dropSpawnXRand;                           //40
    float dropSpawnY;                               //250
    float trashSpawnDuration;                       //15
    float trashDropDuration;                        //85
    float trashHitboxAngle;                         //75
    grGarbageDumpTrashDataEntry trashEntries[7];
};

// helper enum
enum GarbageDumpSndId {
    snd_ambient = 0x1C7E,
    snd_quake = 0x1C7C,
    snd_dust = 0x1C7D,
    snd_bath = 0x1C80,
    snd_refridgerator = 0x1C81,
    snd_container_s = 0x1C82,
    snd_container_l = 0x1C83,
    snd_telephonebox = 0x1C85,
    snd_car = 0x1C86,
    snd_truck = 0x1C7F,
};