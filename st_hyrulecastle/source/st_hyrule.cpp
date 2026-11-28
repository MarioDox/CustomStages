#include "st_hyrule.h"
#include "gr_hyrule_tornado.h"
#include <gr/gr_madein.h>
#include <memory.h>
#include <st/st_class_info.h>

static stClassInfoImpl<Stages::Final, stHyrule> classInfo = stClassInfoImpl<Stages::Final, stHyrule>();

stHyrule* stHyrule::create()
{
    stHyrule* stage = new (Heaps::StageInstance) stHyrule();
    return stage;
}
bool stHyrule::loading()
{
    return true;
}

void stHyrule::createObj()
{
    testStageParamInit(m_fileData, 0xA);
    testStageDataInit(m_fileData, 0x14, 1);
    createGround(0,"","grHyrule");
    grYakumono* twisterPos = createGround(1,"","grHyruleTwisterPos");
    tornado = grHyruleTornado::create(2, "", "grHyruleTwister");
    if (tornado != NULL)
    {
        addGround(tornado);
        tornado->setStageData(m_stageData);
        tornado->setPosWork(twisterPos);
        tornado->startup(m_fileData, 0, gfSceneRoot::Layer_Ground);
    }
    createCollision(m_fileData, 2, NULL);
    initCameraParam();
    nw4r::g3d::ResFile posData(m_fileData->getData(Data_Type_Model, 0x64, 0xfffe));
    if (posData.ptr() == NULL)
    {
        createStagePositions();
    }
    else
    {
        createStagePositions(&posData);
    }
    createWind2ndOnly();
    loadStageAttrParam(m_fileData, 0x1E);
    nw4r::g3d::ResFileData* scnData = static_cast<nw4r::g3d::ResFileData*>(m_fileData->getData(Data_Type_Scene, 0, 0xfffe));
    registScnAnim(scnData, 0);
    initPosPokeTrainer(1, 0);
    createObjPokeTrainer(m_fileData, 0x65, "PokeTrainer00", this->m_pokeTrainerPos, 0x0);
}

void stHyrule::getKirifudaPos(Vec3f* pos, u32 type)
{
    if (type == 1) {            // Ike Final
        type = 2;               // nah, we use Olimar Final's pos instead
    }
    Stage::getKirifudaPos(pos,type);
}

grYakumono* stHyrule::createGround(int mdlIndex, const char* tgtNodeName, const char* taskName)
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

void stHyrule::update(float deltaFrame)
{
}

void stHyrule::notifyEventInfoGo()
{
    tornado->isGo = true;
}


bool stHyrule::isBamperVector()
{
    return true;
}
GXColor stHyrule::getFinalTechniqColor()
{
    return (GXColor){0x14,0x00,0x04,0x96};
}

ST_CLASS_INFO;