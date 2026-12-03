#pragma once

#include <StaticAssert.h>
#include <st/st_melee.h>
#include <types.h>
#include "gr_garbagedump.h"
#include "gr_garbagedump_trash.h"

const float BGM_PLAY_OFFSET_FRAME = 0.0f;
const float BGM_VOLUME = 1.0f;
const float SCROLL_DIR = 0.0f;
const float POKETRAINER_Z = 0.0f;

class stGarbageDump : public stMelee {
protected:
    grGarbageDump* tower[2];
    int ambientSFX;
public:
    stGarbageDump() : stMelee("stGarbageDump", Stages::Final) {
        for (int i=0;i<2;i++) {
            tower[i] = NULL;
        }
        ambientSFX = NULL;
    };
    static stGarbageDump* create();

    virtual void createObj();
    virtual bool loading();
    virtual void notifyEventInfoGo();

    virtual grYakumono* createGround(int mdlIndex, const char* tgtNodeName, const char* taskName);
    virtual grGarbageDump* createTower(int mdlIndex, const char* tgtNodeName, const char* taskName, int typeSet);

    virtual GXColor getFinalTechniqColor();
    virtual bool isBamperVector();
    virtual ~stGarbageDump() { this->releaseArchive(); };

    //STATIC_CHECK(sizeof(stGarbageDump) == 0x1D8)
};