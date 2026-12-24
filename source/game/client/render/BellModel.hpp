#ifndef GAME_CLIENT_RENDER_BELLMODEL_HPP
#define GAME_CLIENT_RENDER_BELLMODEL_HPP

#include "game/client/render/Model.hpp"

class ModelPart;

class BellModel : public Model
{
public:
    BellModel();

    ModelPart* mBody;
    ModelPart* mBase;
};

#endif
