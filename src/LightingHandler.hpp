#pragma once

#include "raylib.h"

#include <vector>

struct ShadowEdge;

/// Owns the textures and rendering passes for world-space lighting.
class LightingHandler
{
public:
    LightingHandler() = default;
    LightingHandler(const LightingHandler &) = delete;
    LightingHandler &operator=(const LightingHandler &) = delete;

    /// Allocate light textures after the graphics context is ready.
    bool Initialize();

    /// Release light textures before closing the graphics context.
    void Shutdown();

    /// Rebuild the viewport-sized mask with the same camera as the room.
    void UpdateMask(Camera2D camera, Vector2 center, bool localLightEnabled,
                    float flashIntensity, bool flashOnly,
                    const std::vector<ShadowEdge> &shadowEdges,
                    const std::vector<Rectangle> &walls) const;

    /// Composite the mask in screen space. Additive mode lights an already visible room.
    void CompositeMask(bool additive) const;

private:
    void DrawRadialLight(Vector2 center, float radius, float strength) const;
    static void DrawBoundaryShadow(const ShadowEdge &boundary, Vector2 center, float radius, Color ambient);

    RenderTexture2D mask{};
    Texture2D gradient{};
};
