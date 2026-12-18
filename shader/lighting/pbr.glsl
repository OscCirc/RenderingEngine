#ifndef PBR_GLSL
#define PBR_GLSL

#include "brdf.glsl"

vec3 evaluatePBR(vec3 baseColor, float metallic, float roughness, vec3 N, vec3 V, vec3 L, vec3 radiance)
{
    metallic = clamp(metallic, 0.0, 1.0);
    roughness = clamp(roughness, 0.05, 1.0);

    float NdotL = max(dot(N, L), 0.0);
    float NdotV = max(dot(N, V), 0.0);

    if(NdotL <= 0.0 || NdotV <= 0.0)
        return vec3(0.0);

    vec3 H = normalize(V + L);

    // Fresnel reflectance at normal incidence
    vec3 F0 = mix(vec3(0.04), baseColor, metallic);

    // Cook-Torrance BRDF
    float D = distributionGGX(N, H, roughness);

    vec3 F = fresnelSchlick(max(dot(H, V), 0.0), F0);

    float G = geometrySmith(N, V, L, roughness);

    // Specular
    vec3 specular = D * F * G / max(4.0 * NdotV * NdotL, 0.0001);

    // Energy distribution
    vec3 kS = F;
    vec3 kD = (1.0 - kS) * (1.0 - metallic);

    // Lambertian diffuse
    vec3 diffuse = kD * baseColor / PI;

    // Direct Lighting
    return (diffuse + specular) * radiance * NdotL;
}

#endif