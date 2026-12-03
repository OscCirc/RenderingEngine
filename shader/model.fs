#version 330 core
in vec3 Normal;
in vec2 TexCoords;
in vec3 FragPosition;
out vec4 FragColor;

const int ALPHA_MASK = 1;
const int ALPHA_BLEND = 2;

struct Material {
    sampler2D texture_diffuse1;
    sampler2D texture_specular1;

    bool hasDiffuseMap;
    bool hasSpecularMap;

    vec3 diffuseColor;
    vec3 specularColor;
    float shininess;

    int alphaMode;
    float alphaCutoff;
    float opacity;

    float reflectivity;
};

uniform Material material;
uniform vec3 cameraPosition;
uniform vec3 lightPosition;
uniform vec3 lightDirection;

uniform samplerCube environmentMap;
uniform bool hasEnvironment;

uniform mat4 lightSpace;
uniform sampler2D shadowDepthMap;

float directionalVisibility(vec3 worldPos, vec3 normal, vec3 lightDir)
{
    vec4 clip = lightSpace * vec4(worldPos, 1.0);
    vec3 p = clip.xyz / clip.w;
    p = p * 0.5 + 0.5;

    if (any(lessThan(p, vec3(0.0))) ||
        any(greaterThan(p, vec3(1.0))))
        return 1.0;

    float nearestDepth = texture(shadowDepthMap, p.xy).r;
    float nDotL = max(dot(normal, lightDir), 0.0);
    float bias = max(0.0005, 0.002 * (1.0 - nDotL));

    return p.z - bias > nearestDepth ? 0.0 : 1.0;
}

float LinearizeDepth(float depth)
{
    float near = 0.1;
    float far = 100.0;
    float z = depth * 2 - 1.0;
    return (2.0 * near * far)
         / (far + near - z * (far - near));
}

void main()
{
    vec4 baseColor = material.hasDiffuseMap ? 
        texture(material.texture_diffuse1, TexCoords) : vec4(material.diffuseColor, 1.0);

    // Alpha cutoff
    if(material.alphaMode == ALPHA_MASK && baseColor.a < material.alphaCutoff)
        discard;

    vec3 albedo = baseColor.rgb;
    
    vec3 specular = material.hasSpecularMap
        ? texture(material.texture_specular1, TexCoords).rgb : material.specularColor;

    vec3 normal = normalize(Normal);
    // vec3 lightDir = normalize(lightPosition - FragPosition);
    vec3 lightDir = normalize(-lightDirection);
    vec3 viewDir = normalize(cameraPosition - FragPosition);
    float diffuse = max(dot(normal, lightDir), 0.0);
    float highlight = diffuse > 0.0
        ? pow(max(dot(viewDir, reflect(-lightDir, normal)), 0.0), material.shininess) : 0.0;

    float visibility = directionalVisibility(FragPosition, normal, lightDir);
    vec3 ambient = 0.2 * albedo;
    vec3 direct = 0.8 * diffuse * albedo + 0.5 * highlight * specular;
    vec3 litColor = ambient + visibility * direct;

    if(hasEnvironment && material.reflectivity > 0.0)
    {
        vec3 reflectionDir = reflect(-viewDir, normal);
        vec3 reflectionColor = texture(environmentMap, reflectionDir).rgb;
        litColor = mix(litColor, reflectionColor, material.reflectivity);
    }
    float alpha = material.alphaMode == ALPHA_BLEND ? material.opacity * baseColor.a : 1.0f;

    FragColor = vec4(litColor, alpha);
    // FragColor = vec4(vec3(FragPosition.x < 0.0 ? 1.0 : 4.0), 1.0);
    return;
    //float depth = LinearizeDepth(gl_FragCoord.z);

    // 用 0～10 个世界单位显示黑到白，增强当前场景的对比度
    //float gray = clamp(depth / 10.0, 0.0, 1.0);
    //FragColor = vec4(vec3(gray), 1.0);
}
