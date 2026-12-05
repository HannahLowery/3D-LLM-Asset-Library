/****************************************************************************
** Meta object code from reading C++ file 'ViewportItem.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.12.0)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../../../QT/src/ViewportItem.h"
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'ViewportItem.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 69
#error "This file was generated using the moc from 6.12.0. It"
#error "cannot be used with the include files from this version of Qt."
#error "(The moc has changed too much.)"
#endif

#ifndef Q_CONSTINIT
#define Q_CONSTINIT
#endif

QT_WARNING_PUSH
QT_WARNING_DISABLE_DEPRECATED
QT_WARNING_DISABLE_GCC("-Wuseless-cast")
namespace {
struct qt_meta_tag_ZN12ViewportItemE_t {};
} // unnamed namespace

template <> constexpr inline auto ViewportItem::qt_create_metaobjectdata<qt_meta_tag_ZN12ViewportItemE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "ViewportItem",
        "QML.Element",
        "Viewport",
        "toolChanged",
        "",
        "showGizmosChanged",
        "materialPreviewChanged",
        "showCharacterChanged",
        "cameraChanged",
        "lightChanged",
        "modelNameChanged",
        "loadingChanged",
        "attireRectsChanged",
        "modelLoaded",
        "name",
        "loadFailed",
        "message",
        "loadModel",
        "QUrl",
        "file",
        "QVariantList",
        "textures",
        "loadDefaultMesh",
        "setTexture",
        "type",
        "resetCamera",
        "setOutfit",
        "items",
        "tool",
        "Tool",
        "showGizmos",
        "materialPreview",
        "showCharacter",
        "cameraPosition",
        "QVector3D",
        "fieldOfView",
        "nearPlane",
        "farPlane",
        "cameraSpeed",
        "lightType",
        "LightType",
        "lightPosition",
        "lightColor",
        "QColor",
        "lightIntensity",
        "ambientStrength",
        "modelName",
        "loading",
        "attireRects",
        "characterRect",
        "QVariantMap",
        "Rotate",
        "Move",
        "Annotate",
        "Fly",
        "PointLight",
        "DirectionalLight",
        "SpotLight"
    };

    QtMocHelpers::UintData qt_methods {
        // Signal 'toolChanged'
        QtMocHelpers::SignalData<void()>(3, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'showGizmosChanged'
        QtMocHelpers::SignalData<void()>(5, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'materialPreviewChanged'
        QtMocHelpers::SignalData<void()>(6, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'showCharacterChanged'
        QtMocHelpers::SignalData<void()>(7, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'cameraChanged'
        QtMocHelpers::SignalData<void()>(8, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'lightChanged'
        QtMocHelpers::SignalData<void()>(9, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'modelNameChanged'
        QtMocHelpers::SignalData<void()>(10, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'loadingChanged'
        QtMocHelpers::SignalData<void()>(11, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'attireRectsChanged'
        QtMocHelpers::SignalData<void()>(12, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'modelLoaded'
        QtMocHelpers::SignalData<void(const QString &)>(13, 4, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 14 },
        }}),
        // Signal 'loadFailed'
        QtMocHelpers::SignalData<void(const QString &)>(15, 4, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 16 },
        }}),
        // Method 'loadModel'
        QtMocHelpers::MethodData<void(const QUrl &, const QVariantList &)>(17, 4, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 18, 19 }, { 0x80000000 | 20, 21 },
        }}),
        // Method 'loadModel'
        QtMocHelpers::MethodData<void(const QUrl &)>(17, 4, QMC::AccessPublic | QMC::MethodCloned, QMetaType::Void, {{
            { 0x80000000 | 18, 19 },
        }}),
        // Method 'loadDefaultMesh'
        QtMocHelpers::MethodData<void()>(22, 4, QMC::AccessPublic, QMetaType::Void),
        // Method 'setTexture'
        QtMocHelpers::MethodData<void(const QString &, const QUrl &)>(23, 4, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 24 }, { 0x80000000 | 18, 19 },
        }}),
        // Method 'resetCamera'
        QtMocHelpers::MethodData<void()>(25, 4, QMC::AccessPublic, QMetaType::Void),
        // Method 'setOutfit'
        QtMocHelpers::MethodData<void(const QVariantList &)>(26, 4, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 20, 27 },
        }}),
    };
    QtMocHelpers::UintData qt_properties {
        // property 'tool'
        QtMocHelpers::PropertyData<enum Tool>(28, 0x80000000 | 29, QMC::DefaultPropertyFlags | QMC::Writable | QMC::EnumOrFlag | QMC::StdCppSet, 0),
        // property 'showGizmos'
        QtMocHelpers::PropertyData<bool>(30, QMetaType::Bool, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet, 1),
        // property 'materialPreview'
        QtMocHelpers::PropertyData<bool>(31, QMetaType::Bool, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet, 2),
        // property 'showCharacter'
        QtMocHelpers::PropertyData<bool>(32, QMetaType::Bool, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet, 3),
        // property 'cameraPosition'
        QtMocHelpers::PropertyData<QVector3D>(33, 0x80000000 | 34, QMC::DefaultPropertyFlags | QMC::Writable | QMC::EnumOrFlag | QMC::StdCppSet, 4),
        // property 'fieldOfView'
        QtMocHelpers::PropertyData<qreal>(35, QMetaType::QReal, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet, 4),
        // property 'nearPlane'
        QtMocHelpers::PropertyData<qreal>(36, QMetaType::QReal, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet, 4),
        // property 'farPlane'
        QtMocHelpers::PropertyData<qreal>(37, QMetaType::QReal, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet, 4),
        // property 'cameraSpeed'
        QtMocHelpers::PropertyData<qreal>(38, QMetaType::QReal, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet, 4),
        // property 'lightType'
        QtMocHelpers::PropertyData<enum LightType>(39, 0x80000000 | 40, QMC::DefaultPropertyFlags | QMC::Writable | QMC::EnumOrFlag | QMC::StdCppSet, 5),
        // property 'lightPosition'
        QtMocHelpers::PropertyData<QVector3D>(41, 0x80000000 | 34, QMC::DefaultPropertyFlags | QMC::Writable | QMC::EnumOrFlag | QMC::StdCppSet, 5),
        // property 'lightColor'
        QtMocHelpers::PropertyData<QColor>(42, 0x80000000 | 43, QMC::DefaultPropertyFlags | QMC::Writable | QMC::EnumOrFlag | QMC::StdCppSet, 5),
        // property 'lightIntensity'
        QtMocHelpers::PropertyData<qreal>(44, QMetaType::QReal, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet, 5),
        // property 'ambientStrength'
        QtMocHelpers::PropertyData<qreal>(45, QMetaType::QReal, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet, 5),
        // property 'modelName'
        QtMocHelpers::PropertyData<QString>(46, QMetaType::QString, QMC::DefaultPropertyFlags, 6),
        // property 'loading'
        QtMocHelpers::PropertyData<bool>(47, QMetaType::Bool, QMC::DefaultPropertyFlags, 7),
        // property 'attireRects'
        QtMocHelpers::PropertyData<QVariantList>(48, 0x80000000 | 20, QMC::DefaultPropertyFlags | QMC::EnumOrFlag, 8),
        // property 'characterRect'
        QtMocHelpers::PropertyData<QVariantMap>(49, 0x80000000 | 50, QMC::DefaultPropertyFlags | QMC::EnumOrFlag, 8),
    };
    QtMocHelpers::UintData qt_enums {
        // enum 'Tool'
        QtMocHelpers::EnumData<enum Tool>(29, 29, QMC::EnumFlags{}).add({
            {   51, Tool::Rotate },
            {   52, Tool::Move },
            {   53, Tool::Annotate },
            {   54, Tool::Fly },
        }),
        // enum 'LightType'
        QtMocHelpers::EnumData<enum LightType>(40, 40, QMC::EnumFlags{}).add({
            {   55, LightType::PointLight },
            {   56, LightType::DirectionalLight },
            {   57, LightType::SpotLight },
        }),
    };
    QtMocHelpers::UintData qt_constructors {};
    QtMocHelpers::ClassInfos qt_classinfo({
            {    1,    2 },
    });
    return QtMocHelpers::metaObjectData<ViewportItem, void>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums, qt_constructors, qt_classinfo);
}
Q_CONSTINIT const QMetaObject ViewportItem::staticMetaObject = { {
    QMetaObject::SuperData::link<QQuickFramebufferObject::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN12ViewportItemE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN12ViewportItemE_t>.data,
    qt_static_metacall,
    nullptr,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN12ViewportItemE_t>.metaTypes,
    nullptr
} };

void ViewportItem::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<ViewportItem *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->toolChanged(); break;
        case 1: _t->showGizmosChanged(); break;
        case 2: _t->materialPreviewChanged(); break;
        case 3: _t->showCharacterChanged(); break;
        case 4: _t->cameraChanged(); break;
        case 5: _t->lightChanged(); break;
        case 6: _t->modelNameChanged(); break;
        case 7: _t->loadingChanged(); break;
        case 8: _t->attireRectsChanged(); break;
        case 9: _t->modelLoaded((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 10: _t->loadFailed((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 11: _t->loadModel((*reinterpret_cast<std::add_pointer_t<QUrl>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QVariantList>>(_a[2]))); break;
        case 12: _t->loadModel((*reinterpret_cast<std::add_pointer_t<QUrl>>(_a[1]))); break;
        case 13: _t->loadDefaultMesh(); break;
        case 14: _t->setTexture((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QUrl>>(_a[2]))); break;
        case 15: _t->resetCamera(); break;
        case 16: _t->setOutfit((*reinterpret_cast<std::add_pointer_t<QVariantList>>(_a[1]))); break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (ViewportItem::*)()>(_a, &ViewportItem::toolChanged, 0))
            return;
        if (QtMocHelpers::indexOfMethod<void (ViewportItem::*)()>(_a, &ViewportItem::showGizmosChanged, 1))
            return;
        if (QtMocHelpers::indexOfMethod<void (ViewportItem::*)()>(_a, &ViewportItem::materialPreviewChanged, 2))
            return;
        if (QtMocHelpers::indexOfMethod<void (ViewportItem::*)()>(_a, &ViewportItem::showCharacterChanged, 3))
            return;
        if (QtMocHelpers::indexOfMethod<void (ViewportItem::*)()>(_a, &ViewportItem::cameraChanged, 4))
            return;
        if (QtMocHelpers::indexOfMethod<void (ViewportItem::*)()>(_a, &ViewportItem::lightChanged, 5))
            return;
        if (QtMocHelpers::indexOfMethod<void (ViewportItem::*)()>(_a, &ViewportItem::modelNameChanged, 6))
            return;
        if (QtMocHelpers::indexOfMethod<void (ViewportItem::*)()>(_a, &ViewportItem::loadingChanged, 7))
            return;
        if (QtMocHelpers::indexOfMethod<void (ViewportItem::*)()>(_a, &ViewportItem::attireRectsChanged, 8))
            return;
        if (QtMocHelpers::indexOfMethod<void (ViewportItem::*)(const QString & )>(_a, &ViewportItem::modelLoaded, 9))
            return;
        if (QtMocHelpers::indexOfMethod<void (ViewportItem::*)(const QString & )>(_a, &ViewportItem::loadFailed, 10))
            return;
    }
    if (_c == QMetaObject::ReadProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast<enum Tool*>(_v) = _t->tool(); break;
        case 1: *reinterpret_cast<bool*>(_v) = _t->showGizmos(); break;
        case 2: *reinterpret_cast<bool*>(_v) = _t->materialPreview(); break;
        case 3: *reinterpret_cast<bool*>(_v) = _t->showCharacter(); break;
        case 4: *reinterpret_cast<QVector3D*>(_v) = _t->cameraPosition(); break;
        case 5: *reinterpret_cast<qreal*>(_v) = _t->fieldOfView(); break;
        case 6: *reinterpret_cast<qreal*>(_v) = _t->nearPlane(); break;
        case 7: *reinterpret_cast<qreal*>(_v) = _t->farPlane(); break;
        case 8: *reinterpret_cast<qreal*>(_v) = _t->cameraSpeed(); break;
        case 9: *reinterpret_cast<enum LightType*>(_v) = _t->lightType(); break;
        case 10: *reinterpret_cast<QVector3D*>(_v) = _t->lightPosition(); break;
        case 11: *reinterpret_cast<QColor*>(_v) = _t->lightColor(); break;
        case 12: *reinterpret_cast<qreal*>(_v) = _t->lightIntensity(); break;
        case 13: *reinterpret_cast<qreal*>(_v) = _t->ambientStrength(); break;
        case 14: *reinterpret_cast<QString*>(_v) = _t->modelName(); break;
        case 15: *reinterpret_cast<bool*>(_v) = _t->loading(); break;
        case 16: *reinterpret_cast<QVariantList*>(_v) = _t->attireRects(); break;
        case 17: *reinterpret_cast<QVariantMap*>(_v) = _t->characterRect(); break;
        default: break;
        }
    }
    if (_c == QMetaObject::WriteProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 0: _t->setTool(*reinterpret_cast<enum Tool*>(_v)); break;
        case 1: _t->setShowGizmos(*reinterpret_cast<bool*>(_v)); break;
        case 2: _t->setMaterialPreview(*reinterpret_cast<bool*>(_v)); break;
        case 3: _t->setShowCharacter(*reinterpret_cast<bool*>(_v)); break;
        case 4: _t->setCameraPosition(*reinterpret_cast<QVector3D*>(_v)); break;
        case 5: _t->setFieldOfView(*reinterpret_cast<qreal*>(_v)); break;
        case 6: _t->setNearPlane(*reinterpret_cast<qreal*>(_v)); break;
        case 7: _t->setFarPlane(*reinterpret_cast<qreal*>(_v)); break;
        case 8: _t->setCameraSpeed(*reinterpret_cast<qreal*>(_v)); break;
        case 9: _t->setLightType(*reinterpret_cast<enum LightType*>(_v)); break;
        case 10: _t->setLightPosition(*reinterpret_cast<QVector3D*>(_v)); break;
        case 11: _t->setLightColor(*reinterpret_cast<QColor*>(_v)); break;
        case 12: _t->setLightIntensity(*reinterpret_cast<qreal*>(_v)); break;
        case 13: _t->setAmbientStrength(*reinterpret_cast<qreal*>(_v)); break;
        default: break;
        }
    }
}

const QMetaObject *ViewportItem::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *ViewportItem::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN12ViewportItemE_t>.strings))
        return static_cast<void*>(this);
    return QQuickFramebufferObject::qt_metacast(_clname);
}

int ViewportItem::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QQuickFramebufferObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 17)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 17;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 17)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 17;
    }
    if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::BindableProperty
            || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 18;
    }
    return _id;
}

// SIGNAL 0
void ViewportItem::toolChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void ViewportItem::showGizmosChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void ViewportItem::materialPreviewChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void ViewportItem::showCharacterChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 3, nullptr);
}

// SIGNAL 4
void ViewportItem::cameraChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 4, nullptr);
}

// SIGNAL 5
void ViewportItem::lightChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 5, nullptr);
}

// SIGNAL 6
void ViewportItem::modelNameChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 6, nullptr);
}

// SIGNAL 7
void ViewportItem::loadingChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 7, nullptr);
}

// SIGNAL 8
void ViewportItem::attireRectsChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 8, nullptr);
}

// SIGNAL 9
void ViewportItem::modelLoaded(const QString & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 9, nullptr, _t1);
}

// SIGNAL 10
void ViewportItem::loadFailed(const QString & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 10, nullptr, _t1);
}
QT_WARNING_POP
