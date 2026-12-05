#include "SceneRenderer.h"

// Engine headers (these bring in glad, so no Qt OpenGL headers in this file)
#include "Model.h"
#include "Gizmos.h"

#include <algorithm>
#include <exception>
#include <stdexcept>

SceneRenderer::SceneRenderer(const ShaderSources& shaders)
{
    if (!gladLoadGL())
        throw std::runtime_error("Could not load OpenGL functions");

    m_shader = std::make_unique<Shader>(Shader::FromSource(shaders.defaultVert, shaders.defaultFrag));
    m_lineShader = std::make_unique<Shader>(Shader::FromSource(shaders.lineVert, shaders.lineFrag));
    m_camera = std::make_unique<Camera>(800, 800, glm::vec3(0.0f, 0.0f, 2.0f));
    m_gizmos = std::make_unique<Gizmos>();
    const unsigned char white[4] = { 255, 255, 255, 255 };
    m_blankTexture = std::make_unique<Texture>(1, 1, white, "diffuse", 0);

    loadDefaultMesh();
}

SceneRenderer::~SceneRenderer()
{
    if (m_model)
        m_model->Delete();
    for (Attire& attire : m_attire)
        attire.model->Delete();
    m_gizmos->Delete();
    m_blankTexture->Delete();
    m_shader->Delete();
    m_lineShader->Delete();
}

void SceneRenderer::replaceModel(std::unique_ptr<Model> model)
{
    if (m_model)
        m_model->Delete();
    m_model = std::move(model);
    m_camera->Frame(m_model->boundsMin, m_model->boundsMax);
    placeAttire();
}

void SceneRenderer::loadDefaultMesh()
{
    m_hasCharacter = false;
    replaceModel(std::make_unique<Model>(Model::DefaultPyramid()));
}

std::unique_ptr<Model> SceneRenderer::loadFile(const std::string& path, const TextureList& textures, std::string& error)
{
    std::unique_ptr<Model> model;
    try
    {
        model = std::make_unique<Model>(path.c_str());
    }
    catch (const std::exception& e)
    {
        error = e.what();
        return nullptr;
    }

    for (const auto& [type, file] : textures)
    {
        try
        {
            model->SetTexture(type.c_str(), file.c_str());
        }
        catch (const std::exception& e)
        {
            // The model still shows without this texture
            error = e.what();
        }
    }
    return model;
}

std::string SceneRenderer::loadModel(const std::string& path, const TextureList& textures)
{
    std::string error;
    std::unique_ptr<Model> model = loadFile(path, textures, error);
    if (!model)
        return error;
    m_hasCharacter = true;
    replaceModel(std::move(model));
    return error;
}

std::string SceneRenderer::setOutfit(const std::vector<AttireRequest>& outfit)
{
    std::vector<Attire> next;
    std::string error;

    for (const AttireRequest& request : outfit)
    {
        // Keep items that are already loaded (unless their files were replaced)
        auto found = std::find_if(m_attire.begin(), m_attire.end(), [&](const Attire& a) {
            return a.id == request.id && a.version == request.version && a.model; });
        if (found != m_attire.end())
        {
            found->category = request.category;
            next.push_back(std::move(*found));
            continue;
        }
        std::unique_ptr<Model> model = loadFile(request.path, request.textures, error);
        if (model)
            next.push_back({ request.id, request.category, request.version, std::move(model) });
    }

    // Free whatever is no longer worn
    for (Attire& old : m_attire)
        if (old.model)
            old.model->Delete();

    m_attire = std::move(next);
    placeAttire();
    return error;
}

void SceneRenderer::placeAttire()
{
    for (Attire& attire : m_attire)
    {
        // Clothing is modelled around the character, so it shares her placement
        attire.model->SetOffset(m_hasCharacter && m_model ? m_model->Offset() : attire.model->GridOffset());
    }
}

std::vector<ScreenRect> SceneRenderer::attireScreenRects() const
{
    std::vector<ScreenRect> rects;
    // The character (or default mesh) first, under a reserved category: annotations are
    // measured against it
    std::vector<std::pair<const Model*, std::pair<std::string, std::string>>> boxes;
    if (m_model)
        boxes.push_back({ m_model.get(), { "character", kCharacterRectCategory } });
    for (const Attire& attire : m_attire)
        boxes.push_back({ attire.model.get(), { attire.id, attire.category } });
    for (const auto& box : boxes)
    {
        const glm::vec3 lo = box.first->boundsMin;
        const glm::vec3 hi = box.first->boundsMax;
        float minX = 1e9f, minY = 1e9f, maxX = -1e9f, maxY = -1e9f;
        bool visible = true;
        for (int i = 0; i < 8 && visible; i++)
        {
            glm::vec3 corner((i & 1) ? hi.x : lo.x, (i & 2) ? hi.y : lo.y, (i & 4) ? hi.z : lo.z);
            glm::vec4 clip = m_camera->cameraMatrix * glm::vec4(corner, 1.0f);
            if (clip.w <= 0.0001f)
            {
                visible = false;    // behind the camera
                break;
            }
            float sx = (clip.x / clip.w * 0.5f + 0.5f) * m_width;
            float sy = (1.0f - (clip.y / clip.w * 0.5f + 0.5f)) * m_height;
            minX = std::min(minX, sx); maxX = std::max(maxX, sx);
            minY = std::min(minY, sy); maxY = std::max(maxY, sy);
        }
        if (visible)
            rects.push_back({ box.second.first, box.second.second, minX, minY, maxX - minX, maxY - minY });
    }
    return rects;
}

std::string SceneRenderer::setTexture(const std::string& type, const std::string& path)
{
    try
    {
        m_model->SetTexture(type.c_str(), path.c_str());
    }
    catch (const std::exception& e)
    {
        return e.what();
    }
    return {};
}

std::string SceneRenderer::modelName() const
{
    return m_model ? m_model->name : std::string();
}

void SceneRenderer::applyCameraInput(const CameraInput& input)
{
    Camera& cam = *m_camera;

    if (input.reset && m_model)
        cam.Frame(m_model->boundsMin, m_model->boundsMax);
    if (input.fov)
        cam.FOVdeg = *input.fov;
    if (input.nearPlane)
        cam.nearPlane = *input.nearPlane;
    if (input.farPlane)
        cam.farPlane = *input.farPlane;
    if (input.speed)
        cam.speed = *input.speed;
    if (input.position)
        cam.SetPosition(*input.position);

    if (input.orbitX != 0 || input.orbitY != 0)
        cam.Orbit(input.orbitX, input.orbitY);
    if (input.panX != 0 || input.panY != 0)
        cam.Pan(input.panX, input.panY);
    if (input.lookX != 0 || input.lookY != 0)
        cam.Look(input.lookX, input.lookY);
    if (input.zoom != 0)
        cam.Zoom(input.zoom);
    if (input.move != glm::vec3(0.0f))
        cam.Move(input.move, input.fast);
}

CameraState SceneRenderer::cameraState() const
{
    return { m_camera->Position, m_camera->FOVdeg, m_camera->nearPlane, m_camera->farPlane, m_camera->speed };
}

void SceneRenderer::render(int width, int height)
{
    m_width = width;
    m_height = height;
    // Qt Quick shares this OpenGL context, so set every piece of state we rely on
    glViewport(0, 0, width, height);
    glDisable(GL_SCISSOR_TEST);
    glDisable(GL_BLEND);
    glDisable(GL_CULL_FACE);
    glEnable(GL_DEPTH_TEST);
    glDepthMask(GL_TRUE);
    glDepthFunc(GL_LESS);

    // Specify the color of the background
    glClearColor(0.17f, 0.19f, 0.23f, 1.0f);
    // Clean the back buffer and depth buffer
    glClear(GL_COLOR_BUFFER_BIT | GL_DEPTH_BUFFER_BIT);

    m_camera->SetViewportSize(width, height);
    // Updates and exports the camera matrix to the Vertex Shader
    m_camera->updateMatrix();

    // Lighting uniforms for default.frag
    m_shader->Activate();
    GLuint id = m_shader->ID;
    glUniform4f(glGetUniformLocation(id, "lightColor"), m_light.color.r, m_light.color.g, m_light.color.b, m_light.color.a);
    glUniform3f(glGetUniformLocation(id, "lightPos"), m_light.position.x, m_light.position.y, m_light.position.z);
    glUniform1i(glGetUniformLocation(id, "lightType"), m_light.type);
    glUniform1f(glGetUniformLocation(id, "lightIntensity"), m_light.intensity);
    glUniform1f(glGetUniformLocation(id, "ambientStrength"), m_light.ambient);
    glUniform1f(glGetUniformLocation(id, "sceneScale"), m_camera->sceneScale);
    glUniform1i(glGetUniformLocation(id, "materialPreview"), m_view.materialPreview ? 1 : 0);

    if (m_view.showGizmos)
        m_gizmos->DrawGrid(*m_lineShader, *m_camera, m_camera->sceneScale);

    // Texture units the shader samples, in case the model has no textures
    for (GLuint unit : { 0u, 1u }) {
        glActiveTexture(GL_TEXTURE0 + unit);
        glBindTexture(GL_TEXTURE_2D, m_blankTexture->ID);
    }

    // Draw the character (or default mesh), unless it is hidden with the eye toggle
    if (m_model && m_view.showCharacter)
        m_model->Draw(*m_shader, *m_camera);

    // Clothes are often made from the body's own faces, so they sit at exactly the same
    // depth as the skin. Pull each layer slightly toward the camera so it wins, with later
    // categories (in closet order) layered over earlier ones.
    glEnable(GL_POLYGON_OFFSET_FILL);
    glDepthFunc(GL_LEQUAL);
    for (size_t i = 0; i < m_attire.size(); i++)
    {
        glPolygonOffset(-1.0f, -4.0f * float(i + 1));
        m_attire[i].model->Draw(*m_shader, *m_camera);
    }
    glDisable(GL_POLYGON_OFFSET_FILL);
    glDepthFunc(GL_LESS);

    if (m_view.showGizmos)
    {
        if (m_light.type != 1)
            m_gizmos->DrawLight(*m_lineShader, *m_camera, m_light.position, m_light.color, m_camera->sceneScale);
        m_gizmos->DrawViewAxes(*m_lineShader, *m_camera, width, height);
    }

    glBindVertexArray(0);
    glUseProgram(0);
}
