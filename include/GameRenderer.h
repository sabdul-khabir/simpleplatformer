// GameRenderer.h - draws a PlatformerSim with SDL3 (the original DrawScene())
#pragma once

#include <SDL3/SDL.h>

#include <map>
#include <string>

#include "SimplePlatformer.h"

// Information from the app shown in the statistics display
struct FrameInfo
{
	double simMs = 0.0;          // time spent in PlatformerSim::Step() this frame
	int stepsThisFrame = 0;      // fixed simulation steps run this frame
	double fps = 0.0;
	std::string message;         // short status message (level loaded, errors...), empty for none
	bool paused = false;         // simulation paused (single-step with '.')
	double timeScale = 1.0;      // slow motion factor
};

class GameRenderer
{
public:
	// The size the game is drawn at (the original's 640x480 ResolutionX/Y);
	// SDL scales it to fit the window
	static constexpr int ResolutionX = 640;
	static constexpr int ResolutionY = 480;

	GameRenderer() = default;
	~GameRenderer();
	GameRenderer(const GameRenderer&) = delete;
	GameRenderer& operator=(const GameRenderer&) = delete;

	// assetsDir: folder holding the images (tile.png, stickman-anim.png, bg.png, ...)
	bool Init(SDL_Renderer* renderer, const std::string& assetsDir);

	// (Re)load the background images named by the current level
	void LoadLevelImages(const PlatformerSim& sim);

	// Draw one frame (does not present it)
	void DrawScene(const PlatformerSim& sim, const FrameInfo& info);

	// Debug toggles (B and S keys in the original)
	bool showBoundingBoxes = false;
	bool showStats = false;

	// Exploration overlays: C shows what the contact solver did in the last step
	// (needs PlatformerSim::captureDebug), F1 shows the fix switches
	bool showCollision = false;
	bool showFixes = false;

	// Errors from loading images (missing files are drawn as nothing)
	const std::string& LastError() const { return lastError; }

private:
	SDL_Texture* LoadTexture(const std::string& filename);
	void FreeTextures();

	// Fill a platform's shape with its surface tile, mapped through the shape's
	// transform (Direct2D's SetAutoAdjustBrushTransform in the original)
	void FillPlatform(const Platform& p, float scrollX, float scrollY);

	void DrawCollisionOverlay(const PlatformerSim& sim, float scrollX, float scrollY);
	void DrawFixesPanel(const PlatformerSim& sim, const FrameInfo& info);
	void DrawPolygon(const ConvexPolygon& poly, float scrollX, float scrollY);

	void DrawRect(float left, float top, float right, float bottom);
	void Text(float x, float y, const std::string& s);
	void TextRight(float y, const std::string& s);

	SDL_Renderer* r = nullptr;
	std::string assets;
	std::string lastError;

	std::map<std::string, SDL_Texture*> textures;   // by filename
	SDL_Texture* player = nullptr;
	SDL_Texture* background = nullptr;
	SDL_Texture* mediumground = nullptr;
};
