#include <SDL3/SDL.h>
#include <SDL3/SDL_main.h>
#include <SDL3_image/SDL_image.h>
#include <SDL3_ttf/SDL_ttf.h>
#include <cstdio>

const int WINDOW_W = 800;
const int WINDOW_H = 600;

const float PLAYER_W = 10.0f;
const float PLAYER_H = 150.0f;

const float BALL_SIZE = 20.0f;

// AABB collision
bool rect_collision(float ax, float ay, float aw, float ah, float bx, float by,
                    float bw, float bh) {
    return ax < bx + bw && ax + aw > bx && ay < by + bh && ay + ah > by;
}

void draw_text(SDL_Renderer *r, TTF_Font *f, const char *text, float x,
               float y) {
    SDL_Surface *s = TTF_RenderText_Blended(f, text, 0, {255, 255, 255, 255});
    SDL_Texture *t = SDL_CreateTextureFromSurface(r, s);
    SDL_DestroySurface(s);

    SDL_FRect dst = {x, y, (float)t->w, (float)t->h};
    SDL_RenderTexture(r, t, nullptr, &dst);

    SDL_DestroyTexture(t);
}

int main() {
    SDL_Window *window;
    SDL_Renderer *renderer;

    if (!SDL_Init(SDL_INIT_VIDEO)) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                     "Couldn't initialize SDL: %s", SDL_GetError());
        return 3;
    }

    if (!SDL_CreateWindowAndRenderer("opengl", WINDOW_W, WINDOW_H,
                                     SDL_WINDOW_OPENGL, &window, &renderer)) {
        SDL_LogError(SDL_LOG_CATEGORY_APPLICATION,
                     "Couldn't create window and renderer: %s", SDL_GetError());
        return 3;
    }

    TTF_Init();
    TTF_Font *font = TTF_OpenFont("assets/monospace.ttf", 15);

    bool running = true;
    Uint64 last = SDL_GetTicks();

    int p1_score = 0;
    int p2_score = 0;

    float p1_y = WINDOW_H / 2.0f - PLAYER_H / 2.0f;
    float p2_y = WINDOW_H / 2.0f - PLAYER_H / 2.0f;
    float movementSpeed = 400.0f;

    float ball_x = WINDOW_W / 2.0f - BALL_SIZE / 2.0f;
    float ball_y = WINDOW_H / 2.0f - BALL_SIZE / 2.0f;
    float ball_vy = (SDL_rand(2) == 0) ? 150.0f : -150.0f;
    float ball_vx = (SDL_rand(2) == 0) ? 150.0f : -150.0f;

    while (running) {

        // 1. handle input
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            if (event.type == SDL_EVENT_KEY_DOWN) {
                if (event.key.key == SDLK_ESCAPE)
                    running = false;
            }
            if (event.type == SDL_EVENT_QUIT)
                running = false;
        }

        float p1_dy = 0.0f;
        float p2_dy = 0.0f;

        const bool *keys = SDL_GetKeyboardState(nullptr);
        // Player 1
        if (keys[SDL_SCANCODE_W])
            p1_dy -= 1.0f;
        if (keys[SDL_SCANCODE_S])
            p1_dy += 1.0f;
        // Player 2
        if (keys[SDL_SCANCODE_UP])
            p2_dy -= 1.0f;
        if (keys[SDL_SCANCODE_DOWN])
            p2_dy += 1.0f;

        // 2. Update
        // update();
        // Game DeltaTime
        Uint64 now = SDL_GetTicks();
        float dt = (now - last) / 1000.0f;
        last = now;

        // Collision checks
        if (ball_y <= 0.0f) {
            ball_y = 0.0f;
            ball_vy = SDL_fabsf(ball_vy);
        }
        if (ball_y + BALL_SIZE >= WINDOW_H) {
            ball_y = WINDOW_H - BALL_SIZE;
            ball_vy = -SDL_fabsf(ball_vy);
        }

        if (rect_collision(ball_x, ball_y, BALL_SIZE, BALL_SIZE, 0.0f, p1_y,
                           PLAYER_W, PLAYER_H)) {
            ball_vx = SDL_fabsf(ball_vx);

            // Where on the paddle did it hit? -1.0 = top, 0.0 = center, 1.0 =
            // bottom
            float hit_pos =
                (ball_y + BALL_SIZE / 2.0f) - (p1_y + PLAYER_H / 2.0f);
            float normalized = hit_pos / (PLAYER_H / 2.0f);

            // Deflect vy based on hit position, max angle at edges
            ball_vy = normalized * 200.0f;
        }

        // Ball vs p2
        if (rect_collision(ball_x, ball_y, BALL_SIZE, BALL_SIZE,
                           WINDOW_W - PLAYER_W, p2_y, PLAYER_W, PLAYER_H)) {
            ball_vx = -SDL_fabsf(ball_vx);

            float hit_pos =
                (ball_y + BALL_SIZE / 2.0f) - (p2_y + PLAYER_H / 2.0f);
            float normalized = hit_pos / (PLAYER_H / 2.0f);

            ball_vy = normalized * 200.0f;
        }

        if (ball_x <= 0.0f || ball_x + BALL_SIZE >= WINDOW_W) {
            if (ball_x <= 0.0f) {
                p2_score++;
            } else {
                p1_score++;
            }
            // reset ball to center
            ball_x = WINDOW_W / 2.0f - BALL_SIZE / 2.0f;
            ball_y = WINDOW_H / 2.0f - BALL_SIZE / 2.0f;
            ball_vx = (SDL_rand(2) == 0) ? 150.0f : -150.0f;
            ball_vy = (SDL_rand(2) == 0) ? 150.0f : -150.0f;
        }

        p1_y += p1_dy * movementSpeed * dt;

        p2_y += p2_dy * movementSpeed * dt;

        ball_x += ball_vx * dt;
        ball_y += ball_vy * dt;

        // 3. draw
        // render();

        SDL_SetRenderDrawColor(renderer, 18, 18, 18, 255);
        SDL_RenderClear(renderer);

        SDL_SetRenderDrawColor(renderer, 188, 188, 188, 200);
        SDL_FRect middle_line = {WINDOW_W / 2.0f - 2.5f, 0.0f, 5.0f, WINDOW_H};
        SDL_RenderFillRect(renderer, &middle_line);

        // Draw Score board

        char pscore_buf[64];
        snprintf(pscore_buf, sizeof(pscore_buf), "%d", p1_score);
        draw_text(renderer, font, pscore_buf, 200.0f, 10.0f);
        // Player 2 Score

        char pscore2_buf[64];
        snprintf(pscore2_buf, sizeof(pscore2_buf), "%d", p2_score);
        draw_text(renderer, font, pscore2_buf, 600.0f, 10.0f);

        // Draw Game Board

        SDL_SetRenderDrawColor(renderer, 255, 255, 255, 255);

        SDL_FRect p1_rect = {0.0f, p1_y, PLAYER_W, PLAYER_H};
        SDL_RenderFillRect(renderer, &p1_rect);

        SDL_FRect p2_rect = {WINDOW_W - PLAYER_W, p2_y, PLAYER_W, PLAYER_H};
        SDL_RenderFillRect(renderer, &p2_rect);

        SDL_FRect ball_rect = {ball_x, ball_y, BALL_SIZE, BALL_SIZE};
        SDL_RenderFillRect(renderer, &ball_rect);

        SDL_RenderPresent(renderer);
    }

    // Always clean up in reverse order of creation
    TTF_CloseFont(font);
    TTF_Quit();
    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}
