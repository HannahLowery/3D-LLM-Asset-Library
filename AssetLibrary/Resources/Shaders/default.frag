#version 330 core

// Outputs colors in RGBA
out vec4 FragColor;

// Imports the current position from the Vertex Shader
in vec3 crntPos;
// Imports the normal from the Vertex Shader
in vec3 Normal;
// Imports the color from the Vertex Shader
in vec3 color;
// Imports the texture coordinates from the Vertex Shader
in vec2 texCoord;



// Gets the Texture Units from the main function
uniform sampler2D diffuse0;
uniform sampler2D specular0;
// 1 when the mesh has that texture, 0 to fall back to the vertex color
uniform int hasDiffuse;
uniform int hasSpecular;
// Gets the color of the light from the main function
uniform vec4 lightColor;
// Gets the position of the light from the main function
// (for the directional light this is the direction the light comes from)
uniform vec3 lightPos;
// Gets the position of the camera from the main function
uniform vec3 camPos;

// 0 = point, 1 = directional, 2 = spot (set from Settings > Lighting)
uniform int lightType;
// Brightness of the light and of the ambient fill
uniform float lightIntensity;
uniform float ambientStrength;
// Size of the model, so point/spot light falloff works for small and large models
uniform float sceneScale;
// 1 = material preview (textures and colors), 0 = solid grey shading
uniform int materialPreview;


vec4 baseColor()
{
	if (materialPreview == 0)
		return vec4(0.8f, 0.8f, 0.8f, 1.0f);
	if (hasDiffuse == 1)
		return texture(diffuse0, texCoord);
	return vec4(color, 1.0f);
}

float specularMap()
{
	if (materialPreview == 1 && hasSpecular == 1)
		return texture(specular0, texCoord).r;
	return 0.3f;
}

float specularTerm(vec3 normal, vec3 lightDirection)
{
	float specularLight = 0.50f;
	vec3 viewDirection = normalize(camPos - crntPos);
	vec3 reflectionDirection = reflect(-lightDirection, normal);
	float specAmount = pow(max(dot(viewDirection, reflectionDirection), 0.0f), 16);
	return specAmount * specularLight;
}

vec4 pointLight()
{
	// used in two variables so I calculate it here to not have to do it twice
	vec3 lightVec = lightPos - crntPos;

	// intensity of light with respect to distance
	float dist = length(lightVec) / sceneScale;
	// (distance is measured in model sizes, so these are gentler than the original 3.0 / 0.7)
	float a = 0.2;
	float b = 0.2;
	float inten = lightIntensity / (a * dist * dist + b * dist + 1.0f);

	// diffuse lighting
	vec3 normal = normalize(Normal);
	vec3 lightDirection = normalize(lightVec);
	float diffuse = max(dot(normal, lightDirection), 0.0f);

	float specular = specularTerm(normal, lightDirection);

	return (baseColor() * (diffuse * inten + ambientStrength) + specularMap() * specular * inten) * lightColor;
}

vec4 direcLight()
{
	// diffuse lighting
	vec3 normal = normalize(Normal);
	vec3 lightDirection = normalize(lightPos);
	float diffuse = max(dot(normal, lightDirection), 0.0f);

	float specular = specularTerm(normal, lightDirection);

	return (baseColor() * (diffuse * lightIntensity + ambientStrength) + specularMap() * specular * lightIntensity) * lightColor;
}

vec4 spotLight()
{
	// controls how big the area that is lit up is
	float outerCone = 0.90f;
	float innerCone = 0.95f;

	// diffuse lighting
	vec3 normal = normalize(Normal);
	vec3 lightDirection = normalize(lightPos - crntPos);
	float diffuse = max(dot(normal, lightDirection), 0.0f);

	float specular = specularTerm(normal, lightDirection);

	// the spot light points from its position toward the model (which sits at the origin)
	vec3 spotDirection = normalize(-lightPos);
	float angle = dot(spotDirection, -lightDirection);
	float inten = lightIntensity * clamp((angle - outerCone) / (innerCone - outerCone), 0.0f, 1.0f);

	return (baseColor() * (diffuse * inten + ambientStrength) + specularMap() * specular * inten) * lightColor;
}


void main()
{
	// outputs final color
	if (lightType == 0)
		FragColor = pointLight();
	else if (lightType == 1)
		FragColor = direcLight();
	else
		FragColor = spotLight();
	// The viewport is opaque
	FragColor.a = 1.0f;
}
