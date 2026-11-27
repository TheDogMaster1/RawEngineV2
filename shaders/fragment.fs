#version 400 core
out vec4 FragColor;
in vec3 fPos;
in vec3 fNor;
in vec2 uv;
in mat3 TBN;
uniform vec4 uniformColor;
uniform sampler2D difTex;
uniform sampler2D normalTex;
uniform float ambientIntensity;
uniform vec3 camPos;
struct Light{
    vec4 color;
    vec3 position;
    float intensity;
    float specularIntensity;
    float type;
};
uniform Light lights[20];

uniform int lightsAmount;

float linearizeDepthOpenGL(float depth, float nearPlane, float farPlane) {
    // Convert [0, 1] depth buffer value to [-1, 1] NDC
    float z_ndc = depth * 2.0f - 1.0f;

    // Return linear distance in world/view units [nearPlane, farPlane]
    return (2.0f * nearPlane * farPlane) / (farPlane + nearPlane - z_ndc * (farPlane - nearPlane));
}

void main()
{
//    FragColor = vec4(0,0, 1,1);
    vec4 result = vec4(0, 0, 0, 1);
    vec4 albedo = texture(difTex, uv);
    vec3 normalColor = texture(normalTex, uv).rgb;
    normalColor = normalColor * 2.0 - 1.0;

    for(int i = 0; i < lightsAmount; i++){
        if (lights[i].type == 0) {
            //     vec3 direction = fPos - lights[0].position;
            vec3 direction = lights[i].position - fPos;
            vec3 T_direction = TBN * direction;
            //    normalize(direction);
            vec4 DiffuseColor = max(dot(normalize(normalColor), normalize(T_direction)), 0) * lights[i].color * albedo * lights[i].intensity;

            vec3 reflection = reflect(normalize(direction), normalize(fNor));
            vec3 camDir = normalize(fPos - camPos);

            vec4 specular = pow(max(dot(reflection, camDir), 0), lights[i].specularIntensity) * lights[i].color * albedo;
            specular.w = 1;
            if (lights[i].specularIntensity == 0 || lights[i].intensity == 0){
                specular = vec4(0);
            }

            vec4 attenuation = (DiffuseColor + specular) / (1 + 0.5 * length(direction) + 0.2 * pow(length(direction),2));

            result += attenuation;
        }
        else if(lights[i].type == 1){
            vec3 direction = lights[i].position;
            vec3 T_direction = TBN * direction;
            //    normalize(direction);
            vec4 DiffuseColor = max(dot(normalize(normalColor), normalize(T_direction)), 0) * lights[i].color * albedo * lights[i].intensity;
            //     DiffuseColor.w = 1;

            result += DiffuseColor;
        }
    }
    result.w = 1;
vec4 ambientColor = vec4(1, 1, 1, 1) * ambientIntensity * albedo;
ambientColor.w = 1;
    FragColor = clamp(result + ambientColor, 0, 1);
//    float z = linearizeDepthOpenGL(gl_FragCoord.z, 0.01, 500);
//    FragColor = vec4(z, z, z, 1);
//  FragColor = DiffuseColor;
//     FragColor = vec4(fNor.x, fNor.y, fNor.z, 1);
}