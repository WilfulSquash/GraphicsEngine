#include "Engine.h"
#include "Core/File.h"
#include "Framework/Scene.h"
#include "Resources/ResourceManager.h"

//#define RTT
#define POSTPROCESS

using namespace nu;

int main(){

    SetWorkingDirectory("Assets");

    // INITIALIZATION
    Engine::Instance().Initialize();
	auto& renderer = Engine::Instance().GetRenderer();

	auto colorTexture = std::make_shared<Texture>();
    colorTexture->Create(
        renderer.GetWidth(),
        renderer.GetHeight(),
		SDL_GPU_TEXTUREFORMAT_R8G8B8A8_UNORM,
        SDL_GPU_TEXTUREUSAGE_COLOR_TARGET | SDL_GPU_TEXTUREUSAGE_SAMPLER,
        renderer
    );

	Resources().AddResource("render_texture", colorTexture);

    auto depthTexture = std::make_shared<Texture>();
    depthTexture->Create(
        renderer.GetWidth(),
        renderer.GetHeight(),
        SDL_GPU_TEXTUREFORMAT_D32_FLOAT,
        SDL_GPU_TEXTUREUSAGE_DEPTH_STENCIL_TARGET,
        renderer
    );

    Scene scene;
	scene.Load("scenes/scene-skybox.json");


    // MAIN LOOP
    bool quit = false;
    while (!quit) {
        // UPDATE
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
			Engine::Instance().GetEditor().ProcessEvent(event);
            if (event.type == SDL_EVENT_QUIT) {quit = true;}
            if (event.type == SDL_EVENT_KEY_DOWN && event.key.scancode == SDL_SCANCODE_ESCAPE){quit = true;}
        }

        // ENGINE
        Engine::Instance().Update();
        float dt = Engine::Instance().GetTime().GetDeltaTime();
        float time = Engine::Instance().GetTime().GetTime();

        //SCENE
		scene.Update(dt);

        //Editor
		Engine::Instance().GetEditor().BeginFrame();
        Engine::Instance().GetEditor().Update(scene);

        // RENDER

#ifdef RTT
        // RENDER
        if (renderer.BeginFrame()) {

            // Get cameras and cube
            auto cameraA = scene.GetActorByName("CameraA");
            auto cameraB = scene.GetActorByName("CameraB");
            auto cube = scene.GetActorByName("Cube");

            // Save original activation states
            bool cameraAActive = cameraA->IsActive();
            bool cameraBActive = cameraB->IsActive();
            bool cubeActive = cube->IsActive();

            // FIRST PASS: RENDER TO TEXTURE

            // Temporarily switch to Camera B
            cameraA->SetActive(false);
            cameraB->SetActive(true);

            // Hide cube while rendering its texture
            cube->SetActive(false);

            renderer.BeginRenderPass(*colorTexture, *depthTexture);

            scene.Draw(renderer);

            renderer.EndRenderPass();


            // SECOND PASS: RENDER TO SCREEN

            // Restore original camera states
            cameraA->SetActive(cameraAActive);
            cameraB->SetActive(cameraBActive);

            // Restore cube
            cube->SetActive(cubeActive);

            renderer.BeginRenderPass();

            scene.Draw(renderer);

            renderer.EndRenderPass();

            // Draw editor
            Engine::Instance().GetEditor().Draw(renderer);

            renderer.EndFrame();
        }

#elif defined(POSTPROCESS)

        if (renderer.BeginFrame()) {

            auto postProcess = scene.GetActorByName("PostProcess");

            // FIRST PASS: Render the normal scene to the texture.
            // PostProcess remains inactive during this pass.
            renderer.BeginRenderPass(*colorTexture, *depthTexture);

            scene.Draw(renderer);

            renderer.EndRenderPass();

            // SECOND PASS: Render the postprocessed texture to the screen.
            renderer.BeginRenderPass();

            postProcess->SetActive(true);
            postProcess->Draw(renderer);
            postProcess->SetActive(false);

            renderer.EndRenderPass();

            // Draw editor
            Engine::Instance().GetEditor().Draw(renderer);

            renderer.EndFrame();
        }

        
#else
        if (renderer.BeginFrame()) {
            renderer.BeginRenderPass();

            scene.Draw(renderer);

            renderer.EndRenderPass();
            Engine::Instance().GetEditor().Draw(renderer);

            renderer.EndFrame();
        }
#endif
    }
    
    // SHUTDOWN
    Engine::Instance().Shutdown();    

    return 0;
}

