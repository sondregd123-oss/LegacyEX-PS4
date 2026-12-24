#ifndef GAME_CLIENT_RENDER_SNEEZEPARTICLE_HPP
#define GAME_CLIENT_RENDER_SNEEZEPARTICLE_HPP

#include "game/client/render/Particle.hpp"
#include "game/client/render/ParticleProvider.hpp"

class Level;

class SneezeParticle : public Particle
{
public:
    SneezeParticle(Level* level, double x, double y, double z);
    virtual void tick();
    virtual uint64_t GetType();

    class Provider : public ParticleProvider
    {
    public:
        virtual Particle* createParticle(ePARTICLE_TYPE type, Level* level, double x, double y, double z, double xa,
                                         double ya, double za, arrayWithLength<int> params);
    };
};

#endif
