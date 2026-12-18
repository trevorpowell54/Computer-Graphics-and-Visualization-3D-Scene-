///////////////////////////////////////////////////////////////////////////////
// scenemanager.cpp
// ============
// manage the preparing and rendering of 3D scenes - textures, materials, lighting
//
//  AUTHOR: Brian Battersby - SNHU Instructor / Computer Science
//	Created for CS-330-Computational Graphics and Visualization, Nov. 1st, 2023
///////////////////////////////////////////////////////////////////////////////

#include "SceneManager.h"

#ifndef STB_IMAGE_IMPLEMENTATION
#define STB_IMAGE_IMPLEMENTATION
#include "stb_image.h"
#endif

#include <glm/gtx/transform.hpp>

// declaration of global variables
namespace
{
	const char* g_ModelName = "model";
	const char* g_ColorValueName = "objectColor";
	const char* g_TextureValueName = "objectTexture";
	const char* g_UseTextureName = "bUseTexture";
	const char* g_UseLightingName = "bUseLighting";
}

/***********************************************************
 *  SceneManager()
 *
 *  The constructor for the class
 ***********************************************************/
SceneManager::SceneManager(ShaderManager *pShaderManager)
{
	m_pShaderManager = pShaderManager;
	m_basicMeshes = new ShapeMeshes();
}

/***********************************************************
 *  ~SceneManager()
 *
 *  The destructor for the class
 ***********************************************************/
SceneManager::~SceneManager()
{
	m_pShaderManager = NULL;
	delete m_basicMeshes;
	m_basicMeshes = NULL;
}

/***********************************************************
 *  CreateGLTexture()
 *
 *  This method is used for loading textures from image files,
 *  configuring the texture mapping parameters in OpenGL,
 *  generating the mipmaps, and loading the read texture into
 *  the next available texture slot in memory.
 ***********************************************************/
bool SceneManager::CreateGLTexture(const char* filename, std::string tag)
{
	int width = 0;
	int height = 0;
	int colorChannels = 0;
	GLuint textureID = 0;

	// indicate to always flip images vertically when loaded
	stbi_set_flip_vertically_on_load(true);

	// try to parse the image data from the specified image file
	unsigned char* image = stbi_load(
		filename,
		&width,
		&height,
		&colorChannels,
		0);

	// if the image was successfully read from the image file
	if (image)
	{
		std::cout << "Successfully loaded image:" << filename << ", width:" << width << ", height:" << height << ", channels:" << colorChannels << std::endl;

		glGenTextures(1, &textureID);
		glBindTexture(GL_TEXTURE_2D, textureID);

		// set the texture wrapping parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_S, GL_REPEAT);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_WRAP_T, GL_REPEAT);
		// set texture filtering parameters
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MIN_FILTER, GL_LINEAR);
		glTexParameteri(GL_TEXTURE_2D, GL_TEXTURE_MAG_FILTER, GL_LINEAR);

		// if the loaded image is in RGB format
		if (colorChannels == 3)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGB8, width, height, 0, GL_RGB, GL_UNSIGNED_BYTE, image);
		// if the loaded image is in RGBA format - it supports transparency
		else if (colorChannels == 4)
			glTexImage2D(GL_TEXTURE_2D, 0, GL_RGBA8, width, height, 0, GL_RGBA, GL_UNSIGNED_BYTE, image);
		else
		{
			std::cout << "Not implemented to handle image with " << colorChannels << " channels" << std::endl;
			return false;
		}

		// generate the texture mipmaps for mapping textures to lower resolutions
		glGenerateMipmap(GL_TEXTURE_2D);

		// free the image data from local memory
		stbi_image_free(image);
		glBindTexture(GL_TEXTURE_2D, 0); // Unbind the texture

		// register the loaded texture and associate it with the special tag string
		m_textureIDs[m_loadedTextures].ID = textureID;
		m_textureIDs[m_loadedTextures].tag = tag;
		m_loadedTextures++;

		return true;
	}

	std::cout << "Could not load image:" << filename << std::endl;

	// Error loading the image
	return false;
}

/***********************************************************
 *  BindGLTextures()
 *
 *  This method is used for binding the loaded textures to
 *  OpenGL texture memory slots.  There are up to 16 slots.
 ***********************************************************/
void SceneManager::BindGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		// bind textures on corresponding texture units
		glActiveTexture(GL_TEXTURE0 + i);
		glBindTexture(GL_TEXTURE_2D, m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  DestroyGLTextures()
 *
 *  This method is used for freeing the memory in all the
 *  used texture memory slots.
 ***********************************************************/
void SceneManager::DestroyGLTextures()
{
	for (int i = 0; i < m_loadedTextures; i++)
	{
		glGenTextures(1, &m_textureIDs[i].ID);
	}
}

/***********************************************************
 *  FindTextureID()
 *
 *  This method is used for getting an ID for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureID(std::string tag)
{
	int textureID = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureID = m_textureIDs[index].ID;
			bFound = true;
		}
		else
			index++;
	}

	return(textureID);
}

/***********************************************************
 *  FindTextureSlot()
 *
 *  This method is used for getting a slot index for the previously
 *  loaded texture bitmap associated with the passed in tag.
 ***********************************************************/
int SceneManager::FindTextureSlot(std::string tag)
{
	int textureSlot = -1;
	int index = 0;
	bool bFound = false;

	while ((index < m_loadedTextures) && (bFound == false))
	{
		if (m_textureIDs[index].tag.compare(tag) == 0)
		{
			textureSlot = index;
			bFound = true;
		}
		else
			index++;
	}

	return(textureSlot);
}

/***********************************************************
 *  FindMaterial()
 *
 *  This method is used for getting a material from the previously
 *  defined materials list that is associated with the passed in tag.
 ***********************************************************/
bool SceneManager::FindMaterial(std::string tag, OBJECT_MATERIAL& material)
{
	if (m_objectMaterials.size() == 0)
	{
		return(false);
	}

	int index = 0;
	bool bFound = false;
	while ((index < m_objectMaterials.size()) && (bFound == false))
	{
		if (m_objectMaterials[index].tag.compare(tag) == 0)
		{
			bFound = true;
			material.diffuseColor = m_objectMaterials[index].diffuseColor;
			material.specularColor = m_objectMaterials[index].specularColor;
			material.shininess = m_objectMaterials[index].shininess;
		}
		else
		{
			index++;
		}
	}

	return(true);
}

/***********************************************************
 *  SetTransformations()
 *
 *  This method is used for setting the transform buffer
 *  using the passed in transformation values.
 ***********************************************************/
void SceneManager::SetTransformations(
	glm::vec3 scaleXYZ,
	float XrotationDegrees,
	float YrotationDegrees,
	float ZrotationDegrees,
	glm::vec3 positionXYZ)
{
	// variables for this method
	glm::mat4 modelView;
	glm::mat4 scale;
	glm::mat4 rotationX;
	glm::mat4 rotationY;
	glm::mat4 rotationZ;
	glm::mat4 translation;

	// set the scale value in the transform buffer
	scale = glm::scale(scaleXYZ);
	// set the rotation values in the transform buffer
	rotationX = glm::rotate(glm::radians(XrotationDegrees), glm::vec3(1.0f, 0.0f, 0.0f));
	rotationY = glm::rotate(glm::radians(YrotationDegrees), glm::vec3(0.0f, 1.0f, 0.0f));
	rotationZ = glm::rotate(glm::radians(ZrotationDegrees), glm::vec3(0.0f, 0.0f, 1.0f));
	// set the translation value in the transform buffer
	translation = glm::translate(positionXYZ);

	modelView = translation * rotationZ * rotationY * rotationX * scale;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setMat4Value(g_ModelName, modelView);
	}
}

/***********************************************************
 *  SetShaderColor()
 *
 *  This method is used for setting the passed in color
 *  into the shader for the next draw command
 ***********************************************************/
void SceneManager::SetShaderColor(
	float redColorValue,
	float greenColorValue,
	float blueColorValue,
	float alphaValue)
{
	// variables for this method
	glm::vec4 currentColor;

	currentColor.r = redColorValue;
	currentColor.g = greenColorValue;
	currentColor.b = blueColorValue;
	currentColor.a = alphaValue;

	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, false);
		m_pShaderManager->setVec4Value(g_ColorValueName, currentColor);
	}
}

/***********************************************************
 *  SetShaderTexture()
 *
 *  This method is used for setting the texture data
 *  associated with the passed in ID into the shader.
 ***********************************************************/
void SceneManager::SetShaderTexture(
	std::string textureTag)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setIntValue(g_UseTextureName, true);

		int textureID = -1;
		textureID = FindTextureSlot(textureTag);
		m_pShaderManager->setSampler2DValue(g_TextureValueName, textureID);
	}
}

/***********************************************************
 *  SetTextureUVScale()
 *
 *  This method is used for setting the texture UV scale
 *  values into the shader.
 ***********************************************************/
void SceneManager::SetTextureUVScale(float u, float v)
{
	if (NULL != m_pShaderManager)
	{
		m_pShaderManager->setVec2Value("UVscale", glm::vec2(u, v));
	}
}

/***********************************************************
 *  SetShaderMaterial()
 *
 *  This method is used for passing the material values
 *  into the shader.
 ***********************************************************/
void SceneManager::SetShaderMaterial(
	std::string materialTag)
{
	if (m_objectMaterials.size() > 0)
	{
		OBJECT_MATERIAL material;
		bool bReturn = false;

		bReturn = FindMaterial(materialTag, material);
		if (bReturn == true)
		{
			m_pShaderManager->setVec3Value("material.diffuseColor", material.diffuseColor);
			m_pShaderManager->setVec3Value("material.specularColor", material.specularColor);
			m_pShaderManager->setFloatValue("material.shininess", material.shininess);
		}
	}
}

/**************************************************************/
/*** STUDENTS CAN MODIFY the code in the methods BELOW for  ***/
/*** preparing and rendering their own 3D replicated scenes.***/
/*** Please refer to the code in the OpenGL sample project  ***/
/*** for assistance.                                        ***/
/**************************************************************/

/***********************************************************
 *  DefineObjectMaterials()
 *
 *  This method is used for configuring the various material
 *  settings for all of the objects within the 3D scene.
 ***********************************************************/
void SceneManager::DefineObjectMaterials()
{
	// Polished wooden desk (warm, broad sheen)
	OBJECT_MATERIAL woodMaterial;
	woodMaterial.diffuseColor = glm::vec3(0.90f, 0.85f, 0.80f);
	woodMaterial.specularColor = glm::vec3(0.55f, 0.48f, 0.40f);
	woodMaterial.shininess = 24.0f;
	woodMaterial.tag = "wood_desk";
	m_objectMaterials.push_back(woodMaterial);

	// Brushed laptop metal (crisp, bright silver reflections)
	OBJECT_MATERIAL metalMaterial;
	metalMaterial.diffuseColor = glm::vec3(0.85f, 0.87f, 0.92f);
	metalMaterial.specularColor = glm::vec3(1.0f, 1.0f, 1.0f);
	metalMaterial.shininess = 96.0f;
	metalMaterial.tag = "metal_laptop";
	m_objectMaterials.push_back(metalMaterial);

	// Glossy ceramic mug (smooth white highlight)
	OBJECT_MATERIAL ceramicMaterial;
	ceramicMaterial.diffuseColor = glm::vec3(0.95f, 0.95f, 0.95f);
	ceramicMaterial.specularColor = glm::vec3(0.90f, 0.90f, 0.92f);
	ceramicMaterial.shininess = 64.0f;
	ceramicMaterial.tag = "ceramic_mug";
	m_objectMaterials.push_back(ceramicMaterial);

	// Matte surfaces (books, notebook, lamp shade - soft diffuse, almost no glare)
	OBJECT_MATERIAL matteMaterial;
	matteMaterial.diffuseColor = glm::vec3(0.80f, 0.80f, 0.80f);
	matteMaterial.specularColor = glm::vec3(0.10f, 0.10f, 0.10f);
	matteMaterial.shininess = 4.0f;
	matteMaterial.tag = "matte_paper";
	m_objectMaterials.push_back(matteMaterial);
}

/***********************************************************
 * SetupSceneLights()
 *
 * Illuminates the entire scene evenly while projecting a
 * warm, visible spotlight beam from the desk lamp.
 ***********************************************************/

/***********************************************************
 * SetupSceneLights()
 *
 * Illuminates the desk brightly with warm golden sunlight,
 * a sunlit background wall glow, soft daylight fill, and
 * a focused desk lamp spotlight beam.
 ***********************************************************/
void SceneManager::SetupSceneLights()
{
	// Enable Phong lighting
	m_pShaderManager->setIntValue("bUseLighting", 1);

	// 1. Directional Light - Warm sunlight streaming from upper-left toward the desk & wall
	m_pShaderManager->setVec3Value("directionalLight.direction", 0.35f, -0.70f, 0.45f);
	m_pShaderManager->setVec3Value("directionalLight.ambient", 0.38f, 0.36f, 0.32f);
	m_pShaderManager->setVec3Value("directionalLight.diffuse", 1.35f, 1.25f, 1.08f);
	m_pShaderManager->setVec3Value("directionalLight.specular", 1.15f, 1.08f, 0.95f);
	m_pShaderManager->setIntValue("directionalLight.bActive", 1);

	// 2. Point Light 0 - Warm bulb glow positioned slightly below/in front of the lamp shade
	m_pShaderManager->setVec3Value("pointLights[0].position", 3.50f, 3.00f, -0.80f);
	m_pShaderManager->setVec3Value("pointLights[0].ambient", 0.08f, 0.06f, 0.03f);
	m_pShaderManager->setVec3Value("pointLights[0].diffuse", 1.15f, 0.92f, 0.55f);
	m_pShaderManager->setVec3Value("pointLights[0].specular", 1.10f, 0.90f, 0.55f);
	m_pShaderManager->setIntValue("pointLights[0].bActive", 1);

	// 3. Point Light 1 - Front-left fill to bring out the mug, books, and front wood grain
	m_pShaderManager->setVec3Value("pointLights[1].position", -6.5f, 5.0f, 6.0f);
	m_pShaderManager->setVec3Value("pointLights[1].ambient", 0.10f, 0.10f, 0.12f);
	m_pShaderManager->setVec3Value("pointLights[1].diffuse", 0.85f, 0.88f, 0.95f);
	m_pShaderManager->setVec3Value("pointLights[1].specular", 0.70f, 0.75f, 0.85f);
	m_pShaderManager->setIntValue("pointLights[1].bActive", 1);

	// 4. Point Light 2 - Cool blue-white bounce from the laptop screen onto the keyboard
	m_pShaderManager->setVec3Value("pointLights[2].position", -0.3f, 2.0f, 0.5f);
	m_pShaderManager->setVec3Value("pointLights[2].ambient", 0.04f, 0.05f, 0.08f);
	m_pShaderManager->setVec3Value("pointLights[2].diffuse", 0.50f, 0.62f, 0.80f);
	m_pShaderManager->setVec3Value("pointLights[2].specular", 0.90f, 1.00f, 1.15f);
	m_pShaderManager->setIntValue("pointLights[2].bActive", 1);

	// 5. Point Light 3 - Bright golden sunbeam pool on the background wall
	m_pShaderManager->setVec3Value("pointLights[3].position", -3.0f, 5.5f, -9.5f);
	m_pShaderManager->setVec3Value("pointLights[3].ambient", 0.18f, 0.15f, 0.10f);
	m_pShaderManager->setVec3Value("pointLights[3].diffuse", 1.80f, 1.55f, 1.15f);
	m_pShaderManager->setVec3Value("pointLights[3].specular", 0.50f, 0.45f, 0.35f);
	m_pShaderManager->setIntValue("pointLights[3].bActive", 1);

	// 6. Spotlight - Strong warm pool of light matching your visual light cone
	m_pShaderManager->setVec3Value("spotLight.position", 3.60f, 3.10f, -0.90f);
	m_pShaderManager->setVec3Value("spotLight.direction", -0.75f, -0.60f, 0.28f);

	m_pShaderManager->setFloatValue("spotLight.cutOff", glm::cos(glm::radians(22.0f)));
	m_pShaderManager->setFloatValue("spotLight.outerCutOff", glm::cos(glm::radians(36.0f)));

	m_pShaderManager->setFloatValue("spotLight.constant", 1.0f);
	m_pShaderManager->setFloatValue("spotLight.linear", 0.007f);
	m_pShaderManager->setFloatValue("spotLight.quadratic", 0.0002f);

	m_pShaderManager->setVec3Value("spotLight.ambient", 0.10f, 0.08f, 0.04f);
	m_pShaderManager->setVec3Value("spotLight.diffuse", 2.60f, 2.10f, 1.25f);
	m_pShaderManager->setVec3Value("spotLight.specular", 2.40f, 2.00f, 1.30f);
	m_pShaderManager->setIntValue("spotLight.bActive", 1);
}






/***********************************************************
 * PrepareScene()
 *
 * This method is used for preparing the 3D scene by loading
 * the shapes, textures in memory to support the 3D scene
 * rendering
 ***********************************************************/
void SceneManager::PrepareScene()
{
	bool bReturn = false;

	// ADD THESE LINES:
	bReturn = CreateGLTexture("textures/wood_desk.jpg", "desk_wood");
	bReturn = CreateGLTexture("textures/book_cover_black.jpg", "book_black");
	bReturn = CreateGLTexture("textures/book_cover_blue.jpg", "book_blue");
	bReturn = CreateGLTexture("textures/book_cover_red.jpg", "book_red");
	bReturn = CreateGLTexture("textures/book_pages.jpg", "book_pages");
	bReturn = CreateGLTexture("textures/ceramic_mug.jpg", "mug_ceramic");
	bReturn = CreateGLTexture("textures/laptop_metal.jpg", "laptop_metal");
	bReturn = CreateGLTexture("textures/laptop_keys.jpg", "laptop_keys");
	bReturn = CreateGLTexture("textures/laptop_screen.jpg", "laptop_screen");

	BindGLTextures();

	BindGLTextures();

	// KEEP THESE LINES AS-IS:
	m_basicMeshes->LoadPlaneMesh();
	m_basicMeshes->LoadBoxMesh();
	m_basicMeshes->LoadCylinderMesh();
	m_basicMeshes->LoadConeMesh();
	m_basicMeshes->LoadSphereMesh();
	m_basicMeshes->LoadTorusMesh();
}

/***********************************************************
 *  RenderScene()
 *
 *  This method renders the 3D desk scene using basic shapes,
 *  transformations, rotations, scaling, and colors.
 ***********************************************************/
void SceneManager::RenderScene()
{
	glm::vec3 scaleXYZ;
	float XrotationDegrees = 0.0f;
	float YrotationDegrees = 0.0f;
	float ZrotationDegrees = 0.0f;
	glm::vec3 positionXYZ;


	// =========================================================
	// Sunlit Background Wall (Warm Morning Daylight)
	// =========================================================
	scaleXYZ = glm::vec3(35.0f, 1.0f, 22.0f);
	XrotationDegrees = 90.0f;
	YrotationDegrees = 0.0f;
	ZrotationDegrees = 0.0f;
	positionXYZ = glm::vec3(0.0f, 7.0f, -12.0f);

	SetTransformations(
		scaleXYZ,
		XrotationDegrees,
		YrotationDegrees,
		ZrotationDegrees,
		positionXYZ);

	// Keep lighting ON so pointLights[3] creates a warm sunbeam gradient across the wall
	m_pShaderManager->setIntValue("bUseTexture", 0);
	SetShaderColor(1.0f, 0.94f, 0.82f, 1.0f); // Warmer sunlit cream
	SetShaderMaterial("ceramic_mug"); // Higher diffuse (0.95) so the wall reflects bright sunlight

	m_basicMeshes->DrawPlaneMesh();

	// Configure and enable scene lights while the shader program is active
	SetupSceneLights();

	
// ================================================================
// 1. WOODEN DESK SURFACE
// ================================================================
scaleXYZ = glm::vec3(18.0f, 1.0f, 10.0f);
positionXYZ = glm::vec3(0.0f, 0.0f, 0.0f);

SetTransformations(
    scaleXYZ,
    0.0f,
    0.0f,
    0.0f,
    positionXYZ
);

// Apply wood material and texture
SetTextureUVScale(4.0f, 2.0f);
SetShaderMaterial("wood_desk");
SetShaderTexture("desk_wood");

m_basicMeshes->DrawPlaneMesh();



	// =================================================================
	// 2. SILVER & BLACK LAPTOP WITH INDIVIDUAL KEYCAPS (Center)
	// =================================================================
	// Laptop Lower Silver Base Chassis (Box)
	scaleXYZ = glm::vec3(5.8f, 0.14f, 3.8f);
	positionXYZ = glm::vec3(-0.3f, 0.07f, 0.5f);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetTextureUVScale(2.0f, 2.0f);
	SetShaderTexture("laptop_metal"); // Brushed aluminum silver
	m_basicMeshes->DrawBoxMesh();

	// Laptop Keyboard Recessed Dark Well Backing (Box)
	scaleXYZ = glm::vec3(5.15f, 0.02f, 1.90f);
	positionXYZ = glm::vec3(-0.3f, 0.142f, 0.05f);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderTexture("laptop_keys"); // Dark matte keyboard well
	m_basicMeshes->DrawBoxMesh();

	// Laptop Individual 3D Keycaps (Rows 1 to 5 via Loops)
	float rowZPositions[5] = { -0.73f, -0.45f, -0.15f, 0.15f, 0.45f };
	float rowZScales[5] = { 0.16f,  0.24f,  0.24f,  0.24f,  0.24f };

	// Bind keycap texture once before the loop for clean, fast rendering
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderTexture("laptop_keys");

	for (int row = 0; row < 5; row++)
	{
		float currentX = -2.80f;
		int numKeys = 14;

		for (int col = 0; col < numKeys; col++)
		{
			float keyWidth = 0.31f;

			if (row == 2 && (col == 0 || col == 13)) keyWidth = 0.48f;
			if (row == 3 && (col == 0 || col == 13)) keyWidth = 0.56f;
			if (row == 4 && (col == 0 || col == 13)) keyWidth = 0.72f;

			float stepX = (5.00f) / (float)numKeys;
			float keyCenterX = -2.80f + (col + 0.5f) * stepX;

			if (keyWidth > stepX - 0.04f)
			{
				keyWidth = stepX - 0.04f;
			}

			scaleXYZ = glm::vec3(keyWidth, 0.035f, rowZScales[row]);
			positionXYZ = glm::vec3(keyCenterX, 0.162f, rowZPositions[row]);
			SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
			m_basicMeshes->DrawBoxMesh();
		}
	}

	// Row 6: Bottom Row (Left Modifiers, Wide Spacebar, Right Modifiers & Arrows)
	float bottomZ = 0.75f;
	float bottomHeight = 0.24f;

	// Left Modifiers (Fn, Control, Option)
	float leftModX[] = { -2.63f, -2.27f, -1.91f };
	for (int i = 0; i < 3; i++)
	{
		scaleXYZ = glm::vec3(0.31f, 0.035f, bottomHeight);
		positionXYZ = glm::vec3(leftModX[i], 0.162f, bottomZ);
		SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
		m_basicMeshes->DrawBoxMesh();
	}

	// Left Command Key (Wider)
	scaleXYZ = glm::vec3(0.42f, 0.035f, bottomHeight);
	positionXYZ = glm::vec3(-1.49f, 0.162f, bottomZ);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	m_basicMeshes->DrawBoxMesh();

	// Center Spacebar (Extra Wide)
	scaleXYZ = glm::vec3(1.80f, 0.035f, bottomHeight);
	positionXYZ = glm::vec3(-0.32f, 0.162f, bottomZ);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	m_basicMeshes->DrawBoxMesh();

	// Right Command Key (Wider)
	scaleXYZ = glm::vec3(0.38f, 0.035f, bottomHeight);
	positionXYZ = glm::vec3(0.83f, 0.162f, bottomZ);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	m_basicMeshes->DrawBoxMesh();

	// Right Option Key
	scaleXYZ = glm::vec3(0.29f, 0.035f, bottomHeight);
	positionXYZ = glm::vec3(1.21f, 0.162f, bottomZ);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	m_basicMeshes->DrawBoxMesh();

	// Right Arrow Cluster
	float arrowX[] = { 1.53f, 1.82f, 2.11f };
	for (int i = 0; i < 3; i++)
	{
		if (i == 1)
		{
			// Up Arrow (Top Half)
			scaleXYZ = glm::vec3(0.25f, 0.035f, 0.105f);
			positionXYZ = glm::vec3(arrowX[i], 0.162f, bottomZ - 0.065f);
			SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
			m_basicMeshes->DrawBoxMesh();

			// Down Arrow (Bottom Half)
			scaleXYZ = glm::vec3(0.25f, 0.035f, 0.105f);
			positionXYZ = glm::vec3(arrowX[i], 0.162f, bottomZ + 0.065f);
			SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
			m_basicMeshes->DrawBoxMesh();
		}
		else
		{
			// Left & Right Arrows
			scaleXYZ = glm::vec3(0.25f, 0.035f, bottomHeight);
			positionXYZ = glm::vec3(arrowX[i], 0.162f, bottomZ);
			SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
			m_basicMeshes->DrawBoxMesh();
		}
	}

	// Laptop Trackpad Accent (Box)
	scaleXYZ = glm::vec3(1.8f, 0.03f, 1.15f);
	positionXYZ = glm::vec3(-0.3f, 0.145f, 1.65f);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderTexture("laptop_metal");
	m_basicMeshes->DrawBoxMesh();

	// Laptop Screen Lid Back Shell (Box - slightly tilted back -6 deg)
	scaleXYZ = glm::vec3(5.8f, 3.8f, 0.10f);
	positionXYZ = glm::vec3(-0.3f, 2.00f, -1.55f);
	SetTransformations(scaleXYZ, -6.0f, 0.0f, 0.0f, positionXYZ);
	SetTextureUVScale(2.0f, 2.0f);
	SetShaderTexture("laptop_metal"); // Brushed silver outer lid
	m_basicMeshes->DrawBoxMesh();

	// Laptop Screen Display Front Panel (Box)
	scaleXYZ = glm::vec3(5.65f, 3.65f, 0.05f);
	positionXYZ = glm::vec3(-0.3f, 2.00f, -1.50f);
	SetTransformations(scaleXYZ, -6.0f, 0.0f, 0.0f, positionXYZ);
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderTexture("laptop_screen"); // Desktop / code editor display
	m_basicMeshes->DrawBoxMesh();

	// ================================================================
   // 3. STACK OF THREE HARDCOVER BOOKS
   // ================================================================

   // BOOK 1 - BLACK

   // Bottom Cover
	scaleXYZ = glm::vec3(2.65f, 0.05f, 3.45f);
	positionXYZ = glm::vec3(-6.35f, 0.025f, -0.55f);
	SetTransformations(scaleXYZ, 0.0f, -26.0f, 0.0f, positionXYZ);
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderTexture("book_black");
	m_basicMeshes->DrawBoxMesh();

	// White Pages
	scaleXYZ = glm::vec3(2.52f, 0.26f, 3.32f);
	positionXYZ = glm::vec3(-6.35f, 0.18f, -0.55f);
	SetTransformations(scaleXYZ, 0.0f, -26.0f, 0.0f, positionXYZ);
	SetTextureUVScale(1.0f, 2.0f);
	SetShaderTexture("book_pages");
	m_basicMeshes->DrawBoxMesh();

	// Top Cover
	scaleXYZ = glm::vec3(2.65f, 0.05f, 3.45f);
	positionXYZ = glm::vec3(-6.35f, 0.335f, -0.55f);
	SetTransformations(scaleXYZ, 0.0f, -26.0f, 0.0f, positionXYZ);
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderTexture("book_black");
	m_basicMeshes->DrawBoxMesh();


	// BOOK 2 - RED

	// Bottom Cover
	scaleXYZ = glm::vec3(2.60f, 0.05f, 3.40f);
	positionXYZ = glm::vec3(-6.30f, 0.385f, -0.58f);
	SetTransformations(scaleXYZ, 0.0f, -24.0f, 0.0f, positionXYZ);
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderTexture("book_red");
	m_basicMeshes->DrawBoxMesh();

	// White Pages
	scaleXYZ = glm::vec3(2.47f, 0.26f, 3.27f);
	positionXYZ = glm::vec3(-6.30f, 0.54f, -0.58f);
	SetTransformations(scaleXYZ, 0.0f, -24.0f, 0.0f, positionXYZ);
	SetTextureUVScale(1.0f, 2.0f);
	SetShaderTexture("book_pages");
	m_basicMeshes->DrawBoxMesh();

	// Top Cover
	scaleXYZ = glm::vec3(2.60f, 0.05f, 3.40f);
	positionXYZ = glm::vec3(-6.30f, 0.695f, -0.58f);
	SetTransformations(scaleXYZ, 0.0f, -24.0f, 0.0f, positionXYZ);
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderTexture("book_red");
	m_basicMeshes->DrawBoxMesh();


	// BOOK 3 - NAVY BLUE

	// Bottom Cover
	scaleXYZ = glm::vec3(2.55f, 0.05f, 3.35f);
	positionXYZ = glm::vec3(-6.25f, 0.745f, -0.60f);
	SetTransformations(scaleXYZ, 0.0f, -28.0f, 0.0f, positionXYZ);
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderTexture("book_blue");
	m_basicMeshes->DrawBoxMesh();

	// White Pages
	scaleXYZ = glm::vec3(2.42f, 0.28f, 3.22f);
	positionXYZ = glm::vec3(-6.25f, 0.91f, -0.60f);
	SetTransformations(scaleXYZ, 0.0f, -28.0f, 0.0f, positionXYZ);
	SetTextureUVScale(1.0f, 2.0f);
	SetShaderTexture("book_pages");
	m_basicMeshes->DrawBoxMesh();

	// Top Cover
	scaleXYZ = glm::vec3(2.55f, 0.05f, 3.35f);
	positionXYZ = glm::vec3(-6.25f, 1.075f, -0.60f);
	SetTransformations(scaleXYZ, 0.0f, -28.0f, 0.0f, positionXYZ);
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderTexture("book_blue");
	m_basicMeshes->DrawBoxMesh();


	// ================================================================
	// 4. WHITE COFFEE MUG
	// ================================================================
	SetShaderMaterial("ceramic_mug");

	// Mug Body
	scaleXYZ = glm::vec3(0.68f, 1.45f, 0.68f);
	positionXYZ = glm::vec3(-4.55f, 0.0f, 1.95f);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderTexture("mug_ceramic");
	m_basicMeshes->DrawCylinderMesh();

	// Mug Handle
	scaleXYZ = glm::vec3(0.42f, 0.52f, 0.35f);
	positionXYZ = glm::vec3(-5.20f, 0.72f, 1.95f);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetTextureUVScale(1.0f, 1.0f);
	SetShaderTexture("mug_ceramic");
	m_basicMeshes->DrawTorusMesh();

	// ================================================================
// 5. BLACK ARTICULATED DESK LAMP
// ================================================================
	SetShaderMaterial("metal_laptop");

	// Circular Base
	scaleXYZ = glm::vec3(1.15f, 0.22f, 1.15f);
	positionXYZ = glm::vec3(5.6f, 0.0f, -1.2f);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderColor(0.20f, 0.20f, 0.22f, 1.0f);
	m_basicMeshes->DrawCylinderMesh();

	// Lower Lamp Arm
	scaleXYZ = glm::vec3(0.10f, 2.5f, 0.10f);
	positionXYZ = glm::vec3(5.6f, 0.20f, -1.2f);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, -14.0f, positionXYZ);
	SetShaderColor(0.22f, 0.22f, 0.25f, 1.0f);
	m_basicMeshes->DrawCylinderMesh();

	// Elbow Joint
	scaleXYZ = glm::vec3(0.20f, 0.20f, 0.20f);
	positionXYZ = glm::vec3(6.20f, 2.62f, -1.2f);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderColor(0.28f, 0.28f, 0.30f, 1.0f);
	m_basicMeshes->DrawSphereMesh();

	// Upper Lamp Arm
	scaleXYZ = glm::vec3(0.09f, 2.3f, 0.09f);
	positionXYZ = glm::vec3(6.20f, 2.62f, -1.2f);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 46.0f, positionXYZ);
	SetShaderColor(0.22f, 0.22f, 0.25f, 1.0f);
	m_basicMeshes->DrawCylinderMesh();

	// Lamp Shade Cap
	scaleXYZ = glm::vec3(0.32f, 0.45f, 0.32f);
	positionXYZ = glm::vec3(4.55f, 4.18f, -1.2f);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 38.0f, positionXYZ);
	SetShaderColor(0.20f, 0.20f, 0.22f, 1.0f);
	m_basicMeshes->DrawCylinderMesh();

	// Lamp Shade Hood
	scaleXYZ = glm::vec3(1.10f, 1.25f, 1.10f);
	positionXYZ = glm::vec3(3.75f, 3.15f, -1.2f);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, -38.0f, positionXYZ);
	SetShaderColor(0.20f, 0.20f, 0.22f, 1.0f);
	m_basicMeshes->DrawConeMesh();

	// Warm Light Bulb (Emissive glow when lamp is ON)
	m_pShaderManager->setIntValue("bUseLighting", 0);
	scaleXYZ = glm::vec3(0.45f, 0.35f, 0.45f);
	positionXYZ = glm::vec3(3.95f, 3.35f, -1.2f);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, -38.0f, positionXYZ);
	SetShaderColor(1.00f, 0.96f, 0.80f, 1.0f);
	m_basicMeshes->DrawSphereMesh();
	m_pShaderManager->setIntValue("bUseLighting", 1);

	// ================================================================
	// 6. BLACK PENCIL HOLDER AND PENS/PENCILS
	// ================================================================
	SetShaderMaterial("matte_paper");

	// Pencil Holder
	scaleXYZ = glm::vec3(0.62f, 1.35f, 0.62f);
	positionXYZ = glm::vec3(4.1f, 0.0f, 0.1f);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, 0.0f, positionXYZ);
	SetShaderColor(0.20f, 0.20f, 0.22f, 1.0f);
	m_basicMeshes->DrawCylinderMesh();

	// Blue Pen
	scaleXYZ = glm::vec3(0.06f, 2.05f, 0.06f);
	positionXYZ = glm::vec3(3.95f, 0.25f, 0.15f);

	SetTransformations(scaleXYZ, 0.0f, 0.0f, 18.0f, positionXYZ);
	SetShaderColor(0.10f, 0.42f, 0.82f, 1.0f);
	m_basicMeshes->DrawCylinderMesh();

	// Black Pen
	scaleXYZ = glm::vec3(0.06f, 1.95f, 0.06f);
	positionXYZ = glm::vec3(4.05f, 0.25f, 0.05f);
	SetTransformations(scaleXYZ, -5.0f, 0.0f, 10.0f, positionXYZ);
	SetShaderColor(0.24f, 0.24f, 0.26f, 1.0f);
	m_basicMeshes->DrawCylinderMesh();

	// Yellow Pencil
	scaleXYZ = glm::vec3(0.06f, 1.95f, 0.06f);
	positionXYZ = glm::vec3(4.20f, 0.25f, 0.15f);
	SetTransformations(scaleXYZ, 4.0f, 0.0f, -18.0f, positionXYZ);
	SetShaderColor(0.95f, 0.72f, 0.12f, 1.0f);
	m_basicMeshes->DrawCylinderMesh();

	// Yellow Pencil Wood Tip
	scaleXYZ = glm::vec3(0.06f, 0.22f, 0.06f);
	positionXYZ = glm::vec3(4.80f, 2.10f, 0.28f);
	SetTransformations(scaleXYZ, 4.0f, 0.0f, -18.0f, positionXYZ);
	SetShaderColor(0.85f, 0.70f, 0.52f, 1.0f);
	m_basicMeshes->DrawConeMesh();

	// Additional Dark Pen
	scaleXYZ = glm::vec3(0.055f, 1.85f, 0.055f);
	positionXYZ = glm::vec3(4.30f, 0.25f, 0.05f);
	SetTransformations(scaleXYZ, -4.0f, 0.0f, -12.0f, positionXYZ);
	SetShaderColor(0.22f, 0.22f, 0.24f, 1.0f);
	m_basicMeshes->DrawCylinderMesh();

	// =================================================================
	// 7. BLACK SPIRAL NOTEBOOK & CENTERED PEN WITH CONE TIP (Front Right)
	// =================================================================
	SetShaderMaterial("matte_paper");

	// Notebook White Pages Block (Box)
	scaleXYZ = glm::vec3(2.2f, 0.16f, 2.8f);
	positionXYZ = glm::vec3(5.3f, 0.08f, 2.0f);
	SetTransformations(scaleXYZ, 0.0f, 24.0f, 0.0f, positionXYZ);
	SetShaderColor(0.94f, 0.94f, 0.94f, 1.0f); // White pages
	m_basicMeshes->DrawBoxMesh();

	// Notebook Black Top Cover (Box)
	scaleXYZ = glm::vec3(2.22f, 0.04f, 2.82f);
	positionXYZ = glm::vec3(5.3f, 0.18f, 2.0f);
	SetTransformations(scaleXYZ, 0.0f, 24.0f, 0.0f, positionXYZ);
	SetShaderColor(0.12f, 0.12f, 0.14f, 1.0f); // Black cover
	m_basicMeshes->DrawBoxMesh();

	// Pen Main Charcoal Barrel Centered Over Notebook (Cylinder)
	scaleXYZ = glm::vec3(0.065f, 1.45f, 0.065f);
	positionXYZ = glm::vec3(5.95f, 0.265f, 2.38f);
	SetTransformations(scaleXYZ, 90.0f, -122.0f, 0.0f, positionXYZ);
	SetShaderColor(0.24f, 0.25f, 0.28f, 1.0f); // Charcoal barrel
	m_basicMeshes->DrawCylinderMesh();

	// Pen Silver Back Clicker Cap (Cylinder)
	scaleXYZ = glm::vec3(0.068f, 0.12f, 0.068f);
	positionXYZ = glm::vec3(5.95f, 0.265f, 2.38f);
	SetTransformations(scaleXYZ, 90.0f, -122.0f, 0.0f, positionXYZ);
	SetShaderColor(0.82f, 0.84f, 0.86f, 1.0f); // Silver clicker cap
	m_basicMeshes->DrawCylinderMesh();

	// Pen Silver Center Ring Accent (Cylinder - aligned at exact midpoint)
	scaleXYZ = glm::vec3(0.068f, 0.08f, 0.068f);
	positionXYZ = glm::vec3(5.335f, 0.265f, 1.996f);
	SetTransformations(scaleXYZ, 90.0f, -122.0f, 0.0f, positionXYZ);
	SetShaderColor(0.82f, 0.84f, 0.86f, 1.0f); // Silver center band
	m_basicMeshes->DrawCylinderMesh();

	// Pen Tapered Tip Pointing Upper-Left (Cone - attached flush at barrel end)
	scaleXYZ = glm::vec3(0.065f, 0.24f, 0.065f);
	positionXYZ = glm::vec3(4.720f, 0.265f, 1.612f);
	SetTransformations(scaleXYZ, 90.0f, -122.0f, 0.0f, positionXYZ);
	SetShaderColor(0.75f, 0.77f, 0.80f, 1.0f); // Metallic cone writing tip
	m_basicMeshes->DrawConeMesh();

	// Visible Translucent Light Beam Cone shining from inside the lamp down to the desk
	m_pShaderManager->setIntValue("bUseLighting", 0);
	scaleXYZ = glm::vec3(2.2f, 4.24f, 2.2f);
	positionXYZ = glm::vec3(1.34f, 0.01f, -1.2f);
	SetTransformations(scaleXYZ, 0.0f, 0.0f, -38.0f, positionXYZ);
	SetShaderColor(1.00f, 0.92f, 0.65f, 0.09f);
	m_basicMeshes->DrawConeMesh();
	m_pShaderManager->setIntValue("bUseLighting", 1);


}
