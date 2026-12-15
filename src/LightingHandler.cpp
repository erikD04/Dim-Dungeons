#include "LightingHandler.hpp"

#include "Configuration.hpp"
#include "LevelHandler.hpp"
#include "raymath.h"
#include "rlgl.h"

#include <algorithm>
#include <cmath>

namespace
{
    Color LightBrightness(float brightness)
    {
        const auto channel = static_cast<unsigned char>(
            std::round(std::clamp(brightness, 0.0f, 1.0f) * 255.0f));
        return {channel, channel, channel, 255};
    }
}

bool LightingHandler::Initialize()
{
    mask = LoadRenderTexture(Configuration::ScreenWidth, Configuration::ScreenHeight);
    if (!IsRenderTextureValid(mask))
    {
        Shutdown();
        return false;
    }

    constexpr int GradientSize = 256;
    // Zero density gives linear falloff from white at the center to black at the edge.
    const Image image = GenImageGradientRadial(GradientSize, GradientSize, 0, WHITE, BLACK);
    gradient = LoadTextureFromImage(image);
    UnloadImage(image);
    if (!IsTextureValid(gradient))
    {
        Shutdown();
        return false;
    }

    SetTextureFilter(gradient, TEXTURE_FILTER_BILINEAR);
    return true;
}

void LightingHandler::Shutdown()
{
    // A failed allocation can still return a render target handle.
    if (gradient.id != 0)
    {
        UnloadTexture(gradient);
    }
    if (mask.id != 0)
    {
        UnloadRenderTexture(mask);
    }
    gradient = {};
    mask = {};
}

void LightingHandler::DrawRadialLight(Vector2 center, float radius, float strength) const
{
    const Rectangle source{0, 0, static_cast<float>(gradient.width),
                           static_cast<float>(gradient.height)};
    const Rectangle bounds{center.x - radius, center.y - radius,
                           2 * radius, 2 * radius};
    DrawTexturePro(gradient, source, bounds, {0, 0}, 0, LightBrightness(strength));
}

void LightingHandler::DrawBoundaryShadow(const ShadowEdge &boundary, Vector2 center,
                                         float radius, Color ambient)
{
    const Vector2 edge = Vector2Subtract(boundary.end, boundary.start);
    const Vector2 toLight = Vector2Subtract(center, boundary.start);
    // Only project from edges where rays leave the solid surface.
    if (edge.x * toLight.y - edge.y * toLight.x <= 0.0f)
    {
        return;
    }

    const float along = std::clamp(Vector2DotProduct(toLight, edge) / Vector2LengthSqr(edge), 0.0f, 1.0f);
    const float distance = Vector2Length(Vector2Subtract(toLight, Vector2Scale(edge, along)));
    if (distance >= radius)
    {
        return;
    }

    // A common scale pushes the entire far edge beyond the light radius.
    const float scale = (radius + 1.0f) / distance;
    const Vector2 farStart = Vector2Add(center, Vector2Scale(Vector2Negate(toLight), scale));
    const Vector2 farEnd = Vector2Add(center, Vector2Scale(Vector2Subtract(boundary.end, center), scale));
    DrawTriangle(boundary.start, boundary.end, farEnd, ambient);
    DrawTriangle(boundary.start, farEnd, farStart, ambient);
}

void LightingHandler::UpdateMask(Camera2D camera, Vector2 center, bool localLightEnabled,
                                 float flashIntensity, bool flashOnly,
                                 const std::vector<ShadowEdge> &shadowEdges,
                                 const std::vector<Rectangle> &walls) const
{
    const Color ambient = flashOnly ? BLACK : LightBrightness(Configuration::AmbientBrightness);
    BeginTextureMode(mask);
    ClearBackground(ambient);
    BeginMode2D(camera);
    // Add light contributions as RGB while keeping the mask opaque.
    float shadowRadius = 0.0f;
    if (!flashOnly)
    {
        BeginBlendMode(BLEND_ADD_COLORS);
        DrawRadialLight(center, Configuration::PassiveLightRadius, Configuration::PassiveLightStrength);
        shadowRadius = Configuration::PassiveLightRadius;
        if (localLightEnabled)
        {
            DrawRadialLight(center, Configuration::LocalLightRadius, Configuration::LocalLightStrength);
            shadowRadius = std::max(shadowRadius, Configuration::LocalLightRadius);
        }
        EndBlendMode();

        // Blend wall light toward ambient while keeping the mask fully opaque.
        const Color wallAmbient = ColorAlpha(ambient, 1.0f - Configuration::WallIlluminationMultiplier);
        rlSetBlendFactorsSeparate(RL_SRC_ALPHA, RL_ONE_MINUS_SRC_ALPHA, RL_ZERO, RL_ONE,
                                  RL_FUNC_ADD, RL_FUNC_ADD);
        BeginBlendMode(BLEND_CUSTOM_SEPARATE);
        for (const Rectangle &wall : walls)
        {
            if (CheckCollisionCircleRec(center, shadowRadius, wall))
            {
                DrawRectangleRec(wall, wallAmbient);
            }
        }
        EndBlendMode();
    }
    if (flashIntensity > 0.0f)
    {
        BeginBlendMode(BLEND_ADD_COLORS);
        DrawRadialLight(center, Configuration::FlashRadius, flashIntensity);
        shadowRadius = std::max(shadowRadius, Configuration::FlashRadius);
        EndBlendMode();
    }

    // Opaque ambient overwrites light contributions. Overlapping shadows write the same value.
    for (const ShadowEdge &boundary : shadowEdges)
    {
        DrawBoundaryShadow(boundary, center, shadowRadius, ambient);
    }
    EndMode2D();
    EndTextureMode();
}

void LightingHandler::CompositeMask(bool additive) const
{
    // Render textures are flipped vertically. A Flash-only mask adds nothing in shadow.
    BeginBlendMode(additive ? BLEND_ADD_COLORS : BLEND_MULTIPLIED);
    const Rectangle source{0, 0, static_cast<float>(mask.texture.width),
                           -static_cast<float>(mask.texture.height)};
    DrawTextureRec(mask.texture, source, {0, 0}, WHITE);
    EndBlendMode();
}
