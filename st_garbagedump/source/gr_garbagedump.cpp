#include "gr_garbagedump.h"
#include <ft/ft_manager.h>
#include <mt/mt_prng.h>

#define maxHp 3200
#define minHp 2400

grGarbageDump* grGarbageDump::create(int mdlIndex, const char* tgtNodeName, const char* taskName)
{
    grGarbageDump* ground = new (Heaps::StageInstance) grGarbageDump(taskName);
    ground->setupMelee();
    ground->setMdlIndex(mdlIndex);
    ground->setTgtNode(tgtNodeName);

    return ground;
}

void grGarbageDump::startup(gfArchive* archive, u32 unk1, gfSceneRoot::LayerType layerType)
{
    grYakumono::startup(archive, unk1, layerType);
    health = minHp+(randf()*(maxHp-minHp));
}

void grGarbageDump::update(float deltaFrame)
{
    if (!isGo) { return; }
    grGimmick::update(deltaFrame);
    for (int i=0;i<MAX_PLAYERS*2;i++) {
        if (!checkTask(impactedTaskIds[i])) {
            impactedTaskIds[i] = NULL;
            continue;
        }
        Fighter* fighter = dynamic_cast<Fighter*>(gfTask::getTask(impactedTaskIds[i]));
        if (fighter == NULL) { continue; }
        float posX = fighter->m_moduleAccesser->getPostureModule().getPos().m_x;
        if ((type == 0 && posX > -84.25) || (type == 1 && posX < 89.11328)) {
            impactedTaskIds[i] = NULL;
        }
    }
    animTimer-= deltaFrame;
    if (animTimer < 0) {
        animTimer = 0;
    }
    damageWindow-=deltaFrame;
    if (damageWindow < 0) {
        damageWindow = 0;
    }
    health-= deltaFrame;
    while (health <= 0) {
        health = minHp+(randf()*(maxHp-minHp));
        if (dropsCount < 3) {
            dropsCount += 1;
        }
    }
    switch (state)
    {
    case IDLE:
        damageCooldown-=deltaFrame;
        if (damageCooldown < 0) {
            damageCooldown = 0;
        }
        if (dropsCount > 0) {
            changeNodeAnim(1,0);
            animTimer = 30.0;
            state = SHAKING;
            damageWindow = 30;
            damageCooldown = 60;
            playEffect();
        }
        break;
    case SHAKING:
        if (animTimer == 0) {
            dropsCount -= 1;
            dropTrash();
            if (dropsCount > 0) {
                state = SHAKING;
                animTimer = 30.0;
            } else {
                state = DROPPING;
                animTimer = 90.0;
                g_ecMgr->killEffect(fallGFX,0,0);
            }
        }
        break;
    case DROPPING:
        if (dropsCount > 0) {
            animTimer = 30.0;
            state = SHAKING;
            playEffect();
        }
        if (animTimer == 0) {
            changeNodeAnim(0,0);
            state = IDLE;
        }
        break;
    default:
        break;
    }
}

void grGarbageDump::playEffect()
{
    Vec3f newPos = Vec3f(0,150,0);
    if (type == 0) {
        newPos.m_x = -88.25+40;
    } else {
        newPos.m_x = 93.11328-40;
    }
    fallGFX = g_ecMgr->setEffect((EfID)0x530001,&newPos);
}

void grGarbageDump::dropTrash()
{
    Vec3f spawnPos = Vec3f(0,200,0);
    if (type == 0) {
        spawnPos.m_x = -88.25+20+(randf()*40);
    } else {
        spawnPos.m_x = 93.11328-20-(randf()*40);
    }
    int loopCount = 0;
    while (loopCount < 7)
    {
        loopCount += 1;
        int rand = randi(7);
        if (trashList[rand] != NULL && trashList[rand]->state == OFF) {
            trashList[rand]->setPos(&spawnPos);
            trashList[rand]->launch();
            break;
        }
        if (loopCount >= 7) {
            break;
        }
    }
}

void grGarbageDump::receiveCollMsg_Wall(grCollStatus* collStatus, grCollisionJoint* collisionJoint, bool isLeft)
{
    if ((damageCooldown > 0 && damageWindow <= 0)) { return; }
    Fighter* fighter = dynamic_cast<Fighter*>(gfTask::getTask(collStatus->m_taskId));
    if (fighter == NULL) { return; }
    if (checkTaskExist(collStatus->m_taskId)) { return; }
    soStatusModuleImpl& statusModule = (soStatusModuleImpl&)fighter->m_moduleAccesser->getStatusModule();
    soPostureModuleImpl& postureModule = (soPostureModuleImpl&)fighter->m_moduleAccesser->getPostureModule();
    soKineticModuleImpl& kineticModule = (soKineticModuleImpl&)fighter->m_moduleAccesser->getKineticModule();
    Vec3f speed = kineticModule.getSumSpeed3f(soKineticEnergy::ATTRIBUTE_MASK_ALL);
    float totalSpeed = (fabsf(speed.m_x) + fabsf(speed.m_y) + fabsf(speed.m_z))*400;
    if (isDamageStatus(statusModule.m_statusKind)) {
        health -= 220+totalSpeed;
        appendTask(collStatus->m_taskId);
        OSReport("damage dealt %f\n",totalSpeed);
    }
}

bool grGarbageDump::isDamageStatus(int statusKind)
{
    switch (statusKind)
    {
    case Fighter::Status::Damage:
    case Fighter::Status::Damage_Air:
    case Fighter::Status::Damage_Fly:
    case Fighter::Status::Damage_Fly_Roll:
    case Fighter::Status::Damage_Fly_Reflect_Lr:
    case Fighter::Status::Damage_Fly_Reflect_U:
    case Fighter::Status::Damage_Fall:
    case Fighter::Status::Ice:
        return true;
    default:
        return false;
    }
}

// checks if the task is a valid fighter task
// returns true if valid
bool grGarbageDump::checkTask(int taskId)
{
    // not a valid task
    if (taskId == NULL) { return false; }
    // not a valid fighter
    if (dynamic_cast<Fighter*>(gfTask::getTask(taskId)) == NULL) { return false; } 
    return true;
}

// checks if the task exists in the list already
bool grGarbageDump::checkTaskExist(int taskId)
{
    for (int i=0;i<MAX_PLAYERS*2;i++) {
        if (impactedTaskIds[i] == taskId) { return true; }
    }
    return false;
}

// adds the task to the first available spot.
// returns the index in the table, otherwise -1.
int grGarbageDump::appendTask(int taskId)
{
    for (int i=0;i<MAX_PLAYERS*2;i++) {
        if (impactedTaskIds[i] != NULL) { continue; }
        impactedTaskIds[i] = taskId;
        return i;
    }
    return -1;          // out of table!
}