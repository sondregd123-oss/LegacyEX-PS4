#include "game/client/render/CampfireSmokeParticle.hpp"
#include "game/core/EntityType.hpp"

#include "game/client/render/Textures.hpp"
#include "game/core/BufferBuilder.hpp"
#include "game/core/GlStateManager.hpp"
#include "game/core/Lighting.hpp"
#include "game/core/Minecraft.hpp"
#include "game/util/Random.hpp"
#include "game/util/ResourceLocation.hpp"
#include "game/world/Level.hpp"

static ResourceLocation CAMPFIRE_SMOKE_LOCATION(std::wstring(L"textures/blocks/campfire_smoke"));

CampfireSmokeParticle::CampfireSmokeParticle(Textures* textures, Level* level, double x, double y, double z,
                                             double xa, double ya, double za, bool signal)
    : Particle(level, x, y, z, 0.0, 0.0, 0.0),
      textures(textures)
{
    rCol = 1.0f;
    gCol = 1.0f;
    bCol = 1.0f;
    scale(3.0f);
    setSize(0.25f, 0.25f);
    lifetime = level->mRandom->nextInt(50) + (signal ? 280 : 80);
    gravity = 3.0e-6f;
    xd = xa;
    yd = ya + level->mRandom->nextFloat() / 500.0f;
    zd = za;
    frame = level->mRandom->nextInt(11);
    hasPhysics = false;
}

void CampfireSmokeParticle::tick()
{
    xo = x;
    yo = y;
    zo = z;
    Random* random = level->mRandom;
    double drift = random->nextFloat() / 5000.0;
    xd += drift * (random->nextBoolean() ? 1.0 : -1.0);
    drift = random->nextFloat() / 5000.0;
    zd += drift * (random->nextBoolean() ? 1.0 : -1.0);
    yd -= gravity;
    move(xd, yd, zd);
    if (y == yo)
        age++;
    if (age++ >= lifetime || alpha <= 0.0f)
        remove();
}

void CampfireSmokeParticle::render(BufferBuilder* buffer, const boost::shared_ptr<Entity>&, float partialTicks,
                                   float xa, float ya, float za, float xa2, float za2)
{
    if (frame > 11)
        return;
    textures->bindTexture(&CAMPFIRE_SMOKE_LOCATION);

    float u0 = (float)frame;
    float u1 = (float)frame + 0.999f;
    float v0 = (float)frame / 12.0f;
    float v1 = v0 + 0.08325f;
    float r = size * 0.1f;
    float px = (float)((x - xo) * partialTicks + xo - Particle::xOff);
    float py = (float)((y - yo) * partialTicks + yo - Particle::yOff);
    float pz = (float)((z - zo) * partialTicks + zo - Particle::zOff);

    GlStateManager::color4f(1.0f, 1.0f, 1.0f, 1.0f);
    GlStateManager::disableLighting();
    Lighting::turnOff();
    buffer->begin(3);
    buffer->color(rCol, gCol, bCol, alpha);
    buffer->tex2(getLightColor(partialTicks));
    buffer->normal(0.0f, 1.0f, 0.0f);
    buffer->vertexUV(px - xa * r - xa2 * r, py - ya * r, pz - za * r - za2 * r, u1, v1);
    buffer->vertexUV(px - xa * r + xa2 * r, py + ya * r, pz - za * r + za2 * r, u1, v0);
    buffer->vertexUV(px + xa * r + xa2 * r, py + ya * r, pz + za * r + za2 * r, u0, v0);
    buffer->vertexUV(px + xa * r - xa2 * r, py - ya * r, pz + za * r - za2 * r, u0, v1);
    buffer->end();
    GlStateManager::enableLighting();
}

int CampfireSmokeParticle::getParticleTexture()
{
    return 3;
}

uint64_t CampfireSmokeParticle::GetType()
{
    return ParticleKind::CAMPFIRE_SMOKE;
}

Particle* CampfireSmokeParticle::Provider::createParticle(ePARTICLE_TYPE, Level* level, double x, double y, double z,
                                                          double xa, double ya, double za, arrayWithLength<int>)
{
    return new CampfireSmokeParticle(Minecraft::GetInstance()->mTextures, level, x, y, z, xa, ya, za, false);
}

Particle* CampfireSmokeParticle::SignalProvider::createParticle(ePARTICLE_TYPE, Level* level, double x, double y,
                                                                double z, double xa, double ya, double za,
                                                                arrayWithLength<int>)
{
    return new CampfireSmokeParticle(Minecraft::GetInstance()->mTextures, level, x, y, z, xa, ya, za, true);
}
