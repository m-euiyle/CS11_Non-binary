/* ---- destructible prop rendering helpers ---------------------------------- */
void DrawProp(const GameWorld *world, int idx)
{
    DestructibleProp *p = &world->props[idx];
    if (!p->active) return;

    Rectangle rect = (Rectangle){ p->position.x - p->radius, p->position.y - p->radius,
                                  p->radius * 2.0f, p->radius * 2.0f };

    switch (p->spriteVariant) {
        case 0: /* Crate */
            DrawRectangleV((Vector2){ p->position.x, p->position.y }, rect.size,
                ColorAlpha((Color){ 139, 69, 19, 255 }, 0.95f));   /* brown wood */
            DrawRectangle(rect.x + rect.width * 0.2f, rect.y + rect.height * 0.8f,
                rect.width * 0.15f, rect.height * 0.2f, ColorAlpha(WHITE, 0.9f));   /* top highlight */
            break;
        case 1: /* Barrel */
            DrawCircleV((Vector2){ p->position.x, p->position.y }, p->radius + 2.0f,
                ColorAlpha((Color){ 101, 67, 33, 255 }, 0.9f));   /* dark brown */
            DrawRing(p->position.x, p->position.y, p->radius, p->radius - 6.0f,
                     p->radius + 4.0f, 360.0f, 12, ColorAlpha((Color){ 192, 57, 43, 255 }, 0.8f));
            break;
        case 2: /* Traffic Cone */
            {
                float h = p->radius * 1.8f;
                DrawTriangleV((Vector2){ p->position.x, p->position.y + h - p->radius },
                             (Vector2){ p->position.x - p->radius, p->position.y + p->radius },
                             (Vector2){ p->position.x + p->radius, p->position.y + p->radius },
                             ColorAlpha((Color){ 158, 49, 26, 255 }, 0.9f));   /* orange */
            }
            break;
        case 3: /* Suitcase */
            DrawRectangle(rect.x + rect.width * 0.05f, rect.y + rect.height * 0.4f,
                rect.width * 0.9f, rect.height * 0.6f, ColorAlpha((Color){ 142, 137, 141, 255 }, 0.9f));
            DrawRectangleV((Vector2){ p->position.x, p->position.y }, rect.size,
                (Color){ 166, 158, 165, 255 });   /* gray body */
            break;
    }
}

void DrawProps(const GameWorld *world)
{
    for (int i = world->nextProp - 5; i < MAX_PROPS && i >= 0; i++) {
        DrawProp(world, i);
    }
}

