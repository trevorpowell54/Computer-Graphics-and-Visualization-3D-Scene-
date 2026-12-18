

#version 330 core

out vec4 fragmentColor;

in vec3 fragmentPosition;
in vec3 fragmentVertexNormal;
in vec2 fragmentTextureCoordinate;

struct Material {
    vec3 diffuseColor;
    vec3 specularColor;
    float shininess;
};

struct DirectionalLight {
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    bool bActive;
};

struct PointLight {
    vec3 position;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    bool bActive;
};

struct SpotLight {
    vec3 position;
    vec3 direction;
    float cutOff;
    float outerCutOff;
    float constant;
    float linear;
    float quadratic;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;
    bool bActive;
};

#define TOTAL_POINT_LIGHTS 5

uniform bool bUseTexture = false;
uniform bool bUseLighting = false;
uniform vec4 objectColor = vec4(1.0);
uniform vec3 viewPosition;

uniform DirectionalLight directionalLight;
uniform PointLight pointLights[TOTAL_POINT_LIGHTS];
uniform SpotLight spotLight;
uniform Material material;

uniform sampler2D objectTexture;
uniform vec2 UVscale = vec2(1.0, 1.0);


// Function prototypes

vec3 CalcDirectionalLight(
    DirectionalLight light,
    vec3 normal,
    vec3 viewDir
);

vec3 CalcPointLight(
    PointLight light,
    vec3 normal,
    vec3 fragPos,
    vec3 viewDir
);

vec3 CalcSpotLight(
    SpotLight light,
    vec3 normal,
    vec3 fragPos,
    vec3 viewDir
);


// Main function

void main()
{
    if (bUseLighting)
    {
        vec3 norm = normalize(fragmentVertexNormal);

        vec3 viewDir = normalize(
            viewPosition - fragmentPosition
        );

        // Get texture or object color
        vec4 surfaceColor;

        if (bUseTexture)
        {
            surfaceColor = texture(
                objectTexture,
                fragmentTextureCoordinate * UVscale
            );
        }
        else
        {
            surfaceColor = objectColor;
        }

        vec3 objectColorRGB = surfaceColor.rgb;

        // Soft baseline ambient lighting
        vec3 phongResult = 0.15 * objectColorRGB;

        // Directional lighting
        if (directionalLight.bActive)
        {
            phongResult += CalcDirectionalLight(
                directionalLight,
                norm,
                viewDir
            );
        }

        // Point lighting
        for (int i = 0; i < TOTAL_POINT_LIGHTS; i++)
        {
            if (pointLights[i].bActive)
            {
                phongResult += CalcPointLight(
                    pointLights[i],
                    norm,
                    fragmentPosition,
                    viewDir
                );
            }
        }

        // Spotlight
        if (spotLight.bActive)
        {
            phongResult += CalcSpotLight(
                spotLight,
                norm,
                fragmentPosition,
                viewDir
            );
        }

        // Preserve brightness without excessive tone mapping
        vec3 finalColor = clamp(
            phongResult,
            0.0,
            1.0
        );

        fragmentColor = vec4(
            finalColor,
            surfaceColor.a
        );
    }
    else
    {
        if (bUseTexture)
        {
            fragmentColor = texture(
                objectTexture,
                fragmentTextureCoordinate * UVscale
            );
        }
        else
        {
            fragmentColor = objectColor;
        }
    }
}


// Directional Light Calculation

vec3 CalcDirectionalLight(
    DirectionalLight light,
    vec3 normal,
    vec3 viewDir
)
{
    vec3 lightDirection = normalize(
        -light.direction
    );

    // Diffuse lighting
    float diff = max(
        dot(normal, lightDirection),
        0.0
    );

    // Specular lighting
    vec3 reflectDir = reflect(
        -lightDirection,
        normal
    );

    float spec = pow(
        max(dot(viewDir, reflectDir), 0.0),
        max(material.shininess, 1.0)
    );

    vec3 texColor = bUseTexture
        ? vec3(texture(
            objectTexture,
            fragmentTextureCoordinate * UVscale
        ))
        : vec3(objectColor);

    vec3 ambient = light.ambient * texColor;

    vec3 diffuse = light.diffuse *
        diff *
        material.diffuseColor *
        texColor;

    vec3 specular = light.specular *
        spec *
        material.specularColor *
        0.5;

    return ambient + diffuse + specular;
}


// Point Light Calculation

vec3 CalcPointLight(
    PointLight light,
    vec3 normal,
    vec3 fragPos,
    vec3 viewDir
)
{
    vec3 lightDir = normalize(
        light.position - fragPos
    );

    float distance = length(
        light.position - fragPos
    );

    // Diffuse lighting
    float diff = max(
        dot(normal, lightDir),
        0.0
    );

    // Specular lighting
    vec3 reflectDir = reflect(
        -lightDir,
        normal
    );

    float spec = pow(
        max(dot(viewDir, reflectDir), 0.0),
        max(material.shininess, 1.0)
    );

    vec3 texColor = bUseTexture
        ? vec3(texture(
            objectTexture,
            fragmentTextureCoordinate * UVscale
        ))
        : vec3(objectColor);

    // Softer distance attenuation
    float attenuation = 1.0 / (
        1.0 +
        0.015 * distance +
        0.003 * distance * distance
    );

    // Ambient lighting
    vec3 ambient = light.ambient * texColor;

    // Diffuse lighting
    vec3 diffuse = light.diffuse *
        diff *
        material.diffuseColor *
        texColor;

    // Softer specular highlights
    vec3 specular = light.specular *
        spec *
        material.specularColor *
        0.5;

    return (ambient + diffuse + specular) * attenuation;
}


// Spotlight Calculation

vec3 CalcSpotLight(
    SpotLight light,
    vec3 normal,
    vec3 fragPos,
    vec3 viewDir
)
{
    vec3 lightDir = normalize(
        light.position - fragPos
    );

    float distance = length(
        light.position - fragPos
    );

    // Diffuse lighting
    float diff = max(
        dot(normal, lightDir),
        0.0
    );

    // Specular lighting
    vec3 reflectDir = reflect(
        -lightDir,
        normal
    );

    float spec = pow(
        max(dot(viewDir, reflectDir), 0.0),
        max(material.shininess, 1.0)
    );

    // Distance attenuation
    float attenuation = 1.0 / max(
        light.constant +
        light.linear * distance +
        light.quadratic * distance * distance,
        0.0001
    );

    // Spotlight cone
    float theta = dot(
        lightDir,
        normalize(-light.direction)
    );

    float epsilon = light.cutOff - light.outerCutOff;

    float intensity = clamp(
        (theta - light.outerCutOff) /
        max(epsilon, 0.0001),
        0.0,
        1.0
    );

    vec3 texColor = bUseTexture
        ? vec3(texture(
            objectTexture,
            fragmentTextureCoordinate * UVscale
        ))
        : vec3(objectColor);

    vec3 ambient = light.ambient * texColor;

    vec3 diffuse = light.diffuse *
        diff *
        material.diffuseColor *
        texColor;

    vec3 specular = light.specular *
        spec *
        material.specularColor *
        0.5;

    return (ambient + diffuse + specular) *
        attenuation *
        intensity;
}
