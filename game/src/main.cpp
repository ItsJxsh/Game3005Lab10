#include "ea1.cpp"

enum AppState
{
    APP_STATE_BALL_PIT,
    APP_STATE_COLLIDER_TEST,
    APP_STATE_FORCES,
    APP_STATE_ANGRYBIRDS
};

struct BallPit
{
    std::vector<Entity> entities;
    // TODO -- test plane in isolation, then integrate into ball pit
};

struct ColliderTest
{
    std::array<Collider, 4> templates;

    Entity a;
    Entity b;
};

struct Forces
{
    std::vector<Entity> entities;
};

struct AngryBirds
{
    std::vector<Entity> entities;
};

void AppInitBallPit(BallPit* ball_pit);
void AppInitColliderTest(ColliderTest* collider_test);
void AppInitForces(Forces* forces);
void AppInitAngryBirds(AngryBirds* angrybirds);

void AppUpdateColliderTest(ColliderTest* collider_test);
void AppUpdateBallPit(BallPit* ball_pit);
void AppUpdateForces(Forces* forces);
void AppUpdateAngryBirds(AngryBirds* angrybirds);

void AppDrawColliderTest(ColliderTest& collider_test);
void AppDrawBallPit(const BallPit& ball_pit);
void AppDrawForces(const Forces& forces);
void AppDrawAngryBirds(const AngryBirds& angrybirds);


void AppReset(int state, ColliderTest* collider_test, BallPit* ball_pit, Forces* forces, AngryBirds* angrybirds);

Entity CreateBall();

void OnCollisionBall(Entity* self, Entity* other)
{
    Color color = BLANK;
    color.r = GetRandomValue(0, 255);
    color.g = GetRandomValue(0, 255);
    color.b = GetRandomValue(0, 255);
    color.a = 255;
    self->color = color;
    self->collision = true;
    self->collision_count++;

    if (self->collision_count >= 3)
    {
        self->destroy = true;
    }
}

void OnDestroyBall(Entity& self, std::vector<Entity>& entities)
{
    entities.push_back(CreateBall());
}

int main()
{
    InitWindow(800, 800, "Game");
    InitAudioDevice();
    SetTargetFPS(60);

    int state = APP_STATE_BALL_PIT;
    BallPit ball_pit{};
    ColliderTest collider_test{};
    Forces forces{};
    AngryBirds angrybirds{};
    AppReset(state, &collider_test, &ball_pit, &forces, &angrybirds);

    int frame_count = 0;
    while (!WindowShouldClose())
    {
        if (IsKeyPressed(KEY_TAB))
        {
            ++state %= 4;
            AppReset(state, &collider_test, &ball_pit, &forces, &angrybirds);
        }

        if (IsKeyPressed(KEY_R))
        {
            AppReset(state, &collider_test, &ball_pit, &forces, &angrybirds);
        }

        // Don't apply motion until GetFrameTime() is stable
        if (frame_count >= 2)
        {
            switch (state)
            {
            case APP_STATE_BALL_PIT:
                AppUpdateBallPit(&ball_pit);
                break;
            case APP_STATE_COLLIDER_TEST:
                AppUpdateColliderTest(&collider_test);
                break;
            case APP_STATE_FORCES:
                AppUpdateForces(&forces);
                break;
			case APP_STATE_ANGRYBIRDS:
				AppUpdateAngryBirds(&angrybirds);
				break;
            }
        }
        
        BeginDrawing();
        switch (state)
        {
        case APP_STATE_BALL_PIT:
            AppDrawBallPit(ball_pit);
            break;
        case APP_STATE_COLLIDER_TEST:
            AppDrawColliderTest(collider_test);
            break;
        case APP_STATE_FORCES:
            AppDrawForces(forces);
            break;
		case APP_STATE_ANGRYBIRDS:
			AppDrawAngryBirds(angrybirds);
			break;
        }
        EndDrawing();

        frame_count++;
    }

    CloseAudioDevice();
    CloseWindow();
    return 0;
}

void AppUpdateBallPit(BallPit* ball_pit)
{
    std::vector<Entity>& entities = ball_pit->entities;

    float dt = GetFrameTime();
    static float spawn_timer = 0.0f;
    spawn_timer += dt;


    if (spawn_timer >= 0.5f)
    {
        spawn_timer = 0.0f;
        Entity new_ball = CreateBall();
        entities.push_back(new_ball);
    }

    for (Entity& e : ball_pit->entities)
    {
        e.collision = false;
        EntityUpdate(e, dt);
    }

    std::vector<EntityHit> hits = WorldDetectCollisions(ball_pit->entities);
    WorldResolveCollisions(hits);

    for (size_t i = 0; i < entities.size();)
    {
        if (entities[i].destroy)
        {
            Entity ballToDestroy = entities[i];
            entities[i] = entities.back();
            entities.pop_back();

            if (ballToDestroy.on_destroy != nullptr)
            {
                ballToDestroy.on_destroy(ballToDestroy, entities);
            }
        }
        else
        {
            ++i;
        }
    }
}

Entity CreateBall()
{
    Entity ball{};
    Vector2 dir = Vector2Rotate(Vector2UnitX, GetRandomValue(0, 360) * DEG2RAD);
    ball.pos = { GetScreenWidth() * 0.5f, GetScreenHeight() * 0.5f };
    ball.pos += dir * 50.0f;
    ball.vel = dir * 150.0f;
    ball.collider.type = COLLIDER_TYPE_CIRCLE;
    ball.collider.circle.radius = 10.0f;
    ball.color.r = GetRandomValue(0, 255);
    ball.color.g = GetRandomValue(0, 255);
    ball.color.b = GetRandomValue(0, 255);
    ball.color.a = 255;
    ball.collision_count = 0;
    ball.mass_inverse = 1.0f;
    ball.gravity_scale = 0.0f;
    ball.coeff_restitution = 1.0f;
    ball.on_collision = OnCollisionBall;
    ball.on_destroy = OnDestroyBall;

    return ball;
}

void AppInitBallPit(BallPit* ball_pit)
{
    ball_pit->entities.clear();

    //{
    //    Entity left;
    //}
    Entity topPlane{};
    topPlane.pos = { 400.0f, 0.0f };
    topPlane.collider.type = COLLIDER_TYPE_PLANE;
    topPlane.collider.plane.normal = { 0.0f, 1.0f };
    topPlane.coeff_restitution = 1.0f;
        

    Entity bottomPlane{};
    bottomPlane.pos = { 400.0f, (float)GetScreenHeight() };
    bottomPlane.collider.type = COLLIDER_TYPE_PLANE;
    bottomPlane.collider.plane.normal = { 0.0f, -1.0f };
    bottomPlane.coeff_restitution = 1.0f;

    Entity leftPlane{};
    leftPlane.pos = { 0.0f, 400.0f };
    leftPlane.collider.type = COLLIDER_TYPE_PLANE;
    leftPlane.collider.plane.normal = { 1.0f, 0.0f };
    leftPlane.coeff_restitution = 1.0f;

    Entity rightPlane{};
    rightPlane.pos = { (float)GetScreenWidth(), 400.0f };
    rightPlane.collider.type = COLLIDER_TYPE_PLANE;
    rightPlane.collider.plane.normal = { -1.0f, 0.0f };
    rightPlane.coeff_restitution = 1.0f;

    ball_pit->entities.push_back(topPlane);
    ball_pit->entities.push_back(bottomPlane);
    ball_pit->entities.push_back(leftPlane);
    ball_pit->entities.push_back(rightPlane);


}

void AppInitColliderTest(ColliderTest* collider_test)
{
    collider_test->templates[COLLIDER_TYPE_CIRCLE].circle.radius = 20.0f;
    collider_test->templates[COLLIDER_TYPE_AABB].aabb.half_extents = { 40.0f, 20.0f };
    collider_test->templates[COLLIDER_TYPE_CAPSULE].capsule.radius = 10.0f;
    collider_test->templates[COLLIDER_TYPE_CAPSULE].capsule.half_length = 80.0f;
    collider_test->templates[COLLIDER_TYPE_CAPSULE].capsule.direction = Vector2Rotate(Vector2UnitX, -30.0f * DEG2RAD);

    collider_test->templates[COLLIDER_TYPE_CIRCLE].type = COLLIDER_TYPE_CIRCLE;
    collider_test->templates[COLLIDER_TYPE_AABB].type = COLLIDER_TYPE_AABB;
    collider_test->templates[COLLIDER_TYPE_CAPSULE].type = COLLIDER_TYPE_CAPSULE;

    Entity& a = collider_test->a;
    Entity& b = collider_test->b;
    a.collider = collider_test->templates[COLLIDER_TYPE_AABB];
    b.collider = collider_test->templates[COLLIDER_TYPE_CAPSULE];
    a.pos = { GetScreenWidth() * 0.25f, GetScreenHeight() * 0.5f };
    b.pos = { GetScreenWidth() * 0.75f, GetScreenHeight() * 0.5f };
}

void AppInitForces(Forces* forces)
{
    forces->entities.clear();

    {
        Entity plane{};
        plane.pos = { 400.0f, 600.0f };
        plane.color = GRAY;

        plane.collider.type = COLLIDER_TYPE_PLANE;
        //plane.collider.plane.normal = Vector2UnitY * -1.0f;
        plane.collider.plane.normal = Vector2Rotate(Vector2UnitX, -60.0f * DEG2RAD);

        forces->entities.push_back(plane);
    }

    {
        Entity light{};
        light.pos = { GetScreenWidth() * 0.25f, GetScreenHeight() * 0.5f };
    
        light.gravity_scale = 1.0f;
        light.mass_inverse = 1.0f / 1.0f;
    
        light.collider.type = COLLIDER_TYPE_CIRCLE;
        light.collider.circle.radius = 20.0f;
    
        forces->entities.push_back(light);
    }

    {
        Entity medium{};
        medium.pos = { GetScreenWidth() * 0.5f, GetScreenHeight() * 0.5f };

        medium.gravity_scale = 1.0f;
        medium.mass_inverse = 1.0f / 2.0f;

        medium.collider.type = COLLIDER_TYPE_CIRCLE;
        medium.collider.circle.radius = 20.0f;

        forces->entities.push_back(medium);
    }

    {
        Entity heavy{};
        heavy.pos = { GetScreenWidth() * 0.75f, GetScreenHeight() * 0.5f };
    
        heavy.gravity_scale = 1.0f;
        heavy.mass_inverse = 1.0f / 5.0f;
    
        heavy.collider.type = COLLIDER_TYPE_CIRCLE;
        heavy.collider.circle.radius = 20.0f;
    
        forces->entities.push_back(heavy);
    }

    Vector2 launch_force = Vector2UnitY * -10000.0f;
    for (Entity& entity : forces->entities)
        entity.force = launch_force;
}

void AppUpdateColliderTest(ColliderTest* test)
{
    Entity& a = test->a;
    Entity& b = test->b;
    b.pos = GetMousePosition();

    Vector2 mtv = Vector2Zeros;
    CollisionFunc func = COLLISION_TABLE[a.collider.type][b.collider.type];
    bool collision = func(a.pos, a.collider, b.pos, b.collider, &mtv);

    a.pos += mtv;
    a.color = collision ? RED : GREEN;
    b.color = collision ? RED : GREEN;
}

void AppUpdateForces(Forces* forces)
{
    float dt = GetFrameTime();
    for (Entity& e : forces->entities)
    {
        e.collision = false;
        EntityUpdate(e, dt);
    }

    std::vector<EntityHit> hits = WorldDetectCollisions(forces->entities);
    WorldResolveCollisions(hits);
}

void AppDrawBallPit(const BallPit& ball_pit)
{
    ClearBackground(WHITE);
    for (const Entity& ball : ball_pit.entities)
        DrawCollider(ball.pos, ball.collider, ball.color);
    if (!ball_pit.entities.empty())
        DrawText(TextFormat("%i", ball_pit.entities.size()), 10, 10, 20, ball_pit.entities.back().color);
    DrawFPS(720, 5);
}

void AppDrawForces(const Forces& forces)
{
    ClearBackground(WHITE);
    for (const Entity& e : forces.entities)
    {
        DrawCollider(e.pos, e.collider, e.collision ? RED : GREEN);
    }
    //DrawCircleV(forces.light.pos, 20.0f, GREEN);
    //DrawCircleV(forces.medium.pos, 20.0f, GREEN);
    //DrawCircleV(forces.heavy.pos, 20.0f, GREEN);
    //DrawCollider(forces.plane.pos, forces.plane.collider, forces.plane.color);
}

void AppReset(int state, ColliderTest* collider_test, BallPit* ball_pit, Forces* forces, AngryBirds* angrybirds)
{
    if (state == APP_STATE_BALL_PIT)
        AppInitBallPit(ball_pit);
    else if (state == APP_STATE_COLLIDER_TEST)
        AppInitColliderTest(collider_test);
    else if (state == APP_STATE_FORCES)
        AppInitForces(forces);
    else if (state == APP_STATE_ANGRYBIRDS)
        AppInitAngryBirds(angrybirds);
}

void AppDrawColliderTest(ColliderTest& test)
{
    DrawCollider(test.a.pos, test.a.collider, test.a.color);
    DrawCollider(test.b.pos, test.b.collider, test.b.color);

    static int type_a = test.a.collider.type;
    static int type_b = test.b.collider.type;
    ClearBackground(WHITE);
    GuiToggleGroup({ 10, 10, 90, 30 }, "None A;Circle A;Box A;Capsule A", &type_a);
    GuiToggleGroup({ 10, 45, 90, 30 }, "None B;Circle B;Box B;Capsule B", &type_b);
    test.a.collider = test.templates[type_a];
    test.b.collider = test.templates[type_b];
}



void AppInitAngryBirds(AngryBirds* angrybirds)
{
	angrybirds->entities.clear();

}

void AppUpdateAngryBirds(AngryBirds* angrybirds)
{
    float dt = GetFrameTime();

}

void AppDrawAngryBirds(const AngryBirds& angrybirds)
{
    ClearBackground(WHITE);

}
