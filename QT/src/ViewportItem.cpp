#include "ViewportItem.h"

#include <QFile>
#include <QOpenGLFramebufferObject>
#include <QOpenGLFramebufferObjectFormat>
#include <QPointer>
#include <QQuickOpenGLUtils>
#include <QQuickWindow>
#include <QtMath>

#include <exception>

namespace {

std::string readResource(const QString& path)
{
    QFile file(path);
    if (!file.open(QIODevice::ReadOnly))
        qFatal("Missing shader resource %s", qPrintable(path));
    return file.readAll().toStdString();
}

glm::vec3 toGlm(const QVector3D& v) { return { v.x(), v.y(), v.z() }; }
QVector3D toQt(const glm::vec3& v) { return { v.x, v.y, v.z }; }

} // namespace

// Lives on Qt Quick's render thread and owns everything OpenGL.
class ViewportRenderer : public QQuickFramebufferObject::Renderer
{
public:
    QOpenGLFramebufferObject* createFramebufferObject(const QSize& size) override
    {
        QOpenGLFramebufferObjectFormat format;
        format.setAttachment(QOpenGLFramebufferObject::CombinedDepthStencil);
        format.setSamples(4);
        return new QOpenGLFramebufferObject(size, format);
    }

    // Runs while the GUI thread is paused: copy state in, report results back
    void synchronize(QQuickFramebufferObject* item) override
    {
        auto* viewport = static_cast<ViewportItem*>(item);
        m_item = viewport;

        m_input = viewport->m_input;
        viewport->m_input = CameraInput {};
        m_loads.insert(m_loads.end(), viewport->m_loads.begin(), viewport->m_loads.end());
        viewport->m_loads.clear();
        m_light = viewport->m_light;
        m_view = viewport->m_view;

        // Signals must be emitted on the GUI thread, so queue them
        if (m_haveCameraState && !(m_cameraState == m_reportedCameraState)) {
            m_reportedCameraState = m_cameraState;
            CameraState state = m_cameraState;
            QMetaObject::invokeMethod(viewport, [viewport, state] { viewport->applyRendererState(state); },
                                      Qt::QueuedConnection);
        }
        if (!(m_rects == m_reportedRects)) {
            m_reportedRects = m_rects;
            std::vector<ScreenRect> rects = m_rects;
            QMetaObject::invokeMethod(viewport, [viewport, rects] { viewport->applyAttireRects(rects); },
                                      Qt::QueuedConnection);
        }
        for (const auto& result : m_results) {
            QMetaObject::invokeMethod(viewport, [viewport, result] {
                viewport->applyLoadResult(result.name, result.error, result.wasTexture);
            }, Qt::QueuedConnection);
        }
        m_results.clear();
    }

    void render() override
    {
        if (!m_scene) {
            try {
                ShaderSources sources {
                    readResource(QStringLiteral(":/shaders/default.vert")),
                    readResource(QStringLiteral(":/shaders/default.frag")),
                    readResource(QStringLiteral(":/shaders/light.vert")),
                    readResource(QStringLiteral(":/shaders/light.frag")),
                };
                m_scene = std::make_unique<SceneRenderer>(sources);
            } catch (const std::exception& e) {
                qFatal("Could not start the 3D viewport: %s", e.what());
            }
        }

        for (const auto& load : m_loads) {
            Result result;
            switch (load.kind) {
            case ViewportItem::LoadRequest::Default:
                m_scene->loadDefaultMesh();
                break;
            case ViewportItem::LoadRequest::File:
                result.error = QString::fromStdString(m_scene->loadModel(load.path, load.textures));
                break;
            case ViewportItem::LoadRequest::Texture:
                result.error = QString::fromStdString(m_scene->setTexture(load.textureType, load.path));
                result.wasTexture = true;
                break;
            case ViewportItem::LoadRequest::Outfit:
                result.error = QString::fromStdString(m_scene->setOutfit(load.outfit));
                result.wasTexture = true;   // not a new character
                break;
            case ViewportItem::LoadRequest::None:
                break;
            }
            result.name = QString::fromStdString(m_scene->modelName());
            m_results.push_back(result);
        }
        bool needsReport = !m_loads.empty();
        m_loads.clear();

        m_scene->applyCameraInput(m_input);
        m_input = CameraInput {};
        m_scene->setLight(m_light);
        m_scene->setView(m_view);

        const QSize size = framebufferObject()->size();
        m_scene->render(size.width(), size.height());

        // Give Qt Quick back the OpenGL state it expects
        QQuickOpenGLUtils::resetOpenGLState();

        m_cameraState = m_scene->cameraState();
        m_haveCameraState = true;
        m_rects = m_scene->attireScreenRects();
        // Run synchronize() once more so the GUI hears about camera / load changes (carousel
        // positions included). Renderer::update() alone only redraws the FBO and skips
        // synchronize(), so ask the item itself, on the GUI thread, for an update.
        if (needsReport || !(m_cameraState == m_reportedCameraState) || !(m_rects == m_reportedRects)) {
            QPointer<ViewportItem> viewport = m_item;
            if (viewport)
                QMetaObject::invokeMethod(viewport.data(), [viewport] { if (viewport) viewport->update(); },
                                          Qt::QueuedConnection);
        }
    }

private:
    struct Result
    {
        QString name;
        QString error;
        bool wasTexture = false;
    };

    std::unique_ptr<SceneRenderer> m_scene;
    CameraInput m_input;
    std::vector<ViewportItem::LoadRequest> m_loads;
    LightSettings m_light;
    ViewSettings m_view;
    CameraState m_cameraState {};
    CameraState m_reportedCameraState {};
    bool m_haveCameraState = false;
    QPointer<ViewportItem> m_item;
    std::vector<ScreenRect> m_rects;
    std::vector<ScreenRect> m_reportedRects;
    std::vector<Result> m_results;
};

ViewportItem::ViewportItem(QQuickItem* parent)
    : QQuickFramebufferObject(parent)
{
    // OpenGL framebuffers are stored bottom-up
    setMirrorVertically(true);
    setAcceptedMouseButtons(Qt::AllButtons);
    setFlag(ItemAcceptsInputMethod, false);
    setActiveFocusOnTab(true);

    m_flyTimer.setInterval(16);
    connect(&m_flyTimer, &QTimer::timeout, this, &ViewportItem::flyTick);
}

QQuickFramebufferObject::Renderer* ViewportItem::createRenderer() const
{
    return new ViewportRenderer();
}

// ---- Loading -------------------------------------------------------------

void ViewportItem::loadModel(const QUrl& file, const QVariantList& textures)
{
    LoadRequest request;
    request.kind = LoadRequest::File;
    request.path = file.toLocalFile().toStdString();
    for (const QVariant& entry : textures) {
        const QVariantMap map = entry.toMap();
        const QUrl url = map.value(QStringLiteral("url")).toUrl();
        if (url.isEmpty())
            continue;
        request.textures.emplace_back(map.value(QStringLiteral("type")).toString().toStdString(),
                                      url.toLocalFile().toStdString());
    }
    m_loads.push_back(std::move(request));
    m_loading = true;
    emit loadingChanged();
    update();
}

void ViewportItem::loadDefaultMesh()
{
    LoadRequest request;
    request.kind = LoadRequest::Default;
    m_loads.push_back(request);
    update();
}

void ViewportItem::setTexture(const QString& type, const QUrl& file)
{
    LoadRequest request;
    request.kind = LoadRequest::Texture;
    request.textureType = type.toStdString();
    request.path = file.toLocalFile().toStdString();
    m_loads.push_back(request);
    update();
}

void ViewportItem::setOutfit(const QVariantList& items)
{
    LoadRequest request;
    request.kind = LoadRequest::Outfit;
    for (const QVariant& entry : items) {
        const QVariantMap map = entry.toMap();
        AttireRequest attire;
        attire.id = map.value(QStringLiteral("id")).toString().toStdString();
        attire.category = map.value(QStringLiteral("category")).toString().toStdString();
        attire.version = map.value(QStringLiteral("version")).toString().toStdString();
        attire.path = map.value(QStringLiteral("file")).toUrl().toLocalFile().toStdString();
        for (const QVariant& tex : map.value(QStringLiteral("textures")).toList()) {
            const QVariantMap t = tex.toMap();
            const QUrl url = t.value(QStringLiteral("url")).toUrl();
            if (!url.isEmpty())
                attire.textures.emplace_back(t.value(QStringLiteral("type")).toString().toStdString(),
                                             url.toLocalFile().toStdString());
        }
        request.outfit.push_back(std::move(attire));
    }
    m_loads.push_back(std::move(request));
    update();
}

void ViewportItem::applyAttireRects(const std::vector<ScreenRect>& rects)
{
    // Framebuffer pixels -> item coordinates
    const qreal dpr = window() ? window()->effectiveDevicePixelRatio() : 1.0;
    QVariantList list;
    m_characterRect.clear();
    for (const ScreenRect& r : rects) {
        if (r.category == kCharacterRectCategory) {
            m_characterRect = QVariantMap {
                { QStringLiteral("x"), r.x / dpr }, { QStringLiteral("y"), r.y / dpr },
                { QStringLiteral("width"), r.w / dpr }, { QStringLiteral("height"), r.h / dpr },
            };
            continue;
        }
        list.append(QVariantMap {
            { QStringLiteral("id"), QString::fromStdString(r.id) },
            { QStringLiteral("category"), QString::fromStdString(r.category) },
            { QStringLiteral("x"), r.x / dpr },
            { QStringLiteral("y"), r.y / dpr },
            { QStringLiteral("width"), r.w / dpr },
            { QStringLiteral("height"), r.h / dpr },
        });
    }
    m_attireRects = list;
    emit attireRectsChanged();
}

void ViewportItem::resetCamera()
{
    m_input.reset = true;
    update();
}

void ViewportItem::applyLoadResult(const QString& name, const QString& error, bool wasTexture)
{
    if (m_loading) {
        m_loading = false;
        emit loadingChanged();
    }
    if (name != m_modelName) {
        m_modelName = name;
        emit modelNameChanged();
    }
    if (!error.isEmpty())
        emit loadFailed(error);
    else if (!wasTexture)
        emit modelLoaded(name);
}

void ViewportItem::applyRendererState(const CameraState& state)
{
    m_camera = state;
    emit cameraChanged();
}

// ---- Properties ----------------------------------------------------------

void ViewportItem::setTool(Tool tool)
{
    if (tool == m_tool)
        return;
    m_tool = tool;
    m_keysDown.clear();
    m_flyTimer.stop();
    emit toolChanged();
}

void ViewportItem::setShowGizmos(bool on)
{
    if (on == m_view.showGizmos)
        return;
    m_view.showGizmos = on;
    emit showGizmosChanged();
    update();
}

void ViewportItem::setMaterialPreview(bool on)
{
    if (on == m_view.materialPreview)
        return;
    m_view.materialPreview = on;
    emit materialPreviewChanged();
    update();
}

void ViewportItem::setShowCharacter(bool on)
{
    if (on == m_view.showCharacter)
        return;
    m_view.showCharacter = on;
    emit showCharacterChanged();
    update();
}

QVector3D ViewportItem::cameraPosition() const { return toQt(m_camera.position); }

void ViewportItem::setCameraPosition(const QVector3D& position)
{
    m_input.position = toGlm(position);
    update();
}

void ViewportItem::setFieldOfView(qreal fov)
{
    m_input.fov = float(qBound(10.0, fov, 150.0));
    update();
}

void ViewportItem::setNearPlane(qreal value)
{
    m_input.nearPlane = float(qMax(value, 0.0001));
    update();
}

void ViewportItem::setFarPlane(qreal value)
{
    m_input.farPlane = float(qMax(value, 0.001));
    update();
}

void ViewportItem::setCameraSpeed(qreal value)
{
    m_input.speed = float(qMax(value, 0.001));
    update();
}

void ViewportItem::setLightType(LightType type)
{
    m_light.type = int(type);
    emit lightChanged();
    update();
}

QVector3D ViewportItem::lightPosition() const { return toQt(m_light.position); }

void ViewportItem::setLightPosition(const QVector3D& position)
{
    m_light.position = toGlm(position);
    emit lightChanged();
    update();
}

QColor ViewportItem::lightColor() const
{
    return QColor::fromRgbF(m_light.color.r, m_light.color.g, m_light.color.b, m_light.color.a);
}

void ViewportItem::setLightColor(const QColor& color)
{
    m_light.color = glm::vec4(color.redF(), color.greenF(), color.blueF(), color.alphaF());
    emit lightChanged();
    update();
}

void ViewportItem::setLightIntensity(qreal value)
{
    m_light.intensity = float(qMax(value, 0.0));
    emit lightChanged();
    update();
}

void ViewportItem::setAmbientStrength(qreal value)
{
    m_light.ambient = float(qBound(0.0, value, 1.0));
    emit lightChanged();
    update();
}

// ---- Input ---------------------------------------------------------------

void ViewportItem::mousePressEvent(QMouseEvent* event)
{
    forceActiveFocus(Qt::MouseFocusReason);
    m_dragButton = event->button();
    m_lastMouse = event->position();
    event->accept();
}

void ViewportItem::mouseMoveEvent(QMouseEvent* event)
{
    if (m_dragButton == Qt::NoButton)
        return;

    // Camera math works in framebuffer pixels
    const qreal dpr = window() ? window()->effectiveDevicePixelRatio() : 1.0;
    const QPointF delta = (event->position() - m_lastMouse) * dpr;
    m_lastMouse = event->position();
    const float dx = float(delta.x());
    const float dy = float(delta.y());

    const bool shift = event->modifiers() & Qt::ShiftModifier;
    if (m_dragButton == Qt::MiddleButton) {
        // Blender style: middle drag orbits, Shift + middle drag pans
        if (shift) { m_input.panX += dx; m_input.panY += dy; }
        else { m_input.orbitX += dx; m_input.orbitY += dy; }
    } else if (m_dragButton == Qt::RightButton) {
        m_input.panX += dx;
        m_input.panY += dy;
    } else {
        switch (m_tool) {
        case Rotate: m_input.orbitX += dx; m_input.orbitY += dy; break;
        case Move: m_input.panX += dx; m_input.panY += dy; break;
        case Fly: m_input.lookX += dx; m_input.lookY += dy; break;
        case Annotate: break;
        }
    }
    event->accept();
    update();
}

void ViewportItem::mouseReleaseEvent(QMouseEvent* event)
{
    if (event->button() == m_dragButton)
        m_dragButton = Qt::NoButton;
    event->accept();
}

void ViewportItem::wheelEvent(QWheelEvent* event)
{
    m_input.zoom += event->angleDelta().y() / 120.0f;
    event->accept();
    update();
}

void ViewportItem::keyPressEvent(QKeyEvent* event)
{
    if (m_tool != Fly || event->isAutoRepeat()) {
        event->ignore();
        return;
    }
    m_keysDown.insert(event->key());
    if (!m_flyTimer.isActive())
        m_flyTimer.start();
    event->accept();
}

void ViewportItem::keyReleaseEvent(QKeyEvent* event)
{
    if (event->isAutoRepeat()) {
        event->ignore();
        return;
    }
    m_keysDown.remove(event->key());
    if (m_keysDown.isEmpty())
        m_flyTimer.stop();
    event->accept();
}

void ViewportItem::focusOutEvent(QFocusEvent* event)
{
    m_keysDown.clear();
    m_flyTimer.stop();
    QQuickFramebufferObject::focusOutEvent(event);
}

void ViewportItem::flyTick()
{
    // Same keys as the original GLFW controls, plus Q / E for down / up
    glm::vec3 dir(0.0f);
    if (m_keysDown.contains(Qt::Key_W)) dir.z += 1;
    if (m_keysDown.contains(Qt::Key_S)) dir.z -= 1;
    if (m_keysDown.contains(Qt::Key_D)) dir.x += 1;
    if (m_keysDown.contains(Qt::Key_A)) dir.x -= 1;
    if (m_keysDown.contains(Qt::Key_Space) || m_keysDown.contains(Qt::Key_E)) dir.y += 1;
    if (m_keysDown.contains(Qt::Key_Control) || m_keysDown.contains(Qt::Key_Q)) dir.y -= 1;
    if (dir == glm::vec3(0.0f))
        return;
    m_input.move += dir;
    m_input.fast = m_keysDown.contains(Qt::Key_Shift);
    update();
}
