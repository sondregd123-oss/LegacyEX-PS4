#include "game/client/render/BellModel.hpp"

#include "game/client/render/ModelPart.hpp"

BellModel::BellModel()
{
    mBody = (new ModelPart(this, 0, 0))->setTexSize(32, 32);
    mBody->addBox(-3.0f, -6.0f, -3.0f, 6, 7, 6);
    mBody->setPos(-8.0f, -12.0f, -8.0f);

    mBase = (new ModelPart(this, 0, 13))->setTexSize(32, 32);
    mBase->addBox(4.0f, 4.0f, 4.0f, 8, 2, 8);
    mBase->setPos(-8.0f, -12.0f, -8.0f);
    mBody->addChild(mBase);

    mBody->compile(0.0625f);
}
