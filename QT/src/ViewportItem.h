#pragma once

#include <QColor>
#include <QPointF>
#include <QQuickFramebufferObject>
#include <QSet>
#include <QTimer>
#include <QUrl>
#include <QVariantList>
#include <QVector3D>
#include <QtQml/qqmlregistration.h>

#include "SceneRenderer.h"

// The 3D view. Renders the AssetLibrary engine into a Qt Quick item and turns
// mouse / keyboard input into camera moves. Used in QML as `Viewport { }`.
class ViewportItem : public QQuickFramebufferObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Viewport)

    Q_PROPERTY(Tool tool READ tool WRITE setTool NOTIFY toolChanged)
    Q_PROPERTY(bool showGizmos READ showGizmos WRITE setShowGizmos NOTIFY showGizmosChanged)
    Q_PROPERTY(bool materialPreview READ materialPreview WRITE setMaterialPreview NOTIFY materialPreviewChanged)
    // Eye toggle: hide the character but keep showing the clothes
    Q_PROPERTY(bool showCharacter READ showCharacter WRITE setShowCharacter NOTIFY showCharacterChanged)

    Q_PROPERTY(QVector3D cameraPosition READ cameraPosition WRITE setCameraPosition NOTIFY cameraChanged)
    Q_PROPERTY(qreal fieldOfView READ fieldOfView WRITE setFieldOfView NOTIFY cameraChanged)
    Q_PROPERTY(qreal nearPlane READ nearPlane WRITE setNearPlane NOTIFY cameraChanged)
    Q_PROPERTY(qreal farPlane READ farPlane WRITE setFarPlane NOTIFY cameraChanged)
    Q_PROPERTY(qreal cameraSpeed READ cameraSpeed WRITE setCameraSpeed NOTIFY cameraChanged)

    Q_PROPERTY(LightType lightType READ lightType WRITE setLightType NOTIFY lightChanged)
    Q_PROPERTY(QVector3D lightPosition READ lightPosition WRITE setLightPosition NOTIFY lightChanged)
    Q_PROPERTY(QColor lightColor READ lightColor WRITE setLightColor NOTIFY lightChanged)
    Q_PROPERTY(qreal lightIntensity READ lightIntensity WRITE setLightIntensity NOTIFY lightChanged)
    Q_PROPERTY(qreal ambientStrength READ ambientStrength WRITE setAmbientStrength NOTIFY lightChanged)

    Q_PROPERTY(QString modelName READ modelName NOTIFY modelNameChanged)
    Q_PROPERTY(bool loading READ loading NOTIFY loadingChanged)
    // Where each worn clothing item is in the view: [{ id, category, x, y, width, height }]
    Q_PROPERTY(QVariantList attireRects READ attireRects NOTIFY attireRectsChanged)
    // Where the character (or default mesh) is in the view: { x, y, width, height }, empty if none
    Q_PROPERTY(QVariantMap characterRect READ characterRect NOTIFY attireRectsChanged)

public:
    enum Tool { Rotate, Move, Annotate, Fly };
    Q_ENUM(Tool)
    enum LightType { PointLight, DirectionalLight, SpotLight };
    Q_ENUM(LightType)

    explicit ViewportItem(QQuickItem* parent = nullptr);

    Renderer* createRenderer() const override;

    // textures: list of { type: "diffuse" | "specular", url: file url }
    Q_INVOKABLE void loadModel(const QUrl& file, const QVariantList& textures = {});
    Q_INVOKABLE void loadDefaultMesh();
    Q_INVOKABLE void setTexture(const QString& type, const QUrl& file);
    Q_INVOKABLE void resetCamera();
    // items: [{ id, category, file, textures }], one per category being worn
    Q_INVOKABLE void setOutfit(const QVariantList& items);

    Tool tool() const { return m_tool; }
    void setTool(Tool tool);
    bool showGizmos() const { return m_view.showGizmos; }
    void setShowGizmos(bool on);
    bool materialPreview() const { return m_view.materialPreview; }
    void setMaterialPreview(bool on);
    bool showCharacter() const { return m_view.showCharacter; }
    void setShowCharacter(bool on);

    QVector3D cameraPosition() const;
    void setCameraPosition(const QVector3D& position);
    qreal fieldOfView() const { return m_camera.fov; }
    void setFieldOfView(qreal fov);
    qreal nearPlane() const { return m_camera.nearPlane; }
    void setNearPlane(qreal value);
    qreal farPlane() const { return m_camera.farPlane; }
    void setFarPlane(qreal value);
    qreal cameraSpeed() const { return m_camera.speed; }
    void setCameraSpeed(qreal value);

    LightType lightType() const { return LightType(m_light.type); }
    void setLightType(LightType type);
    QVector3D lightPosition() const;
    void setLightPosition(const QVector3D& position);
    QColor lightColor() const;
    void setLightColor(const QColor& color);
    qreal lightIntensity() const { return m_light.intensity; }
    void setLightIntensity(qreal value);
    qreal ambientStrength() const { return m_light.ambient; }
    void setAmbientStrength(qreal value);

    QString modelName() const { return m_modelName; }
    bool loading() const { return m_loading; }
    QVariantList attireRects() const { return m_attireRects; }
    QVariantMap characterRect() const { return m_characterRect; }

signals:
    void toolChanged();
    void showGizmosChanged();
    void materialPreviewChanged();
    void showCharacterChanged();
    void cameraChanged();
    void lightChanged();
    void modelNameChanged();
    void loadingChanged();
    void attireRectsChanged();
    void modelLoaded(const QString& name);
    void loadFailed(const QString& message);

protected:
    void mousePressEvent(QMouseEvent* event) override;
    void mouseMoveEvent(QMouseEvent* event) override;
    void mouseReleaseEvent(QMouseEvent* event) override;
    void wheelEvent(QWheelEvent* event) override;
    void keyPressEvent(QKeyEvent* event) override;
    void keyReleaseEvent(QKeyEvent* event) override;
    void focusOutEvent(QFocusEvent* event) override;

private:
    friend class ViewportRenderer;

    // A request for the render thread to load something
    struct LoadRequest
    {
        enum Kind { None, Default, File, Texture, Outfit } kind = None;
        std::string path;
        std::string textureType;
        TextureList textures;
        std::vector<AttireRequest> outfit;
    };

    void flyTick();
    // Called (on the GUI thread) with what the renderer did
    void applyRendererState(const CameraState& state);
    void applyAttireRects(const std::vector<ScreenRect>& rects);
    void applyLoadResult(const QString& name, const QString& error, bool wasTexture);

    Tool m_tool = Rotate;
    ViewSettings m_view;
    LightSettings m_light;
    CameraState m_camera { glm::vec3(0.0f), 45.0f, 0.1f, 100.0f, 0.1f };
    QString m_modelName = QStringLiteral("Default mesh");
    bool m_loading = false;
    QVariantList m_attireRects;
    QVariantMap m_characterRect;

    // Collected on the GUI thread, handed to the renderer in synchronize()
    CameraInput m_input;
    std::vector<LoadRequest> m_loads;

    Qt::MouseButton m_dragButton = Qt::NoButton;
    QPointF m_lastMouse;
    QSet<int> m_keysDown;
    QTimer m_flyTimer;
};
