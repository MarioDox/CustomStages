#pragma once

#include "gr_garbagedump_trash.h"
#include <gr/gr_madein.h>

#define MAX_PLAYERS 7

enum towerState {
    IDLE,
    SHAKING,
    DROPPING,
};

class grGarbageDump : public grMadein {
protected:
    snd3DGenerator sndGenerator;
    float health;
    float animTimer;
    int dropsCount;
    int impactedTaskIds[MAX_PLAYERS*2];
    int type;
    int fallGFX;
    float damageWindow;
    float damageCooldown;
    towerState state;
    bool isHit;
public:
    grGarbageDumpTrash* trashList[7];
    bool isGo;
    grGarbageDump(const char* taskName) : grMadein(taskName)
    {
        health = 0.0;
        animTimer = 0.0;
        dropsCount = 0;
        __memfill(&impactedTaskIds,0x0,sizeof(impactedTaskIds));
        __memfill(&trashList,0x0,sizeof(trashList));
        type = 0;
        fallGFX = NULL;
        state = IDLE;
        damageWindow = 0;
        damageCooldown = 0;
        isHit = false;
    };

    virtual void startup(gfArchive* archive, u32 unk1, gfSceneRoot::LayerType layerType);
    virtual void update(float deltaFrame);
    virtual void receiveCollMsg_Wall(grCollStatus* collStatus, grCollisionJoint* collisionJoint, bool isLeft);
    virtual bool isDamageStatus(int statusKind);
    virtual bool checkTask(int taskId);
    virtual bool checkTaskExist(int taskId);
    virtual int appendTask(int taskId);
    virtual void setType(int typeSet) {type = typeSet;};
    virtual void dropTrash();

    virtual ~grGarbageDump(){};

    static grGarbageDump* create(int mdlIndex, const char* tgtNodeName, const char* taskName);

};
