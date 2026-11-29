#version 330 core
in vec3 Normal;
in vec2 TexCoords;
in vec3 FragPosition;
out vec4 FragColor;

uniform vec3 cameraPosition;
struct Light{
    vec3 position;
    vec3 direction;
    vec3 ambient;
    vec3 diffuse;
    vec3 specular;

    float linear;
    float constant;
    float quadratic;
};
struct Material{
    sampler2D diffuse;
    sampler2D specular;
    float shininess;
};
uniform Material material;
uniform Light light;

void main()
{
    vec3 lightVec = normalize(light.position - FragPosition);
    //vec3 lightVec = normalize(-light.direction);
    float distance    = length(light.position - FragPosition);
    float attenuation = 1.0 / (light.constant + light.linear * distance + light.quadratic * (distance * distance)); 

    vec3 ambientColor = vec3(texture(material.diffuse, TexCoords)) * light.ambient * attenuation;
    
    float diffuseStrength = max(dot(normalize(Normal), lightVec), 0.0);
    vec3 diffuseColor = diffuseStrength * light.diffuse * vec3(texture(material.diffuse, TexCoords)) * attenuation;

    vec3 cameraVec = normalize(cameraPosition - FragPosition);
    vec3 reflection = reflect(-lightVec, normalize(Normal));
    float specStrength = 0.5 * pow(max(dot(cameraVec, reflection),0), material.shininess);
    vec3 specColor = specStrength * light.specular * vec3(texture(material.specular, TexCoords)) * attenuation;

    vec3 result = ambientColor + diffuseColor + specColor;
    //FragColor = vec4(result, 1.0f);
    FragColor = vec4(vec3(gl_FragCoord.z), 1.0f);
}  