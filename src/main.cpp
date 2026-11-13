// SimplePlatformer - SDL3 port of Katy Coe's 2D platform game (Part 11)
//
// Usage: SimplePlatformer [level.ssf]
//   Without an argument, simplelevels/level1.ssf is loaded. The other .ssf files in
//   the same folder as the starting level can be cycled through while playing.
//
// Controls:
//   Left/Right  move           Up/Down  climb ladders      Space  jump
//   B           toggle bounding boxes of the objects being collision tested
//   S           toggle collision statistics
//   PageDown/]  next level     PageUp/[  previous level
//   R           respawn the player at the level start
//   F5          reload the current level from disk (e.g. after saving it in the editor)
//   Escape      quit
//
// Exploring the collision code:
//   C           collision overlay (swept bounds, tested objects, intersections, collision points)
//   F1          show the Part 11 fix switches
//   1..7        toggle a fix (off = the code before the article fixed it)
//   8           crush test: contact counts (repo code) / flags (article)
//   9 / 0       fewer / more contact solver iterations
//   Backspace   restore all fixes and settings
//   P           pause / resume       .  single step while paused
//   - / =       slower / faster (x1, x0.5, x0.25, x0.1)

#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>

#include <algorithm>
#include <cstdio>
#include <filesystem>
#include <string>
#include <vector>

#include "FixSwitches.h"
#include "GameClock.h"
#include "GameRenderer.h"
#include "SimplePlatformer.h"

namespace fs = std::filesystem;

namespace
{
	// How long a status message stays on screen
	constexpr double MessageSeconds = 3.0;

	// Slow motion settings for - and =
	constexpr double TimeScales[] = { 1.0, 0.5, 0.25, 0.1 };
	constexpr int TimeScaleCount = static_cast<int>(sizeof(TimeScales) / sizeof(TimeScales[0]));

	// Find the folder containing assets/ and simplelevels/: next to the exe (for a
	// copied build), or the repository root when run from VisualC/x64/<Config>/
	fs::path FindDataRoot()
	{
		std::error_code ec;
		std::vector<fs::path> candidates;
		if (const char* base = SDL_GetBasePath())
		{
			const fs::path exeDir = fs::path(base);
			candidates.push_back(exeDir);
			candidates.push_back(exeDir / ".." / ".." / "..");
		}
		candidates.push_back(fs::current_path(ec));
		candidates.push_back(fs::current_path(ec) / "..");

		for (const fs::path& c : candidates)
			if (fs::exists(c / "assets" / "stickman-anim.png", ec))
				return fs::weakly_canonical(c, ec);

		return fs::current_path(ec);
	}

	// All .ssf levels in a folder, sorted by name
	std::vector<fs::path> ListLevels(const fs::path& dir)
	{
		std::vector<fs::path> levels;
		std::error_code ec;
		for (const auto& entry : fs::directory_iterator(dir, ec))
			if (entry.is_regular_file(ec) && entry.path().extension() == ".ssf")
				levels.push_back(entry.path());
		std::sort(levels.begin(), levels.end());
		return levels;
	}

	// Current player controls, only while the window has keyboard focus
	GameInput ReadInput(SDL_Window* window)
	{
		GameInput in;
		if (SDL_GetKeyboardFocus() != window) return in;

		const bool* keys = SDL_GetKeyboardState(nullptr);
		in.left = keys[SDL_SCANCODE_LEFT];
		in.right = keys[SDL_SCANCODE_RIGHT];
		in.up = keys[SDL_SCANCODE_UP];
		in.down = keys[SDL_SCANCODE_DOWN];
		in.jump = keys[SDL_SCANCODE_SPACE];
		return in;
	}

	// The game window: owns the simulation, renderer and level list
	class App
	{
	public:
		App(SDL_Window* w, SDL_Renderer* r, const fs::path& dataRoot) : window(w), renderer(r), root(dataRoot) {}

		// Set up the level list and load the first level; false if nothing could be loaded
		bool Start(const fs::path& firstLevel)
		{
			std::error_code ec;
			current = fs::weakly_canonical(firstLevel, ec);
			if (ec) current = firstLevel;
			levels = ListLevels(current.parent_path());

			if (!view.Init(renderer, (root / "assets").string()))
				SDL_Log("Some images failed to load: %s", view.LastError().c_str());

			return Load(current);
		}

		void Run()
		{
			lastCounter = SDL_GetPerformanceCounter();
			const double counterFreq = static_cast<double>(SDL_GetPerformanceFrequency());

			bool quit = false;
			while (!quit)
			{
				// Handle events on queue
				SDL_Event e;
				while (SDL_PollEvent(&e))
				{
					if (e.type == SDL_EVENT_QUIT)
						quit = true;

					if (e.type == SDL_EVENT_KEY_DOWN && !e.key.repeat)
					{
						switch (e.key.key)
						{
						case SDLK_ESCAPE: quit = true; break;
						case SDLK_B: view.showBoundingBoxes = !view.showBoundingBoxes; break;
						case SDLK_S: view.showStats = !view.showStats; break;
						case SDLK_PAGEDOWN:
						case SDLK_RIGHTBRACKET: Cycle(+1); break;
						case SDLK_PAGEUP:
						case SDLK_LEFTBRACKET: Cycle(-1); break;
						case SDLK_F5: if (Load(current)) ShowMessage("Reloaded " + current.filename().string()); break;
						case SDLK_R: sim.spawnPlayer(); ShowMessage("Respawned"); break;
						default: ExplorationKey(e.key.key); break;
						}
					}
				}

				// Run as many fixed simulation steps as real time requires
				const Uint64 now = SDL_GetPerformanceCounter();
				const double elapsed = static_cast<double>(now - lastCounter) / counterFreq;
				lastCounter = now;
				if (elapsed > 0.0)
					fps = fps * 0.9 + (1.0 / elapsed) * 0.1;

				// Paused: only run the steps requested with '.'
				int steps = stepper.Advance(paused ? 0.0 : elapsed);
				steps += pendingSingleSteps;
				pendingSingleSteps = 0;

				const GameInput input = ReadInput(window);
				const Uint64 simStart = SDL_GetPerformanceCounter();
				for (int i = 0; i < steps; i++)
				{
					GameClock::Step();
					sim.Step(input);
				}

				// Keep showing the last frame that actually ran the simulation
				if (steps > 0)
				{
					info.stepsThisFrame = steps;
					info.simMs = static_cast<double>(SDL_GetPerformanceCounter() - simStart) * 1000.0 / counterFreq;
				}
				info.fps = fps;
				info.paused = paused;
				info.timeScale = TimeScales[timeScaleIndex];

				// Expire the status message
				if (!info.message.empty())
				{
					messageTime -= elapsed;
					if (messageTime <= 0.0) info.message.clear();
				}

				view.DrawScene(sim, info);
				SDL_RenderPresent(renderer);
			}
		}

	private:
		// Keys for exploring the collision code (see the list at the top of this file)
		void ExplorationKey(SDL_Keycode key)
		{
			// 1..7: toggle a Part 11 fix
			if (key >= SDLK_1 && key < SDLK_1 + FixSwitchCount)
			{
				const FixSwitch& f = FixSwitches[key - SDLK_1];
				bool& flag = sim.options.*(f.flag);
				flag = !flag;
				ShowMessage(std::string(f.label) + (flag ? ": ON" : ": OFF (pre-Part 11)") + " - try " + f.level);
				return;
			}

			switch (key)
			{
			case SDLK_8:
				sim.options.crushTest = (sim.options.crushTest == CollisionOptions::CrushTest::Counts)
					? CollisionOptions::CrushTest::Flags : CollisionOptions::CrushTest::Counts;
				ShowMessage(sim.options.crushTest == CollisionOptions::CrushTest::Counts
					? "Crush test: contact counts (repo code)" : "Crush test: flags (article)");
				break;

			case SDLK_9:
			case SDLK_0:
				sim.options.iterations = std::clamp(sim.options.iterations + (key == SDLK_0 ? 1 : -1), 1, CollisionOptions::MaxIterations);
				ShowMessage("Contact solver iterations: " + std::to_string(sim.options.iterations));
				break;

			case SDLK_BACKSPACE:
				sim.options = CollisionOptions();
				ShowMessage("All Part 11 fixes and solver settings restored");
				break;

			case SDLK_C:
				view.showCollision = !view.showCollision;
				sim.captureDebug = view.showCollision;
				break;

			case SDLK_F1:
				view.showFixes = !view.showFixes;
				break;

			case SDLK_P:
				paused = !paused;
				stepper.Reset();
				break;

			case SDLK_PERIOD:
				if (paused) pendingSingleSteps++;
				break;

			case SDLK_MINUS:
			case SDLK_EQUALS:
				timeScaleIndex = std::clamp(timeScaleIndex + (key == SDLK_MINUS ? 1 : -1), 0, TimeScaleCount - 1);
				stepper.SetTimeScale(TimeScales[timeScaleIndex]);
			{
				char msg[32];
				std::snprintf(msg, sizeof(msg), "Speed x%g", TimeScales[timeScaleIndex]);
				ShowMessage(msg);
			}
				break;

			default:
				break;
			}
		}

		// Load a level, keeping the current one if it fails
		bool Load(const fs::path& path)
		{
			if (!sim.LoadLevel(path.string(), GameRenderer::ResolutionY))
			{
				SDL_Log("Failed to load level %s: %s", path.string().c_str(), sim.loadError.c_str());
				ShowMessage("Can't load " + path.filename().string() + ": " + sim.loadError);
				return false;
			}

			current = path;
			SDL_Log("Loaded level %s: %zu objects, player start (%g, %g)", path.string().c_str(),
				sim.worldGeometry.size(), sim.playerStartX, sim.playerStartY);

			view.LoadLevelImages(sim);

			// Don't try to catch up on the time spent loading
			stepper.Reset();
			lastCounter = SDL_GetPerformanceCounter();

			UpdateTitle();
			return true;
		}

		// Load the next/previous level in the folder, skipping any that fail
		void Cycle(int direction)
		{
			if (levels.empty()) return;

			int index = static_cast<int>(std::find(levels.begin(), levels.end(), current) - levels.begin());
			const int n = static_cast<int>(levels.size());
			if (index >= n) index = (direction > 0) ? -1 : 0;   // current level isn't in the list

			for (int tries = 0; tries < n; tries++)
			{
				index = ((index + direction) % n + n) % n;
				if (Load(levels[index]))
				{
					ShowMessage(levels[index].filename().string());
					return;
				}
			}
		}

		void UpdateTitle()
		{
			std::string title = "SimplePlatformer - " + current.filename().string();
			const auto it = std::find(levels.begin(), levels.end(), current);
			if (it != levels.end())
				title += " (" + std::to_string(it - levels.begin() + 1) + "/" + std::to_string(levels.size()) + ")";
			SDL_SetWindowTitle(window, title.c_str());
		}

		void ShowMessage(const std::string& message)
		{
			info.message = message;
			messageTime = MessageSeconds;
		}

		SDL_Window* window;
		SDL_Renderer* renderer;
		fs::path root;

		std::vector<fs::path> levels;
		fs::path current;

		PlatformerSim sim;
		GameRenderer view;
		FixedStepper stepper;
		FrameInfo info;

		Uint64 lastCounter = 0;
		double fps = 0.0;
		double messageTime = 0.0;

		// Exploration time controls
		bool paused = false;
		int pendingSingleSteps = 0;
		int timeScaleIndex = 0;
	};
}

int main(int argc, char* args[])
{
	SDL_SetHint(SDL_HINT_RENDER_DRIVER, "direct3d11");

	if (!SDL_Init(SDL_INIT_VIDEO))
	{
		SDL_Log("SDL could not initialize! SDL Error: %s", SDL_GetError());
		return 1;
	}

	const fs::path root = FindDataRoot();
	const fs::path firstLevel = (argc > 1) ? fs::path(args[1]) : root / "simplelevels" / "level1.ssf";

	SDL_Window* window = nullptr;
	SDL_Renderer* renderer = nullptr;
	if (!SDL_CreateWindowAndRenderer("SimplePlatformer", GameRenderer::ResolutionX, GameRenderer::ResolutionY, SDL_WINDOW_RESIZABLE, &window, &renderer))
	{
		SDL_Log("Window/renderer could not be created! SDL Error: %s", SDL_GetError());
		SDL_Quit();
		return 1;
	}

	// Always draw at 640x480 and let SDL scale it to the window
	SDL_SetRenderLogicalPresentation(renderer, GameRenderer::ResolutionX, GameRenderer::ResolutionY, SDL_LOGICAL_PRESENTATION_LETTERBOX);
	SDL_SetRenderVSync(renderer, 1);

	int result = 0;
	{
		App app(window, renderer, root);
		if (app.Start(firstLevel))
		{
			app.Run();
		}
		else
		{
			const std::string msg = "Failed to load level " + firstLevel.string();
			SDL_ShowSimpleMessageBox(SDL_MESSAGEBOX_ERROR, "SimplePlatformer", msg.c_str(), window);
			result = 1;
		}
	}

	SDL_DestroyRenderer(renderer);
	SDL_DestroyWindow(window);
	SDL_Quit();
	return result;
}
