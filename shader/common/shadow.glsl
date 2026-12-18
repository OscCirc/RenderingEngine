#ifndef SHADOW_GLSL
#define SHADOW_GLSL

float directionalVisibility(in sampler2D shadowDepthMap, in mat4 lightSpace, vec3 worldPos, vec3 normal, vec3 lightDir)
{
    vec4 clip = lightSpace * vec4(worldPos, 1.0);
    vec3 p = clip.xyz / clip.w;
    p = p * 0.5 + 0.5;

    if (any(lessThan(p, vec3(0.0))) || any(greaterThan(p, vec3(1.0))))
        return 1.0;

    float nearestDepth = texture(shadowDepthMap, p.xy).r;
    float nDotL = max(dot(normal, lightDir), 0.0);
    float bias = max(0.0005, 0.002 * (1.0 - nDotL));

    return p.z - bias > nearestDepth ? 0.0 : 1.0;
}

#endif