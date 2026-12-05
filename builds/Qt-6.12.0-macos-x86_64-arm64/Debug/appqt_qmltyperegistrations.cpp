/****************************************************************************
** Generated QML type registration code
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include <QtQml/qqml.h>
#include <QtQml/qqmlmoduleregistration.h>

#if __has_include(<AssetStore.h>)
#  include <AssetStore.h>
#endif
#if __has_include(<BackendClient.h>)
#  include <BackendClient.h>
#endif
#if __has_include(<BlenderLink.h>)
#  include <BlenderLink.h>
#endif
#if __has_include(<ModelExporter.h>)
#  include <ModelExporter.h>
#endif
#if __has_include(<ViewportItem.h>)
#  include <ViewportItem.h>
#endif
#if __has_include(<WindowControls.h>)
#  include <WindowControls.h>
#endif


#if !defined(QT_STATIC)
#define Q_QMLTYPE_EXPORT Q_DECL_EXPORT
#else
#define Q_QMLTYPE_EXPORT
#endif
Q_QMLTYPE_EXPORT void qml_register_types_QT()
{
    QT_WARNING_PUSH QT_WARNING_DISABLE_DEPRECATED
    qmlRegisterTypesAndRevisions<AssetStore>("QT", 1);
    qmlRegisterTypesAndRevisions<BackendClient>("QT", 1);
    qmlRegisterTypesAndRevisions<BlenderLink>("QT", 1);
    qmlRegisterTypesAndRevisions<ModelExporter>("QT", 1);
    QMetaType::fromType<QQuickFramebufferObject *>().id();
    qmlRegisterTypesAndRevisions<ViewportItem>("QT", 1);
    qmlRegisterAnonymousType<QQuickItem, 254>("QT", 1);
    qmlRegisterEnum<ViewportItem::Tool>("ViewportItem::Tool");
    qmlRegisterEnum<ViewportItem::LightType>("ViewportItem::LightType");
    qmlRegisterTypesAndRevisions<WindowControls>("QT", 1);
    QT_WARNING_POP
    qmlRegisterModule("QT", 1, 0);
}

static const QQmlModuleRegistration qTRegistration("QT", qml_register_types_QT);
