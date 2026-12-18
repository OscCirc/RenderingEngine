#ifndef PHONG_GLSL
#define PHONG_GLSL

#include "../common/material.glsl"

vec3 evaluatePhong(in samplerCube environmentMap, bool hasEnvironment, vec3 baseColor, in Material material, vec2 texCoords, vec3 normal, vec3 viewDir, vec3 lightDir, float visibility)
{
    vec3 specular = material.hasSpecularMap
        ? texture(material.texture_specular1, texCoords).rgb : material.specularColor;

    vec3 ambient = 0.2 * baseColor;
    
    float diffuse = max(dot(normal, lightDir), 0.0);
    float highlight = diffuse > 0.0
        ? pow(max(dot(viewDir, reflect(-lightDir, normal)), 0.0), material.shininess) : 0.0;
    
    vec3 direct = 0.8 * diffuse * baseColor + 0.5 * highlight * specular;
    vec3 litColor = ambient + visibility * direct;

    if(hasEnvironment && material.reflectivity > 0.0)
    {
        vec3 reflectionDir = reflect(-viewDir, normal);
        vec3 reflectionColor = texture(environmentMap, reflectionDir).rgb;
        litColor = mix(litColor, reflectionColor, material.reflectivity);
    }

    return litColor;
}

#endif