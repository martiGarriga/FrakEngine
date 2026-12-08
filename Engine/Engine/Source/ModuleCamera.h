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
	//Dependency
    ModuleInput* input = nullptr;
    
	//Camera properties
    Vector3 position;
    Vector3 forward;
    Vector3 up;
    
	//Camera settings
    float fov;
    float aspectRatio;
    float nearPlane;
    float farPlane;

	//Camera movement and control
    float movementSpeed;
    float mouseSensitivity;
    float yaw;
    float pitch;

	//Camera zoom
    float zoomSpeed;
    int previousScrollWheelValue;

	//Camera focus
    Vector3 focusPoint;
    bool previousFocusKeyDown = false;

	//Mouse interaction states
    bool isLooking = false;
    bool isOrbiting = false;

private:

    void updateFocus();
    void updateZoom(const DirectX::Mouse::State& mouseState);
    void updateMouseControl(const DirectX::Mouse::State& mouseState);
    void updateMovement(float deltaTime, bool fastMovement);
    void clampPitch();
    void updateOrientation();

};