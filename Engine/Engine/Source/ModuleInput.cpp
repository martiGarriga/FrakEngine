#include "Globals.h"
#include "Application.h"
#include "ModuleInput.h"

#include "Keyboard.h"
#include "Mouse.h"
#include "GamePad.h"

ModuleInput::ModuleInput(HWND hWnd)
{
    keyboard = std::make_unique<Keyboard>();
    mouse = std::make_unique<Mouse>();
    gamePad = std::make_unique<GamePad>();

    mouse->SetWindow(hWnd);
}

DirectX::Keyboard::State ModuleInput::getKeyboardState() const
{
    return keyboard->GetState();
}

DirectX::Mouse::State ModuleInput::getMouseState() const
{
    return mouse->GetState();
}

bool ModuleInput::isKeyDown(DirectX::Keyboard::Keys key) const
{
    return keyboard->GetState().IsKeyDown(key);
}

bool ModuleInput::isRightMouseButtonDown() const
{
    return mouse->GetState().rightButton;
}

bool ModuleInput::isLeftMouseButtonDown() const
{
    return mouse->GetState().leftButton;
}

int ModuleInput::getMouseX() const
{
    return mouse->GetState().x;
}

int ModuleInput::getMouseY() const
{
    return mouse->GetState().y;
}

int ModuleInput::getMouseWheel() const
{
    return mouse->GetState().scrollWheelValue;
}

void ModuleInput::setMouseMode(DirectX::Mouse::Mode mode)
{
    mouse->SetMode(mode);
}

void ModuleInput::endInputFrame()
{
    mouse->EndOfInputFrame();
}

void ModuleInput::setMouseVisible(bool visible)
{
    mouse->SetVisible(visible);
}