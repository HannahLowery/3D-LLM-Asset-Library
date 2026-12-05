#pragma once

#include <QObject>
#include <QUrl>
#include <QVariantList>
#include <QtQml/qqmlregistration.h>

// File → Export: writes the character and/or worn clothes to one file (GLB, glTF, OBJ, STL,
// FBX, PLY, DAE, 3MF) with Assimp. Each model keeps the coordinates it was exported with, so
// clothes stay fitted to the character, as in Blender. Textures are embedded in GLB/glTF and
// copied next to the file for the other formats. Runs on a background thread.
class ModelExporter : public QObject
{
    Q_OBJECT
    QML_NAMED_ELEMENT(Exporter)
    QML_SINGLETON

    Q_PROPERTY(bool busy READ busy NOTIFY busyChanged)
    // [{ id, name, extension }] for the format list
    Q_PROPERTY(QVariantList formats READ formats CONSTANT)

public:
    explicit ModelExporter(QObject* parent = nullptr);

    // parts: [{ name, file (url), textures: [{ type, url }] }]; format: one of formats' ids
    Q_INVOKABLE void exportModels(const QVariantList& parts, const QString& format, const QUrl& destination);

    bool busy() const { return m_busy; }
    QVariantList formats() const;

signals:
    void busyChanged();
    void finished(bool ok, const QString& message);

private:
    bool m_busy = false;
};
