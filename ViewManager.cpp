
///////////////////////////////////////////////////////////////////////////////
// viewmanager.cpp
// ============
// Manage the viewing of 3D objects within the viewport - camera, projection
//
// AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
// Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
//
// UPDATED: Added vertical camera movement, mouse scroll speed adjustment,
//          and perspective/orthographic projection switching.
///////////////////////////////////////////////////////////////////////////////

#include "ViewManager.h"

// GLM Math Header inclusions
#include <glm/glm.hpp>
#include <glm/gtx/transform.hpp>
#include <glm/gtc/type_ptr.hpp>
#include <glm/gtc/matrix_transform.hpp>

// Declaration of global variables and defines
namespace
{
    // Window dimensions
    const int WINDOW_WIDTH = 1000;
    const int WINDOW_HEIGHT = 800;

    const char* g_ViewName = "view";
    const char* g_ProjectionName = "projection";

    // Camera object
    Camera* g_pCamera = nullptr;

    // Mouse movement variables
    float gLastX = WINDOW_WIDTH / 2.0f;
    float gLastY = WINDOW_HEIGHT / 2.0f;
    bool gFirstMouse = true;

    // Frame timing variables
    float gDeltaTime = 0.0f;
    float gLastFrame = 0.0f;

    // Projection setting
    // False = Perspective
    // True = Orthographic
    bool bOrthographicProjection = false;
}


/***********************************************************
 * ViewManager()
 *
 * Constructor for the class
 ***********************************************************/
ViewManager::ViewManager(ShaderManager* pShaderManager)
{
    m_pShaderManager = pShaderManager;
    m_pWindow = NULL;

    g_pCamera = new Camera();

    // Default camera position and orientation
    g_pCamera->Position = glm::vec3(0.0f, 5.0f, 12.0f);

    // Synchronize camera yaw and pitch with starting direction
    g_pCamera->Yaw = -90.0f;
    g_pCamera->Pitch = -14.04f;

    // Update camera direction
    g_pCamera->ProcessMouseMovement(0.0f, 0.0f);

    // Set camera up direction
    g_pCamera->Up = glm::vec3(0.0f, 1.0f, 0.0f);

    // Set camera zoom and movement speed
    g_pCamera->Zoom = 80;
    g_pCamera->MovementSpeed = 20;
}

/***********************************************************
 * ~ViewManager()
 *
 * Destructor for the class
 ***********************************************************/
ViewManager::~ViewManager()
{
    m_pShaderManager = NULL;
    m_pWindow = NULL;

    if (NULL != g_pCamera)
    {
        delete g_pCamera;
        g_pCamera = NULL;
    }
}

/***********************************************************
 * CreateDisplayWindow()
 *
 * Creates the main OpenGL display window.
 ***********************************************************/
GLFWwindow* ViewManager::CreateDisplayWindow(const char* windowTitle)
{
    GLFWwindow* window = nullptr;

    window = glfwCreateWindow(
        WINDOW_WIDTH,
        WINDOW_HEIGHT,
        windowTitle,
        NULL,
        NULL);

    if (window == NULL)
    {
        std::cout << "Failed to create GLFW window" << std::endl;
        glfwTerminate();
        return NULL;
    }

    glfwMakeContextCurrent(window);

    // Capture mouse movement
    glfwSetInputMode(window, GLFW_CURSOR, GLFW_CURSOR_DISABLED);

    // Register mouse position callback
    glfwSetCursorPosCallback(
        window,
        &ViewManager::Mouse_Position_Callback);

    // Register mouse scroll callback
    glfwSetScrollCallback(
        window,
        &ViewManager::Mouse_Scroll_Callback);

    // Enable blending
    glEnable(GL_BLEND);
    glBlendFunc(GL_SRC_ALPHA, GL_ONE_MINUS_SRC_ALPHA);

    m_pWindow = window;

    return window;
}

/***********************************************************
 * Mouse_Position_Callback()
 *
 * Processes mouse movement to change camera orientation.
 ***********************************************************/
void ViewManager::Mouse_Position_Callback(
    GLFWwindow* window,
    double xMousePos,
    double yMousePos)
{
    if (gFirstMouse)
    {
        gLastX = static_cast<float>(xMousePos);
        gLastY = static_cast<float>(yMousePos);
        gFirstMouse = false;
    }

    // Calculate mouse movement offsets
    float xOffset = static_cast<float>(xMousePos) - gLastX;
    float yOffset = gLastY - static_cast<float>(yMousePos);

    // Update previous mouse positions
    gLastX = static_cast<float>(xMousePos);
    gLastY = static_cast<float>(yMousePos);

    // Update camera orientation
    g_pCamera->ProcessMouseMovement(xOffset, yOffset);
}

/***********************************************************
 * Mouse_Scroll_Callback()
 *
 * Adjusts camera movement speed using the mouse scroll wheel.
 ***********************************************************/
void ViewManager::Mouse_Scroll_Callback(
    GLFWwindow* window,
    double xOffset,
    double yOffset)
{
    // Increase or decrease camera movement speed
    g_pCamera->MovementSpeed +=
        static_cast<float>(yOffset) * 3.0f;

    // Set minimum camera speed
    if (g_pCamera->MovementSpeed < 1.0f)
    {
        g_pCamera->MovementSpeed = 1.0f;
    }

    // Set maximum camera speed
    if (g_pCamera->MovementSpeed > 100.0f)
    {
        g_pCamera->MovementSpeed = 100.0f;
    }

    // Display current camera speed for testing
    std::cout << "Camera Speed: "
        << g_pCamera->MovementSpeed
        << std::endl;
}

/***********************************************************
 * ProcessKeyboardEvents()
 *
 * Processes keyboard input for camera movement and
 * projection switching.
 ***********************************************************/
void ViewManager::ProcessKeyboardEvents()
{
    // Close application using Escape
    if (glfwGetKey(m_pWindow, GLFW_KEY_ESCAPE) == GLFW_PRESS)
    {
        glfwSetWindowShouldClose(m_pWindow, true);
    }

    // Move camera forward
    if (glfwGetKey(m_pWindow, GLFW_KEY_W) == GLFW_PRESS)
    {
        g_pCamera->ProcessKeyboard(FORWARD, gDeltaTime);
    }

    // Move camera backward
    if (glfwGetKey(m_pWindow, GLFW_KEY_S) == GLFW_PRESS)
    {
        g_pCamera->ProcessKeyboard(BACKWARD, gDeltaTime);
    }

    // Move camera left
    if (glfwGetKey(m_pWindow, GLFW_KEY_A) == GLFW_PRESS)
    {
        g_pCamera->ProcessKeyboard(LEFT, gDeltaTime);
    }

    // Move camera right
    if (glfwGetKey(m_pWindow, GLFW_KEY_D) == GLFW_PRESS)
    {
        g_pCamera->ProcessKeyboard(RIGHT, gDeltaTime);
    }

    // Move camera upward
    if (glfwGetKey(m_pWindow, GLFW_KEY_Q) == GLFW_PRESS)
    {
        g_pCamera->Position.y +=
            g_pCamera->MovementSpeed * gDeltaTime;
    }

    // Move camera downward
    if (glfwGetKey(m_pWindow, GLFW_KEY_E) == GLFW_PRESS)
    {
        g_pCamera->Position.y -=
            g_pCamera->MovementSpeed * gDeltaTime;
    }

    // Switch to perspective projection
    if (glfwGetKey(m_pWindow, GLFW_KEY_P) == GLFW_PRESS)
    {
        bOrthographicProjection = false;
    }

    // Switch to orthographic projection
    if (glfwGetKey(m_pWindow, GLFW_KEY_O) == GLFW_PRESS)
    {
        bOrthographicProjection = true;
    }
}



/***********************************************************
 * PrepareSceneView()
 *
 * Updates camera view and projection matrices for rendering.
 ***********************************************************/
void ViewManager::PrepareSceneView()
{
    glm::mat4 view;
    glm::mat4 projection;

    // Calculate time between frames
    float currentFrame = static_cast<float>(glfwGetTime());

    gDeltaTime = currentFrame - gLastFrame;
    gLastFrame = currentFrame;

    // Process keyboard input
    ProcessKeyboardEvents();

    // Use the same camera view for both projection modes
    // to preserve camera position and orientation
    view = g_pCamera->GetViewMatrix();

    // Store the current camera position for lighting
    glm::vec3 viewPosition = g_pCamera->Position;

    // Select projection type
    if (bOrthographicProjection)
    {
        // Orthographic projection
        projection = glm::ortho(
            -10.0f,
            10.0f,
            -8.0f,
            8.0f,
            0.1f,
            100.0f
        );
    }
    else
    {
        // Perspective projection
        projection = glm::perspective(
            glm::radians(g_pCamera->Zoom),
            (GLfloat)WINDOW_WIDTH / (GLfloat)WINDOW_HEIGHT,
            0.1f,
            100.0f
        );
    }

    // Update shader matrices
    if (NULL != m_pShaderManager)
    {
        m_pShaderManager->setMat4Value(
            g_ViewName,
            view
        );

        m_pShaderManager->setMat4Value(
            g_ProjectionName,
            projection
        );

        m_pShaderManager->setVec3Value(
            "viewPosition",
            viewPosition
        );
    }
}
