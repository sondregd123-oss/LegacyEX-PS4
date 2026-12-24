#ifndef GAME_WORLD_GENERATION_VILLAGERTRADES_HPP
#define GAME_WORLD_GENERATION_VILLAGERTRADES_HPP

class MerchantRecipeList;
class Random;
class Villager;

class VillagerTrades
{
public:
    static void addOffers(Villager* villager, int profession, MerchantRecipeList* list, Random* random);
};

#endif
