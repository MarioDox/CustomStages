#include "gr_garbagedump_trash.h"
#include "st_garbagedump_data.h"
#include <ec/ec_mgr.h>
#include <gr/gr_madein.h>
#include <mt/mt_prng.h>
#include <ai/ai_mgr.h>
#include <cm/cm_quake.h>

grGarbageDumpTrash* grGarbageDumpTrash::create(int mdlIndex, const char* tgtNodeName, const char* taskName)
{
    grGarbageDumpTrash* ground = new (Heaps::StageInstance) grGarbageDumpTrash(taskName);
    ground->setupMelee();
    ground->setMdlIndex(mdlIndex);
    ground->setTgtNode(tgtNodeName);
    ground->makeCalcuCallback(1, Heaps::StageInstance);
    ground->setCalcuCallbackRoot(7);

    return ground;
}

void grGarbageDumpTrash::startup(gfArchive* archive, u32 unk1, gfSceneRoot::LayerType layerType)
{
    grMadein::startup(archive, unk1, layerType);
    setupAttack();
    initializeEntity();
    startEntity();
    endEntity();
}

void grGarbageDumpTrash::setType(u8 idx, float side)
{
    stGarbageDumpData* stageData = (stGarbageDumpData*)m_stageData;
    type = idx;
    spawnSide = side;
    data = stageData->trashEntries[idx];
}

void grGarbageDumpTrash::setupAttack()
{
    stGarbageDumpData* stageData = (stGarbageDumpData*)m_stageData;

    Vec3f offsetPos = Vec3f(0,0,0);
    setAttack(1.0,&offsetPos);
    m_attackInfo->m_preset = Attack_Overwrite;
    soCollisionAttackData* overwriteAttackData = getOverwriteAttackData();
    createAttackPointNormal(overwriteAttackData);
    overwriteAttackData->m_power = data.power;
    overwriteAttackData->m_reactionEffect = data.reactionEffect;
    overwriteAttackData->m_reactionFix = 0;
    overwriteAttackData->m_reactionAdd = data.reactionAdd;
    overwriteAttackData->m_vector = stageData->trashHitboxAngle;
    overwriteAttackData->m_soundLevel = (soCollisionAttackData::SoundLevel)data.sndLevel;
    overwriteAttackData->m_soundAttribute = (soCollisionAttackData::SoundAttribute)data.sndAttr;
    overwriteAttackData->m_size = data.size;
    overwriteAttackData->m_offsetPos = Vec3f(data.offsetX,data.offsetY,data.offsetZ);
    overwriteAttackData->m_shapeType = soCollision::Shape_Capsule;
    overwriteAttackData->m_hitStopFrame = 1.0;
    overwriteAttackData->m_hitStopDelay = 1.0; //SDI mult
    overwriteAttackData->m_nodeIndex = getNodeIndex(0,"hit0N");;
    overwriteAttackData->m_targetCategory = soCollision::CATEGORY_MASK_ALL;

    overwriteAttackData->m_targetSituationODD = true;
    overwriteAttackData->m_targetSituationAir = true;
    overwriteAttackData->m_targetSituationGround = true;

    overwriteAttackData->m_targetLr = false;
    overwriteAttackData->m_targetPart = soCollision::PART_MASK_ALL;
    overwriteAttackData->m_attribute = soCollisionAttackData::Attribute_Normal;

    overwriteAttackData->m_setOffKind = soCollisionAttackData::SetOff_Off;

    overwriteAttackData->m_noScale = false;
    overwriteAttackData->m_isShieldable = false;
    overwriteAttackData->m_isReflectable = false;
    overwriteAttackData->m_isAbsorbable = false;
    overwriteAttackData->m_region = soCollisionAttackData::Region_None;

    overwriteAttackData->m_serialHitFrame = 0;
    overwriteAttackData->m_isDirect = false;
    overwriteAttackData->m_isInvalidInvincible = false;
    overwriteAttackData->m_isInvalidXlu = false;
    if (spawnSide == 1.0) {
        overwriteAttackData->m_lrCheck = soCollisionAttackData::Lr_Check_F;
    } else {
        overwriteAttackData->m_lrCheck = soCollisionAttackData::Lr_Check_B;
    }
    overwriteAttackData->m_isCatch = false;
    overwriteAttackData->m_noTeam = true;
    overwriteAttackData->m_noHitStop = false;
    overwriteAttackData->m_noEffect = false;
    overwriteAttackData->m_noTransaction = false;
    overwriteAttackData->m_subShield = 0;
    overwriteAttackData->m_slipChance = 0.0;
}

void grGarbageDumpTrash::update(float deltaFrame)
{
    stGarbageDumpData* stageData = (stGarbageDumpData*)m_stageData;
    grMadein::update(deltaFrame);
    stateTimer -= deltaFrame;
    if (stateTimer < 0) {
        stateTimer = 0;
    }
    Vec3f newPos = getPos();
    Vec2f aiAreaMin = Vec2f(getPos().m_x-40,0);
    Vec2f aiAreaMax = Vec2f(getPos().m_x+40,1800);
    switch (state)
    {
    case SPAWNING:
        if (stateTimer == 0) {
            state = FALLING;
            stateTimer = stageData->trashDropDuration;
            setVisibility(true);
            setupAttack();
            setSleepAttack(false);
            dangerZone = g_aiMgr->setDangerZone(&aiAreaMin,&aiAreaMax,dangerZone,0,0);
        }
        break;    
    case FALLING:
        newPos.m_y = stageData->dropSpawnY*(stateTimer/stageData->trashDropDuration);
        setPos(&newPos);
        if (stateTimer == 0) {
            state = END;
            setMotion(1);
            g_ecMgr->killEffect(fallGFX,0,0);
            Vec3f newRot = Vec3f(0,0,0);
            Vec3f newScale = Vec3f(1,1,1)*data.GFXScaleMult;
            g_ecMgr->setEffect((EfID)0x480002,&newPos,&newRot,&newScale);
            soundGenerator.setPos(&newPos);
            soundGenerator.playSE((SndID)data.impactSnd,0,0,0);
            Vec3f quakeOffset = Vec3f(0,1,0);
            cmReqQuake(cmQuake::Amplitude_Large,&quakeOffset);
            dangerZone = g_aiMgr->setDangerZone(&aiAreaMin,&aiAreaMax,dangerZone,0,0);
        }
        break;
    case END:
        newPos.m_y = 0;
        setPos(&newPos);
        if (dangerZone != -1) {
            g_aiMgr->delDangerZone(dangerZone);
            dangerZone = -1;
        }
        if (hitboxTimer == 0) {
            deleteAttackPoint();
            setSleepAttack(true);
        }
        hitboxTimer-=deltaFrame;
        if (hitboxTimer < 0.0) {
            hitboxTimer = 0.0;
        }
        if (isEndEntity()) {            // func for animation end
            state = OFF;
            newPos.m_y = 1800;
            setPos(&newPos);
            endEntity();
        }
        break;
    default:
        break;
    }
}

void grGarbageDumpTrash::launch()
{
    stGarbageDumpData* stageData = (stGarbageDumpData*)m_stageData;
    startEntity();
    setVisibility(false);
    state = SPAWNING;
    stateTimer = stageData->trashSpawnDuration;
    hitboxTimer = 4;
    setMotion(0);
    playEffect();
}

void grGarbageDumpTrash::playEffect()
{
    Vec3f newPos = Vec3f(0,0,0);
    newPos.m_x = getPos().m_x;
    Vec3f newRot = Vec3f(0,0,0);
    Vec3f newScale = Vec3f(1,1,1)*data.GFXScaleMult;
    fallGFX = g_ecMgr->setEffect((EfID)0x480001,&newPos,&newRot,&newScale);
}