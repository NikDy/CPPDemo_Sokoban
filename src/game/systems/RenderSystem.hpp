#pragma once
#include "../../ecs/Registry.hpp"
#include "../../ecs/System.hpp"
#include "../components/Components.hpp"
#include "render/Origami.hpp"
#include <raylib.h>
#include <raymath.h>
#include <rlgl.h>
#include <algorithm>
#include <cmath>
#include <vector>

namespace game {

    namespace render_config {

        const char* const kVertexShader = "assets/shaders/paper.vs";
        const char* const kPaperShader  = "assets/shaders/paper.fs";
        const char* const kDepthShader  = "assets/shaders/depth.fs";

        constexpr float kPaperHalfThickness = 0.006f;
        const Vector3 kUp{0.0f, 1.0f, 0.0f};

        // --- камера ---
        constexpr float kCameraFovY       = 28.0f;   
        constexpr float kCameraMargin     = 1.2f;    
        constexpr float kDepthForeshorten = 0.85f;   
        constexpr float kCameraUp         = 0.82f;   
        constexpr float kCameraBack       = 0.57f;   

        // --- солнце и карта теней ---
        constexpr int    kShadowSize        = 2048;
        constexpr int    kShadowSlot        = 4;      
        constexpr int    kUnusedDepthFormat = 19;     
        const Vector3    kSunDirection{-0.5f, 1.0f, 0.45f};
        constexpr float  kSunDistance       = 20.0f;
        constexpr float  kSunTargetHeight   = 0.4f;
        constexpr float  kSunExtentPerCell  = 0.9f;   
        constexpr float  kSunExtentPadding  = 3.0f;
        constexpr double kShadowNear        = 1.0;
        constexpr double kShadowFar         = 40.0;

        // --- пол и стены ---
        constexpr float kSheetY            = -0.01f;  
        constexpr float kSheetBorder       = 0.3f;
        constexpr float kTileShadeMin      = 0.97f;
        constexpr float kTileShadeRange    = 0.06f;
        constexpr float kWallJitterDegrees = 3.0f;
        constexpr int   kWallJitterSalt    = 2;       
        constexpr int   kTileShadeSalt     = 6;

        // --- объёмы для затенения углов (AO) ---
        constexpr std::size_t kMaxOccluders  = 64;    
        constexpr float       kBoxHalfWidth  = 0.391f;
        constexpr float       kBoxHalfHeight = 0.36f;
        constexpr float       kWallHalfWidth = 0.47f;
        constexpr float       kWallHeight    = 0.95f;

        constexpr int kHostPlayerId = 0;

    }

    class RenderSystem final : public ecs::ISystem {
    public:
        RenderSystem()
            : paper_(LoadShader(render_config::kVertexShader, render_config::kPaperShader)),
              depth_(LoadShader(render_config::kVertexShader, render_config::kDepthShader)),
              shadow_(loadShadowMap(render_config::kShadowSize)) {
            setThickness(paper_);
            setThickness(depth_);
        }

        ~RenderSystem() override {
            UnloadShader(paper_);
            UnloadShader(depth_);
            if (shadow_.id > 0) rlUnloadFramebuffer(shadow_.id);
        }
        RenderSystem(const RenderSystem&) = delete;
        RenderSystem& operator=(const RenderSystem&) = delete;

        void run(ecs::Registry& registry, float) override {
            bool loaded = false;
            registry.each<CurrentLevel>([&](ecs::Entity, CurrentLevel& l) {
                width_ = l.width;
                height_ = l.height;
                loaded = true;
            });
            if (!loaded) {
                ClearBackground(origami::kBackground);
                return;
            }

            uploadOccluders(registry);

            renderShadowMap(registry);

            ClearBackground(origami::kBackground);
            SetShaderValueMatrix(paper_, GetShaderLocation(paper_, "lightVP"), lightVP_);

            BeginMode3D(makeCamera());
            BeginShaderMode(paper_);
            bindShadowMap();
            drawScene(registry, false);
            EndShaderMode();
            EndMode3D();
        }

    private:
        static void setThickness(Shader shader) {
            SetShaderValue(shader, GetShaderLocation(shader, "paperThickness"),
                           &render_config::kPaperHalfThickness, SHADER_UNIFORM_FLOAT);
        }

        static RenderTexture2D loadShadowMap(int size) {
            RenderTexture2D target = {};
            target.id = rlLoadFramebuffer();
            target.texture.width = size;
            target.texture.height = size;
            if (target.id > 0) {
                rlEnableFramebuffer(target.id);
                target.depth.id = rlLoadTextureDepth(size, size, false);
                target.depth.width = size;
                target.depth.height = size;
                target.depth.format = render_config::kUnusedDepthFormat;
                target.depth.mipmaps = 1;
                rlFramebufferAttach(target.id, target.depth.id, RL_ATTACHMENT_DEPTH,
                                    RL_ATTACHMENT_TEXTURE2D, 0);
                rlFramebufferComplete(target.id);
                rlDisableFramebuffer();
            }
            return target;
        }

        void renderShadowMap(ecs::Registry& registry) {
            const double nearPlane = rlGetCullDistanceNear();
            const double farPlane = rlGetCullDistanceFar();

            BeginTextureMode(shadow_);
            ClearBackground(WHITE);
            rlSetClipPlanes(render_config::kShadowNear, render_config::kShadowFar);
            BeginMode3D(makeLightCamera());
            const Matrix view = rlGetMatrixModelview();
            const Matrix proj = rlGetMatrixProjection();
            rlDisableBackfaceCulling();
            BeginShaderMode(depth_);
            drawScene(registry, true);
            EndShaderMode();
            rlEnableBackfaceCulling();
            EndMode3D();
            EndTextureMode();
            rlSetClipPlanes(nearPlane, farPlane);

            lightVP_ = MatrixMultiply(view, proj);
        }

        void bindShadowMap() {
            const int slot = render_config::kShadowSlot;
            rlActiveTextureSlot(slot);
            rlEnableTexture(shadow_.depth.id);
            SetShaderValue(paper_, GetShaderLocation(paper_, "shadowMap"),
                           &slot, SHADER_UNIFORM_INT);
            rlActiveTextureSlot(0);
        }

        void drawScene(ecs::Registry& registry, bool shadowPass) {
            if (!shadowPass) {
                drawFloor();
                registry.each<SecretExit, Revealed, GridPosition>(
                    [](ecs::Entity, SecretExit&, Revealed&, GridPosition& p) {
                        at(cell(p), 0, [] { origami::drawExit(origami::kExit); });
                    });
            }

            registry.each<Wall, GridPosition>([](ecs::Entity, Wall&, GridPosition& p) {
                const float noise = origami::rnd(p.x, p.y, render_config::kWallJitterSalt);
                const float angle = (noise - 0.5f) * render_config::kWallJitterDegrees;
                at(cell(p), angle, [&] {
                    origami::drawWall(p.x, p.y, origami::kWall);
                });
            });

            registry.each<Box, GridPosition>(
                [&](ecs::Entity e, Box&, GridPosition& p) {
                    at(visual(registry, e, p, 0), 0, [] { origami::drawBox(origami::kBox); });
                });

            registry.each<Player, GridPosition>(
                [&](ecs::Entity e, Player& pl, GridPosition& p) {
                    const float angle = registry.has<Heading>(e) ? registry.get<Heading>(e).yaw : 0.0f;
                    const Color c = pl.id == render_config::kHostPlayerId
                        ? origami::kPlayer1 : origami::kPlayer2;
                    at(visual(registry, e, p, 0), angle, [c] { origami::drawCrane(c); });
                });
        }

        template <class Fn>
        static void at(Vector3 pos, float angle, Fn draw) {
            rlPushMatrix();
            rlTranslatef(pos.x, pos.y, pos.z);
            rlRotatef(angle, render_config::kUp.x, render_config::kUp.y, render_config::kUp.z);
            draw();
            rlPopMatrix();
        }

        static Vector3 cell(GridPosition p) { return {float(p.x), 0.0f, float(p.y)}; }

        Vector3 fieldCenter(float y) const {
            return {(width_ - 1) * 0.5f, y, (height_ - 1) * 0.5f};
        }

        Camera3D makeCamera() const {
            using namespace render_config;
            const Vector3 target = fieldCenter(0.0f);
            const float t = std::tan(kCameraFovY * 0.5f * DEG2RAD);
            const float aspect = float(GetScreenWidth()) / GetScreenHeight();
            const float dist = kCameraMargin *
                std::max(height_ * kDepthForeshorten / (2 * t), width_ / (2 * t * aspect));
            return {{target.x, dist * kCameraUp, target.z + dist * kCameraBack}, target,
                    kUp, kCameraFovY, CAMERA_PERSPECTIVE};
        }

        Camera3D makeLightCamera() const {
            using namespace render_config;
            const Vector3 target = fieldCenter(kSunTargetHeight);
            const Vector3 sun = Vector3Normalize(kSunDirection);
            const Vector3 position = Vector3Add(target, Vector3Scale(sun, kSunDistance));
            const float extent = (width_ + height_) * kSunExtentPerCell + kSunExtentPadding;
            return {position, target, kUp, extent, CAMERA_ORTHOGRAPHIC};
        }

        void drawFloor() const {
            using namespace render_config;
            DrawPlane(fieldCenter(kSheetY),
                      {width_ + kSheetBorder, height_ + kSheetBorder}, origami::kSheet);
            for (int y = 0; y < height_; ++y)
                for (int x = 0; x < width_; ++x) {
                    const Color base = (x + y) % 2 ? origami::kFloorA : origami::kFloorB;
                    const Color c = origami::shade(
                        base, kTileShadeMin + kTileShadeRange * origami::rnd(x, y, kTileShadeSalt));
                    at(cell({x, y}), 0, [c] { origami::drawTile(c); });
                }
        }

        static float smoothstep(float t) { return t * t * (3.0f - 2.0f * t); }

        static Vector3 visual(ecs::Registry& registry, ecs::Entity e,
                              GridPosition p, float y) {
            float x = float(p.x);
            float z = float(p.y);
            if (registry.has<MoveAnimation>(e)) {
                const MoveAnimation& a = registry.get<MoveAnimation>(e);
                const float k = smoothstep(a.progress);
                x = a.fromX + (p.x - a.fromX) * k;
                z = a.fromY + (p.y - a.fromY) * k;
            }
            return {x, y, z};
        }

        void uploadOccluders(ecs::Registry& registry) {
            using namespace render_config;
            std::vector<Vector3> centers;
            std::vector<Vector3> halves;
            auto push = [&](Vector3 c, Vector3 h) {
                if (centers.size() < kMaxOccluders) { centers.push_back(c); halves.push_back(h); }
            };

            registry.each<Box, GridPosition>(
                [&](ecs::Entity e, Box&, GridPosition& p) {
                    push(visual(registry, e, p, kBoxHalfHeight),
                         {kBoxHalfWidth, kBoxHalfHeight, kBoxHalfWidth});
                });
            registry.each<Wall, GridPosition>([&](ecs::Entity, Wall&, GridPosition& p) {
                const float h = kWallHeight * 0.5f;
                push({float(p.x), h, float(p.y)}, {kWallHalfWidth, h, kWallHalfWidth});
            });

            const int count = static_cast<int>(centers.size());
            SetShaderValue(paper_, GetShaderLocation(paper_, "boxCount"),
                           &count, SHADER_UNIFORM_INT);
            if (count == 0) return;
            SetShaderValueV(paper_, GetShaderLocation(paper_, "boxCenter"),
                            centers.data(), SHADER_UNIFORM_VEC3, count);
            SetShaderValueV(paper_, GetShaderLocation(paper_, "boxHalf"),
                            halves.data(), SHADER_UNIFORM_VEC3, count);
        }

        int width_ = 0;
        int height_ = 0;
        Shader paper_;
        Shader depth_;
        RenderTexture2D shadow_;
        Matrix lightVP_ = MatrixIdentity();
    };

}
