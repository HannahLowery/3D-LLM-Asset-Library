#pragma once

// Bridge between the Qt viewport and the OpenGL engine in ../AssetLibrary.
// This header must stay free of OpenGL includes: glad (used by the engine) and
// Qt's OpenGL headers cannot be included in the same .cpp file.

#include <memory>
#include <optional>
#include <string>
#include <utility>
#include <vector>

#include <glm/glm.hpp>

class Camera;
class Gizmos;
class Model;
class Shader;
class Texture;

struct LightSettings
{
    int type = 1;                                   // 0 point, 1 directional, 2 spot
    glm::vec3 position = glm::vec3(1.0f, 2.0f, 2.0f);
    glm::vec4 color = glm::vec4(1.0f);
    float intensity = 1.0f;
    float ambient = 0.3f;
};

struct ViewSettings
{
    bool showGizmos = true;
    bool materialPreview = true;
    bool showCharacter = true;
};

// Everything the user did to the camera since the last frame
struct CameraInput
{
    float orbitX = 0, orbitY = 0;
    float panX = 0, panY = 0;
    float lookX = 0, lookY = 0;
    float zoom = 0;
    glm::vec3 move = glm::vec3(0.0f);
    bool fast = false;
    bool reset = false;
    std::optional<glm::vec3> position;
    std::optional<float> fov, nearPlane, farPlane, speed;
};

struct CameraState
{
    glm::vec3 position;
    float fov, nearPlane, farPlane, speed;
    bool operator==(const CameraState& o) const
    {
        return position == o.position && fov == o.fov && nearPlane == o.nearPlane
            && farPlane == o.farPlane && speed == o.speed;
    }
};

// (texture type, image file path), type is "diffuse" or "specular"
using TextureList = std::vector<std::pair<std::string, std::string>>;

// A clothing item to wear (one per closet category)
struct AttireRequest
{
    std::string id;
    std::string category;
    std::string version;        // the item's file ids: a new version is loaded again
    std::string path;
    TextureList textures;
};

// Where a worn item is on screen, in framebuffer pixels (y down)
// ScreenRect::category of the character's own box (the clothes use their closet category)
inline constexpr const char* kCharacterRectCategory = "__character__";

struct ScreenRect
{
    std::string id;
    std::string category;
    float x = 0, y = 0, w = 0, h = 0;
    bool operator==(const ScreenRect& o) const
    {
        return id == o.id && category == o.category && x == o.x && y == o.y && w == o.w && h == o.h;
    }
};

struct ShaderSources
{
    std::string defaultVert, defaultFrag, lineVert, lineFrag;
};

class SceneRenderer
{
public:
    // Needs a current OpenGL context
    explicit SceneRenderer(const ShaderSources& shaders);
    ~SceneRenderer();

    void loadDefaultMesh();
    // Returns an error message, or an empty string on success
    std::string loadModel(const std::string& path, const TextureList& textures);
    std::string setTexture(const std::string& type, const std::string& path);
    // Replaces the worn clothing. Items already loaded are kept. Returns an error message or "".
    std::string setOutfit(const std::vector<AttireRequest>& outfit);
    // Screen position of each worn item, from the last frame
    std::vector<ScreenRect> attireScreenRects() const;
    std::string modelName() const;

    void applyCameraInput(const CameraInput& input);
    CameraState cameraState() const;

    void setLight(const LightSettings& light) { m_light = light; }
    void setView(const ViewSettings& view) { m_view = view; }

    void render(int width, int height);

private:
    void replaceModel(std::unique_ptr<Model> model);
    // Lines clothing up with the character (or centers it when there is no character)
    void placeAttire();
    static std::unique_ptr<Model> loadFile(const std::string& path, const TextureList& textures, std::string& error);

    struct Attire
    {
        std::string id;
        std::string category;
        std::string version;
        std::unique_ptr<Model> model;
    };
    std::vector<Attire> m_attire;
    bool m_hasCharacter = false;
    int m_width = 1;
    int m_height = 1;

    std::unique_ptr<Shader> m_shader;
    std::unique_ptr<Shader> m_lineShader;
    std::unique_ptr<Camera> m_camera;
    std::unique_ptr<Gizmos> m_gizmos;
    std::unique_ptr<Model> m_model;
    // 1x1 white texture bound when a mesh has no textures of its own
    std::unique_ptr<Texture> m_blankTexture;
    LightSettings m_light;
    ViewSettings m_view;
};
