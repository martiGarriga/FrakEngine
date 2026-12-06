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
}

void ModuleCamera::update()
{
    float deltaTime = app->getDeltaTime();
    bool fastMovement =
        input->isKeyDown(DirectX::Keyboard::LeftShift) ||
        input->isKeyDown(DirectX::Keyboard::RightShift);

    deltaTime = std::min(deltaTime, 0.05f);

    DirectX::Mouse::State mouseState = input->getMouseState();

    if (mouseState.rightButton && !isLooking)
    {
        input->setMouseMode(DirectX::Mouse::MODE_RELATIVE);
        isLooking = true;
    }
    else if (!mouseState.rightButton && isLooking)
    {
        input->setMouseMode(DirectX::Mouse::MODE_ABSOLUTE);
        input->setMouseVisible(true);
        isLooking = false;
    }
    else if (isLooking)
    {
        float mouseDeltaX = static_cast<float>(mouseState.x);
        float mouseDeltaY = static_cast<float>(mouseState.y);

        yaw += XMConvertToRadians(mouseDeltaX * mouseSensitivity);
        pitch -= XMConvertToRadians(mouseDeltaY * mouseSensitivity);

        if (pitch > XM_PIDIV2 - 0.01f)
            pitch = XM_PIDIV2 - 0.01f;

        if (pitch < -XM_PIDIV2 + 0.01f)
            pitch = -XM_PIDIV2 + 0.01f;

        updateOrientation();
    }

    input->endInputFrame();

    Vector3 horizontalForward = forward;
    horizontalForward.y = 0.0f;
    horizontalForward.Normalize();

    Vector3 right = horizontalForward.Cross(up);

	// Movement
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

    bool rightMouseDown = input->isRightMouseButtonDown();

    if (rightMouseDown)
    {
        input->setMouseMode(DirectX::Mouse::MODE_RELATIVE);
    }
    else
    {
        input->setMouseMode(DirectX::Mouse::MODE_ABSOLUTE);
    }

    if (movement.LengthSquared() > 0.0f)
    {
        movement.Normalize();

        float currentSpeed = fastMovement ? movementSpeed * 2.0f : movementSpeed;

        position += movement * currentSpeed * deltaTime;
    }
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

void ModuleCamera::updateOrientation()
{
    forward.x = cosf(pitch) * cosf(yaw);
    forward.y = sinf(pitch);
    forward.z = cosf(pitch) * sinf(yaw);

    forward.Normalize();
}