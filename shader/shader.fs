#version 330 core

#include "common/material.glsl"
#include "common/shadow.glsl"
#include "lighting/phong.glsl"
#include "lighting/pbr.glsl"

in vec3 Normal;
in vec2 TexCoords;
in vec3 FragPosition;
out vec4 FragColor;

uniform Material material;
uniform vec3 cameraPosition;
uniform vec3 lightDirection;
uniform vec3 lightRadiance;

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
    
    vec3 color;
    // Lighting
    if(material.shadingModel == SHADING_PHONG)
    {
        color = evaluatePhong(environmentMap, hasEnvironment, 
            baseColor.rgb, material, TexCoords, 
            normal, viewDir, lightDir, 
            visibility);
    }
    else if(material.shadingModel == SHADING_PBR)
    {
        color = evaluatePBR(baseColor.rgb, material.metallic, material.roughness,
            normal, viewDir, lightDir,
            lightRadiance);
        color = visibility * color;
    }

    // Output
    float alpha = material.alphaMode == ALPHA_BLEND ? material.opacity * baseColor.a : 1.0f;
    FragColor = vec4(color, alpha);
}
