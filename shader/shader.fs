#version 330 core

#include "common/material.glsl"
#include "common/shadow.glsl"
#include "lighting/phong.glsl"

in vec3 Normal;
in vec2 TexCoords;
in vec3 FragPosition;
out vec4 FragColor;

uniform Material material;
uniform vec3 cameraPosition;
uniform vec3 lightDirection;

uniform samplerCube environmentMap;
uniform bool hasEnvironment;

uniform mat4 lightSpace;
uniform sampler2D shadowDepthMap;

void main()
{
    // Sampling
    vec4 baseColor = sampleBaseColor(material, TexCoords);

    // Alpha mask
    if(shouldDiscardAlpha(material, baseColor.a))
        discard;

    // Shading inputs
    vec3 normal = normalize(Normal);
    vec3 lightDir = -lightDirection;
    vec3 viewDir = normalize(cameraPosition - FragPosition);

    // Shadow
    float visibility = directionalVisibility(shadowDepthMap, lightSpace, FragPosition, normal, lightDir);
    
    // Lighting
    vec3 litColor = evaluatePhong(environmentMap, hasEnvironment, baseColor, material, TexCoords, normal, viewDir, lightDir, visibility);

    // Output
    float alpha = material.alphaMode == ALPHA_BLEND ? material.opacity * baseColor.a : 1.0f;
    FragColor = vec4(litColor, alpha);

    return;
}
