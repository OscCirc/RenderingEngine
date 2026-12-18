#ifndef BRDF_GLSL
#define BRDF_GLSL

const float PI = 3.14159265359;

float distributionGGX(vec3 N, vec3 H, float roughness)
{
    float a = roughness * roughness;
    float a2 = a * a;

    float NdotH = dot(N, H);
    float NdotH2 = NdotH * NdotH;

    float denominator = NdotH2 * (a2 - 1) + 1;

    return a2 / (PI * denominator * denominator);
}

vec3 fresnelSchlick(float cosTheta, vec3 F0)
{
    return F0 + (1.0 - F0) * pow(clamp(1.0 - cosTheta, 0.0, 1.0), 5.0);
}

float geometrySchlickGGX(float NdotX, float roughness)
{
    float r = roughness + 1;
    float k = r * r / 8.0;

    return NdotX / (NdotX * (1 - k) + k);
}

float geometrySmith(vec3 N, vec3 V, vec3 L, float roughness)
{
    float NdotV = dot(N, V);
    float NdotL = dot(N, L);

    float ggxV = geometrySchlickGGX(NdotV, roughness);
    float ggxL = geometrySchlickGGX(NdotL, roughness);

    return ggxV * ggxL;
}

#endif