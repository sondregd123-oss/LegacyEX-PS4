#ifndef GAME_ITEM_FURNACERECIPES_HPP
#define GAME_ITEM_FURNACERECIPES_HPP

#include <boost/unordered_map.hpp>

#include "game/item/ItemInstance.hpp"

class Block;
class Item;

class FurnaceRecipes : public boost::unordered_map<ItemInstance*, ItemInstance*>
{
public:
    enum ECooker
    {
        COOKER_FURNACE = 0,
        COOKER_BLAST_FURNACE = 1,
        COOKER_SMOKER = 2,
        COOKER_CAMPFIRE = 3
    };
    static const int FURNACE_ONLY = 1 << COOKER_FURNACE;
    static const int FURNACE_AND_BLAST_FURNACE = (1 << COOKER_FURNACE) | (1 << COOKER_BLAST_FURNACE);
    static const int FOOD = (1 << COOKER_FURNACE) | (1 << COOKER_SMOKER) | (1 << COOKER_CAMPFIRE);

    FurnaceRecipes();
    bool isSameItem(not_null_ptr<ItemInstance> item, ItemInstance* recipeItem);
    ItemInstance* getResult(not_null_ptr<ItemInstance> item);
    ItemInstance* getResult(not_null_ptr<ItemInstance> item, int cooker);
    static FurnaceRecipes* getInstance();
    float getRecipeValue(not_null_ptr<ItemInstance> item);
    void addFurnaceRecipe(ItemInstance* item, ItemInstance* result, float experience, int cookers = FURNACE_ONLY);
    void addFurnaceRecipe(Item* item, ItemInstance* result, float experience, int cookers = FURNACE_ONLY);
    void addFurnaceRecipe(Block* block, ItemInstance* result, float experience, int cookers = FURNACE_ONLY);
    static void staticCtor();
    boost::unordered_map<ItemInstance*, ItemInstance*> getRecipies();

private:
    boost::unordered_map<ItemInstance*, float> mRecipeExperience;
    boost::unordered_map<ItemInstance*, int> mRecipeCookers;
};

#endif
