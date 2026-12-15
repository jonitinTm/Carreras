#pragma once

#include "Globals.h"
#include "Module.h"

#include "p2Point.h"

#include "raylib.h"
#include <vector>

class PhysBody;
class PhysicEntity;
class Car;

class ModuleGame : public Module
{
public:
	bool race_started = false;
	bool race_finished = false;
	float race_time = 0.0f;
	float race_limit = 60.0f;
	float best_time = 0.0f;
	bool has_best = false;
	ModuleGame(Application* app, bool start_enabled = true);
	~ModuleGame();
	void DrawHUD();
	bool Start();
	//Aqui sera donde moveremos la camara, por eso queremos que se actualize
	update_status PreUpdate();


	update_status Update();
	void ResetRace();

	bool CleanUp();

	void OnCollision(PhysBody* bodyA, PhysBody* bodyB) override;

	void DestroyEntity(PhysicEntity* entity);
	void DestroyAllEntities();

public:

	std::vector<PhysicEntity*> entities;

	Texture2D circle = {};
	Texture2D box = {};
	Texture2D rick = {};
	Texture2D car = {};
	Texture2D track = {};

	uint32 bonus_fx;

	vec2<int> ray;
	bool ray_on;

	// Sensor at the bottom of the screen
	PhysBody* sensor;

	//Vamos a crear un nuevo objeto que seran las paredes
	PhysBody* walls = NULL;
	PhysBody* walls_inner = NULL;
	//Movimiento de la camara
	float camera_smooth = 0.1f;


	//Nuestro coche
	Car* player = NULL;

	std::vector<PhysBody*> bodies_to_destroy;
};
