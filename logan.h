#include <SDL.h>
#include <cmath>
#include <cstdlib>
#include <ctime>
#include <iostream>
#include <string>
#include <vector>

struct Particle {
    float x;
    float y;
    float vx;
    float vy;
    float size;
    float life;
    float maxLife;
    SDL_Color color;
};

static float randFloat(float min, float max) {
    return min + static_cast<float>(rand()) / static_cast<float>(RAND_MAX) * (max - min);
}

static Uint8 clampColor(float v) {
    if (v < 0.0f) return 0;
    if (v > 255.0f) return 255;
    return static_cast<Uint8>(v);
}

static SDL_Color hsvToRgb(float h, float s, float v) {
    float c = v * s;
    float x = c * (1.0f - std::fabs(std::fmod(h / 60.0f, 2.0f) - 1.0f));
    float m = v - c;

    float r = 0, g = 0, b = 0;

    if (h < 60) {
        r = c; g = x; b = 0;
    } else if (h < 120) {
        r = x; g = c; b = 0;
    } else if (h < 180) {
        r = 0; g = c; b = x;
    } else if (h < 240) {
        r = 0; g = x; b = c;
    } else if (h < 300) {
        r = x; g = 0; b = c;
    } else {
        r = c; g = 0; b = x;
    }

    SDL_Color color;
    color.r = clampColor((r + m) * 255.0f);
    color.g = clampColor((g + m) * 255.0f);
    color.b = clampColor((b + m) * 255.0f);
    color.a = 255;
    return color;
}

enum class Palette {
    Rainbow,
    Neon,
    Fire,
    Ice,
    Mono
};

enum class Mode {
    Paint,
    Erase
};

static SDL_Color getPaletteColor(Palette palette, float& hue) {
    switch (palette) {
        case Palette::Rainbow:
            hue += 2.0f;
            if (hue >= 360.0f) hue -= 360.0f;
            return hsvToRgb(hue, 1.0f, 1.0f);
        case Palette::Neon: {
            const float neonHues[] = {180.0f, 210.0f, 280.0f, 320.0f};
            return hsvToRgb(neonHues[rand() % 4], 0.9f, 1.0f);
        }
        case Palette::Fire:
            return hsvToRgb(randFloat(15.0f, 60.0f), 1.0f, 1.0f);
        case Palette::Ice:
            return hsvToRgb(randFloat(180.0f, 220.0f), 0.45f, 1.0f);
        case Palette::Mono: {
            Uint8 v = static_cast<Uint8>(randFloat(140.0f, 255.0f));
            return SDL_Color{v, v, v, 255};
        }
    }
    return SDL_Color{255, 255, 255, 255};
}

static void drawFilledCircle(SDL_Renderer* renderer, int cx, int cy, int radius, SDL_Color color, Uint8 alpha) {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, alpha);

    for (int dy = -radius; dy <= radius; ++dy) {
        int dx = static_cast<int>(std::sqrt(radius * radius - dy * dy));
        SDL_RenderDrawLine(renderer, cx - dx, cy + dy, cx + dx, cy + dy);
    }
}

static void drawCircleOutline(SDL_Renderer* renderer, int cx, int cy, int radius, SDL_Color color, Uint8 alpha) {
    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);
    SDL_SetRenderDrawColor(renderer, color.r, color.g, color.b, alpha);

    const int segments = 64;
    for (int i = 0; i < segments; ++i) {
        float a1 = (static_cast<float>(i) / segments) * 2.0f * 3.14159265f;
        float a2 = (static_cast<float>(i + 1) / segments) * 2.0f * 3.14159265f;
        int x1 = cx + static_cast<int>(std::cos(a1) * radius);
        int y1 = cy + static_cast<int>(std::sin(a1) * radius);
        int x2 = cx + static_cast<int>(std::cos(a2) * radius);
        int y2 = cy + static_cast<int>(std::sin(a2) * radius);
        SDL_RenderDrawLine(renderer, x1, y1, x2, y2);
    }
}

static void spawnParticle(std::vector<Particle>& particles,
                          float x,
                          float y,
                          float brushSize,
                          float speed,
                          Palette palette,
                          float& hue) {
    float angle = randFloat(0.0f, 2.0f * 3.14159265f);
    float velocity = randFloat(0.5f, speed + 0.5f);
    float size = randFloat(1.5f, brushSize * 0.35f + 1.5f);
    float life = randFloat(160.0f, 340.0f);

    Particle p;
    p.x = x;
    p.y = y;
    p.vx = std::cos(angle) * velocity;
    p.vy = std::sin(angle) * velocity;
    p.size = size;
    p.life = life;
    p.maxLife = life;
    p.color = getPaletteColor(palette, hue);

    particles.push_back(p);
}

int main(int argc, char* argv[]) {
    (void)argc;
    (void)argv;

    srand(static_cast<unsigned int>(time(nullptr)));

    if (SDL_Init(SDL_INIT_VIDEO) != 0) {
        std::cerr << "SDL_Init failed: " << SDL_GetError() << "\n";
        return 1;
    }

    SDL_Window* window = SDL_CreateWindow(
        "Particle Art Game",
        SDL_WINDOWPOS_CENTERED,
        SDL_WINDOWPOS_CENTERED,
        1280,
        800,
        SDL_WINDOW_SHOWN | SDL_WINDOW_RESIZABLE
    );

    if (!window) {
        std::cerr << "SDL_CreateWindow failed: " << SDL_GetError() << "\n";
        SDL_Quit();
        return 1;
    }

    SDL_Renderer* renderer = SDL_CreateRenderer(
        window,
        -1,
        SDL_RENDERER_ACCELERATED | SDL_RENDERER_PRESENTVSYNC
    );

    if (!renderer) {
        std::cerr << "SDL_CreateRenderer failed: " << SDL_GetError() << "\n";
        SDL_DestroyWindow(window);
        SDL_Quit();
        return 1;
    }

    SDL_SetRenderDrawBlendMode(renderer, SDL_BLENDMODE_BLEND);

    const SDL_Color background = {5, 8, 20, 255};
    std::vector<Particle> particles;
    particles.reserve(12000);

    float brushSize = 26.0f;
    int spawnRate = 10;
    float gravity = 0.03f;
    float speed = 2.2f;
    int trailFadeAlpha = 24;
    float hue = 200.0f;

    bool running = true;
    bool paused = false;
    bool mouseDown = false;
    int mouseX = 0;
    int mouseY = 0;
    Mode mode = Mode::Paint;
    Palette palette = Palette::Rainbow;

    while (running) {
        SDL_Event event;
        while (SDL_PollEvent(&event)) {
            switch (event.type) {
                case SDL_QUIT:
                    running = false;
                    break;

                case SDL_MOUSEBUTTONDOWN:
                    if (event.button.button == SDL_BUTTON_LEFT) {
                        mouseDown = true;
                        mouseX = event.button.x;
                        mouseY = event.button.y;
                    }
                    break;

                case SDL_MOUSEBUTTONUP:
                    if (event.button.button == SDL_BUTTON_LEFT) {
                        mouseDown = false;
                    }
                    break;

                case SDL_MOUSEMOTION:
                    mouseX = event.motion.x;
                    mouseY = event.motion.y;
                    break;

                case SDL_KEYDOWN:
                    switch (event.key.keysym.sym) {
                        case SDLK_ESCAPE:
                            running = false;
                            break;
                        case SDLK_SPACE:
                            paused = !paused;
                            break;
                        case SDLK_c:
                            particles.clear();
                            SDL_SetRenderDrawColor(renderer, background.r, background.g, background.b, 255);
                            SDL_RenderClear(renderer);
                            break;
                        case SDLK_p:
                            mode = Mode::Paint;
                            break;
                        case SDLK_e:
                            mode = Mode::Erase;
                            break;
                        case SDLK_1:
                            palette = Palette::Rainbow;
                            break;
                        case SDLK_2:
                            palette = Palette::Neon;
                            break;
                        case SDLK_3:
                            palette = Palette::Fire;
                            break;
                        case SDLK_4:
                            palette = Palette::Ice;
                            break;
                        case SDLK_5:
                            palette = Palette::Mono;
                            break;
                        case SDLK_UP:
                            brushSize = std::min(brushSize + 2.0f, 80.0f);
                            break;
                        case SDLK_DOWN:
                            brushSize = std::max(brushSize - 2.0f, 4.0f);
                            break;
                        case SDLK_RIGHT:
                            spawnRate = std::min(spawnRate + 1, 25);
                            break;
                        case SDLK_LEFT:
                            spawnRate = std::max(spawnRate - 1, 1);
                            break;
                        case SDLK_w:
                            gravity = std::min(gravity + 0.01f, 0.2f);
                            break;
                        case SDLK_s:
                            gravity = std::max(gravity - 0.01f, -0.08f);
                            break;
                        case SDLK_d:
                            speed = std::min(speed + 0.1f, 6.0f);
                            break;
                        case SDLK_a:
                            speed = std::max(speed - 0.1f, 0.5f);
                            break;
                        case SDLK_q:
                            trailFadeAlpha = std::max(trailFadeAlpha - 2, 2);
                            break;
                        case SDLK_r:
                            trailFadeAlpha = std::min(trailFadeAlpha + 2, 77);
                            break;
                        default:
                            break;
                    }
                    break;

                default:
                    break;
            }
        }

        int width = 0;
        int height = 0;
        SDL_GetWindowSize(window, &width, &height);

        if (!paused) {
            SDL_SetRenderDrawColor(renderer, background.r, background.g, background.b, trailFadeAlpha);
            SDL_RenderFillRect(renderer, nullptr);

            if (mouseDown && mode == Mode::Paint) {
                for (int i = 0; i < spawnRate; ++i) {
                    float spread = brushSize * 0.6f;
                    spawnParticle(
                        particles,
                        mouseX + randFloat(-spread * 0.5f, spread * 0.5f),
                        mouseY + randFloat(-spread * 0.5f, spread * 0.5f),
                        brushSize,
                        speed,
                        palette,
                        hue
                    );
                }
            }

            if (mouseDown && mode == Mode::Erase) {
                std::vector<Particle> kept;
                kept.reserve(particles.size());
                for (const auto& p : particles) {
                    float dx = p.x - static_cast<float>(mouseX);
                    float dy = p.y - static_cast<float>(mouseY);
                    float distance = std::sqrt(dx * dx + dy * dy);
                    if (distance > brushSize * 1.2f) {
                        kept.push_back(p);
                    }
                }
                particles.swap(kept);
            }

            std::vector<Particle> next;
            next.reserve(particles.size());

            for (auto p : particles) {
                p.x += p.vx;
                p.y += p.vy;
                p.vy += gravity;
                p.vx *= 0.995f;
                p.life -= 1.0f;

                if (p.x - p.size < 0.0f) {
                    p.x = p.size;
                    p.vx *= -0.9f;
                }
                if (p.x + p.size > static_cast<float>(width)) {
                    p.x = width - p.size;
                    p.vx *= -0.9f;
                }
                if (p.y - p.size < 0.0f) {
                    p.y = p.size;
                    p.vy *= -0.9f;
                }
                if (p.y + p.size > static_cast<float>(height)) {
                    p.y = height - p.size;
                    p.vy *= -0.9f;
                }

                if (p.life > 0.0f) {
                    float alphaFactor = p.life / p.maxLife;
                    Uint8 alpha = static_cast<Uint8>(std::max(20.0f, alphaFactor * 255.0f));

                    drawFilledCircle(renderer, static_cast<int>(p.x), static_cast<int>(p.y), static_cast<int>(p.size * 2.4f), p.color, alpha / 7);
                    drawFilledCircle(renderer, static_cast<int>(p.x), static_cast<int>(p.y), static_cast<int>(p.size), p.color, alpha);

                    next.push_back(p);
                }
            }

            if (next.size() > 9000) {
                next.erase(next.begin(), next.begin() + (next.size() - 9000));
            }
            particles.swap(next);
        }

        drawCircleOutline(renderer, mouseX, mouseY, static_cast<int>(brushSize), SDL_Color{255, 255, 255, 255}, 60);

        SDL_RenderPresent(renderer);
    }

    SDL_DestroyRenderer(renderer);
    SDL_DestroyWindow(window);
    SDL_Quit();
    return 0;
}

/*
Build instructions (SDL2):

Windows (MSYS2/MinGW):
  g++ particle_art_game.cpp -o particle_art_game -lmingw32 -lSDL2main -lSDL2

Linux:
  g++ particle_art_game.cpp -o particle_art_game $(sdl2-config --cflags --libs)

macOS:
  clang++ particle_art_game.cpp -o particle_art_game $(sdl2-config --cflags --libs)

Controls:
  Left mouse: paint / erase
  P: paint mode
  E: erase mode
  Space: pause
  C: clear
  1-5: palettes
  Up/Down: brush size
  Left/Right: spawn rate
  W/S: gravity
  A/D: speed
  Q/R: trail fade amount
  Esc: quit
*/

