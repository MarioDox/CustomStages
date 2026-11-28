#include "gr_hyrule_tornado.h"
#include "st_hyrule_data.h"
#include <gm/gm_global.h>
#include <ec/ec_mgr.h>
#include <memory.h>
#include <ft/ft_manager.h>
#include <mt/mt_prng.h>
#include <ft/ft_external_value_accesser.h>
#include <st/st_utility.h>
#include <ai/ai_mgr.h>

grHyruleTornado* grHyruleTornado::create(int mdlIndex, const char* tgtNodeName, const char* taskName)
{
    grHyruleTornado* ground = new (Heaps::StageInstance) grHyruleTornado(taskName);
    ground->setupMelee();
    ground->setMdlIndex(mdlIndex);
    ground->setTgtNode(tgtNodeName);
    ground->makeCalcuCallback(1, Heaps::StageInstance);
    ground->setCalcuCallbackRoot(7);
    return ground;
}

void grHyruleTornado::startup(gfArchive* archive, u32 unk1, gfSceneRoot::LayerType layerType)
{
    stHyruleData* stageData = (stHyruleData*)m_stageData;
    grMadein::startup(archive, unk1, layerType);
    areaData.set(soAreaInstance::Shape_Rectangle, gfArea::Stage_Group_Gimmick_Normal, 0, 0, 0, 0, stageData->tornado_areaOffsetPos, stageData->tornado_areaRange);
    setAreaGimmick(&areaData, &areaInit, &areaInfo, false);
    stTrigger* trigger = g_stTriggerMng->createTrigger((Gimmick::AreaKind)0x1D,-1);         // type 29, identical as 30, aka Area_Common
    trigger->setObserveYakumono(m_yakumono);

    // shenanigans will occur.
    // Area_Common gets read as a Gimmick SimpleBootYakumono, which just calls presentEventGimmick.
    // however, its hardcoded flags read during checkGimmickInfofromAreaID (op address @ $8093cf04)
    // make it always ignore Nana (subfighter), and we don't like that
    // we forcefully set the flag we need and revert it upon destruct.
    // each table entry is 0xC long:
    // type
    // playerLock
    // flags (0x1 = stickUp, 0x2 = groundOnly, 0x4 = attackPressed, 0x8 = allowSubfighter)
    char *tableAddr = (char*)(0x80b2a780+(29*12)+9);     //table+(areaKind*entrySize)+bytePosition
    restoreByte = *tableAddr;
    *tableAddr = 0x8; // enable subfighters! was 0

    // TODO: add wind for havok
    // the area below would need to get moved manually, which we can't access currently

    // stTrigger* windTrigger = g_stTriggerMng->createTrigger(Gimmick::Area_Wind_2nd,-1);
    // grGimmickWindData2nd windData = grGimmickWindData2nd();
    // windData.m_pos = getPos();
    // windData.m_areaData.m_shapeType = gfArea::Shape_Rectangle;
    // windData.m_areaData.m_group = gfArea::Stage_Group_Space_Wind;
    // windData.m_areaData.m_offsetPos = Vec2f(0,10);
    // windData.m_areaData.m_range = Vec2f(40,40);
    // windData.m_speed = 30;
    // windData.m_vector = 0.0;       // stpm horizontal?
    // windData.m_60 = 90.0;       // stpm vertical?
    // stTrigger::setWindTrigger2(stTrigger *param_1,grGimmickWindData2nd *param_2)
    // reinterpret_cast<gfCallBack*(*)(stTrigger*,grGimmickWindData2nd*)>(0x8093e0fc)(trigger,&windData);
    // windTrigger->setObserveYakumono(m_yakumono);
    
    float randMin = stageData->tornado_spawnTimeMin;
    float randMax = stageData->tornado_spawnTimeMax;
    stateTimer = randMin+(randf()*(randMax-randMin));
    setVisibility(false);
    disableArea();
    // set the various zones, these are used to check if characters are in the range area for the tornado to speed up
    // using a rect2d since it's smaller and doesn't move with the actual object unless you pass its position
    for (int i=0;i<6;i++) {
        char nodeNameE[16];
        char nodeNameN[16];
        sprintf(nodeNameE,"TwisterPos%01dE",i);
        sprintf(nodeNameN,"TwisterPos%01dN",i);
        setupZone(&zone[i],nodeNameE,nodeNameN);
    }
}

void grHyruleTornado::setupZone(Rect2D* rect, char* node1, char* node2)
{
    stHyruleData* stageData = (stHyruleData*)m_stageData;
    Vec3f tempVec = Vec3f(0,0,0);
    posWork->getNodePosition(&tempVec,0,node1);
    rect->m_left = tempVec.m_x;
    rect->m_down = tempVec.m_y;
    posWork->getNodePosition(&tempVec,0,node2);
    rect->m_right = tempVec.m_x;
    rect->m_up = tempVec.m_y+stageData->tornado_detectZoneHeight;
}

void grHyruleTornado::update(float deltaFrame)
{
    if (!isGo) { return; }
    if (g_GameGlobal->m_modeMelee->m_meleeInitData.m_isHazardOff) { return; }
    grMadein::update(deltaFrame);
    grGimmick::updateCallback(0);
    stateTimer-=deltaFrame;
    if (stateTimer < 0) {
        stateTimer = 0;
    }
    turnTimer-=deltaFrame;
    if (turnTimer < 0) {
        turnTimer = 0;
    }
    if (state != TURNING) {
        speedTimer-=deltaFrame;
        if (speedTimer < 0) {
            speedTimer = 0;
        }
    }
    gfxTimer -= deltaFrame;
    if (gfxTimer < 0) {
        gfxTimer = 0;
    }
    switch (state)
    {
    case SLEEP:
        updateSleep(deltaFrame);
        break;
    case SPAWNING:
        updateSpawn(deltaFrame);
        break;
    case MOVING:
        updateMoving(deltaFrame);
        break;
    case TURNING:
        updateTurning(deltaFrame);
        break;
    case STOP:
        updateStop(deltaFrame);
        break;
    case DISAPPEAR:
        updateDisappear(deltaFrame);
        break;
    default:
        break;
    }
    for (int i=0; i<MAX_PLAYERS*2; i++) {
        if (captures[i].taskId == NULL) { continue; }       // skip this prematurely
        if (!checkTask(captures[i].taskId)) {               // if invalid, reset the entry and skip!
            resetTask(i);
            continue;
        }
        updatePlayer(deltaFrame,i);
    }
    updateAiDangerZone();
}

void grHyruleTornado::updateSleep(float deltaFrame)
{
    stHyruleData* stageData = (stHyruleData*)m_stageData;
    Vec3f newPos = Vec3f(0,0,0);
    float distance = 1.0;
    if (stateTimer == 0) {
        selectSpawnPos();
        calcPos(&newPos,&distance);
        state = SPAWNING;
        stateTimer = stageData->tornado_spawnAnimDuration;
        setVisibility(true);
        sndGenerator.setPos(&newPos);
        int randSnd = randi(2);
        sndGenerator.playSE((SndID)(snd_twister_spawn+randSnd),0,0,-1);
        if (stageData->tornado_GFXType == 2) {
            g_ecMgr->preSetAnmIdx(0,0,0,0,0,0);
            g_ecMgr->setEffect((EfID)0x640001,&newPos);
        } else {
            gfxId = g_ecMgr->setEffect((EfID)0x640001,&newPos);
        }
    }
}

void grHyruleTornado::updateSpawn(float deltaFrame)
{
    stHyruleData* stageData = (stHyruleData*)m_stageData;
    Vec3f newPos = Vec3f(0,0,0);
    float distance = 1.0;
    calcPos(&newPos,&distance);
    doEffect();
    if (stateTimer == 0) {
        state = MOVING;
        float randMin = stageData->tornado_durationMin;
        float randMax = stageData->tornado_durationMax;
        stateTimer = randMin+(randf()*(randMax-randMin));
        randMin = stageData->tornado_speedUpTimerMin;
        randMax = stageData->tornado_speedUpTimerMax;
        speedTimer = randMin+(randf()*(randMax-randMin));
        travelSpeed = stageData->tornado_travelSpeed;
        speedType = READY;
        enableArea();
        if (stageData->tornado_GFXType == 2) {
            g_ecMgr->preSetAnmIdx(1,1,1,1,1,1);
            gfxId = g_ecMgr->setEffect((EfID)0x640001,&newPos);
        } else if (stageData->tornado_GFXType == 1) {
            gfxId = g_ecMgr->setEffect((EfID)0x640002,&newPos);
        }
    }
}

void grHyruleTornado::updateMoving(float deltaFrame)
{
    stHyruleData* stageData = (stHyruleData*)m_stageData;
    Vec3f newPos = Vec3f(0,0,0);
    float distance = 1.0;
    if (speedTimer == 0) {
        switch (speedType)
        {
        case READY:
            if (randf() <= stageData->tornado_speedUpChance) {
                u32 entries[MAX_PLAYERS*2] = {};
                // to do: replace when added to repos
                // ftManager::enumIncludeEntryId (ftManager *this,Rect2D param_1,u32 *param_2,bool param_3,bool param_4)
                reinterpret_cast<int(*)(ftManager*,Rect2D,u32*,bool,bool)>(0x80815c38)(g_ftManager,zone[zoneIdx],entries,false,true);
                speedChoseDir(entries);
                travelSpeed = stageData->tornado_travelSpeedUp;
                speedType = SPEEDING;
                float randMin = stageData->tornado_speedUpDurationMin;
                float randMax = stageData->tornado_speedUpDurationMax;
                speedTimer = randMin+(randf()*(randMax-randMin));
            } else {
                speedType = END;
            }
            break;
        case SPEEDING:
            travelSpeed = stageData->tornado_travelSpeed;
            speedType = END;
        default:
            break;
        }
    }
    calcPos(&newPos,&distance);
    doEffect();
    g_ecMgr->setPos(gfxId,&newPos);
    g_ecMgr->setPos(gfxIdFloor,&newPos);
    if (distance == 0) {
        if (travelDir == 1.0) {
            posProgress = 1.0;
        } else {
            posProgress = 0.0;
        }
    } else {
        posProgress+=((travelSpeed*travelDir)*deltaFrame)/distance;
    }
    if (travelDir == 1.0 && posProgress >= 1.0) { 
        posProgress = 1.0;
        turnTimer = stageData->tornado_turnDuration;
        state = TURNING;
    } else if (travelDir == -1.0 && posProgress <= 0.0) {
        posProgress = 0.0;
        turnTimer = stageData->tornado_turnDuration;
        state = TURNING;
    }
    if (stateTimer == 0) {
        state = STOP;
    }
}

void grHyruleTornado::speedChoseDir(u32* entries)
{
    int countL = 0;
    int countR = 0;
    for (int i=0;i<MAX_PLAYERS*2;i++) {
        if (entries[i] == NULL) { continue; }
        Vec3f fighterPos = g_ftManager->getFighterCenterPos(entries[i],-1);
        if (fighterPos.m_x < getPos().m_x) {
            countL++;
        } else if (fighterPos.m_x > getPos().m_x) {
            countR++;
        }
    }
    if (countL > countR) {
        travelDir = -1;
    } else if (countL < countR) {
        travelDir = 1;
    } else {
        int rand = randi(2);
        if (rand == 0) {
            travelDir = 1;
        } else {
            travelDir = -1;
        }
    }
}

void grHyruleTornado::updateTurning(float deltaFrame)
{
    Vec3f newPos = Vec3f(0,0,0);
    float distance = 1.0;
    calcPos(&newPos,&distance);
    doEffect();
    g_ecMgr->setPos(gfxId,&newPos);
    g_ecMgr->setPos(gfxIdFloor,&newPos);
    if (turnTimer == 0) {
        travelDir *= -1;
        state = MOVING;
    }
    if (stateTimer == 0) {
        state = STOP;
    }
}

void grHyruleTornado::updateStop(float deltaFrame)
{
    stHyruleData* stageData = (stHyruleData*)m_stageData;
    Vec3f newPos = Vec3f(0,0,0);
    float distance = 1.0;
    calcPos(&newPos,&distance);
    g_ecMgr->setPos(gfxId,&newPos);
    g_ecMgr->setPos(gfxIdFloor,&newPos);
    if (checkDespawn()) {
        state = DISAPPEAR;
        stateTimer = stageData->tornado_disappearAnimDuration;
        disableArea();
        g_ecMgr->killEffect(gfxId,0,1);
        g_ecMgr->killEffect(gfxIdFloor,0,1);
        if (stageData->tornado_GFXType == 2) {
            g_ecMgr->preSetAnmIdx(2,2,2,2,2,2);
            g_ecMgr->setEffect((EfID)0x640001,&newPos);
        } else if (stageData->tornado_GFXType == 1) {
            g_ecMgr->setEffect((EfID)0x640003,&newPos);
        }
    }
}

void grHyruleTornado::updateDisappear(float deltaFrame)
{
    stHyruleData* stageData = (stHyruleData*)m_stageData;
    Vec3f newPos = Vec3f(0,0,0);
    float distance = 1.0;
    doEffect();
    if (stateTimer == 0) {
        state = SLEEP;
        float randMin = stageData->tornado_spawnTimeMin;
        float randMax = stageData->tornado_spawnTimeMax;
        stateTimer = randMin+(randf()*(randMax-randMin));
        setVisibility(false);
    }
}

void grHyruleTornado::updateAiDangerZone()
{
    stHyruleData* stageData = (stHyruleData*)m_stageData;
    if (state == SLEEP || state == DISAPPEAR) {
        if (dangerZone != -1) {
            g_aiMgr->delDangerZone(dangerZone);
            dangerZone = -1;
        }
    } else {
        Vec2f aiAreaMin = Vec2f(getPos().m_x+stageData->tornado_areaOffsetPos.m_x-stageData->tornado_areaRange.m_x,getPos().m_y+stageData->tornado_areaOffsetPos.m_y+stageData->tornado_areaRange.m_y);
        Vec2f aiAreaMax = Vec2f(getPos().m_x+stageData->tornado_areaOffsetPos.m_x+stageData->tornado_areaRange.m_x,getPos().m_y+stageData->tornado_areaOffsetPos.m_y-stageData->tornado_areaRange.m_y);
        dangerZone = g_aiMgr->setDangerZone(&aiAreaMin,&aiAreaMax,dangerZone,0,0);
    }
}

inline void grHyruleTornado::calcPos(Vec3f* newPos,float* distance)
{
    *newPos = endPos-startPos;
    *distance = newPos->length();
    *newPos = startPos+((endPos-startPos)*posProgress);
    setPos(newPos);
}

inline bool grHyruleTornado::checkDespawn()
{
    for (int i=0; i<MAX_PLAYERS*2; i++) {
        if (captures[i].state == FIGHTER_CAPTURED) {
            return false;
        }
    }
    return true;
}

void grHyruleTornado::doEffect()
{
    stHyruleData* stageData = (stHyruleData*)m_stageData;
    if (gfxTimer != 0) { return; }
    Vec3f gfxPos = getPos();
    Vec3f gfxRot = Vec3f(0,0,0);
    Vec3f gfxScale = Vec3f(1,1,1);
    Vec3f rayPos = getPos();
    Vec3f rayEndPos = Vec3f(0,-1,0);
    Vec3f hitPos = Vec3f(0,0,0);
    Vec3f hitNormal = Vec3f(0,0,0);
    if (stRayCheck(&rayPos,&rayEndPos,&hitPos,&hitNormal,true,NULL,false,5)) {
        gfxRot.m_z = -hitNormal.m_x;
    }
    g_ecMgr->setEffect((EfID)0x640004,&gfxPos,&gfxRot,&gfxScale);
    gfxTimer = stageData->tornado_GFXFrames;
}

void grHyruleTornado::updatePlayer(float deltaFrame, int idx)
{
    stHyruleData* stageData = (stHyruleData*)m_stageData;
    Fighter* fighter = dynamic_cast<Fighter*>(gfTask::getTask(captures[idx].taskId));
    if (fighter == NULL) { return; }        // not a valid fighter
    soStatusModuleImpl& statusModule = (soStatusModuleImpl&)fighter->m_moduleAccesser->getStatusModule();
    soPostureModuleImpl& postureModule = (soPostureModuleImpl&)fighter->m_moduleAccesser->getPostureModule();
    soDamageModuleImpl& damageModule = (soDamageModuleImpl&)fighter->m_moduleAccesser->getDamageModule();
    soDamageTransactor* damageTransactor = damageModule.getTransactor();
    soCollisionAttackModuleImpl& collisionAttackModule = (soCollisionAttackModuleImpl&)fighter->m_moduleAccesser->getCollisionAttackModule();
    soDamageLog* damageLog;
    Vec3f newPos = Vec3f(0,0,0);
    // if captured and somehow changed action, then get off immediately! but keep the task id.
    // only in captured, as we don't want to check this during launch.
    if (captures[idx].state == FIGHTER_CAPTURED && statusModule.m_statusKind != 0x111) {
        captures[idx].state = FIGHTER_LAUNCHED;
        captures[idx].timer = stageData->tornado_pickupCooldown;         // cooldown to not get repicked again
        captures[idx].value = 0.0;
        postureModule.setRot(&newPos,0);
        return;
    }
    captures[idx].timer-=deltaFrame;
    if (captures[idx].timer < 0) {
        captures[idx].timer = 0;
    }
    switch (captures[idx].state)
    {
    case FIGHTER_CAPTURED:
        newPos = getPos();
        // place the fighter in the center, and move it up the less time has passed
        newPos.m_y += stageData->tornado_wiggleHeightMax-(stageData->tornado_wiggleHeightReduction*(captures[idx].timer/stageData->tornado_pickupDuration));
        // the fighter will move in a wave motion from left to right based on the time left
        newPos.m_x += stageData->tornado_wiggleOffsetX*sin(((stageData->tornado_pickupDuration-captures[idx].timer)/stageData->tornado_pickupDuration-0.5)*4*NW4R_MATH_PI);
        // smooth transition for pos instead of teleporting
        // n64 only, removed in modern
        if (captures[idx].value < 1) {
            captures[idx].value += 0.1*deltaFrame;
            newPos = postureModule.getPos()+(newPos-postureModule.getPos())*captures[idx].value;
        }
        postureModule.setPos(&newPos);
        newPos = Vec3f(0,0,0);
        newPos.m_y = 360*(captures[idx].timer/60.0);
        postureModule.setRot(&newPos,0);
        if (captures[idx].timer == 0) {
            captures[idx].state = FIGHTER_LAUNCHED;
            captures[idx].timer = stageData->tornado_pickupCooldown;         // cooldown to not get repicked again
            captures[idx].value = 0.0;
            damageModule.clearDamageLog();
            //  setupDamageFlyRollStatus/[soDamageTransactorActor]/(so_damage_transactor_actor.o)(float angle,float speed,ftDamageTransactorImpl *param_3,soModuleAccesser *param_4,soDamageLog *param_5)
            // reinterpret_cast<int(*)(float,float,soDamageTransactor*,soModuleAccesser*,soDamageLog*)>(0x8076db80)(90,4,damageTransactor,fighter->m_moduleAccesser,damageModule.getDamageLog());
            setupDamageFlyRollStatus(damageTransactor,fighter,damageModule.getDamageLog());
        } 
        break;
    case FIGHTER_LAUNCHED:
        if (captures[idx].timer == 0) {
            captures[idx].state = FIGHTER_OUT;
            resetTask(idx);
        } 
        break;
    default:
        break;
    }
}

// recreation (and heavy modification) of setupDamageFlyRollStatus of ftDamageTransactor
void grHyruleTornado::setupDamageFlyRollStatus(soDamageTransactor* damageTransactor, Fighter* fighter, soDamageLog* damageLog)
{
    stHyruleData* stageData = (stHyruleData*)m_stageData;
    if (dynamic_cast<Fighter*>(fighter) == NULL) { return; }    // not a valid fighter
    soDamageModuleImpl& damageModule = (soDamageModuleImpl&)fighter->m_moduleAccesser->getDamageModule();
    float temporaryDamage = damageModule.getDamage(0);
    float speed = stageData->tornado_launchBaseSpeed;
    // tornado doesn't use normal knockback calculation
    // rather it boosts the knockback speed by a static value for every 20%
    while (temporaryDamage > stageData->tornado_launchDamageIncreaseRequirement) {
        temporaryDamage-=stageData->tornado_launchDamageIncreaseRequirement;
        speed+=stageData->tornado_launchDamageIncrease;
    }
    // make an empty collision data because the reaction functions below specifically access for WDSK, which we aren't using.
    // required or it crashes.
    Vec3f tempVec = getPos();
    soCollisionAttackData collData = soCollisionAttackData(stageData->tornado_launchDamage, &tempVec, 1, 90,
                                 0, 0, 0,
                                 0.0, 0.0, 0.0,
                                 0, soCollision::CATEGORY_MASK_FIGHTER, soCollision::SITUATION_MASK_ALL,
                                 0, soCollision::PART_MASK_ALL,
                                 soCollisionAttackData::Attribute_Normal, soCollisionAttackData::Sound_Level_Small, soCollisionAttackData::Sound_Attribute_None,
                                 soCollisionAttackData::SetOff_Off, false,
                                 false, false, false, 0,
                                 0, true, true, true,
                                 soCollisionAttackData::Lr_Check_Along, true, true, true, true,
                                 true, soCollisionAttackData::Region_None, soCollision::Shape_Sphere);
    // formula!
    // catapult doesn't include weight, and just like catapult, it doesn't follow the damage formula. We're adding it as it's a deadly hazard.
    // fast fallers would make the gimmick completely useless, so a part of their falling speed is added as knockback to compensate.
    float fallSpeed = soValueAccesser::getConstantFloat(fighter->m_moduleAccesser,ftValueAccesser::Customize_Param_Float_Air_Speed_Y_Stable);
    // getWeightReactionMul/[ftUtil]/(ft_util.o)(soModuleAccesser *param_1)
    float weight = reinterpret_cast<float(*)(soModuleAccesser*)>(0x8089f8f4)(fighter->m_moduleAccesser);
    // to do, update when added
    // getReactionMul/[ftDamageTransactorImpl]/(ft_damage_transactor_impl.o) (soDamageTransactor param_1,soModuleAccesser *param_2,soCollisionAttackData *param_3)
    float reactionMul = reinterpret_cast<float(*)(soDamageTransactor*,soModuleAccesser*,soCollisionAttackData*)>(0x8085cb88)(damageTransactor,fighter->m_moduleAccesser,&collData);
    // getReactionSub/[ftDamageTransactorImpl]/(ft_damage_transactor_impl.o) (soDamageTransactor param_1,soModuleAccesser *param_2,soCollisionAttackData *param_3)
    float reactionSub = reinterpret_cast<float(*)(soDamageTransactor*,soModuleAccesser*,soCollisionAttackData*)>(0x8085cad4)(damageTransactor,fighter->m_moduleAccesser,&collData);
    // reacreation of the knockback formula
    // but reactionSub (metal kb reduction) is lowered extremely as our velocity isn't as high
    speed = speed*weight+fallSpeed*stageData->tornado_launchTerminalVelMult;
    speed = (speed*(damageModule.m_reactionMul2nd*reactionMul))-(reactionSub*0.04);
    OSReport("final speed: %f\n",speed);
    float react = speed/soValueAccesser::getConstantFloat(fighter->m_moduleAccesser,soValueAccesser::Common_Param_Float_Damage_Speed_Mul);
    float frame = react*soValueAccesser::getConstantFloat(fighter->m_moduleAccesser,soValueAccesser::Common_Param_Float_Damage_Frame_Mul);
    damageLog->m_level = soDamage::Level_Fly;
    damageLog->m_height = -1;
    damageLog->m_speed = Vec2f(0,speed);
    damageLog->m_angle = 90.0;
    damageLog->m_lr = 1.0;
    damageLog->m_hitStopFrame = 0;
    damageLog->m_attribute = soCollisionAttackData::Attribute_Normal;
    damageLog->m_damageAdd = 0;
    damageLog->m_attackerTaskId = -1;
    damageLog->m_attackerTeamNo = -1;
    damageLog->m_hitStopDelay = 1.0;
    damageLog->m_reaction = react;
    damageLog->m_frame = frame;
    // normally it would've called onDamageChangeStatusRequest/[ftDamageTransactorImpl]
    // but the request system will perform the changeStatus way after this function here
    // and it disallows us from disabling DI
    fighter->m_moduleAccesser->getStatusModule().changeStatus(Fighter::Status::Damage_Fly_Roll,fighter->m_moduleAccesser);
    fighter->m_moduleAccesser->getWorkManageModule().onFlag(0x22000017);       // set RA-Bit 23 to true to forcefully set that DI has already been performed, so we can't perform it
    soArray<soDamage>* damageList = damageModule.m_damageArray;
    // if we somehow don't have a list, skip
    if (damageList == NULL || damageList->isEmpty() || damageList->isNull()) { return; }
    // replicating initdamage, but forcefully on index 0
    soDamage* damage = &damageList->at(0);
    damage->m_damageAdd = stageData->tornado_launchDamage;      // actual damage value added to %
    damage->m_damageAdd_ = 0.0;
    damage->m_reaction = react;
    *damage->_156 = 1;           // this flag (0x9C) expresses that it needs to be processed, allows the check below to actually occur, normally this is set to 0
    // called normally every frame twice to apply knockback and then send notifyEventOnDamage
    // if true, it will not apply knockback, and instead just send the events
    // we need the events to trigger specific conditions such as regaining air resources on some characters
    damageModule.check(true);
    *damage->_156 = 0;          // we have to set it back to 0 or it applies twice by the upcoming thread
}

void grHyruleTornado::onGimmickEvent(soGimmickEventArgs* eventInfo, int* taskId)
{
    stHyruleData* stageData = (stHyruleData*)m_stageData;
    if (state != MOVING && state != TURNING && state != STOP) { return; }
    int entryID = g_ftManager->getEntryIdFromTaskId(*taskId, NULL);
    Fighter* fighter = dynamic_cast<Fighter*>(gfTask::getTask(*taskId));
    if (fighter == NULL) { return; }
    if (checkTaskExist(*taskId)) { return; }                          // already captured
    soKineticModuleImpl& kineticModule = (soKineticModuleImpl&)fighter->m_moduleAccesser->getKineticModule();
    soPostureModuleImpl& postureModule = (soPostureModuleImpl&)fighter->m_moduleAccesser->getPostureModule();
    soStatusModuleImpl& statusModule = (soStatusModuleImpl&)fighter->m_moduleAccesser->getStatusModule();
    soMotionModuleImpl& motionModule = (soMotionModuleImpl&)fighter->m_moduleAccesser->getMotionModule();
    soWorkManageModuleImpl& workModule = (soWorkManageModuleImpl&)fighter->m_moduleAccesser->getWorkManageModule();
    soCollisionHitModuleImpl& collisionHitModule = (soCollisionHitModuleImpl&)fighter->m_moduleAccesser->getCollisionHitModule();
    soStopModuleImpl& stopModule = (soStopModuleImpl&)fighter->m_moduleAccesser->getStopModule();
    soGroundModuleImpl& groundModule = (soGroundModuleImpl&)fighter->m_moduleAccesser->getGroundModule();
    if (statusModule.m_statusKind == 0x111) { return; }         // they're gimmicking already!
    if (!canCatchStatus(statusModule.m_statusKind)) { return; }         // if target in an unique state that shouldn't interrupted, ignore!
    if (collisionHitModule.getInvincibleFrameGlobal(0) > 0) { return; } // respawn invulnerable, skip!
    if (stopModule.isStop()) { return; }        // in hitstop, don't handle yet
    int idx = appendTask(*taskId);              // try to append it
    if (idx == -1) { return; }                  // if it's full, don't process it!
    Vec3f tempRot = Vec3f(0,0,0);
    postureModule.setRot(&tempRot,0);
    statusModule.changeStatus(0x111,fighter->m_moduleAccesser);
    soMotionChangeParam motionParam;
    motionParam.m_kind = Fighter::Motion::Damage_Fall;
    motionParam.m_frame = 0.0;
    motionParam.m_rate = 1.0;
    motionParam._12 = false;
    motionParam._13 = false;
    motionParam._14 = false;
    motionParam._15 = false;
    motionModule.changeMotion(&motionParam);
    motionModule.setLoopFlag(true);
    workModule.onFlag(Fighter::Instance::Work::Flag_No_Speed_Operation_Chk);
    kineticModule.clearSpeedAll();
    workModule.offFlag(Fighter::Instance::Work::Flag_No_Speed_Operation_Chk);
    kineticModule.changeKinetic(0x11,fighter->m_moduleAccesser);
    groundModule.setCorrect(soGroundShapeImpl::Correct_Air,0);
    groundModule.setPassableCheck(false,0);     // disable interaction with platforms
    captures[idx].timer = stageData->tornado_pickupDuration;
    captures[idx].state = FIGHTER_CAPTURED;
    captures[idx].value = 0.0;
    Vec3f tempVec = getPos();
    sndGenerator.setPos(&tempVec);
    sndGenerator.playSE((SndID)snd_twister_grab,0,0,-1);
}


// checks if the task is a valid fighter task
// returns true if valid
bool grHyruleTornado::checkTask(int taskId)
{
    // not a valid task
    if (taskId == NULL) { return false; }
    // not a valid fighter
    if (dynamic_cast<Fighter*>(gfTask::getTask(taskId)) == NULL) { return false; } 
    return true;
}

// checks if the task exists in the list already
bool grHyruleTornado::checkTaskExist(int taskId)
{
    if (!checkTask(taskId)) { return true; }        // if invalid, let's just assume it's in and cannot be utilized
    for (int i=0;i<MAX_PLAYERS*2;i++) {
        if (captures[i].taskId == taskId) { return true; }
    }
    return false;
}

// adds the task to the first available spot.
// returns the index in the table, otherwise -1.
int grHyruleTornado::appendTask(int taskId)
{
    if (!checkTask(taskId)) { return -1; }             // don't add if invalid
    for (int i=0;i<MAX_PLAYERS*2;i++) {
        if (captures[i].taskId != NULL) { continue; }
        captures[i].taskId = taskId;
        return i;
    }
    return -1;          // out of table!
}

bool grHyruleTornado::canCatchStatus(int statusKind)
{
    switch (statusKind)
    {
    case Fighter::Status::Warpstar:
    case Fighter::Status::Dragoon_Ride:
    case Fighter::Status::Metaknight_Final:
    case Fighter::Status::Heart_Swap:
    case Fighter::Status::Heart_Swap_End:
    case Fighter::Status::Adv_Follow:
    case Fighter::Status::Ike_Final_Damage_Fly:
    case Fighter::Status::Ike_Final_Damage:
    case Fighter::Status::Ike_Final_Damage_Fall:
    case Fighter::Status::Final_Visual_Attack_Other:
    case Fighter::Status::Captain_Final_Start:
    case Fighter::Status::Captain_Final_FuraFura:
    case Fighter::Status::Captain_Final_Clash:
    case Fighter::Status::Captain_Final_End:
    case Fighter::Status::Kirby_Final_Damage_Fly:
    case Fighter::Status::Kirby_Final_Damage_Wait:
        return false;
    default:
        return true;
    }
}

// select a random position based on the bones of the posWork
void grHyruleTornado::selectSpawnPos()
{
    startPos = Vec3f(0,0,0);
    endPos = Vec3f(0,0,0);
    travelDir = 1.0;
    int randomPos = randi(6);       // spawn pos random
    zoneIdx = randomPos;
    int randomOffset = randi(3);    // to spawn either at left, right or center of the selected floor
    if (randomOffset == 0) {
        posProgress = 0;
        travelDir = 1;
    } else if (randomOffset == 1) {
        posProgress = 0.5;
        int randomDir = randi(2);
        if (randomDir == 0) {
            travelDir = 1;
        } else {
            travelDir = -1;
        }
    } else {
        posProgress = 1;
        travelDir = -1;
    }
    char nodeNameE[16];
    char nodeNameN[16];
    sprintf(nodeNameE,"TwisterPos%01dE",randomPos);
    sprintf(nodeNameN,"TwisterPos%01dN",randomPos);
    posWork->getNodePosition(&startPos,0,nodeNameE);
    posWork->getNodePosition(&endPos,0,nodeNameN);
}