#include "Globals.h"
#include "ModuleCamera.h"
#include "Application.h"

ModuleCamera::ModuleCamera(ModuleInput* input) : input(input)
{
    position = Vector3(0.0f, 10.0f, 10.0f);

    forward = Vector3(0.0f, -0.7071f, -0.7071f);
    up = Vector3::Up;

    fov = XM_PIDIV4;
    aspectRatio = 16.0f / 9.0f;

    nearPlane = 0.1f;
    farPlane = 1000.0f;

    movementSpeed = 5.0f;
    mouseSensitivity = 0.1f;
    yaw = -XM_PIDIV2;
    pitch = -XM_PIDIV4;

    zoomSpeed = 1.0f;
    previousScrollWheelValue = input->getMouseWheel();

    focusPoint = Vector3(0.0f, 0.0f, 0.0f);
}

void ModuleCamera::update()
{
    float deltaTime = app->getDeltaTime();

    bool fastMovement =
        input->isKeyDown(DirectX::Keyboard::LeftShift) ||
        input->isKeyDown(DirectX::Keyboard::RightShift);

    deltaTime = std::min(deltaTime, 0.05f);

    DirectX::Mouse::State mouseState = input->getMouseState();

    updateFocus();
    updateZoom(mouseState);
    updateMouseControl(mouseState);

    input->endInputFrame();

    updateMovement(deltaTime, fastMovement);
}

Matrix ModuleCamera::getViewMatrix() const
{
    Matrix cameraWorld = Matrix::CreateWorld(position, forward, up);

    return cameraWorld.Invert();
}

Matrix ModuleCamera::getProjectionMatrix() const
{
    return Matrix::CreatePerspectiveFieldOfView(fov,aspectRatio,nearPlane,farPlane);
}

void ModuleCamera::setAspectRatio(float aspectRatio)
{
    this->aspectRatio = aspectRatio;
}

void ModuleCamera::updateFocus()
{
    bool focusKeyDown = input->isKeyDown(DirectX::Keyboard::F);

    if (focusKeyDown && !previousFocusKeyDown)
    {
        Vector3 direction = focusPoint - position;

        if (direction.LengthSquared() > 0.0001f)
        {
            direction.Normalize();

            pitch = asinf(direction.y);
            yaw = atan2f(direction.z, direction.x);

            updateOrientation();
        }
    }

    previousFocusKeyDown = focusKeyDown;
}

void ModuleCamera::updateZoom(const DirectX::Mouse::State& mouseState)
{
    int currentScrollWheelValue = mouseState.scrollWheelValue;

    int wheelDelta = currentScrollWheelValue - previousScrollWheelValue;

    previousScrollWheelValue = currentScrollWheelValue;

    if (wheelDelta != 0)
    {
        float wheelSteps = static_cast<float>(wheelDelta) / WHEEL_DELTA;

        position += forward * wheelSteps * zoomSpeed;
    }
}

void ModuleCamera::updateMouseControl(const DirectX::Mouse::State& mouseState)
{
    bool altDown =
        input->isKeyDown(DirectX::Keyboard::LeftAlt) ||
        input->isKeyDown(DirectX::Keyboard::RightAlt);

    bool wantsOrbit = mouseState.leftButton && altDown;
    bool wantsLook = mouseState.rightButton;

    if (wantsLook && !isLooking)
    {
        isLooking = true;
        isOrbiting = false;

        input->setMouseMode(DirectX::Mouse::MODE_RELATIVE);
    }
    else if (wantsOrbit && !isOrbiting)
    {
        isOrbiting = true;
        isLooking = false;

        input->setMouseMode(DirectX::Mouse::MODE_RELATIVE);
    }
    else if (!wantsLook && !wantsOrbit && (isLooking || isOrbiting))
    {
        isLooking = false;
        isOrbiting = false;

        input->setMouseMode(DirectX::Mouse::MODE_ABSOLUTE);
        input->setMouseVisible(true);
    }
    else if (isLooking && mouseState.positionMode == DirectX::Mouse::MODE_RELATIVE)
    {
        float mouseDeltaX = static_cast<float>(mouseState.x);
        float mouseDeltaY = static_cast<float>(mouseState.y);

        yaw += XMConvertToRadians(mouseDeltaX * mouseSensitivity);
        pitch -= XMConvertToRadians(mouseDeltaY * mouseSensitivity);

        clampPitch();
        updateOrientation();
    }
    else if (isOrbiting && mouseState.positionMode == DirectX::Mouse::MODE_RELATIVE)
    {
        float orbitDistance = (focusPoint - position).Length();

        float mouseDeltaX = static_cast<float>(mouseState.x);
        float mouseDeltaY = static_cast<float>(mouseState.y);

        yaw += XMConvertToRadians(mouseDeltaX * mouseSensitivity);
        pitch -= XMConvertToRadians(mouseDeltaY * mouseSensitivity);

        clampPitch();
        updateOrientation();

        position = focusPoint - forward * orbitDistance;
    }
}

void ModuleCamera::updateMovement(float deltaTime, bool fastMovement)
{
    Vector3 horizontalForward = forward;
    horizontalForward.y = 0.0f;
    horizontalForward.Normalize();

    Vector3 right = horizontalForward.Cross(up);

    Vector3 movement = Vector3::Zero;

    if (input->isKeyDown(DirectX::Keyboard::W))
        movement += horizontalForward;

    if (input->isKeyDown(DirectX::Keyboard::S))
        movement -= horizontalForward;

    if (input->isKeyDown(DirectX::Keyboard::D))
        movement += right;

    if (input->isKeyDown(DirectX::Keyboard::A))
        movement -= right;

    if (input->isKeyDown(DirectX::Keyboard::E))
        movement += up;

    if (input->isKeyDown(DirectX::Keyboard::Q))
        movement -= up;

    if (movement.LengthSquared() > 0.0f)
    {
        movement.Normalize();

        float currentSpeed = fastMovement ? movementSpeed * 2.0f : movementSpeed;

        position += movement * currentSpeed * deltaTime;
    }
}

void ModuleCamera::clampPitch()
{
    if (pitch > XM_PIDIV2 - 0.01f)
        pitch = XM_PIDIV2 - 0.01f;

    if (pitch < -XM_PIDIV2 + 0.01f)
        pitch = -XM_PIDIV2 + 0.01f;
}

void ModuleCamera::updateOrientation()
{
    forward.x = cosf(pitch) * cosf(yaw);
    forward.y = sinf(pitch);
    forward.z = cosf(pitch) * sinf(yaw);

    forward.Normalize();
}