#include "gr_garbagedump_trash.h"
#include "st_garbagedump_data.h"
#include <ec/ec_mgr.h>
#include <gr/gr_madein.h>
#include <mt/mt_prng.h>
#include <nw4r/math/math_types.h>
#include <hkmath/hkMath.h>
using namespace nw4r;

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

void grGarbageDumpTrash::setType(u8 idx)
{
    // temp, will replace with stdt
    type = idx;
    if (type == 0) {                    //bath
        data.power = 10;
        data.reactionEffect = 30;
        data.reactionAdd = 140;
        data.size = 10;
        data.nodeIndex = 0;
        data.offset = Vec3f(0,4,0);
        data.sndLevel = soCollisionAttackData::Sound_Level_Large;
        data.sndAttr = soCollisionAttackData::Sound_Attribute_Kick;
    } else if (type == 1) {             //car
        data.power = 30;
        data.reactionEffect = 60;
        data.reactionAdd = 140;
        data.size = 10;
        data.nodeIndex = 4;
        data.offset = Vec3f(-9,33,0);
        data.sndLevel = soCollisionAttackData::Sound_Level_Large;
        data.sndAttr = soCollisionAttackData::Sound_Attribute_Punch;
    } else if (type == 2) {             //dust box
        data.power = 10;
        data.reactionEffect = 30;
        data.reactionAdd = 120;
        data.size = 15;
        data.nodeIndex = 2;
        data.offset = Vec3f(0,0,0);
        data.sndLevel = soCollisionAttackData::Sound_Level_Medium;
        data.sndAttr = soCollisionAttackData::Sound_Attribute_Kick;
    } else if (type == 3) {             //metal box
        data.power = 5;
        data.reactionEffect = 0;
        data.reactionAdd = 180;
        data.size = 10;
        data.nodeIndex = 2;
        data.offset = Vec3f(0,0,0);
        data.sndLevel = soCollisionAttackData::Sound_Level_Small;
        data.sndAttr = soCollisionAttackData::Sound_Attribute_Kick;
    } else if (type == 4) {             //fridge
        data.power = 10;
        data.reactionEffect = 70;
        data.reactionAdd = 120;
        data.size = 8;
        data.nodeIndex = 3;
        data.offset = Vec3f(-1,20,0);
        data.sndLevel = soCollisionAttackData::Sound_Level_Large;
        data.sndAttr = soCollisionAttackData::Sound_Attribute_Kick;
    } else if (type == 5) {             //telephone box
        data.power = 10;
        data.reactionEffect = 70;
        data.reactionAdd = 140;
        data.size = 6;
        data.nodeIndex = 2;
        data.offset = Vec3f(20,2,0);
        data.sndLevel = soCollisionAttackData::Sound_Level_Medium;
        data.sndAttr = soCollisionAttackData::Sound_Attribute_Punch;
    } else if (type == 6) {             //ambulance
        data.power = 40;
        data.reactionEffect = 20;
        data.reactionAdd = 90;
        data.size = 15;
        data.nodeIndex = 4;
        data.offset = Vec3f(40,0,0);
        data.sndLevel = soCollisionAttackData::Sound_Level_Large;
        data.sndAttr = soCollisionAttackData::Sound_Attribute_Punch;
    }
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
    overwriteAttackData->m_vector = 90;
    overwriteAttackData->m_soundLevel = data.sndLevel;
    overwriteAttackData->m_soundAttribute = data.sndAttr;
    overwriteAttackData->m_size = data.size;
    overwriteAttackData->m_offsetPos = data.offset;
    overwriteAttackData->m_shapeType = soCollision::Shape_Capsule;
    overwriteAttackData->m_hitStopFrame = 1.0;
    overwriteAttackData->m_hitStopDelay = 1.0; //SDI mult
    overwriteAttackData->m_nodeIndex = data.nodeIndex;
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
    overwriteAttackData->m_lrCheck = soCollisionAttackData::Lr_Check_Pos;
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
    grMadein::update(deltaFrame);

    // decreasing our timer
    stateTimer -= deltaFrame;
    if (stateTimer < 0) {
        stateTimer = 0;
    }

    // now we check our the state we're in
    if (state == SPAWNING) {
        if (stateTimer == 0) {
            state = FALLING;
            stateTimer = 50;
            setVisibility(true);
            setupAttack();
            setSleepAttack(false);
        }
    } else if (state == FALLING) {
        Vec3f newPos = getPos();
        newPos.m_y = 200*(stateTimer/50.0);
        setPos(&newPos);
        if (stateTimer == 0) {
            state = END;
            deleteAttackPoint();
            setSleepAttack(true);
            setMotion(1);
            g_ecMgr->killEffect(fallGFX,0,0);
            Vec3f newPos = getPos();
            g_ecMgr->setEffect((EfID)0x530002,&newPos);
        }
    } else {
        Vec3f newPos = getPos();
        newPos.m_y = 0;
        setPos(&newPos);
        if (isEndEntity()) {            // func for animation end
            state = OFF;
            endEntity();
        }
    }
}

void grGarbageDumpTrash::launch()
{
    stGarbageDumpData* stageData = (stGarbageDumpData*)m_stageData;
    startEntity();
    setVisibility(false);
    setSleepAttack(true);
    state = SPAWNING;
    stateTimer = 15.0;
    setMotion(0);
}