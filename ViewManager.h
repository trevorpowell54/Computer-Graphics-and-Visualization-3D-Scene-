
///////////////////////////////////////////////////////////////////////////////
// viewmanager.h
// ============
// Manage the viewing of 3D objects within the viewport - camera, projection
//
// AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
// Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
//
// UPDATED: Added mouse scroll callback for camera movement speed adjustment.
///////////////////////////////////////////////////////////////////////////////

#pragma once

#include "ShaderManager.h"
#include "camera.h"

// GLFW library
#include "GLFW/glfw3.h"

class ViewManager
{
public:
    // Constructor
    ViewManager(ShaderManager* pShaderManager);

    // Destructor
    ~ViewManager();

    // Mouse position callback for camera orientation
    static void Mouse_Position_Callback(
        GLFWwindow* window,
        double xMousePos,
        double yMousePos);

    // Mouse scroll callback for camera movement speed
    static void Mouse_Scroll_Callback(
        GLFWwindow* window,
        double xOffset,
        double yOffset);

private:
    // Pointer to shader manager object
    ShaderManager* m_pShaderManager;

    // Active OpenGL display window
    GLFWwindow* m_pWindow;

    // Process keyboard events for camera movement
    void ProcessKeyboardEvents();

public:
    // Create the initial OpenGL display window
    GLFWwindow* CreateDisplayWindow(const char* windowTitle);

    // Prepare the camera view and projection matrices
    void PrepareSceneView();
};