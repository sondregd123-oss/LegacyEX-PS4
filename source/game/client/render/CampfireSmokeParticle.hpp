#ifndef GAME_CLIENT_RENDER_CAMPFIRESMOKEPARTICLE_HPP
#define GAME_CLIENT_RENDER_CAMPFIRESMOKEPARTICLE_HPP

#include <boost/shared_ptr.hpp>

#include "game/client/render/Particle.hpp"
#include "game/client/render/ParticleProvider.hpp"

class BufferBuilder;
class Entity;
class Level;
class Textures;

class CampfireSmokeParticle : public Particle
{
public:
    CampfireSmokeParticle(Textures* textures, Level* level, double x, double y, double z, double xa, double ya,
                          double za, bool signal);
    virtual void render(BufferBuilder* buffer, const boost::shared_ptr<Entity>& camera, float partialTicks, float xa,
                        float ya, float za, float xa2, float za2);
    virtual void tick();
    virtual int getParticleTexture();
    virtual uint64_t GetType();

    class Provider : public ParticleProvider
    {
    public:
        virtual Particle* createParticle(ePARTICLE_TYPE type, Level* level, double x, double y, double z, double xa,
                                         double ya, double za, arrayWithLength<int> params);
    };

    class SignalProvider : public ParticleProvider
    {
    public:
        virtual Particle* createParticle(ePARTICLE_TYPE type, Level* level, double x, double y, double z, double xa,
                                         double ya, double za, arrayWithLength<int> params);
    };

private:
    Textures* textures;
    int frame;
};

#endif
