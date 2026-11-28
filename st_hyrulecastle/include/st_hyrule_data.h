#pragma once

#include <StaticAssert.h>
#include <types.h>

struct stHyruleData {
    float tornado_spawnTimeMin;                     // 160
    float tornado_spawnTimeMax;                     // 280
    float tornado_spawnAnimDuration;                // 80
    float tornado_durationMin;                      // 520
    float tornado_durationMax;                      // 1120
    float tornado_speedUpTimerMin;                  // 180
    float tornado_speedUpTimerMax;                  // 300
    float tornado_speedUpChance;                    // 0.2
    float tornado_speedUpDurationMin;               // 300
    float tornado_speedUpDurationMax;               // 480
    float tornado_travelSpeed;                      // 0.15
    float tornado_travelSpeedUp;                    // 0.5
    float tornado_turnDuration;                     // 120
    float tornado_disappearAnimDuration;            // 32
    Vec2f tornado_areaOffsetPos;                    // (0,10)
    Vec2f tornado_areaRange;                        // (15,20)
    float tornado_detectZoneHeight;                 // 25
    float tornado_pickupDuration;                   // 60
    float tornado_pickupCooldown;                   // 45
    float tornado_wiggleOffsetX;                    // 5
    float tornado_wiggleHeightMax;                  // 10
    float tornado_wiggleHeightReduction;            // 5
    float tornado_launchBaseSpeed;                  // 4.5
    float tornado_launchDamageIncreaseRequirement;  // 20
    float tornado_launchDamageIncrease;             // 0.4
    float tornado_launchTerminalVelMult;            // 0.75
    float tornado_launchDamage;                     // 14
    float tornado_GFXFrames;                        // 15
    int tornado_GFXType;                            // 0 = Single (infinite loop), 1 = Multiple, 2 = Single w/ GFX Index
};

enum HyruleSndId {
    snd_twister_spawn = 0x1BBC,
    snd_twister_spawn2 = 0x1BBD,
    snd_twister_grab = 0x1BBB,
};