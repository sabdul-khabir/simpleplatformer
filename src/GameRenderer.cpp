// GameRenderer.cpp - SDL3 port of the Part 11 DrawScene()
//
// Direct2D -> SDL3:
//   - Images are loaded with stb_image (SDL3 has no built-in PNG loader).
//   - Platforms were filled with a tiled bitmap brush whose transform followed the
//     geometry (SetAutoAdjustBrushTransform). Here each platform is drawn with
//     SDL_RenderGeometry: the texture coordinates are the shape's local (untransformed)
//     coordinates divided by the tile size, and the texture address mode repeats or
//     clamps the tile per axis exactly like D2D1_EXTEND_MODE_WRAP / _CLAMP.
//   - Screen->SetTransform(Translation(scrollX, scrollY)) becomes adding the scroll
//     offset to world positions when drawing.
//   - Text uses SDL_RenderDebugText (8x8 font) instead of DirectWrite.

#include "GameRenderer.h"
#include "FixSwitches.h"

#define STB_IMAGE_IMPLEMENTATION
#define STBI_ONLY_PNG
#define STBI_FAILURE_USERMSG
#include "stb_image.h"

#include <algorithm>
#include <cmath>
#include <cstdio>

namespace
{
	// Simple2D's StringFactory(float): default iostream formatting
	std::string Num(double v)
	{
		char buf[64];
		std::snprintf(buf, sizeof(buf), "%g", v);
		return buf;
	}

	std::string Num(int v) { return std::to_string(v); }

	SDL_FRect Rect(float x, float y, float w, float h) { return SDL_FRect{ x, y, w, h }; }
}

GameRenderer::~GameRenderer()
{
	FreeTextures();
}

bool GameRenderer::Init(SDL_Renderer* renderer, const std::string& assetsDir)
{
	r = renderer;
	assets = assetsDir;
	lastError.clear();

	// Load player sprite sheet
	player = LoadTexture("stickman-anim.png");

	// Load the surface tiles up front
	for (int i = 0; i < SurfaceTypes; i++)
		LoadTexture(surfaces[i].tileImage);

	return player != nullptr;
}

void GameRenderer::LoadLevelImages(const PlatformerSim& sim)
{
	background = LoadTexture(sim.backgroundFile);
	mediumground = LoadTexture(sim.mediumgroundFile);
}

SDL_Texture* GameRenderer::LoadTexture(const std::string& filename)
{
	if (filename.empty()) return nullptr;

	auto found = textures.find(filename);
	if (found != textures.end()) return found->second;

	const std::string path = assets + "/" + filename;
	int w = 0, h = 0, channels = 0;
	unsigned char* pixels = stbi_load(path.c_str(), &w, &h, &channels, 4);
	if (!pixels)
	{
		lastError = "Cannot load " + path + ": " + stbi_failure_reason();
		SDL_Log("%s", lastError.c_str());
		textures[filename] = nullptr;
		return nullptr;
	}

	SDL_Texture* tex = nullptr;
	if (SDL_Surface* surface = SDL_CreateSurfaceFrom(w, h, SDL_PIXELFORMAT_RGBA32, pixels, w * 4))
	{
		tex = SDL_CreateTextureFromSurface(r, surface);
		SDL_DestroySurface(surface);
	}
	stbi_image_free(pixels);

	if (!tex)
	{
		lastError = "Cannot create texture for " + path + ": " + SDL_GetError();
		SDL_Log("%s", lastError.c_str());
	}
	else
	{
		SDL_SetTextureBlendMode(tex, SDL_BLENDMODE_BLEND);
		SDL_SetTextureScaleMode(tex, SDL_SCALEMODE_LINEAR);
	}

	textures[filename] = tex;
	return tex;
}

void GameRenderer::FreeTextures()
{
	for (auto& t : textures)
		if (t.second) SDL_DestroyTexture(t.second);
	textures.clear();
	player = background = mediumground = nullptr;
}

void GameRenderer::FillPlatform(const Platform& p, float scrollX, float scrollY)
{
	const Surface& s = GetSurface(p.surface);
	SDL_Texture* tile = LoadTexture(s.tileImage);
	if (!tile) return;

	float tw = 0, th = 0;
	SDL_GetTextureSize(tile, &tw, &th);
	if (tw <= 0 || th <= 0) return;

	// Corners in the shape's local space; texture coordinates are local / tile size
	const Vec2 local[4] = { { 0, 0 }, { p.geom.width, 0 }, { p.geom.width, p.geom.height }, { 0, p.geom.height } };

	SDL_Vertex v[4];
	for (int i = 0; i < 4; i++)
	{
		const Vec2 w = p.geom.transform.Apply(local[i]);
		v[i].position = SDL_FPoint{ w.x + scrollX, w.y + scrollY };
		v[i].color = SDL_FColor{ 1, 1, 1, 1 };
		v[i].tex_coord = SDL_FPoint{ local[i].x / tw, local[i].y / th };
	}
	static const int indices[6] = { 0, 1, 2, 0, 2, 3 };

	SDL_SetRenderTextureAddressMode(r,
		s.tileWrapX ? SDL_TEXTURE_ADDRESS_WRAP : SDL_TEXTURE_ADDRESS_CLAMP,
		s.tileWrapY ? SDL_TEXTURE_ADDRESS_WRAP : SDL_TEXTURE_ADDRESS_CLAMP);
	SDL_RenderGeometry(r, tile, v, 4, indices, 6);
	SDL_SetRenderTextureAddressMode(r, SDL_TEXTURE_ADDRESS_AUTO, SDL_TEXTURE_ADDRESS_AUTO);
}

void GameRenderer::DrawRect(float left, float top, float right, float bottom)
{
	const SDL_FRect rc = Rect(left, top, right - left, bottom - top);
	SDL_RenderRect(r, &rc);
}

void GameRenderer::Text(float x, float y, const std::string& s)
{
	SDL_RenderDebugText(r, x, y, s.c_str());
}

void GameRenderer::TextRight(float y, const std::string& s)
{
	Text(ResolutionX - 5.0f - SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE * static_cast<float>(s.size()), y, s);
}

// Render the game world
void GameRenderer::DrawScene(const PlatformerSim& sim, const FrameInfo& info)
{
	const float playerX = sim.playerX, playerY = sim.playerY;
	const int playerW = sim.playerW, playerH = sim.playerH;
	const float levelExtentX = sim.levelExtentX, levelExtentY = sim.levelExtentY;

	SDL_SetRenderDrawColor(r, 0, 0, 0, 255);
	SDL_RenderClear(r);

	// Draw the background
	if (background)
	{
		float bw = 0, bh = 0;
		SDL_GetTextureSize(background, &bw, &bh);
		const SDL_FRect dst = Rect(0, 0, bw, bh);
		SDL_RenderTexture(r, background, nullptr, &dst);
	}

	// Calculate scroll amount
	float scrollX = ResolutionX / 2 - playerW / 2 - playerX;

	if (playerX < ResolutionX / 2 - playerW / 2)
		scrollX = 0.0f;

	if (playerX > levelExtentX - ResolutionX / 2 - playerW / 2)
		scrollX = -(levelExtentX - ResolutionX);

	float scrollY = ResolutionY / 2 - playerH / 2 - playerY;

	if (playerY >= ResolutionY / 2 - playerH / 2)
		scrollY = 0.0f;

	if (playerY < -levelExtentY + ResolutionY + ResolutionY / 2 - playerH / 2)
		scrollY = levelExtentY - ResolutionY;

	// Draw a portion of the mediumground based on the scroll amount
	// (guarded: the original divided by zero when the level was exactly one screen wide)
	if (mediumground)
	{
		const float scrollRange = levelExtentX - ResolutionX;
		const float scrollPc = scrollRange != 0.0f ? -scrollX / scrollRange : 0.0f;
		float mgW = 0, mgH = 0;
		SDL_GetTextureSize(mediumground, &mgW, &mgH);
		const float mgX = (mgW - ResolutionX) * scrollPc;

		const SDL_FRect src = Rect(static_cast<float>(static_cast<int>(mgX)), 0, ResolutionX, ResolutionY);
		const SDL_FRect dst = Rect(0, 0, ResolutionX, ResolutionY);
		SDL_RenderTexture(r, mediumground, &src, &dst);
	}

	// Set scroll amount (applied to each world position below)

	// Draw the landscape objects
	int clippedScenery = 0;

	for (auto it = sim.worldGeometry.begin(); it != sim.worldGeometry.end(); it++)
	{
		if (it->bounds.left < -scrollX + ResolutionX && it->bounds.right >= -scrollX
			&& it->bounds.top < -scrollY + ResolutionY && it->bounds.bottom >= -scrollY)
		{
			FillPlatform(*it, scrollX, scrollY);
		}
		else
			clippedScenery++;
	}

	// Draw the player
	// (The walking animation speed is set in PlatformerSim::Step(), because it changes state)
	auto drawPlayerFrame = [&](float srcX, float srcY) {
		if (!player) return;
		const SDL_FRect src = Rect(srcX, srcY, 20, 40);
		const SDL_FRect dst = Rect(static_cast<float>(static_cast<int>(playerX)) + scrollX,
			static_cast<float>(static_cast<int>(playerY)) + scrollY, 20, 40);
		SDL_RenderTexture(r, player, &src, &dst);
	};

	// If in mid-air, use the jumping animation
	if (sim.jumping)
		drawPlayerFrame(static_cast<float>(static_cast<int>(std::floor(sim.playerJumpAnim.GetAnimOffset()) * 20) + (sim.playerXfacing == 1 ? 60 : 0)), 80);

	// If on a platform:
	else
	{
		// Test if we are on a ladder. Note that when standing at the top of a ladder, we want to
		// use the player's normal animation, not the climbing one, so we also check the standing*
		// flags to see whether we are in the ladder or at the top
		bool onLadder = false;
		if (sim.standingPlatform)
			if (sim.standingPlatform->surface == SurfaceType::Ladder && (sim.standingT || sim.standingL || sim.standingR))
				onLadder = true;

		// If on a ladder, use the climbing animation
		if (onLadder)
			drawPlayerFrame(static_cast<float>(static_cast<int>(std::floor(sim.playerLadderAnim.GetAnimOffset()) * 20)), 120);

		// Otherwise use the normal movement animation
		else
			drawPlayerFrame(static_cast<float>(static_cast<int>(std::floor(sim.playerXanim.GetAnimOffset()) * 20)), (sim.playerXfacing == 1 ? 40.0f : 0.0f));
	}

	// Draw the landscape object bounding boxes currently constraining the player
	SDL_SetRenderDrawColor(r, 255, 255, 255, 255);

	// Draw bounding boxes if requested
	if (showBoundingBoxes)
	{
		for (auto it = sim.boundObjects.begin(); it != sim.boundObjects.end(); it++)
		{
			const RectF& box = (*it)->bounds;

			DrawRect(static_cast<int>(box.left) + scrollX, static_cast<int>(box.top) + scrollY,
				static_cast<int>(box.right) + scrollX, static_cast<int>(box.bottom) + scrollY);
		}

		DrawRect(static_cast<int>(playerX) + scrollX, static_cast<int>(playerY) + scrollY,
			static_cast<int>(playerX) + scrollX + playerW, static_cast<int>(playerY) + scrollY + playerH);
	}

	// Exploration: what the contact solver did in the last step
	if (showCollision)
		DrawCollisionOverlay(sim, scrollX, scrollY);

	// Display the collision detection statistics
	SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
	if (!showStats)
	{
		// (only when the statistics are hidden; they use the same part of the screen)
		TextRight(ResolutionY - 39, "C - collisions / F1 - fixes / P - pause");
		TextRight(ResolutionY - 27, "PgUp/PgDn - level / R - respawn / F5 - reload");
	}
	TextRight(ResolutionY - 15, "S - toggle data / B - toggle bounds");

	if (showFixes)
		DrawFixesPanel(sim, info);

	// Paused / slow motion indicator
	if (info.paused || info.timeScale != 1.0)
	{
		char state[64];
		if (info.paused)
			std::snprintf(state, sizeof(state), "PAUSED  (. = step)");
		else
			std::snprintf(state, sizeof(state), "SPEED x%g", info.timeScale);
		SDL_SetRenderDrawColor(r, 255, 255, 0, 255);
		TextRight(10, state);
	}

	// Status message (level changes, load errors), centred near the top on a dark band
	if (!info.message.empty())
	{
		const float charSize = SDL_DEBUG_TEXT_FONT_CHARACTER_SIZE;
		const float w = charSize * static_cast<float>(info.message.size());
		const float x = std::max(4.0f, (ResolutionX - w) / 2.0f);
		const SDL_FRect band = Rect(x - 6, 6, std::min(w + 12, ResolutionX - 2 * (x - 6)), charSize + 10);
		SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
		SDL_SetRenderDrawColor(r, 0, 0, 0, 160);
		SDL_RenderFillRect(r, &band);
		SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
		Text(x, 11, info.message);
	}

	if (showStats)
	{
		SDL_SetRenderDrawColor(r, 0, 0, 0, 255);

		// (the original layout has room for its 3 iterations; more are not listed)
		const int listedIterations = std::min(sim.options.iterations, 3);

		for (int i = 0; i < listedIterations; i++)
		{
			Text(25, i * 15 * 2 + 10.0f, "Iteration " + Num(i + 1) + ": "
				+ Num(sim.CollisionStats[i].boundConstraints) + " nearby geometries; "
				+ Num(sim.CollisionStats[i].penetrationCorrections) + " penetration adjustments; ");
			Text(25, i * 15 * 2 + 25.0f, "Iteration " + Num(i + 1) + ": "
				+ Num(sim.CollisionStats[i].specSteps) + " spec. contact pixels; "
				+ Num(sim.CollisionStats[i].specDiscards) + " AABBs pruned; "
				+ Num(sim.CollisionStats[i].contacts) + " contacts");
		}

		SDL_SetRenderDrawColor(r, 255, 255, 255, 255);

		char timing[128];
		// (shorter than the original's "Total processing time this frame" so it doesn't
		// run into the key hint on the same line with the 8x8 font)
		std::snprintf(timing, sizeof(timing), "Sim %.3fms/%d steps, %.0f fps", info.simMs, info.stepsThisFrame, info.fps);
		Text(25, ResolutionY - 15, timing);

		if (sim.standingPlatform)
			Text(25, ResolutionY - 40, "Standing on platform with origin (" + Num(std::floor(sim.standingPlatform->bounds.left)) + ", " + Num(std::floor(sim.standingPlatform->bounds.top)) + ")");
		else
			Text(25, ResolutionY - 40, "In flight / Moving down slope");

		Text(25, ResolutionY - 60, "Clipped " + Num(clippedScenery) + " off-screen objects");
		Text(25, ResolutionY - 80, "Deaths (crushed) since level start: " + Num(sim.deaths));

		if (sim.standingPlatform)
			if (sim.standingPlatform->surface == SurfaceType::Ladder)
				Text(25, ResolutionY - 100, std::string("On ladder - player collision points active: ") + (sim.standingB ? "Bottom " : "") + (sim.standingT ? "Top " : "") + (sim.standingL ? "Left " : "") + (sim.standingR ? "Right " : ""));

		SDL_SetRenderDrawColor(r, 0, 0, 0, 255);

		for (int i = 0, n = 0; i < listedIterations; i++, n = 0)
			for (auto it2 = sim.nextMoveCandidate[i].begin(); it2 != sim.nextMoveCandidate[i].end() && n < 4; it2++, n++)
				Text(25, 150.0f + i * 64 + n * 16, "Candidate move: (" + Num(it2->first) + ", " + Num(it2->second) + ")");

		SDL_SetRenderDrawColor(r, 255, 255, 255, 255);

		Text(25, 150.0f + 3 * 64 + 3 * 16 + 10, "Player at (" + Num(playerX) + ", " + Num(playerY) + ")");
	}
}

void GameRenderer::DrawPolygon(const ConvexPolygon& poly, float scrollX, float scrollY)
{
	const auto& p = poly.Points();
	if (p.size() < 2) return;
	std::vector<SDL_FPoint> pts;
	pts.reserve(p.size() + 1);
	for (const Vec2& v : p)
		pts.push_back(SDL_FPoint{ v.x + scrollX, v.y + scrollY });
	pts.push_back(pts.front());
	SDL_RenderLines(r, pts.data(), static_cast<int>(pts.size()));
}

// Exploration overlay: the contact solver's view of the last step
//   yellow   - the player's bounds swept along this step's movement, per iteration
//              (only objects touching this box are tested)
//   cyan     - outlines of the objects being tested
//   magenta  - each intersection the solver resolved, labelled with its size
//              (intX x intY = how far the player was pushed back)
//   dots     - the 8 collision points: red if inside an intersection, green if not
//   white    - the player's collision outline
void GameRenderer::DrawCollisionOverlay(const PlatformerSim& sim, float scrollX, float scrollY)
{
	const SolverDebug& d = sim.debug;
	SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);

	// Swept bounds per iteration
	SDL_SetRenderDrawColor(r, 255, 230, 0, 255);
	for (int i = 0; i < d.iterationsRun; i++)
	{
		const RectF& b = d.sweptBounds[i];
		DrawRect(b.left + scrollX, b.top + scrollY, b.right + scrollX, b.bottom + scrollY);
	}

	// Objects tested this step
	SDL_SetRenderDrawColor(r, 0, 255, 255, 255);
	for (const Platform* p : sim.boundObjects)
		DrawPolygon(p->geom.world, scrollX, scrollY);

	// Intersections resolved
	unsigned pointsHit = 0;
	int line = 0;
	for (const SolverDebug::Contact& c : d.contacts)
	{
		SDL_SetRenderDrawColor(r, 255, 0, 255, 255);
		DrawPolygon(c.intersection, scrollX, scrollY);
		pointsHit |= c.pointsHit;

		char label[96];
		std::snprintf(label, sizeof(label), "it%d #%d %.1fx%.1f move(%.2f,%.2f)->(%.2f,%.2f)",
			c.iteration + 1, c.platformIndex, c.intX, c.intY, c.moveInX, c.moveInY, c.moveOutX, c.moveOutY);
		Text(5, 40.0f + 10.0f * line++, label);
		if (line > 12) break;
	}

	// Player outline and collision points (where the player is now)
	SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
	DrawPolygon(PlayerShape::OutlineAt(sim.playerX, sim.playerY), scrollX, scrollY);

	for (int i = 0; i < 8; i++)
	{
		const bool hit = (pointsHit >> i) & 1u;
		SDL_SetRenderDrawColor(r, hit ? 255 : 0, hit ? 0 : 255, 0, 255);
		const SDL_FRect dot = Rect(sim.playerX + sim.collisionPoint[i].x + scrollX - 1.5f,
			sim.playerY + sim.collisionPoint[i].y + scrollY - 1.5f, 3, 3);
		SDL_RenderFillRect(r, &dot);
	}

	// Outcome of the step
	std::string outcome = "solver iterations run: " + Num(d.iterationsRun) + "/" + Num(sim.options.iterations);
	if (d.wedged) outcome += "  WEDGED";
	if (d.crushed) outcome += "  CRUSHED";
	SDL_SetRenderDrawColor(r, 255, 230, 0, 255);
	Text(5, 28, outcome);
}

// Exploration panel: the Part 11 fixes and solver settings, with their keys
void GameRenderer::DrawFixesPanel(const PlatformerSim& sim, const FrameInfo& info)
{
	const float x = 70, y = 110, w = 500;
	const float lineH = 14;
	const float h = lineH * (FixSwitchCount + 8) + 12;

	SDL_SetRenderDrawBlendMode(r, SDL_BLENDMODE_BLEND);
	SDL_SetRenderDrawColor(r, 0, 0, 0, 200);
	const SDL_FRect panel = Rect(x, y, w, h);
	SDL_RenderFillRect(r, &panel);
	SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
	SDL_RenderRect(r, &panel);

	float ty = y + 8;
	SDL_SetRenderDrawColor(r, 255, 230, 0, 255);
	Text(x + 8, ty, "Part 11 fixes (off = code before the article)");
	ty += lineH + 4;

	for (int i = 0; i < FixSwitchCount; i++)
	{
		const bool on = sim.options.*(FixSwitches[i].flag);
		SDL_SetRenderDrawColor(r, on ? 255 : 255, on ? 255 : 110, on ? 255 : 110, 255);
		char row[128];
		std::snprintf(row, sizeof(row), "%d [%c] %-33s %s", i + 1, on ? 'x' : ' ', FixSwitches[i].label, FixSwitches[i].level);
		Text(x + 8, ty, row);
		ty += lineH;
	}

	ty += 4;
	SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
	Text(x + 8, ty, std::string("8 Crush test: ") + (sim.options.crushTest == CollisionOptions::CrushTest::Counts
		? "counts (top+bottom > 2, repo code)" : "flags (top && bottom, article)"));
	ty += lineH;
	Text(x + 8, ty, "9/0 Solver iterations: " + Num(sim.options.iterations) + " (original 3)");
	ty += lineH + 6;

	SDL_SetRenderDrawColor(r, 170, 170, 170, 255);
	Text(x + 8, ty, "P pause   . single step   - / = slower / faster");
	ty += lineH;
	char speed[64];
	std::snprintf(speed, sizeof(speed), "Speed x%g%s   C collision overlay", info.timeScale, info.paused ? " (paused)" : "");
	Text(x + 8, ty, speed);
	ty += lineH;
	Text(x + 8, ty, "F1 close   Backspace restore all fixes");
}
