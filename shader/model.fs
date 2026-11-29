#version 330 core
in vec3 Normal;
in vec2 TexCoords;
in vec3 FragPosition;
out vec4 FragColor;

struct Material {
    sampler2D texture_diffuse1;
    sampler2D texture_specular1;
    bool hasDiffuseMap;
    bool hasSpecularMap;
    vec3 diffuseColor;
    vec3 specularColor;
    float shininess;
};
uniform Material material;
uniform vec3 cameraPosition;
uniform vec3 lightPosition;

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
    vec3 albedo = material.hasDiffuseMap
        ? texture(material.texture_diffuse1, TexCoords).rgb : material.diffuseColor;
    vec3 specular = material.hasSpecularMap
        ? texture(material.texture_specular1, TexCoords).rgb : material.specularColor;
    vec3 normal = normalize(Normal);
    vec3 lightDir = normalize(lightPosition - FragPosition);
    vec3 viewDir = normalize(cameraPosition - FragPosition);
    float diffuse = max(dot(normal, lightDir), 0.0);
    float highlight = diffuse > 0.0
        ? pow(max(dot(viewDir, reflect(-lightDir, normal)), 0.0), material.shininess) : 0.0;
    FragColor = vec4((0.2 + 0.8 * diffuse) * albedo + 0.5 * highlight * specular, 1.0);
    //float depth = LinearizeDepth(gl_FragCoord.z);

    // 用 0～10 个世界单位显示黑到白，增强当前场景的对比度
    //float gray = clamp(depth / 10.0, 0.0, 1.0);
    //FragColor = vec4(vec3(gray), 1.0);
}
