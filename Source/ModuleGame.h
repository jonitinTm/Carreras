#pragma once

#include "Globals.h"
#include "Module.h"

#include "p2Point.h"

#include "raylib.h"
#include <vector>

class PhysBody;
class PhysicEntity;
class Car;

enum GameState
{
	MENU,
	PLAYING
};

class ModuleGame : public Module
{
public:
	ModuleGame(Application* app, bool start_enabled = true);
	~ModuleGame();
	void DrawHUD();
	bool Start();

	update_status PreUpdate();
	update_status Update();
	bool CleanUp();

	void OnCollision(PhysBody* bodyA, PhysBody* bodyB) override;

	void DestroyEntity(PhysicEntity* entity);
	void DestroyAllEntities();

	// --- CARRERA ---
	void ResetRace();
	bool race_started = false;
	bool race_finished = false;
	float race_time = 0.0f;
	float best_time = 0.0f;
	bool has_best = false;

	// Vueltas
	int current_lap = 0;
	int total_laps = 2;
	bool can_count_lap = false;

public:

	std::vector<PhysicEntity*> entities;

	Texture2D circle = {};
	Texture2D box = {};
	Texture2D rick = {};
	Texture2D car = {};
	Texture2D track = {};
	Texture2D portada = {};

	uint32 bonus_fx;

	vec2<int> ray;
	bool ray_on;

	GameState state = MENU;

	PhysBody* sensor;
	PhysBody* finish_sensor = NULL;

	PhysBody* walls = NULL;
	PhysBody* walls_inner = NULL;

	float camera_smooth = 0.1f;

	Car* player = NULL;

	std::vector<PhysBody*> bodies_to_destroy;
};