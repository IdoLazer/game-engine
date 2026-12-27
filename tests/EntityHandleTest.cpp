#include <gtest/gtest.h>
#include <vector>
#include "Core/Scene.h"
#include "Entity/EntityHandle.h"

using namespace Engine;

namespace
{
    class ISwitchable
    {
    public:
        virtual ~ISwitchable() = default;
        virtual void Toggle() = 0;
    };

    class Rock : public Entity
    {
    };

    class Lever : public Entity, public ISwitchable
    {
    public:
        void Toggle() override {}
    };
}

// --- Live and destroyed entities ---

TEST(EntityHandleTest, ReachesALiveEntity)
{
    Scene scene;
    Rock *rock = scene.Instantiate<Rock>();

    EntityHandle<Rock> handle(rock);

    EXPECT_EQ(handle.Get(), rock);
    EXPECT_TRUE(handle);
}

TEST(EntityHandleTest, EmptyAsSoonAsTheSceneDestroysTheEntity)
{
    Scene scene;
    Rock *rock = scene.Instantiate<Rock>();
    scene.Update(0.0f);
    EntityHandle<Rock> handle(rock);

    scene.Destroy(rock); // marks the rock for deletion; it's still in memory here

    EXPECT_EQ(handle.Get(), nullptr);
    EXPECT_FALSE(handle);
}

TEST(EntityHandleTest, EmptyOnceTheSceneClears)
{
    Scene scene;
    EntityHandle<Rock> running(scene.Instantiate<Rock>());
    scene.Update(0.0f);
    EntityHandle<Rock> pending(scene.Instantiate<Rock>());

    scene.Clear();

    EXPECT_FALSE(running);
    EXPECT_FALSE(pending);
}

TEST(EntityHandleTest, HandleMadeFromADestroyedEntityIsEmpty)
{
    Scene scene;
    Rock *rock = scene.Instantiate<Rock>();
    scene.Update(0.0f);
    scene.Destroy(rock); // marks the rock for deletion; it's still in memory here

    EntityHandle<Rock> handle(rock);

    EXPECT_EQ(handle.Get(), nullptr);
}

// --- Equality ---

TEST(EntityHandleTest, CopiesStayEqualOnceTheEntityIsGone)
{
    Scene scene;
    Rock *rock = scene.Instantiate<Rock>();
    EntityHandle<Rock> handle(rock);
    EntityHandle<Rock> copy = handle;
    EXPECT_EQ(copy, handle);

    scene.Destroy(rock);
    scene.Update(0.0f);

    EXPECT_EQ(copy, handle);
}

TEST(EntityHandleTest, NewEntityNeverEqualsAnOldHandle)
{
    // Enough rocks that some new ones are likely to land at an old one's address.
    constexpr int rockCount = 64;
    Scene scene;

    std::vector<EntityHandle<Rock>> oldHandles;
    for (int i = 0; i < rockCount; ++i)
    {
        Rock *oldRock = scene.Instantiate<Rock>();
        oldHandles.emplace_back(oldRock);
        scene.Destroy(oldRock);
    }
    scene.Update(0.0f); // frees the old rocks

    for (int i = 0; i < rockCount; ++i)
    {
        Rock *newRock = scene.Instantiate<Rock>();
        EntityHandle<Rock> newHandle(newRock);
        EXPECT_EQ(newHandle.Get(), newRock);

        for (const EntityHandle<Rock> &oldHandle : oldHandles)
            EXPECT_NE(newHandle, oldHandle);
    }

    for (const EntityHandle<Rock> &oldHandle : oldHandles)
        EXPECT_EQ(oldHandle.Get(), nullptr);
}

// --- Interfaces ---

TEST(EntityHandleTest, InterfaceHandleReachesAnEntityThatImplementsIt)
{
    Scene scene;
    Lever *lever = scene.Instantiate<Lever>();

    EntityHandle<ISwitchable> handle(lever);

    EXPECT_EQ(handle.Get(), lever);
}

TEST(EntityHandleTest, InterfaceHandleIsEmptyForAnEntityThatDoesNotImplementIt)
{
    Scene scene;
    Rock *rock = scene.Instantiate<Rock>();

    EntityHandle<ISwitchable> handle(rock);

    EXPECT_EQ(handle.Get(), nullptr);
}
