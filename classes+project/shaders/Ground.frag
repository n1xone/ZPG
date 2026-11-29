#version 330 core

in vec3 worldPosition;
in vec3 worldNormal;
in vec2 uv;

// Must match Light::MAX_LIGHTS in Light.h.
#define MAX_LIGHTS 10

struct Light
{
    vec3 position;
    vec3 color;
    float intensity;
    float constant;
    float linear;
    float quadratic;

    int type;
    vec3 direction;

    float innerCutoff;
    float outerCutoff;
};

uniform Light lights[MAX_LIGHTS];
uniform int lightCount;
uniform sampler2D textureUnitID;
uniform vec3 fragmentColor = vec3(0.45);

out vec4 FragColor;

void main()
{
    vec3 N = normalize(worldNormal);
    // Tile the grass and tint it for the night scene.
    vec3 albedo = texture(textureUnitID, uv * vec2(7.0, 9.0)).rgb * fragmentColor;
    vec3 ambient = 0.02 * albedo;
    vec3 totalLight = vec3(0.0);

    for (int i = 0; i < lightCount && i < MAX_LIGHTS; ++i)
    {
        vec3 L;
        float attenuation = 1.0;
        float spotIntensity = 1.0;

        if (lights[i].type == 1)
        {
            // Directional Light: rays are parallel, no distance attenuation.
            L = normalize(-lights[i].direction);
        }
        else
        {
            // Point Light and Spot Light.
            vec3 offset = lights[i].position - worldPosition;
            float distanceToLight = length(offset);
            L = offset / max(distanceToLight, 0.0001);

            attenuation = 1.0 / max(
                lights[i].constant +
                lights[i].linear * distanceToLight +
                lights[i].quadratic * distanceToLight * distanceToLight,
                0.0001
            );

            if (lights[i].type == 2)
            {
                // Spot Light: compare the light direction with light-to-fragment.
                float theta = dot(normalize(lights[i].direction), -L);
                float epsilon = max(
                    lights[i].innerCutoff - lights[i].outerCutoff,
                    0.0001
                );

                float t = clamp(
                    (theta - lights[i].outerCutoff) / epsilon,
                    0.0, 1.0
                );

                // Smooth transition between inner and outer cone angles.
                // Equal cutoffs give a sharp boundary; otherwise fade smoothly.
                spotIntensity = lights[i].innerCutoff <= lights[i].outerCutoff
                    ? step(lights[i].outerCutoff, theta)
                    : t * t * (3.0 - 2.0 * t);
            }
        }

        float diffuse = max(dot(N, L), 0.0);
        totalLight += lights[i].color *
                      lights[i].intensity *
                      diffuse *
                      attenuation *
                      spotIntensity;
    }

    FragColor = vec4(ambient + totalLight * albedo, 1.0);
}
