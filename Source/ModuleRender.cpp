#include "Globals.h"
#include "Application.h"
#include "ModuleWindow.h"
#include "ModuleRender.h"
#include <math.h>
#include "ModuleGame.h"

ModuleRender::ModuleRender(Application* app, bool start_enabled) : Module(app, start_enabled)
{
    background = RAYWHITE;




    //NUEVO Construimos la camara
    //Aqui la estamos construyendo de manera estatica, rellenando sus 4 valores
    camera2d.offset = {SCREEN_WIDTH/2.0F, SCREEN_HEIGHT / 2.0f};
    camera2d.target = { SCREEN_WIDTH / 2.0F, SCREEN_HEIGHT / 2.0f };
    camera2d.rotation = 0.0f;
    camera2d.zoom = 1.0f;



}

// Destructor
ModuleRender::~ModuleRender()
{}

// Called before render is available
bool ModuleRender::Init()
{
	LOG("Creating Renderer context");
	bool ret = true;

	return ret;
}

// PreUpdate: clear buffer
update_status ModuleRender::PreUpdate()
{



    //Dibujamos antes de nada las cosas y la camara

    BeginDrawing();
    ClearBackground(background);
    BeginMode2D(camera2d);



	return UPDATE_CONTINUE;
}

// Update: debug camera
update_status ModuleRender::Update()
{
    ClearBackground(background);

    // NOTE: This function setups render batching system for
    // maximum performance, all consecutive Draw() calls are
    // not processed until EndDrawing() is called
  //  BeginDrawing();

	return UPDATE_CONTINUE;
}

// PostUpdate present buffer to screen

update_status ModuleRender::PostUpdate()

{
    //Lo dejamos fijos

    EndMode2D();
    // HUD en coordenadas de pantalla (la camara ya esta desactivada)

    App->scene_intro->DrawHUD();


    EndDrawing();


    return UPDATE_CONTINUE;

}


// Called before quitting
bool ModuleRender::CleanUp()
{
	return true;
}

void ModuleRender::SetBackgroundColor(Color color)
{
	background = color;
}

// Draw to screen
bool ModuleRender::Draw(Texture2D texture, int x, int y, const Rectangle* section, double angle, int pivot_x, int pivot_y) const
{
	bool ret = true;

	float scale = 1.0f;
    Vector2 position = { (float)x, (float)y };
    Rectangle rect = { 0.f, 0.f, (float)texture.width, (float)texture.height };

    if (section != NULL) rect = *section;

    position.x = (float)(x-pivot_x) * scale + camera.x;
    position.y = (float)(y-pivot_y) * scale + camera.y;

	rect.width *= scale;
	rect.height *= scale;

    DrawTextureRec(texture, rect, position, WHITE);

	return ret;
}

bool ModuleRender::DrawText(const char * text, int x, int y, Font font, int spacing, Color tint) const
{
    bool ret = true;

    Vector2 position = { (float)x, (float)y };

    DrawTextEx(font, text, position, (float)font.baseSize, (float)spacing, tint);

    return ret;
}
