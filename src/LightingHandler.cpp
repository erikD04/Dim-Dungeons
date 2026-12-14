#include "LightingHandler.hpp"

#include "Configuration.hpp"
#include "raymath.h"

#include <algorithm>
#include <array>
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

void LightingHandler::DrawSolidShadow(Rectangle solid, Vector2 center, float radius, Color ambient)
{
    const float right = solid.x + solid.width;
    const float bottom = solid.y + solid.height;
    const Vector2 closest{std::clamp(center.x, solid.x, right),
                          std::clamp(center.y, solid.y, bottom)};
    const float distance = Vector2Distance(center, closest);
    // Collision keeps the light center outside solids.
    if (distance == 0.0f || distance >= radius)
    {
        return;
    }

    // A shared scale moves the entire far edge beyond the light radius.
    // Extending the two endpoints by a fixed distance can leave the middle short.
    const float scale = (radius + 1.0f) / distance;
    const std::array<Vector2, 4> corners{{
        {solid.x, solid.y},
        {right, solid.y},
        {right, bottom},
        {solid.x, bottom},
    }};
    for (size_t i = 0; i < corners.size(); ++i)
    {
        const Vector2 start = corners[i];
        const Vector2 end = corners[(i + 1) % corners.size()];
        const Vector2 edge = Vector2Subtract(end, start);
        const Vector2 toLight = Vector2Subtract(center, start);
        // The light must be on the exterior side of this clockwise edge.
        if (edge.x * toLight.y - edge.y * toLight.x >= 0.0f)
        {
            continue;
        }

        const Vector2 farStart = Vector2Add(center, Vector2Scale(
                                                        Vector2Subtract(start, center), scale));
        const Vector2 farEnd = Vector2Add(center, Vector2Scale(
                                                      Vector2Subtract(end, center), scale));
        DrawTriangle(start, farEnd, end, ambient);
        DrawTriangle(start, farStart, farEnd, ambient);
    }
}

void LightingHandler::UpdateMask(Camera2D camera, Vector2 center, bool localLightEnabled,
                                 float flashIntensity, bool flashOnly,
                                 const std::vector<Rectangle> &solids) const
{
    const Color ambient = flashOnly ? BLACK : LightBrightness(Configuration::AmbientBrightness);
    BeginTextureMode(mask);
    ClearBackground(ambient);
    BeginMode2D(camera);
    // Add light contributions as RGB while keeping the mask opaque.
    BeginBlendMode(BLEND_ADD_COLORS);
    float shadowRadius = 0.0f;
    if (!flashOnly)
    {
        DrawRadialLight(center, Configuration::PassiveLightRadius, Configuration::PassiveLightStrength);
        shadowRadius = Configuration::PassiveLightRadius;
        if (localLightEnabled)
        {
            DrawRadialLight(center, Configuration::LocalLightRadius, Configuration::LocalLightStrength);
            shadowRadius = std::max(shadowRadius, Configuration::LocalLightRadius);
        }
    }
    if (flashIntensity > 0.0f)
    {
        DrawRadialLight(center, Configuration::FlashRadius, flashIntensity);
        shadowRadius = std::max(shadowRadius, Configuration::FlashRadius);
    }
    EndBlendMode();

    // Opaque ambient overwrites light contributions. Overlapping shadows write the same value.
    for (const Rectangle &solid : solids)
    {
        DrawSolidShadow(solid, center, shadowRadius, ambient);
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
