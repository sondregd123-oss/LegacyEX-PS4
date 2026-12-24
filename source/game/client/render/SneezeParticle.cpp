#include "game/client/render/SneezeParticle.hpp"

#include "game/core/EntityType.hpp"
#include "game/util/Random.hpp"
#include "game/world/Level.hpp"

SneezeParticle::SneezeParticle(Level* level, double x, double y, double z) : Particle(level, x, y, z, 0.0, 0.0, 0.0)
{
    xd = 0.0;
    yd = 0.0;
    zd = 0.0;
    setColor(0.2f, 0.78f, 0.55f);
    setAlpha(0.35f);
    size = 3.5f;
    lifetime = (int)((8.0f / level->mRandom->nextFloat()) * 0.8f + 0.2f);
    setMiscTex(7);
}

void SneezeParticle::tick()
{
    xo = x;
    yo = y;
    zo = z;
    if (age++ >= lifetime)
    {
        remove();
    }

    setMiscTex(7 - (age << 3) / lifetime);
}

uint64_t SneezeParticle::GetType()
{
    return ParticleKind::SNEEZE;
}

Particle* SneezeParticle::Provider::createParticle(ePARTICLE_TYPE type, Level* level, double x, double y, double z,
                                                   double xa, double ya, double za, arrayWithLength<int> params)
{
    return new SneezeParticle(level, x, y, z);
}
