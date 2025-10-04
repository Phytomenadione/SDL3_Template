#include <SDL3/SDL.h>
#include <iostream>
#include <string>
#include <vector>
#include <deque>

// ------------------------------------------------------------
// Button
// ------------------------------------------------------------
struct Button {
    SDL_FRect rect;
    bool hovered;
    bool pressed;
    SDL_Color baseColor;
    SDL_Color hoverColor;
    SDL_Color pressColor;
    std::string label;

    Button() {
        rect.x = rect.y = rect.w = rect.h = 0.0f;
        hovered = false;
        pressed = false;
        baseColor = {70, 70, 180, 255};
        hoverColor = {120, 120, 255, 255};
        pressColor = {220, 60, 60, 255};
    }

    void handleEvent(const SDL_Event& e) {
        if (e.type == SDL_EVENT_MOUSE_MOTION) {
            float mx = (float)e.motion.x;
            float my = (float)e.motion.y;
            hovered = (mx >= rect.x && mx <= rect.x + rect.w &&
                       my >= rect.y && my <= rect.y + rect.h);
        } else if (e.type == SDL_EVENT_MOUSE_BUTTON_DOWN && hovered) {
            pressed = true;
        } else if (e.type == SDL_EVENT_MOUSE_BUTTON_UP) {
            pressed = false;
        }
    }

    void render(SDL_Renderer* renderer) {
        SDL_Color c = baseColor;
        if (pressed) c = pressColor;
        else if (hovered) c = hoverColor;
        SDL_SetRenderDrawColor(renderer, c.r, c.g, c.b, c.a);
        SDL_RenderFillRect(renderer, &rect);
    }
};

// ------------------------------------------------------------
// UI Manager
// ------------------------------------------------------------
struct UIManager {
    std::vector<Button> buttons;

    void addButton(float x, float y, float w, float h, const std::string& label,
                   SDL_Color base, SDL_Color hover, SDL_Color press) {
        Button btn;
        btn.rect.x = x;
        btn.rect.y = y;
        btn.rect.w = w;
        btn.rect.h = h;
        btn.label = label;
        btn.baseColor = base;
        btn.hoverColor = hover;
        btn.pressColor = press;
        buttons.push_back(btn);
    }

    void handleEvent(const SDL_Event& e) {
        for (size_t i = 0; i < buttons.size(); ++i)
            buttons[i].handleEvent(e);
    }

    void render(SDL_Renderer* renderer) {
        for (size_t i = 0; i < buttons.size(); ++i)
            buttons[i].render(renderer);
    }

    Button* getButtonByLabel(const std::string& name) {
        for (size_t i = 0; i < buttons.size(); ++i)
            if (buttons[i].label == name)
                return &buttons[i];
        return NULL;
    }

    void clear() { buttons.clear(); }
};

// ------------------------------------------------------------
// Scene Base
// ------------------------------------------------------------
struct Scene {
    virtual ~Scene() {}
    virtual void onEnter() {}
    virtual void onExit() {}
    virtual void handleEvent(const SDL_Event& e) {}
    virtual void update(float dt) {}
    virtual void render(SDL_Renderer* renderer) {}
};

struct App; // forward declare

// ------------------------------------------------------------
// Scene: Main Menu
// ------------------------------------------------------------
struct MainMenuScene : public Scene {
    UIManager ui;
    App* app;

    explicit MainMenuScene(App* app) { this->app = app; }

    void onEnter();
    void handleEvent(const SDL_Event& e);
    void render(SDL_Renderer* renderer);
};

// ------------------------------------------------------------
// Scene: Console Scene
// ------------------------------------------------------------
struct ConsoleScene : public Scene {
    UIManager ui;
    App* app;

    bool consoleActive;           // UI-only flag now
    std::string buffer;           // current input
    std::deque<std::string> log;  // scrollback
    const int maxLines = 20;

    explicit ConsoleScene(App* app) {
        this->app = app;
        consoleActive = false;
    }

    void onEnter();
    void onExit();
    void handleEvent(const SDL_Event& e);
    void render(SDL_Renderer* renderer);

    void executeCommand(const std::string& cmd);
};

// ------------------------------------------------------------
// Other Scenes
// ------------------------------------------------------------
struct SettingsScene : public Scene {
    UIManager ui;
    App* app;
    explicit SettingsScene(App* app) { this->app = app; }
    void onEnter();
    void handleEvent(const SDL_Event& e);
    void render(SDL_Renderer* renderer);
};

struct BoxScene : public Scene {
    UIManager ui;
    App* app;
    float boxX;
    float boxY;
    float boxSpeed;
    int boxDir;

    explicit BoxScene(App* app) {
        this->app = app;
        boxX = 400.0f;
        boxY = 250.0f;
        boxSpeed = 120.0f;
        boxDir = 1;
    }

    void onEnter();
    void handleEvent(const SDL_Event& e);
    void update(float dt);
    void render(SDL_Renderer* renderer);
};

struct CreditsScene : public Scene {
    UIManager ui;
    App* app;
    float barY;
    explicit CreditsScene(App* app) { this->app = app; barY = 600.0f; }
    void onEnter();
    void handleEvent(const SDL_Event& e);
    void update(float dt);
    void render(SDL_Renderer* renderer);
};

// ------------------------------------------------------------
// App Struct
// ------------------------------------------------------------
struct App {
    SDL_Window* window;
    SDL_Renderer* renderer;
    SDL_Event event;
    bool running;

    Scene* currentScene;
    MainMenuScene mainMenu;
    SettingsScene settings;
    BoxScene boxScene;
    CreditsScene credits;
    ConsoleScene consoleScene;

    App()
        : window(NULL), renderer(NULL), running(true),
          currentScene(NULL),
          mainMenu(this), settings(this), boxScene(this),
          credits(this), consoleScene(this) {}

    bool init();
    void setScene(Scene* newScene);
    void handleEvents();
    void update();
    void render();
    void cleanup();
};

// ------------------------------------------------------------
// Scene Implementations
// ------------------------------------------------------------
void MainMenuScene::onEnter() {
    ui.clear();
    SDL_Color base = {200, 60, 60, 255};
    SDL_Color hover = {255, 220, 120, 255};
    SDL_Color press = {255, 80, 80, 255};
    ui.addButton(100, 100, 150, 50, "BoxScene", base, hover, press);
    ui.addButton(100, 180, 150, 50, "Settings", base, hover, press);
    ui.addButton(100, 260, 150, 50, "Credits", base, hover, press);
    ui.addButton(100, 340, 150, 50, "Console", base, hover, press);
    ui.addButton(100, 420, 150, 50, "Quit", base, hover, press);
}

void MainMenuScene::handleEvent(const SDL_Event& e) {
    ui.handleEvent(e);
    if (e.type == SDL_EVENT_MOUSE_BUTTON_UP) {
        Button* b = ui.getButtonByLabel("BoxScene");
        if (b && b->hovered) app->setScene(&app->boxScene);
        Button* s = ui.getButtonByLabel("Settings");
        if (s && s->hovered) app->setScene(&app->settings);
        Button* c = ui.getButtonByLabel("Credits");
        if (c && c->hovered) app->setScene(&app->credits);
        Button* cn = ui.getButtonByLabel("Console");
        if (cn && cn->hovered) app->setScene(&app->consoleScene);
        Button* q = ui.getButtonByLabel("Quit");
        if (q && q->hovered) app->running = false;
    }
}

void MainMenuScene::render(SDL_Renderer* r) {
    SDL_SetRenderDrawColor(r, 25, 25, 50, 255);
    SDL_RenderClear(r);
    ui.render(r);
}

// ------------------------------------------------------------
// Console Scene Implementation
// ------------------------------------------------------------
// tiny helper to “draw text” as rectangles (no SDL_ttf needed)
static void DrawFakeText(SDL_Renderer* r, const std::string& s, int x, int y, SDL_Color col) {
    SDL_SetRenderDrawColor(r, col.r, col.g, col.b, col.a);
    for (size_t i = 0; i < s.size(); ++i) {
        SDL_FRect g = { (float)(x + int(i) * 6), (float)y, 4.0f, 10.0f };
        SDL_RenderFillRect(r, &g);
    }
}

void ConsoleScene::onEnter() {
    ui.clear();

    // Button colors
    SDL_Color base = { 100, 100, 100, 255 };
    SDL_Color hover = { 150, 150, 150, 255 };
    SDL_Color press = { 255, 80, 80, 255 };

    // Move "Back" button below console text area
    // (e.g. near bottom-left corner of window)
    ui.addButton(20, 520, 120, 40, "Back", base, hover, press);

    buffer.clear();
    log.clear();
    log.push_back("=== SDL3 In-Window Console ===");
    log.push_back("Type commands: main | box | credits | settings | clear | quit");

    SDL_StartTextInput(app->window);
    consoleActive = true;
}

void ConsoleScene::onExit() {
    SDL_StopTextInput(app->window);     // ✅ no thread to stop/detach anymore
    consoleActive = false;
}

void ConsoleScene::handleEvent(const SDL_Event& e) {
    ui.handleEvent(e);

    if (e.type == SDL_EVENT_MOUSE_BUTTON_UP) {
        Button* back = ui.getButtonByLabel("Back");
        if (back && back->hovered) {
            app->setScene(&app->mainMenu);
            return;
        }
    }

    if (e.type == SDL_EVENT_TEXT_INPUT) {
        buffer += e.text.text;
    }
    else if (e.type == SDL_EVENT_KEY_DOWN) {
        if (e.key.key == SDLK_BACKSPACE) {
            if (!buffer.empty()) buffer.erase(buffer.size() - 1);
        }
        else if (e.key.key == SDLK_RETURN) {
            executeCommand(buffer);
            buffer.clear();
        }
    }
}

void ConsoleScene::executeCommand(const std::string& cmd) {
    if (cmd.empty()) return;
    log.push_back("> " + cmd);

    if (cmd == "quit")       app->running = false;
    else if (cmd == "main")  app->setScene(&app->mainMenu);
    else if (cmd == "box")   app->setScene(&app->boxScene);
    else if (cmd == "credits")  app->setScene(&app->credits);
    else if (cmd == "settings") app->setScene(&app->settings);
    else if (cmd == "clear") log.clear();
    else                     log.push_back("Unknown: " + cmd);

    while ((int)log.size() > maxLines) log.pop_front();
}

void ConsoleScene::render(SDL_Renderer* r) {
    SDL_SetRenderDrawColor(r, 20, 20, 20, 255);
    SDL_RenderClear(r);

    // console panel
    SDL_FRect bg = { 0, 0, 800, 360 };
    SDL_SetRenderDrawColor(r, 0, 0, 0, 200);
    SDL_RenderFillRect(r, &bg);

    // log lines
    int y = 10;
    SDL_Color white = { 255,255,255,255 };
    for (size_t i = 0; i < log.size(); ++i) {
        DrawFakeText(r, log[i], 10, y, white);
        y += 14;
    }

    // input line
    SDL_Color green = { 0,255,0,255 };
    DrawFakeText(r, "> " + buffer + "_", 10, y + 10, green);

    ui.render(r);
}

// ------------------------------------------------------------
// Other Scenes (unchanged)
// ------------------------------------------------------------
void SettingsScene::onEnter() {
    ui.clear();
    SDL_Color base = {40, 120, 100, 255};
    SDL_Color hover = {70, 200, 160, 255};
    SDL_Color press = {255, 90, 90, 255};
    ui.addButton(100, 100, 150, 50, "Back", base, hover, press);
}
void SettingsScene::handleEvent(const SDL_Event& e) {
    ui.handleEvent(e);
    if (e.type == SDL_EVENT_MOUSE_BUTTON_UP) {
        Button* back = ui.getButtonByLabel("Back");
        if (back && back->hovered)
            app->setScene(&app->mainMenu);
    }
}
void SettingsScene::render(SDL_Renderer* r) {
    SDL_SetRenderDrawColor(r, 0, 90, 80, 255);
    SDL_RenderClear(r);
    ui.render(r);
}

void BoxScene::onEnter() {
    ui.clear();
    SDL_Color base = {200, 120, 40, 255};
    SDL_Color hover = {255, 180, 80, 255};
    SDL_Color press = {255, 60, 60, 255};
    ui.addButton(50, 50, 120, 40, "Back", base, hover, press);
}
void BoxScene::handleEvent(const SDL_Event& e) {
    ui.handleEvent(e);
    if (e.type == SDL_EVENT_MOUSE_BUTTON_UP) {
        Button* back = ui.getButtonByLabel("Back");
        if (back && back->hovered)
            app->setScene(&app->mainMenu);
    }
}
void BoxScene::update(float dt) {
    boxX += boxSpeed * dt * boxDir;
    if (boxX < 150 || boxX > 650) boxDir *= -1;
}
void BoxScene::render(SDL_Renderer* r) {
    SDL_SetRenderDrawColor(r, 100, 40, 20, 255);
    SDL_RenderClear(r);
    SDL_FRect box;
    box.x = boxX - 50; box.y = boxY - 50;
    box.w = 100; box.h = 100;
    SDL_SetRenderDrawColor(r, 255, 200, 50, 255);
    SDL_RenderFillRect(r, &box);
    ui.render(r);
}

void CreditsScene::onEnter() {
    ui.clear();
    SDL_Color base = {150, 100, 180, 255};
    SDL_Color hover = {200, 160, 255, 255};
    SDL_Color press = {255, 100, 100, 255};
    ui.addButton(50, 50, 120, 40, "Back", base, hover, press);
    barY = 600.0f;
}
void CreditsScene::handleEvent(const SDL_Event& e) {
    ui.handleEvent(e);
    if (e.type == SDL_EVENT_MOUSE_BUTTON_UP) {
        Button* back = ui.getButtonByLabel("Back");
        if (back && back->hovered)
            app->setScene(&app->mainMenu);
    }
}
void CreditsScene::update(float dt) {
    barY -= 60.0f * dt;
    if (barY < -100.0f) barY = 600.0f;
}
void CreditsScene::render(SDL_Renderer* r) {
    SDL_SetRenderDrawColor(r, 60, 40, 80, 255);
    SDL_RenderClear(r);
    SDL_FRect bar;
    bar.x = 300; bar.y = barY; bar.w = 200; bar.h = 30;
    SDL_SetRenderDrawColor(r, 255, 255, 255, 255);
    SDL_RenderFillRect(r, &bar);
    ui.render(r);
}

// ------------------------------------------------------------
// App Implementation
// ------------------------------------------------------------
bool App::init() {
    if (!SDL_Init(SDL_INIT_VIDEO)) {
        std::cerr << "SDL_Init failed: " << SDL_GetError() << "\n";
        return false;
    }
    window = SDL_CreateWindow("SDL3 Scene System", 800, 600, SDL_WINDOW_RESIZABLE);
    if (!window) {
        std::cerr << "SDL_CreateWindow failed: " << SDL_GetError() << "\n";
        return false;
    }
    renderer = SDL_CreateRenderer(window, NULL);
    if (!renderer) {
        std::cerr << "SDL_CreateRenderer failed: " << SDL_GetError() << "\n";
        return false;
    }
    setScene(&mainMenu);
    return true;
}

void App::setScene(Scene* newScene) {
    if (currentScene) currentScene->onExit();
    currentScene = newScene;
    if (currentScene) currentScene->onEnter();
}

void App::handleEvents() {
    while (SDL_PollEvent(&event)) {
        if (event.type == SDL_EVENT_QUIT)
            running = false;
        if (currentScene)
            currentScene->handleEvent(event);
    }
}

void App::update() {
    static Uint64 last = SDL_GetTicks();
    Uint64 now = SDL_GetTicks();
    float dt = (now - last) / 1000.0f;
    last = now;
    if (currentScene)
        currentScene->update(dt);
}

void App::render() {
    if (currentScene)
        currentScene->render(renderer);
    SDL_RenderPresent(renderer);
}

void App::cleanup() {
    if (renderer) SDL_DestroyRenderer(renderer);
    if (window) SDL_DestroyWindow(window);
    SDL_Quit();
}

// ------------------------------------------------------------
// Main
// ------------------------------------------------------------
int main() {
    std::unique_ptr<App> app = std::make_unique<App>();

    if (!app->init())
        return 1;

    while (app->running) {
        app->handleEvents();
        app->update();
        app->render();
        SDL_Delay(16);
    }

    app->cleanup();
    return 0;
}