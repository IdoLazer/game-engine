#include <gtest/gtest.h>
#include "Rendering/Camera2D.h"

using namespace Engine;

class Camera2DTest : public ::testing::Test
{
protected:
    void SetUp() override
    {
        // The width follows the window's aspect ratio:
        // 10 * 1200 / 800 = 15, so the view spans 15 by 10 units.
        camera.SetWorldHeight(10.0f);
        camera.SetWindowSize(1200, 800);
    }

    Camera2D camera;
};

// --- Default position ---

TEST_F(Camera2DTest, DefaultPositionPutsTheWorldOriginAtTheCenter)
{
    Vec2 openGL = camera.WorldToOpenGL(Vec2::Zero);
    EXPECT_FLOAT_EQ(openGL.x, 0.0f);
    EXPECT_FLOAT_EQ(openGL.y, 0.0f);

    Vec2 screen = camera.WorldToScreen(Vec2::Zero);
    EXPECT_FLOAT_EQ(screen.x, 600.0f);
    EXPECT_FLOAT_EQ(screen.y, 400.0f);
}

TEST_F(Camera2DTest, ViewCornerMapsToOpenGLCorner)
{
    // Half the view is 7.5 wide and 5 tall.
    Vec2 openGL = camera.WorldToOpenGL(Vec2(7.5f, 5.0f));
    EXPECT_FLOAT_EQ(openGL.x, 1.0f);
    EXPECT_FLOAT_EQ(openGL.y, 1.0f);
}

// --- SetWorldPosition ---

TEST_F(Camera2DTest, PositionBecomesTheCenterOfTheView)
{
    Vec2 worldPosition(3.0f, -2.0f);
    camera.SetWorldPosition(worldPosition);

    EXPECT_EQ(camera.GetWorldPosition(), worldPosition);

    Vec2 openGL = camera.WorldToOpenGL(worldPosition);
    EXPECT_FLOAT_EQ(openGL.x, 0.0f);
    EXPECT_FLOAT_EQ(openGL.y, 0.0f);

    Vec2 screen = camera.WorldToScreen(worldPosition);
    EXPECT_FLOAT_EQ(screen.x, 600.0f);
    EXPECT_FLOAT_EQ(screen.y, 400.0f);
}

TEST_F(Camera2DTest, ScreenToWorldIsRelativeToThePosition)
{
    Vec2 worldPosition(3.0f, -2.0f);
    camera.SetWorldPosition(worldPosition);

    Vec2 center = camera.ScreenToWorld(Vec2(600.0f, 400.0f));
    EXPECT_FLOAT_EQ(center.x, worldPosition.x);
    EXPECT_FLOAT_EQ(center.y, worldPosition.y);

    // Screen y grows downward, so the top-left pixel is above the center in world space.
    Vec2 topLeft = camera.ScreenToWorld(Vec2(0.0f, 0.0f));
    EXPECT_FLOAT_EQ(topLeft.x, worldPosition.x - 7.5f);
    EXPECT_FLOAT_EQ(topLeft.y, worldPosition.y + 5.0f);
}

// --- Round trip ---

TEST_F(Camera2DTest, WorldToScreenThenScreenToWorldReturnsTheOriginalPoint)
{
    camera.SetWorldPosition(Vec2(3.0f, -2.0f));

    Vec2 original(1.25f, 2.5f);
    Vec2 roundTrip = camera.ScreenToWorld(camera.WorldToScreen(original));
    EXPECT_NEAR(roundTrip.x, original.x, 1e-4f);
    EXPECT_NEAR(roundTrip.y, original.y, 1e-4f);
}

// --- SetWorldHeight ---

TEST_F(Camera2DTest, WidthFollowsTheAspectRatioAfterTheHeightChanges)
{
    camera.SetWorldHeight(20.0f);

    // 20 * 1200 / 800 = 30
    EXPECT_FLOAT_EQ(camera.GetWorldHeight(), 20.0f);
    EXPECT_FLOAT_EQ(camera.GetWorldWidth(), 30.0f);
}

TEST_F(Camera2DTest, ConversionsUseTheNewHeight)
{
    camera.SetWorldHeight(20.0f);

    // Half the view is now 15 wide and 10 tall.
    Vec2 openGL = camera.WorldToOpenGL(Vec2(15.0f, 10.0f));
    EXPECT_FLOAT_EQ(openGL.x, 1.0f);
    EXPECT_FLOAT_EQ(openGL.y, 1.0f);

    Vec2 topLeft = camera.ScreenToWorld(Vec2(0.0f, 0.0f));
    EXPECT_FLOAT_EQ(topLeft.x, -15.0f);
    EXPECT_FLOAT_EQ(topLeft.y, 10.0f);

    Vec2 screen = camera.WorldToScreen(Vec2(15.0f, -10.0f));
    EXPECT_FLOAT_EQ(screen.x, 1200.0f);
    EXPECT_FLOAT_EQ(screen.y, 800.0f);
}

TEST(Camera2DWithoutWindowSizeTest, HeightTakesEffectOnceTheWindowSizeIsSet)
{
    Camera2D camera;
    camera.SetWorldHeight(20.0f);

    camera.SetWindowSize(1200, 800);

    EXPECT_FLOAT_EQ(camera.GetWorldHeight(), 20.0f);
    EXPECT_FLOAT_EQ(camera.GetWorldWidth(), 30.0f);
}
