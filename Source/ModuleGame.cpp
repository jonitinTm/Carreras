#include "Globals.h"
#include "Application.h"
#include "ModuleRender.h"
#include "ModuleGame.h"
#include "ModuleAudio.h"
#include "ModulePhysics.h"

#include <algorithm>
#include <cstdlib>


//Para dibujar el circuito 3 veces mas grande
const int TRACK_SCALE = 3;

//mapa
static const int map_border[] = {
	170, 29,   170, 156,   70, 157,   70, 442,   191, 442,   191, 363,
	270, 362,  271, 382,   292, 382,  293, 404,  315, 404,   316, 427,
	336, 427,  337, 446,   358, 446,  359, 464,  468, 464,   468, 351,
	439, 351,  438, 331,   413, 331,  412, 310,  394, 309,   394, 288,
	351, 287,  352, 282,   468, 282,  468, 143,  401, 143,   400, 110,
	315, 110,  315, 135,   303, 136,  302, 29
};


static const int map_inner[] = {
	233, 89,   233, 161,   223, 162,   224, 242,   268, 242,   315, 195,
	359, 196,   360, 206,   381, 206,   382, 214,   402, 214,   402, 225,
	309, 225,   295, 239,   295, 288,   400, 393,   400, 396,   393, 403,
	383, 405,   223, 245,   141, 246,   141, 382,   130, 382,   130, 226,
	170, 226,   171, 211,   220, 210,   220, 158,   230, 157,   230, 89
};


//paret de dentrop




// Base class for everything in the scene that has a physics body
class PhysicEntity
{
protected:

	PhysicEntity(PhysBody* _body)
		: body(_body)
	{

	}

public:
	virtual ~PhysicEntity() = default;

	// Draw the entity at the position of its body
	virtual void Update() = 0;

public:
	PhysBody* body;
};

class Circle : public PhysicEntity
{
public:
	Circle(ModulePhysics* physics, int _x, int _y, Texture2D _texture)
		: PhysicEntity(physics->CreateCircle(_x, _y, 25))
		, texture(_texture)
	{

	}

	void Update() override
	{
		int x, y;
		body->GetPosition(x, y);

		// Red when the mouse is inside the body
		Color tint = body->Contains(GetMouseX(), GetMouseY()) ? RED : WHITE;

		// Box2D positions are the center of the body: draw the texture around its center
		Rectangle source = { 0.0f, 0.0f, (float)texture.width, (float)texture.height };
		Rectangle dest = { (float)x, (float)y, (float)texture.width, (float)texture.height };
		Vector2 origin = { (float)texture.width / 2.0f, (float)texture.height / 2.0f };
		DrawTexturePro(texture, source, dest, origin, body->GetRotation() * RAD2DEG, tint);
	}

private:
	Texture2D texture;
};

class Box : public PhysicEntity
{
public:
	Box(ModulePhysics* physics, int _x, int _y, Texture2D _texture)
		: PhysicEntity(physics->CreateRectangle(_x, _y, 50, 25))
		, texture(_texture)
	{

	}

	void Update() override
	{
		int x, y;
		body->GetPosition(x, y);

		Color tint = body->Contains(GetMouseX(), GetMouseY()) ? RED : WHITE;

		Rectangle source = { 0.0f, 0.0f, (float)texture.width, (float)texture.height };
		Rectangle dest = { (float)x, (float)y, (float)texture.width, (float)texture.height };
		Vector2 origin = { (float)texture.width / 2.0f, (float)texture.height / 2.0f };
		DrawTexturePro(texture, source, dest, origin, body->GetRotation() * RAD2DEG, tint);
	}

private:
	Texture2D texture;
};




//NUEVO Creacion de la clase de Car
class Car : public PhysicEntity
{

public:

	Car(ModulePhysics* physics, int _x, int _y, Texture2D _texture)
		: PhysicEntity(physics->CreateRectangle(_x, _y, 10, 20))
		, texture(_texture)
	{
		body->body->SetGravityScale(0.0f);
	}

	float GetNitro() const { return nitro; }
	bool EstaUsandoNitro() const { return nitro_activo; }


	void Update() override
	{

		// NUEVO -C Vamos a hacer que al chocar pierda velocidad
// Cogemos el cuerpo fisico del coche
		b2Body* car_body = body->body;
		float mass = car_body->GetMass();

		//Direcciones del coche
		b2Vec2 forward = car_body->GetWorldVector(b2Vec2(0.0f, -1.0f));
		b2Vec2 right = car_body->GetWorldVector(b2Vec2(1.0f, 0.0f));

		//Velocidad real del coche Uwu
		b2Vec2 velocity = car_body->GetLinearVelocity();

		float forward_speed = b2Dot(velocity, forward);
		float sideways_speed = b2Dot(velocity, right);
		float speed = velocity.Length();

		//Freno de mano
		bool handbrake = IsKeyDown(KEY_LEFT_SHIFT);

		// --- NITRO (barra espaciadora) ---
		bool quiere_nitro = IsKeyDown(KEY_SPACE) && nitro > 0.0f;
		nitro_activo = quiere_nitro;

		float top = max_speed;

		if (quiere_nitro)
		{
			top *= 1.6f;                       // más velocidad máxima
			nitro -= 40.0f * GetFrameTime();   // gasta nitro
			if (nitro < 0.0f) nitro = 0.0f;
		}
		else
		{
			nitro += 15.0f * GetFrameTime();   // recarga poco a poco
			if (nitro > 100.0f) nitro = 100.0f;
		}

		//Rozamiento natural del coche
		float acceleration = -0.8f * forward_speed;

		//Frenado y marcha atras
		if (IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S))
		{
			acceleration = b2Clamp(
				(-2.0f - forward_speed) * 4.0f,
				-16.0f, 6.0f);
		}

		//Aceleracion
		else if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W))
		{
			acceleration = b2Clamp(
				(top - forward_speed) * 3.0f,
				-10.0f, 10.0f);
		}

		//El freno de mano reduce la velocidad
		if (handbrake)
		{
			acceleration -= b2Clamp(
				forward_speed * 2.0f, -4.0f, 4.0f);
		}

		//Para no atorpecer UwU o algo ns lo que diga el jonatan
		car_body->ApplyForceToCenter(
			(mass * acceleration) * forward, true);

		//-UWU End C

		//Nuestro giro (Uwu Giro) -C

		float turn = 0.0f;

		if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) turn = -1.0f;
		if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) turn = 1.0f;

		//Evitamos girar estando parados
		float low_speed = b2Clamp(
			b2Abs(forward_speed) / 2.0f, 0.0f, 1.0f);

		//A mayor velocidad, mas dificil girar
		float high_speed = 1.0f / (1.0f + speed / 5.0f);

		//Invertimos el giro en marcha atras
		float direction = forward_speed < 0.0f ? -1.0f : 1.0f;

		//El freno de mano facilita la rotacion
		if (handbrake) turn *= 1.25f;

		//Velocidad angular deseada
		float target_turn =
			turn * 3.0f * low_speed * high_speed * direction;

		//Aplicamos el giro progresivamente
		float angular_acceleration = b2Clamp(
			(target_turn - car_body->GetAngularVelocity()) * 8.0f,
			-8.0f, 8.0f);

		//Aplicamos torque al coche Uwu soy el jonatan o algo
		car_body->ApplyTorque(
			car_body->GetInertia() * angular_acceleration, true);
		//Se divide entre max_speed para que parado no se mueva

		// End-C


		//Realismo para mirar y moverse hacia nuestro morro
		//Starto of the C hohoho		
		float grip = 6.0f;

		//Perdemos agarre al utilizar el freno de mano
		if (handbrake) grip = 2.0f;

		//Fuerza que se opone al derrape
		float side_acceleration = b2Clamp(
			-sideways_speed * 8.0f,
			-grip, grip);

		//Aplicamos la friccion lateral
		car_body->ApplyForceToCenter(
			(mass * side_acceleration) * right, true);
		// -C




		//Queremos que nos dibuje nustro coche

		int x, y;


		//RAD2DEG convertir angulos a radianes
		body->GetPosition(x, y);

		//Vamos a coger su angulo, para poder usarlo 

		float angle = body->GetRotation() * RAD2DEG;



		//Ahora si a dibujar

		Rectangle source = { 0.0f, 0.0f, (float)texture.width, (float)texture.height };
		Rectangle dest = { (float)x, (float)y, 20.0f, 40.0f };
		Vector2 origin = { 10.0f, 20.0f };

		DrawTexturePro(texture, source, dest, origin, angle, WHITE);


	}


private:
	//Vamos a darle los atributos que haran que nuestro yao mcquennnnnn se mueva, dale gassssss!!!!!!!!!!!!!!!!!!

	Texture2D texture;
	float max_speed = 7.0f; //m/s
	float nitro = 100.0f;   // de 0 a 100
	bool nitro_activo = false;

};













class Rick : public PhysicEntity
{
public:
	// Pivot 0, 0
	static constexpr int rick_head[64] = {
		14, 36,
		42, 40,
		40, 0,
		75, 30,
		88, 4,
		94, 39,
		111, 36,
		104, 58,
		107, 62,
		117, 67,
		109, 73,
		110, 85,
		106, 91,
		109, 99,
		103, 104,
		100, 115,
		106, 121,
		103, 125,
		98, 126,
		95, 137,
		83, 147,
		67, 147,
		53, 140,
		46, 132,
		34, 136,
		38, 126,
		23, 123,
		30, 114,
		10, 102,
		29, 90,
		0, 75,
		30, 62
	};

	Rick(ModulePhysics* physics, int _x, int _y, Texture2D _texture)
		: PhysicEntity(physics->CreateChain(_x, _y, rick_head, 64))
		, texture(_texture)
	{

	}

	void Update() override
	{
		int x, y;
		body->GetPosition(x, y);

		// Chains have no volume: Contains() is never true for them
		Color tint = body->Contains(GetMouseX(), GetMouseY()) ? RED : WHITE;

		DrawTextureEx(texture, Vector2{ (float)x, (float)y }, body->GetRotation() * RAD2DEG, 1.0f, tint);
	}

private:
	Texture2D texture;
};














ModuleGame::ModuleGame(Application* app, bool start_enabled) : Module(app, start_enabled)
{
	ray_on = false;
	ray.x = ray.y = 0;
	sensor = NULL;
}

ModuleGame::~ModuleGame()
{
}

// Load assets
bool ModuleGame::Start()
{
	// NUEVO Creamos las paredes, multiplicando los puntos por la escala

	const int border_count = sizeof(map_border) / sizeof(int);
	int border_scaled[border_count];

	for (int i = 0; i < border_count; i++)
	{
		border_scaled[i] = map_border[i] * TRACK_SCALE;
	}

	walls = App->physics->CreateChain(0, 0, border_scaled, border_count);


	//hacemos lo mismo para la paret del centor
	const int inner_count = sizeof(map_inner) / sizeof(int);
	int inner_scaled[inner_count];

	for (int i = 0; i < inner_count; i++)
		inner_scaled[i] = map_inner[i] * TRACK_SCALE;

	walls_inner = App->physics->CreateChain(0, 0, inner_scaled, inner_count);

	LOG("Loading Intro assets");
	bool ret = true;

	App->renderer->camera.x = App->renderer->camera.y = 0;

	circle = LoadTexture("Assets/wheel.png");
	box = LoadTexture("Assets/crate.png");
	rick = LoadTexture("Assets/rick_head.png");
	car = LoadTexture("Assets/CAR.png");
	SetTextureFilter(car, TEXTURE_FILTER_POINT);

	portada = LoadTexture("Assets/portada.png");
	nitro_efecto = LoadTexture("Assets/nitro.png");

	bonus_fx = App->audio->LoadFx("Assets/bonus.wav");



	//meter las textura

	track = LoadTexture("Assets/circuito.png");
	//El resto lo ponemos verde
	App->renderer->SetBackgroundColor(Color{ 62, 119, 41, 255 });

	/*
	// Sensor at the bottom of the screen
	sensor = App->physics->CreateRectangleSensor(SCREEN_WIDTH / 2, SCREEN_HEIGHT, SCREEN_WIDTH / 2, 25);
	sensor->listener = this;
	*/

	//NUEVO Vamos a dibujar el coche en el centro, le damos su cuerpo y cordenadas
	//Y obvio lo añadimos a la lista de entities y ya se regula, por el codigo que tenemos en el update

	//Creamos el player en la meta
	player = new Car(App->physics, 108 * TRACK_SCALE, 270 * TRACK_SCALE, car);
	entities.push_back(player);


	//ponemos la camara al jugador al empezar
	int x, y;
	player->body->GetPosition(x, y);
	App->renderer->camera2d.target = { (float)x, (float)y };

	// Sensor de meta
	finish_sensor = App->physics->CreateRectangleSensor(108 * TRACK_SCALE, 330 * TRACK_SCALE, 30, 15);
	finish_sensor->listener = this;

	return ret;
}



// logica del movimiento de la camara

update_status ModuleGame::PreUpdate()
{

	//por si no existe el player, no haga nada
	if (player == NULL || state == MENU)
	{
		return UPDATE_CONTINUE;
	}

	//cogemos nuestra camara y la llamamos cam (Obviamente cojemos su referencia)
	Camera2D& cam = App->renderer->camera2d;

	//creamos variables y le asignamos el valos de donde esta el player

	//las rellenamos con el GetPosition

	int car_x, car_y;
	player->body->GetPosition(car_x, car_y);

	//movemos la camara alrededor de player

	cam.target.x += (car_x - cam.target.x) * camera_smooth;

	cam.target.y += (car_y - cam.target.y) * camera_smooth;

	//definimos todo para saber los extremos del mapa
	float map_w = (SCREEN_WIDTH * TRACK_SCALE);

	float map_h = (SCREEN_HEIGHT * TRACK_SCALE);


	float half_view_w = (SCREEN_WIDTH / 2.0f) / cam.zoom;

	float half_view_h = (SCREEN_HEIGHT / 2.0f) / cam.zoom;



	// con el b2clamp lo restingimos a unos valores que queremos, sin pasarse de los limite que ponemos

	cam.target.x = b2Clamp(cam.target.x, half_view_w, map_w - half_view_w);

	cam.target.y = b2Clamp(cam.target.y, half_view_h, map_h - half_view_h);

	return UPDATE_CONTINUE;







}


// Unload assets
bool ModuleGame::CleanUp()
{
	LOG("Unloading Intro scene");

	DestroyAllEntities();

	player = NULL;

	App->physics->DestroyBody(sensor);
	sensor = NULL;

	App->physics->DestroyBody(finish_sensor);
	finish_sensor = NULL;

	//Destruimos nuestras paredes
	App->physics->DestroyBody(walls);
	walls = NULL;

	App->physics->DestroyBody(walls_inner);
	walls_inner = NULL;

	//Eliminamos las texturas
	UnloadTexture(circle);
	UnloadTexture(box);
	UnloadTexture(rick);
	UnloadTexture(car);
	UnloadTexture(track);
	UnloadTexture(portada);
	UnloadTexture(nitro_efecto);

	return true;
}



// Update: draw background
update_status ModuleGame::Update()
{
	if (state == MENU) return UPDATE_CONTINUE;

	//Dibujar las texturas, usamos este para poder escalarlo por 3
	DrawTextureEx(track, Vector2{ 0.0f, 0.0f }, 0.0f, (float)TRACK_SCALE, WHITE);


	// Destroy the bodies that touched the sensor
	for (PhysBody* body : bodies_to_destroy)
	{
		for (PhysicEntity* entity : entities)
		{
			if (entity->body == body)
			{
				DestroyEntity(entity);
				break;
			}
		}
	}
	bodies_to_destroy.clear();

	// Top view balls ------------------------------------------------------

	// TODO 1: Every second, create a ball at the left of the screen, at a random height
	// Destroy it after 10 seconds


	// TODO 2: Push each ball to the right with a constant force


	// TODO 3: Random mass for each ball, from 1 kg to 100 kg. Heavier balls are bigger


	// TODO 4: Friction against the floor: static and dynamic
	// Implement it in ModulePhysics::ApplyFriction()


	// TODO 5: S increases the static friction coefficient. Past 1.0, back to 0


	// TODO 6: D increases the dynamic friction coefficient. Past 1.0, back to 0


	// --- LOGICA DE CARRERA ---
	if (player != NULL)
	{
		if (!race_started && !race_finished)
		{
			if (IsKeyDown(KEY_UP) || IsKeyDown(KEY_W) ||
				IsKeyDown(KEY_DOWN) || IsKeyDown(KEY_S) ||
				IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A) ||
				IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D))
			{
				race_started = true;
				race_time = 0.0f;
				current_lap = 0;
				can_count_lap = false;
			}
		}

		if (race_started && !race_finished)
		{
			race_time += GetFrameTime();

			int car_x, car_y;
			player->body->GetPosition(car_x, car_y);

			if (car_y < 300 * TRACK_SCALE)
			{
				can_count_lap = true;
			}
		}

		if (race_finished && IsKeyPressed(KEY_ENTER))
		{
			ResetRace();

			player->body->body->SetTransform(
				b2Vec2(PIXEL_TO_METERS(108 * TRACK_SCALE), PIXEL_TO_METERS(270 * TRACK_SCALE)), 0.0f);
			player->body->body->SetLinearVelocity(b2Vec2(0.0f, 0.0f));
			player->body->body->SetAngularVelocity(0.0f);

			int cx, cy;
			player->body->GetPosition(cx, cy);
			App->renderer->camera2d.target = { (float)cx, (float)cy };
		}
	}

	if (IsKeyPressed(KEY_R))
	{
		ray_on = !ray_on;
		ray.x = GetMouseX();
		ray.y = GetMouseY();
	}

	if (IsKeyPressed(KEY_ONE))
	{
		Circle* c = new Circle(App->physics, GetMouseX(), GetMouseY(), circle);
		c->body->listener = this;
		entities.push_back(c);
	}

	if (IsKeyPressed(KEY_TWO))
	{
		entities.push_back(new Box(App->physics, GetMouseX(), GetMouseY(), box));
	}

	if (IsKeyPressed(KEY_FOUR))
	{
		entities.push_back(new Rick(App->physics, GetMouseX(), GetMouseY(), rick));
	}

	if (IsKeyPressed(KEY_FIVE) && IsTextureReady(car))
	{
		entities.push_back(new Car(App->physics, GetMouseX(), GetMouseY(), car));
	}

	if (IsKeyPressed(KEY_BACKSPACE))
	{
		DestroyAllEntities();
	}

	// Prepare for raycast ------------------------------------------------------

	vec2i mouse;
	mouse.x = GetMouseX();
	mouse.y = GetMouseY();
	int ray_hit = ray.DistanceTo(mouse);

	vec2f normal(0.0f, 0.0f);

	// All draw functions ------------------------------------------------------

	for (PhysicEntity* entity : entities)
	{
		entity->Update();

		// Keep the closest hit
		if (ray_on)
		{
			vec2f hit_normal(0.0f, 0.0f);
			int hit = entity->body->RayCast(ray.x, ray.y, mouse.x, mouse.y, hit_normal.x, hit_normal.y);
			if (hit >= 0 && hit < ray_hit)
			{
				ray_hit = hit;
				normal = hit_normal;
			}
		}
	}

	// TODO 5 and 6: Show both coefficients at the bottom of the screen


	// ray -----------------
	if (ray_on == true)
	{
		vec2f destination((float)(mouse.x - ray.x), (float)(mouse.y - ray.y));
		destination.Normalize();
		destination *= (float)ray_hit;

		DrawLine(ray.x, ray.y, (int)(ray.x + destination.x), (int)(ray.y + destination.y), RED);

		if (normal.x != 0.0f || normal.y != 0.0f)
		{
			DrawLine((int)(ray.x + destination.x), (int)(ray.y + destination.y), (int)(ray.x + destination.x + normal.x * 25.0f), (int)(ray.y + destination.y + normal.y * 25.0f), Color{ 100, 255, 100, 255 });
		}
	}

	return UPDATE_CONTINUE;
}

// Circles play bonus_fx when they collide
void ModuleGame::OnCollision(PhysBody* bodyA, PhysBody* bodyB)
{
	// Bodies that touch the sensor are destroyed
	if (bodyA == sensor)
	{
		// Never destroy bodies inside a collision callback: the world is locked
		// Keep them in a list and destroy them in Update()
		if (bodyB != NULL && std::find(bodies_to_destroy.begin(), bodies_to_destroy.end(), bodyB) == bodies_to_destroy.end())
			bodies_to_destroy.push_back(bodyB);
		return;
	}

	if (bodyB == sensor)
		return;

	if (bodyA == finish_sensor || bodyB == finish_sensor)
	{
		if (race_started && !race_finished && can_count_lap)
		{
			current_lap++;
			can_count_lap = false;

			if (current_lap >= total_laps)
			{
				race_finished = true;

				if (!has_best || race_time < best_time)
				{
					best_time = race_time;
					has_best = true;
				}
			}
		}
		return;
	}

	App->audio->PlayFx(bonus_fx);
}

void ModuleGame::DestroyEntity(PhysicEntity* entity)
{
	entities.erase(std::find(entities.begin(), entities.end(), entity));
	App->physics->DestroyBody(entity->body);
	delete entity;
}

void ModuleGame::DestroyAllEntities()
{
	for (PhysicEntity* entity : entities)
	{
		App->physics->DestroyBody(entity->body);
		delete entity;
	}
	entities.clear();

	bodies_to_destroy.clear();

	player = NULL;
}

void ModuleGame::ResetRace()
{
	race_started = false;
	race_finished = false;
	race_time = 0.0f;
	current_lap = 0;
	can_count_lap = false;
}

void ModuleGame::DrawHUD()
{
	if (state == MENU)
	{
		Rectangle src = { 0.0f, 0.0f, (float)portada.width, (float)portada.height };
		Rectangle dst = { 0.0f, 0.0f, (float)SCREEN_WIDTH, (float)SCREEN_HEIGHT };
		DrawTexturePro(portada, src, dst, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);

		int btn_w = 240;
		int btn_h = 60;
		int btn_x = (SCREEN_WIDTH / 2) - (btn_w / 2);
		int btn_y = (SCREEN_HEIGHT / 2) - (btn_h / 2) - 40;

		bool hover_play = (GetMouseX() >= btn_x && GetMouseX() <= btn_x + btn_w &&
			GetMouseY() >= btn_y && GetMouseY() <= btn_y + btn_h);

		DrawRectangle(btn_x, btn_y, btn_w, btn_h, hover_play ? RED : DARKGRAY);
		DrawRectangleLines(btn_x, btn_y, btn_w, btn_h, WHITE);
		DrawText("PLAY", btn_x + 80, btn_y + 18, 30, WHITE);

		int exit_x = btn_x;
		int exit_y = btn_y + btn_h + 20;

		bool hover_exit = (GetMouseX() >= exit_x && GetMouseX() <= exit_x + btn_w &&
			GetMouseY() >= exit_y && GetMouseY() <= exit_y + btn_h);

		DrawRectangle(exit_x, exit_y, btn_w, btn_h, hover_exit ? RED : DARKGRAY);
		DrawRectangleLines(exit_x, exit_y, btn_w, btn_h, WHITE);
		DrawText("EXIT", exit_x + 85, exit_y + 18, 30, WHITE);

		if ((hover_play && IsMouseButtonPressed(MOUSE_BUTTON_LEFT)) || IsKeyPressed(KEY_ENTER) || IsKeyPressed(KEY_SPACE))
		{
			state = PLAYING;
			race_started = false;
			race_finished = false;
			race_time = 0.0f;
			current_lap = 0;
			can_count_lap = false;
			App->audio->PlayFx(bonus_fx);
		}

		if (hover_exit && IsMouseButtonPressed(MOUSE_BUTTON_LEFT))
		{
			exit(0);
		}

		return;
	}

	if (player == NULL) return;

	// --- EFECTO DE NITRO A PANTALLA COMPLETA ---
	if (player->EstaUsandoNitro() && IsTextureReady(nitro_efecto))
	{
		Rectangle src_nitro = { 0.0f, 0.0f, (float)nitro_efecto.width, (float)nitro_efecto.height };
		Rectangle dst_nitro = { 0.0f, 0.0f, (float)SCREEN_WIDTH, (float)SCREEN_HEIGHT };
		DrawTexturePro(nitro_efecto, src_nitro, dst_nitro, Vector2{ 0.0f, 0.0f }, 0.0f, WHITE);
	}

	// Barra de nitro
	DrawRectangle(20, 20, 200, 20, DARKGRAY);
	float valor = player->GetNitro();
	DrawRectangle(20, 20, (int)(200 * (valor / 100.0f)), 20, SKYBLUE);
	DrawRectangleLines(20, 20, 200, 20, BLACK);
	DrawText("NITRO", 25, 45, 20, WHITE);

	// Tiempos y vueltas
	char timeText[64];
	sprintf_s(timeText, "TIME: %.2f", race_time);
	DrawText(timeText, 20, 80, 20, WHITE);

	char lapText[64];
	sprintf_s(lapText, "VUELTAS: %d / %d", current_lap, total_laps);
	DrawText(lapText, 20, 105, 20, WHITE);

	if (has_best)
	{
		char bestText[64];
		sprintf_s(bestText, "BEST: %.2f", best_time);
		DrawText(bestText, 20, 130, 20, WHITE);
	}

	if (!race_started && !race_finished)
	{
		DrawText("PRESS W/A/S/D OR ARROWS TO START", 200, 200, 20, YELLOW);
	}

	if (race_finished)
	{
		DrawText("FINISHED!", 300, 180, 30, RED);

		char finalText[64];
		sprintf_s(finalText, "TIME: %.2f", race_time);
		DrawText(finalText, 300, 220, 20, WHITE);

		DrawText("PRESS ENTER TO RESTART", 250, 260, 20, WHITE);
	}
}