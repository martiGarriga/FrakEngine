#pragma once

#include "Module.h"
#include "Globals.h"
#include "ModuleInput.h"

class ModuleCamera : public Module
{
public:
    ModuleCamera(ModuleInput* input);
    
    void update() override;

    Matrix getViewMatrix() const;
    Matrix getProjectionMatrix() const;

    void setAspectRatio(float aspectRatio);

private:
    ModuleInput* input = nullptr;
    
    Vector3 position;
    Vector3 forward;
    Vector3 up;

    float fov;
    float aspectRatio;
    float nearPlane;
    float farPlane;

    float movementSpeed;
    float mouseSensitivity;
    float yaw;
    float pitch;

    bool isLooking = false;

    float zoomSpeed;
    int previousScrollWheelValue;

    Vector3 focusPoint;
    bool previousFocusKeyDown = false;

    bool isOrbiting = false;

private:

    void updateOrientation();

};