#pragma once

#include "Math/Vec2.h"

namespace Engine
{
    class Camera2D
    {
    public:
        // --- Configuration ---
        void SetWindowSize(int pixelWidth, int pixelHeight);
        void SetWorldHeight(float worldHeight);
        void SetWorldPosition(const Vec2 &position);

        // --- Coordinate Conversion ---
        float WorldToOpenGLX(float worldX) const;
        float WorldToOpenGLY(float worldY) const;
        Vec2 WorldToOpenGL(const Vec2 &worldPos) const;
        Vec2 ScreenToWorld(const Vec2 &screenPos) const;
        Vec2 WorldToScreen(const Vec2 &worldPos) const;

        // --- Accessors ---
        float GetWorldWidth() const;
        float GetWorldHeight() const;
        int GetPixelWidth() const;
        int GetPixelHeight() const;
        Vec2 GetWorldPosition() const;

    private:
        // --- Fields ---
        float m_worldHeight{10.0f};
        float m_worldWidth{0.0f};
        int m_pixelWidth{0};
        int m_pixelHeight{0};
        Vec2 m_worldPosition{}; // World point shown at the center of the screen
    };
}
