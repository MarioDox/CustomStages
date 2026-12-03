#pragma once

#include <gr/gr_madein.h>

enum trashState {
    OFF,
    SPAWNING,
    FALLING,
    END,
};

struct TrashData {
    float power;
    float reactionEffect;
    float reactionAdd;
    float size;
    int nodeIndex;
    Vec3f offset;
    soCollisionAttackData::SoundLevel sndLevel;
    soCollisionAttackData::SoundAttribute sndAttr;
};

class grGarbageDumpTrash : public grMadein {
protected:
    snd3DGenerator soundGenerator;
    TrashData data;
    float stateTimer;
    int fallGFX;
    u8 type;
public:
    trashState state;
    grGarbageDumpTrash(const char* taskName) : grMadein(taskName)
    {
        stateTimer = 0.0;
        fallGFX = NULL;
        state = OFF;
    };
    virtual ~grGarbageDumpTrash(){};

    virtual void update(float deltaFrame);
    virtual void startup(gfArchive* archive, u32 unk1, gfSceneRoot::LayerType layerType);
    virtual void setType(u8 idx);
    virtual void setupAttack();
    virtual void launch();

    static grGarbageDumpTrash* create(int mdlIndex, const char* tgtNodeName, const char* taskName);

};
