#pragma once

#include "st_garbagedump_data.h"
#include <gr/gr_madein.h>

enum trashState {
    OFF,
    SPAWNING,
    FALLING,
    END,
};

class grGarbageDumpTrash : public grMadein {
protected:
    snd3DGenerator soundGenerator;
    grGarbageDumpTrashDataEntry data;
    float stateTimer;
    float hitboxTimer;
    int fallGFX;
    float spawnSide;
    int dangerZone;
    u8 type;
public:
    trashState state;
    grGarbageDumpTrash(const char* taskName) : grMadein(taskName)
    {
        __memfill(&data,0x0,sizeof(data));
        stateTimer = 0.0;
        hitboxTimer = 0;
        fallGFX = NULL;
        state = OFF;
        spawnSide = 0.0;
        dangerZone = -1;
    };
    virtual ~grGarbageDumpTrash(){};

    virtual void update(float deltaFrame);
    virtual void startup(gfArchive* archive, u32 unk1, gfSceneRoot::LayerType layerType);
    virtual void setType(u8 idx, float side);
    virtual void setupAttack();
    virtual void launch();
    virtual void playEffect();

    static grGarbageDumpTrash* create(int mdlIndex, const char* tgtNodeName, const char* taskName);

};
