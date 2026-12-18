#version 330 core

#include "common/material.glsl"

in vec2 shadowUV;

uniform Material material;

void main()
{
    vec4 baseColor = sampleBaseColor(material, shadowUV);

    if(shouldDiscardAlpha(material, baseColor.a))
        discard;
}