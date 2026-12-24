#ifndef GAME_ENTITY_MOB_ENTITYCATSPLITFIX_HPP
#define GAME_ENTITY_MOB_ENTITYCATSPLITFIX_HPP

#include "game/data/CompoundTag.hpp"
#include "game/data/DataFix.hpp"

class EntityCatSplitFix : public DataFix
{
public:
    virtual ~EntityCatSplitFix();
    virtual int getVersion();
    virtual CompoundTag* fix(CompoundTag* tag);
};

#endif
