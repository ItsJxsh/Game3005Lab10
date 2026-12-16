std::vector<EntityHit> WorldDetectCollisions(const std::vector<Entity>& entities)
{
	std::vector<EntityHit> hits;
    for (size_t i = 0; i < entities.size(); i++)
    {
        for (size_t j = i + 1; j < entities.size(); j++)
        {
            const Entity& a = entities[i];
            const Entity& b = entities[j];

            if (EntityIsStatic(a) && EntityIsStatic(b)) continue;

            Vector2 mtv = Vector2Zeros;
            CollisionFunc func = COLLISION_TABLE[a.collider.type][b.collider.type];
            bool collision = func(a.pos, a.collider, b.pos, b.collider, &mtv);

            EntityHit hit{};
            if (collision)
            {
                // Ensure A is dynamic and B is static
                if (EntityIsStatic(a))
                {
                    hit.a = (Entity*)&b;
                    hit.b = (Entity*)&a;
                }
                else
                {
                    hit.a = (Entity*)&a;
                    hit.b = (Entity*)&b;
                }

                // We want our MTV to point FROM B TO A, so ensure that's the case:
                Vector2 ba = hit.a->pos - hit.b->pos;
                if (Vector2DotProduct(ba, mtv) < 0.0f)
                {
                    mtv *= -1.0f;
                }

                hit.mtv = mtv;
                hits.push_back(hit);
            }
        }
    }
	return hits;
}

void WorldResolveCollisions(std::vector<EntityHit> hits)
{
    for (EntityHit hit : hits)
    {
        // Insert Lab 8 code here

        //Impulse resolution
        float invMass1 = hit.a->mass_inverse;
        float invMass2 = hit.b->mass_inverse;
        float invMassSum = invMass1 + invMass2;

        if (invMassSum == 0.0f)
        {
            continue;
        }

        Vector2 n = Vector2Normalize(hit.mtv);
        Vector2 vr = hit.a->vel - hit.b->vel;
        float proj_vn = Vector2DotProduct(vr, n);

        if (proj_vn > 0.0)
        {
            continue;
        }

        float e = fminf(hit.a->coeff_restitution, hit.b->coeff_restitution);
        float j = (-(1.0f + e)) * proj_vn / invMassSum;
        Vector2 impulse = n * j;

        hit.a->vel += impulse * invMass1;
        hit.b->vel -= impulse * invMass2;

        // Friction resolution

        Vector2 tangent = Vector2Normalize(vr - n * Vector2DotProduct(vr, n));
        float jt = -Vector2DotProduct(vr, tangent) / invMassSum;
        float f = sqrtf(hit.a->coeff_friction * hit.b->coeff_friction);
        jt = std::clamp(jt, -j * f, j * f);
        Vector2 ti = tangent * jt;

        hit.a->vel += ti * invMass1;
        hit.b->vel -= ti * invMass2;
    }
    

    // Apply the MTV regardless of the physics-resolution to prevent tunnelling
    for (EntityHit hit : hits)
    {
        if (!EntityIsStatic(*hit.b))
        {
            // Resolve each entity 50% in opposite directions if they're both dynamic
            hit.a->pos += hit.mtv * 0.5f;
            hit.b->pos -= hit.mtv * 0.5f;
        }
        else
        {
            // Resolve A in 100% of the mtv since A is static and B is dynamic
            hit.a->pos += hit.mtv;
        }
    }

    for (EntityHit hit : hits)
    {
        if (hit.a->on_collision != nullptr)
        {
            hit.a->on_collision(hit.a, hit.b);
        }

        if (hit.b->on_collision != nullptr)
        {
            hit.b->on_collision(hit.b, hit.a);
        }
    }
}
