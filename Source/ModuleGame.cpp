#include "Globals.h"
#include "Application.h"
#include "ModuleRender.h"
#include "ModuleGame.h"
#include "ModuleAudio.h"
#include "ModulePhysics.h"

#include <algorithm>


//Para dibujar el circuito 3 veces mas grande
const int TRACK_SCALE = 3;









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

	Car(ModulePhysics* physics, int _x, int _y) :PhysicEntity(physics->CreateRectangle(_x, _y, 10, 20))
	{
	}


	void Update() override
	{

		// NUEVO Vamos a hacer que al chocar pierda velocidad
		//cojemos la velocidad al chocar
		float real_speed = body->body->GetLinearVelocity().Length();
		if (speed > real_speed) speed = real_speed;





	//Logica de nuetro cochau (movimiento)
		if (IsKeyDown(KEY_UP)) speed += 0.2f;
		if (IsKeyDown(KEY_DOWN)) speed -= 0.3f;
		else speed *= 0.98f;


		//Logica del frno de mano

		bool handbrake = IsKeyDown(KEY_LEFT_SHIFT);

		//
		if (handbrake) speed *= 0.92;








		//NUEVO creamos el turbo

		float top = max_speed;
		if (IsKeyDown(KEY_SPACE)) top = max_speed * 1.6f;


		//Para no tener velocidades insanas las cpamos
		if (speed > top) speed = top;
		//Para no entorpecer el trafico UwU yendo muy rapido en reversa
		if (speed < -2.0f) speed = -2.0f;



		//Nuestro giro

		float turn = 0.0f;
		float friction = 0.0f;

		if (IsKeyDown(KEY_LEFT) || IsKeyDown(KEY_A)) turn = -3.0f ;
		if (IsKeyDown(KEY_RIGHT) || IsKeyDown(KEY_D)) turn = 3.0f;
		//Obviamente no le daremos velocidad lineal, sino que la angula


		if (handbrake) turn *= 1.5f;


		body->body->SetAngularVelocity(turn * speed / max_speed);
		//Se divide entre max_speed para que parado no se mueva




		//Realismo para mirar y moverse hacia nuestro morro
		//Creamos un vector que siempre mira hacia delante alante 
		b2Vec2 Espana = body->body->GetWorldVector(b2Vec2(0.0f, -1.0f));
		//nos movemos en ese espacio del vector, Dentro de su subEspacio (Dios, el poder de las mates)
		body->body->SetLinearVelocity( (speed * Espana) );





		//Queremos que nos dibuje nustro coche

		int x, y;


		//RAD2DEG convertir angulos a radianes
		body->GetPosition(x, y);

		//Vamos a coger su angulo, para poder usarlo 

		float angle = body->GetRotation() * RAD2DEG;




		//Ahora si a dibujar

		Rectangle rect = { (float)x, (float)y, 20.0f, 40.0f };
		Vector2 origin = { 10.0f, 20.0f };

		DrawRectanglePro(rect, origin, angle, GREEN);




		//Dibujar el morro

		Rectangle glass = { x + Espana.x * 8.0f, y + Espana.y * 8.0f, 16.0f, 8.0f };
		Vector2 glass_origin = { 8.0f, 4.0f };
		DrawRectanglePro(glass, glass_origin, angle, SKYBLUE);


	}


private:
	//Vamos a darle los atributos que haran que nuestro yao mcquennnnnn se mueva, dale gassssss!!!!!!!!!!!!!!!!!!


	float speed = 0.0f; //+ hacia delante y - hacia atras UOOOO
	float max_speed = 7.0f; //m/s

};















class Chain : public PhysicEntity
{
public:
	static constexpr int points[24] = {
		-38, 80,
		-44, -54,
		-16, -60,
		-16, -17,
		19, -19,
		19, -79,
		61, -77,
		57, 73,
		17, 78,
		20, 16,
		-25, 13,
		-9, 72
	};

	Chain(ModulePhysics* physics, int _x, int _y)
		: PhysicEntity(physics->CreateChain(_x, _y, points, 24))
	{

	}

	void Update() override
	{
		// No texture: press F1 to see it
	}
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
{}

// Load assets
bool ModuleGame::Start()
{
	// NUEVO Creamos las paredes
	const int border[8] = {
		10,10,
		10, SCREEN_HEIGHT - 10,
		SCREEN_WIDTH - 10, SCREEN_HEIGHT - 10,
		SCREEN_WIDTH - 10, 10
	};
	// NUEVO Creamos la chain y le pasamos nuestro conjunto de puntos en el espacio
	walls = App->physics->CreateChain(0, 0, border, 8);
	LOG("Loading Intro assets");
	bool ret = true;

	App->renderer->camera.x = App->renderer->camera.y = 0;

	circle = LoadTexture("Assets/wheel.png");
	box = LoadTexture("Assets/crate.png");
	rick = LoadTexture("Assets/rick_head.png");

	bonus_fx = App->audio->LoadFx("Assets/bonus.wav");



	//meter las textura

	track = LoadTexture("Assets/circuito.png");
	//El resto lo ponemos verde
	App->renderer->SetBackgroundColor(Color{ 62, 119, 41, 255 });


	// Sensor at the bottom of the screen
	sensor = App->physics->CreateRectangleSensor(SCREEN_WIDTH / 2, SCREEN_HEIGHT, SCREEN_WIDTH / 2, 25);
	sensor->listener = this;


	//NUEVO Vamos a dibujar el coche en el centro, le damos su cuerpo y cordenadas
	//Y obvio lo añadimos a la lista de entities y ya se regula, por el codigo que tenemos en el update
	entities.push_back(new Car(App->physics, SCREEN_WIDTH / 2, SCREEN_HEIGHT / 2));

	return ret;
}



// Unload assets
bool ModuleGame::CleanUp()
{
	LOG("Unloading Intro scene");

	DestroyAllEntities();

	App->physics->DestroyBody(sensor);
	sensor = NULL;


	//Destruimos nuestras paredes
	App->physics->DestroyBody(walls);
	walls = NULL;


	//Eliminamos las texturas
	UnloadTexture(circle);
	UnloadTexture(box);
	UnloadTexture(rick);
	UnloadTexture(track);

	return true;
}



// Update: draw background
update_status ModuleGame::Update()
{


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


	if (IsKeyPressed(KEY_SPACE))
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

	if (IsKeyPressed(KEY_THREE))
	{
		entities.push_back(new Chain(App->physics, GetMouseX(), GetMouseY()));
	}

	if (IsKeyPressed(KEY_FOUR))
	{
		entities.push_back(new Rick(App->physics, GetMouseX(), GetMouseY(), rick));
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
}
