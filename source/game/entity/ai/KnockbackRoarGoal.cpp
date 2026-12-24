#include "game/entity/ai/KnockbackRoarGoal.hpp"

#include <typeinfo>

#include "game/client/audio/SoundEvents.hpp"
#include "game/core/DamageSource.hpp"
#include "game/core/EntityType.hpp"
#include "game/entity/mob/EntityDamageSource.hpp"
#include "game/entity/mob/LivingEntity.hpp"
#include "game/entity/mob/Mob.hpp"
#include "game/network/ClientboundSetEntityMotionPacket.hpp"
#include "game/network/ServerGamePacketListenerImpl.hpp"
#include "game/server/ServerPlayer.hpp"
#include "game/util/AABB.hpp"
#include "game/world/block/BlockPos.hpp"
#include "game/world/Level.hpp"
#include "game/world/LevelEvent.hpp"

KnockbackRoarGoal::KnockbackRoarGoal(Mob* mob, float cooldownSeconds, int duration, int attackTime, int damage,
                                     int strength, int range, const std::vector<unsigned long long>& knockbackFilter,
                                     const std::vector<unsigned long long>& damageFilter,
                                     const std::wstring& roarEndEvent)
    : mDuration(duration),
      mAttackTime(attackTime),
      mDamage(damage),
      mStrength(strength),
      mRange(range),
      mKnockbackFilter(knockbackFilter),
      mDamageFilter(damageFilter),
      mRoarEndEvent(roarEndEvent),
      mCooldown(static_cast<int>(cooldownSeconds * 20.0f)),
      mCooldownTicks(static_cast<int>(cooldownSeconds * 20.0f)),
      mMob(mob),
      mTicks(0)
{
    setRequiredControlFlags(3);
}

bool KnockbackRoarGoal::canUse()
{
    return mCooldownTicks++ > mCooldown;
}

bool KnockbackRoarGoal::canContinueToUse()
{
    return mTicks < mDuration;
}

void KnockbackRoarGoal::start()
{
    mMob->setSharedFlag(Entity::FLAG_ROARING, true);
    mMob->playSound(SoundEvents::RAVAGER_ROAR, 1.0f, 1.0f);
    mTicks = 0;
    mCooldownTicks = 0;
}

void KnockbackRoarGoal::stop()
{
    mMob->setSharedFlag(Entity::FLAG_ROARING, false);
    mMob->fireEvent(mRoarEndEvent);
}

void KnockbackRoarGoal::tick()
{
    if (++mTicks != mAttackTime)
        return;

    boost::shared_ptr<LivingEntity> self = boost::static_pointer_cast<LivingEntity>(mMob->shared_from_this());
    DamageSource* source = DamageSource::CreateMobAttack(self);
    std::vector<boost::shared_ptr<Entity> >* entities =
        mMob->mLevel->getEntitiesOfClass(typeid(LivingEntity), mMob->mBoundingBox->grow(static_cast<double>(mRange)));
    for (std::vector<boost::shared_ptr<Entity> >::iterator it = entities->begin(); it != entities->end(); ++it)
    {
        boost::shared_ptr<Entity> entity = *it;
        if (entity == NULL || entity.get() == mMob)
            continue;
        boost::shared_ptr<LivingEntity> living = boost::static_pointer_cast<LivingEntity>(entity);
        if (!isFiltered(entity, mKnockbackFilter))
        {
            living->knockback(self, static_cast<float>(mStrength), mMob->mX - living->mX, mMob->mZ - living->mZ);
            if (living->GetType() == EntityType::SERVER_PLAYER)
            {
                boost::static_pointer_cast<ServerPlayer>(living)->mConnection->send(
                    boost::shared_ptr<Packet>(new ClientboundSetEntityMotionPacket(entity)));
            }
        }
        if (!isFiltered(entity, mDamageFilter))
            living->hurt(source, static_cast<float>(mDamage));
    }
    delete entities;
    delete source;

    mMob->mLevel->levelEvent(LevelEvent::PARTICLES_KNOCKBACK_ROAR, BlockPos(mMob->mBoundingBox->getCenter()), 0);
}

bool KnockbackRoarGoal::isFiltered(boost::shared_ptr<Entity> entity, const std::vector<unsigned long long>& filter)
{
    for (std::vector<unsigned long long>::const_iterator it = filter.begin(); it != filter.end(); ++it)
    {
        if (eTYPE_DERIVED_FROM(*it, entity->GetType()))
            return true;
    }
    return false;
}
