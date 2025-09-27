#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3/SDL_events.h>
//#include <SDL3_image/SDL_image.h>
//Screen dimension constants
const int SCREEN_WIDTH = 640;
const int SCREEN_HEIGHT = 480;

//The window we'll be rendering to
static SDL_Window* gWindow = NULL;

//The window renderer
static SDL_Renderer* gRenderer = NULL;

//Current displayed texture
static SDL_Texture* gTexture = NULL;

/// <summary>
/// 
/// </summary>
/// <param name="argc"></param>
/// <param name="args"></param>
/// <returns></returns>

int main(int argc, char* args[])
{
	SDL_SetHint(SDL_HINT_RENDER_DRIVER, "direct3d11");

	//Initialize SDL
	if (!SDL_Init(SDL_INIT_VIDEO))//|SDL_INIT_EVENTS|SDL_INIT_TIMER
	{
		SDL_Log("SDL could not initialize! SDL Error: %s\n", SDL_GetError());
	}
	else
	{
		//Create window and renderer
		if (!SDL_CreateWindowAndRenderer("SDL Tutorial", SCREEN_WIDTH, SCREEN_HEIGHT, 0, &gWindow, &gRenderer))
		{
			SDL_Log("Renderer could not be created! SDL Error: %s\n", SDL_GetError());
		}
		else
		{
			//Initialize renderer color
			SDL_SetRenderDrawColor(gRenderer, 0xFF, 0xFF, 0xFF, 0xFF);
		}
	}

	//Main loop flag
	bool quit = false;

	//Event handler
	SDL_Event e;

	//While application is running
	while (!quit)
	{
		//Handle events on queue
		while (SDL_PollEvent(&e) != 0)
		{
			//User requests quit
			if (e.type == SDL_EVENT_QUIT)
			{
				quit = true;
			}
		}

		//Clear screen
		SDL_RenderClear(gRenderer);

		//Update screen
		SDL_RenderPresent(gRenderer);

	}

	//Free resources and close SDL

	//Destroy window	
	SDL_DestroyRenderer(gRenderer);
	SDL_DestroyWindow(gWindow);
	gWindow = NULL;
	gRenderer = NULL;

	//Quit SDL subsystems

	SDL_Quit();
	return 0;
}