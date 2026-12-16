#include "raylib.h"
#include "raymath.h"
#include "raygui.h"

bool HitTestCircleAABB(Vector2 pos_circle, float radius, Vector2 pos_aabb, Vector2 half_extents, Vector2* mtv)
{
	Vector2 proj = Vector2Clamp(pos_circle, pos_aabb - half_extents, pos_aabb + half_extents);

	float distance = Vector2Distance(pos_circle, proj);
	bool collision = distance <= radius;
	if (collision && mtv != nullptr)
	{
		Vector2 direction = Vector2Normalize(pos_circle - proj);
		*mtv = direction * (radius - distance);
	}

	return collision;
}

bool HitTestCircleOrientedBoundingBox(Vector2 circlePos, float circleRadius, Vector2 translation, float rotation, Vector2 half_extents, Vector2* mtv)
{
	float r = rotation;
	Matrix m = MatrixRotateZ(-r);
	Vector2 p = circlePos - translation;
	p *= m;

	bool collision = HitTestCircleAABB(p, circleRadius, Vector2Zeros, half_extents, mtv);

	if (collision && mtv != nullptr)
		*mtv *= MatrixRotateZ(r);

	return collision;
}

bool HitTestPointOrientedBoundingBox(Vector2 point, Vector2 translation, float rotation, Vector2 half_extents)
{
	Vector2 vertices[4] =
	{
		{ -half_extents.x, -half_extents.y }, // top-left
		{ half_extents.x, -half_extents.y }, // top-right
		{ half_extents.x,  half_extents.y }, // bottom-right
		{ -half_extents.x,  half_extents.y }  // bottom-left
	};

	Matrix transform = MatrixInvert(MatrixRotateZ(rotation) * MatrixTranslate(translation.x, translation.y, 0.0f));

	point *= transform;

	bool collision =
		point.x >= -half_extents.x && point.x <= half_extents.x &&
		point.y >= -half_extents.y && point.y <= half_extents.y;

	return collision;
}

void DrawOrientedBoundingBox(Vector2 translation, float rotation, Vector2 half_extents, float thick, Color color)
{
	Vector2 vertices[4] =
	{
		{ -half_extents.x, -half_extents.y }, // top-left
		{ half_extents.x, -half_extents.y }, // top-right
		{ half_extents.x,  half_extents.y }, // bottom-right
		{ -half_extents.x,  half_extents.y }  // bottom-left
	};

	Matrix transform = MatrixRotateZ(rotation) * MatrixTranslate(translation.x, translation.y, 0.0f);
	for (int i = 0; i < 4; i++)
		vertices[i] *= transform;

	for (int i = 0; i < 4; i++)
	{
		Vector2 v0 = vertices[(i + 0) % 4];
		Vector2 v1 = vertices[(i + 1) % 4];
		DrawLineEx(v0, v1, thick, color);
	}
}

int main()
{
	InitWindow(800, 800, "Game");
	InitAudioDevice();
	SetTargetFPS(60);

	Vector2 obb_half_extents = { 100.0f, 50.0f };
	Vector2 obb_translation = { 200.0f, 300.0f };
	float obb_rotation = 30.0f * DEG2RAD;
	float circle_radius = 25.0f;

	while (!WindowShouldClose())
	{
		BeginDrawing();
		ClearBackground(WHITE);

		Vector2 point = GetMousePosition();
		Vector2 mtv = Vector2Zeros;
		bool collision = HitTestCircleOrientedBoundingBox(point, circle_radius, obb_translation, obb_rotation, obb_half_extents, &mtv);
		if (collision)
		{
			obb_translation -= mtv;
		}
		Color color = collision ? RED : GREEN;
		DrawOrientedBoundingBox(obb_translation, obb_rotation, obb_half_extents, 2.0f, color);
		DrawCircleV(point, circle_radius, color);

		EndDrawing();
	}

	CloseAudioDevice();
	CloseWindow();
	return 0;
}