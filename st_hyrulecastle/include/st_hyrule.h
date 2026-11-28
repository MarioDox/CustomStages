#pragma once

#include <StaticAssert.h>
#include <st/st_melee.h>
#include <types.h>
#include <gr/gr_madein.h>
#include "gr_hyrule_tornado.h"

const float BGM_PLAY_OFFSET_FRAME = 0.0f;
const float BGM_VOLUME = 1.0f;
const float SCROLL_DIR = 0.0f;
const float POKETRAINER_Z = 0.0f;

class stHyrule : public stMelee {
protected:
    grHyruleTornado* tornado;
public:

    stHyrule() : stMelee("stHyrule", Stages::Final) {
        tornado = NULL;
    };
    static stHyrule* create();

    virtual void createObj();
    virtual bool loading();
    virtual void update(float deltaFrame);
    virtual grYakumono* createGround(int mdlIndex, const char* tgtNodeName, const char* taskName);
    virtual void notifyEventInfoGo();
    virtual void getKirifudaPos(Vec3f* pos, u32 type);


    virtual GXColor getFinalTechniqColor();
    virtual bool isBamperVector();
    virtual ~stHyrule() { this->releaseArchive(); };

    //STATIC_CHECK(sizeof(stHyrule) == 0x1D8)
};