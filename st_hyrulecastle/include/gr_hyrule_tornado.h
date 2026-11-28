#pragma once

#include <gr/gr_madein.h>
#include <ft/ft_manager.h>

#define MAX_PLAYERS 7

class grHyruleTornado : public grMadein {
protected:
    enum areaState {
        SLEEP,
        SPAWNING,
        MOVING,
        TURNING,
        STOP,
        DISAPPEAR,
    };
    enum speedState {
        READY,
        SPEEDING,
        END,
    };
    enum fighterState {
        FIGHTER_OUT,
        FIGHTER_CAPTURED,
        FIGHTER_LAUNCHED,           // mainly for cooldown
    };
    struct capturedFighter {
        int taskId;
        fighterState state;
        float timer;
        float value;
    };
    soAreaData areaData;
    soSet<soAreaData> areaInit;
    ykAreaData areaInfo;
    snd3DGenerator sndGenerator;
    int dangerZone;
    capturedFighter captures[MAX_PLAYERS*2];
    Rect2D zone[6];
    float stateTimer;
    float turnTimer;
    float speedTimer;
    float gfxTimer;
    grYakumono* posWork;
    Vec3f startPos;
    Vec3f endPos;
    float posProgress;
    float travelSpeed;
    float travelDir;
    int gfxId;
    int gfxIdFloor;
    areaState state;
    speedState speedType;
    char zoneIdx;
    char restoreByte;
public:
    bool isGo;
    grHyruleTornado(const char* taskName) : grMadein(taskName)
    {
        __memfill(&captures,0x0,sizeof(captures));
        __memfill(&zone,0x0,sizeof(zone));
        state = SLEEP;
        stateTimer = 300.0;
        turnTimer = 0.0;
        posWork = NULL;
        startPos = Vec3f(0,0,0);
        endPos = Vec3f(0,0,0);
        posProgress = 0;
        travelSpeed = 0;
        travelDir = 1.0;
        speedTimer = 0.0;
        speedType = READY;
        gfxTimer = 0;
        gfxId = NULL;
        gfxIdFloor = NULL;
        restoreByte = NULL;
        isGo = false;
        dangerZone = -1;
    };
    virtual void update(float deltaFrame);
    virtual void startup(gfArchive* archive, u32 unk1, gfSceneRoot::LayerType layerType);
    virtual ~grHyruleTornado(){
        char *tableAddr = (char*)(0x80b2a780+(29*12)+9);     //table+(areaKind*entrySize)+bytePosition
        *tableAddr = restoreByte; // reset to the original
    };
    virtual void updatePlayer(float deltaFrame, int idx);
    virtual void setupDamageFlyRollStatus(soDamageTransactor* damageTransactor, Fighter* fighter, soDamageLog* damageLog);
    virtual void selectSpawnPos();

    virtual void updateSleep(float deltaFrame);
    virtual void updateSpawn(float deltaFrame);
    virtual void updateMoving(float deltaFrame);
    virtual void updateTurning(float deltaFrame);
    virtual void updateStop(float deltaFrame);
    virtual void updateDisappear(float deltaFrame);

    virtual void updateAiDangerZone();

    virtual void setupZone(Rect2D* rect, char* node1, char* node2);
    virtual void speedChoseDir(u32* entries);

    virtual bool checkTask(int taskId);
    virtual bool checkTaskExist(int taskId);
    virtual int appendTask(int taskId);
    inline void resetTask(int idx) {
        captures[idx].taskId = NULL;
        captures[idx].timer = 0.0;
        captures[idx].state = FIGHTER_OUT;
        captures[idx].value = 0.0;
    };
    virtual bool canCatchStatus(int statusKind);
    virtual void onGimmickEvent(soGimmickEventArgs* eventInfo, int* taskId);
    virtual void setPosWork(grYakumono* obj) { posWork = obj; };
    virtual void doEffect();
    inline void calcPos(Vec3f* newPos,float* distance);
    inline bool checkDespawn();
    static grHyruleTornado* create(int mdlIndex, const char* tgtNodeName, const char* taskName);

};
