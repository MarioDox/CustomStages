#include "st_garbagedump.h"
#include "gr_garbagedump.h"
#include "gr_garbagedump_trash.h"
#include "st_garbagedump_data.h"
#include <memory.h>
#include <st/st_class_info.h>

static stClassInfoImpl<Stages::Final, stGarbageDump> classInfo = stClassInfoImpl<Stages::Final, stGarbageDump>();

stGarbageDump* stGarbageDump::create()
{
    stGarbageDump* stage = new (Heaps::StageInstance) stGarbageDump();
    return stage;
}
bool stGarbageDump::loading()
{
    return true;
}

void stGarbageDump::createObj()
{
    testStageParamInit(m_fileData, 0xA);
    testStageDataInit(m_fileData, 0x14, 1);

    stGarbageDumpData* stageData = (stGarbageDumpData*)m_stageData;
    createGround(0,"","grGarbageDumpBG");
    tower[0] = createTower(1,"","grGarbageDumpTowerL",0);
    tower[1] = createTower(2,"","grGarbageDumpTowerR",1);
    for (int i=0;i<7;i++) {
        grGarbageDumpTrash* trash = grGarbageDumpTrash::create(3+i, "", "grGarbageDumpTrash");
        addGround(trash);
        trash->setStageData(m_stageData);
        trash->setType(i,-1);
        trash->startup(m_fileData, 0, gfSceneRoot::Layer_Ground);
        tower[0]->trashList[i] = trash;
    }
    for (int i=0;i<7;i++) {
        grGarbageDumpTrash* trash = grGarbageDumpTrash::create(3+i, "", "grGarbageDumpTrash");
        addGround(trash);
        trash->setStageData(m_stageData);
        trash->setType(i,1.0);
        trash->startup(m_fileData, 0, gfSceneRoot::Layer_Ground);
        tower[1]->trashList[i] = trash;
    }

    createCollision(m_fileData, 2, NULL);
    initCameraParam();
    nw4r::g3d::ResFile posData(m_fileData->getData(Data_Type_Model, 0x64, 0xfffe));
    if (posData.ptr() == NULL)
    {
        // if no stgPos model in pac, use defaults
        createStagePositions();
    }
    else
    {
        createStagePositions(&posData);
    }
    ambientSFX = playSeBasic((SndID)snd_ambient,0.0);
    createWind2ndOnly();
    loadStageAttrParam(m_fileData, 0x1E);
    nw4r::g3d::ResFileData* scnData = static_cast<nw4r::g3d::ResFileData*>(m_fileData->getData(Data_Type_Scene, 0, 0xfffe));
    registScnAnim(scnData, 0);
    initPosPokeTrainer(1, 0);
    createObjPokeTrainer(m_fileData, 0x65, "PokeTrainer00", this->m_pokeTrainerPos, 0x0);
}

grYakumono* stGarbageDump::createGround(int mdlIndex, const char* tgtNodeName, const char* taskName)
{
    grYakumono* ground = new (Heaps::StageInstance) grYakumono(taskName);
    ground->setupMelee();
    ground->setMdlIndex(mdlIndex);
    ground->setTgtNode(tgtNodeName);
    if (ground != NULL) {
        addGround(ground);
        ground->startup(m_fileData, 0, gfSceneRoot::Layer_Ground);
    }
    return ground;
}
grGarbageDump* stGarbageDump::createTower(int mdlIndex, const char* tgtNodeName, const char* taskName, int typeSet)
{
    grGarbageDump* ground = grGarbageDump::create(mdlIndex,tgtNodeName,taskName);
    if (ground != NULL) {
        addGround(ground);
        ground->setStageData(m_stageData);
        ground->setType(typeSet);
        ground->startup(m_fileData, 0, gfSceneRoot::Layer_Ground);
    }
    return ground;
}

void stGarbageDump::notifyEventInfoGo()
{
    tower[0]->isGo = true;
    tower[1]->isGo = true;
}

bool stGarbageDump::isBamperVector()
{
    return true;
}
GXColor stGarbageDump::getFinalTechniqColor()
{
    return (GXColor){0x14,0x00,0x04,0x96};
}

ST_CLASS_INFO;