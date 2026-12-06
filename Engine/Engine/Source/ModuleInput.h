#pragma once

#include "Module.h"
#include "Keyboard.h"
#include "Mouse.h"

namespace DirectX { class GamePad;  }

class ModuleInput : public Module
{
public:

    ModuleInput(HWND hWnd);

    DirectX::Keyboard::State getKeyboardState() const;
    DirectX::Mouse::State getMouseState() const;

    bool isKeyDown(DirectX::Keyboard::Keys key) const;

    bool isRightMouseButtonDown() const;
    bool isLeftMouseButtonDown() const;

    int getMouseX() const;
    int getMouseY() const;
    int getMouseWheel() const;

    void setMouseMode(DirectX::Mouse::Mode mode);
    void endInputFrame();

    void setMouseVisible(bool visible);

private:
    std::unique_ptr<Keyboard> keyboard;
    std::unique_ptr<Mouse> mouse;
    std::unique_ptr<GamePad> gamePad;
};
