#include "game/core/BehaviorRegistry.hpp"

#include <set>

BehaviorRegistry::BehaviorRegistry(DispenseItemBehavior* defaultBehavior)
    : boost::unordered_map<Item*, DispenseItemBehavior*>(11),
      mDefaultBehavior(defaultBehavior)
{
}

BehaviorRegistry::~BehaviorRegistry()
{
    std::set<DispenseItemBehavior*> behaviors;
    for (iterator it = begin(); it != end(); ++it)
    {
        behaviors.insert(it->second);
    }
    behaviors.erase(mDefaultBehavior);
    for (std::set<DispenseItemBehavior*>::iterator it = behaviors.begin(); it != behaviors.end(); ++it)
    {
        delete *it;
    }

    delete mDefaultBehavior;
}

void BehaviorRegistry::add(Item* item, DispenseItemBehavior* behavior)
{
    insert(value_type(item, behavior));
}

DispenseItemBehavior* BehaviorRegistry::get(Item* item)
{
    iterator it = find(item);
    if (it == end())
    {
        return mDefaultBehavior;
    }

    return it->second;
}
