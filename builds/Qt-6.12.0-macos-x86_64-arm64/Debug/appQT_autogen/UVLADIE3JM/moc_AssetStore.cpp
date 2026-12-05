/****************************************************************************
** Meta object code from reading C++ file 'AssetStore.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.12.0)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../../../QT/src/AssetStore.h"
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'AssetStore.h' doesn't include <QObject>."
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
struct qt_meta_tag_ZN10AssetStoreE_t {};
} // unnamed namespace

template <> constexpr inline auto AssetStore::qt_create_metaobjectdata<qt_meta_tag_ZN10AssetStoreE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "AssetStore",
        "QML.Element",
        "auto",
        "QML.Singleton",
        "true",
        "changed",
        "",
        "currentCharacterChanged",
        "outfitChanged",
        "loadCharacterRequested",
        "QUrl",
        "file",
        "QVariantList",
        "textures",
        "syncMessage",
        "text",
        "isError",
        "addCharacter",
        "name",
        "description",
        "modelFile",
        "addItem",
        "category",
        "owner",
        "refresh",
        "addCategory",
        "removeCategory",
        "isDefaultCategory",
        "categoryItemCount",
        "updateItem",
        "id",
        "removeItem",
        "updateCharacter",
        "removeCharacter",
        "ownedItemCount",
        "characterId",
        "itemsFor",
        "character",
        "QVariantMap",
        "item",
        "toggleSelected",
        "itemId",
        "selectionNumber",
        "isWorn",
        "selectedCount",
        "showingCount",
        "activeNumber",
        "cycle",
        "step",
        "removeWorn",
        "selectedIds",
        "wornIds",
        "applyAgentResult",
        "action",
        "ids",
        "characters",
        "categories",
        "currentCharacterId",
        "currentCharacter",
        "revision",
        "outfit",
        "visiblePerCategory"
    };

    QtMocHelpers::UintData qt_methods {
        // Signal 'changed'
        QtMocHelpers::SignalData<void()>(5, 6, QMC::AccessPublic, QMetaType::Void),
        // Signal 'currentCharacterChanged'
        QtMocHelpers::SignalData<void()>(7, 6, QMC::AccessPublic, QMetaType::Void),
        // Signal 'outfitChanged'
        QtMocHelpers::SignalData<void()>(8, 6, QMC::AccessPublic, QMetaType::Void),
        // Signal 'loadCharacterRequested'
        QtMocHelpers::SignalData<void(const QUrl &, const QVariantList &)>(9, 6, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 10, 11 }, { 0x80000000 | 12, 13 },
        }}),
        // Signal 'syncMessage'
        QtMocHelpers::SignalData<void(const QString &, bool)>(14, 6, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 15 }, { QMetaType::Bool, 16 },
        }}),
        // Method 'addCharacter'
        QtMocHelpers::MethodData<QString(const QString &, const QString &, const QUrl &, const QVariantList &)>(17, 6, QMC::AccessPublic, QMetaType::QString, {{
            { QMetaType::QString, 18 }, { QMetaType::QString, 19 }, { 0x80000000 | 10, 20 }, { 0x80000000 | 12, 13 },
        }}),
        // Method 'addItem'
        QtMocHelpers::MethodData<QString(const QString &, const QString &, const QString &, const QString &, const QUrl &, const QVariantList &)>(21, 6, QMC::AccessPublic, QMetaType::QString, {{
            { QMetaType::QString, 18 }, { QMetaType::QString, 19 }, { QMetaType::QString, 22 }, { QMetaType::QString, 23 },
            { 0x80000000 | 10, 20 }, { 0x80000000 | 12, 13 },
        }}),
        // Method 'refresh'
        QtMocHelpers::MethodData<void()>(24, 6, QMC::AccessPublic, QMetaType::Void),
        // Method 'addCategory'
        QtMocHelpers::MethodData<void(const QString &)>(25, 6, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 18 },
        }}),
        // Method 'removeCategory'
        QtMocHelpers::MethodData<void(const QString &)>(26, 6, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 18 },
        }}),
        // Method 'isDefaultCategory'
        QtMocHelpers::MethodData<bool(const QString &) const>(27, 6, QMC::AccessPublic, QMetaType::Bool, {{
            { QMetaType::QString, 18 },
        }}),
        // Method 'categoryItemCount'
        QtMocHelpers::MethodData<int(const QString &) const>(28, 6, QMC::AccessPublic, QMetaType::Int, {{
            { QMetaType::QString, 18 },
        }}),
        // Method 'updateItem'
        QtMocHelpers::MethodData<void(const QString &, const QString &, const QString &, const QString &, const QString &)>(29, 6, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 30 }, { QMetaType::QString, 18 }, { QMetaType::QString, 19 }, { QMetaType::QString, 22 },
            { QMetaType::QString, 23 },
        }}),
        // Method 'removeItem'
        QtMocHelpers::MethodData<void(const QString &)>(31, 6, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 30 },
        }}),
        // Method 'updateCharacter'
        QtMocHelpers::MethodData<void(const QString &, const QString &, const QString &)>(32, 6, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 30 }, { QMetaType::QString, 18 }, { QMetaType::QString, 19 },
        }}),
        // Method 'removeCharacter'
        QtMocHelpers::MethodData<void(const QString &)>(33, 6, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 30 },
        }}),
        // Method 'ownedItemCount'
        QtMocHelpers::MethodData<int(const QString &) const>(34, 6, QMC::AccessPublic, QMetaType::Int, {{
            { QMetaType::QString, 35 },
        }}),
        // Method 'itemsFor'
        QtMocHelpers::MethodData<QVariantList(const QString &) const>(36, 6, QMC::AccessPublic, 0x80000000 | 12, {{
            { QMetaType::QString, 22 },
        }}),
        // Method 'character'
        QtMocHelpers::MethodData<QVariantMap(const QString &) const>(37, 6, QMC::AccessPublic, 0x80000000 | 38, {{
            { QMetaType::QString, 30 },
        }}),
        // Method 'item'
        QtMocHelpers::MethodData<QVariantMap(const QString &) const>(39, 6, QMC::AccessPublic, 0x80000000 | 38, {{
            { QMetaType::QString, 30 },
        }}),
        // Method 'toggleSelected'
        QtMocHelpers::MethodData<int(const QString &)>(40, 6, QMC::AccessPublic, QMetaType::Int, {{
            { QMetaType::QString, 41 },
        }}),
        // Method 'selectionNumber'
        QtMocHelpers::MethodData<int(const QString &) const>(42, 6, QMC::AccessPublic, QMetaType::Int, {{
            { QMetaType::QString, 41 },
        }}),
        // Method 'isWorn'
        QtMocHelpers::MethodData<bool(const QString &) const>(43, 6, QMC::AccessPublic, QMetaType::Bool, {{
            { QMetaType::QString, 41 },
        }}),
        // Method 'selectedCount'
        QtMocHelpers::MethodData<int(const QString &) const>(44, 6, QMC::AccessPublic, QMetaType::Int, {{
            { QMetaType::QString, 22 },
        }}),
        // Method 'showingCount'
        QtMocHelpers::MethodData<int(const QString &) const>(45, 6, QMC::AccessPublic, QMetaType::Int, {{
            { QMetaType::QString, 22 },
        }}),
        // Method 'activeNumber'
        QtMocHelpers::MethodData<int(const QString &) const>(46, 6, QMC::AccessPublic, QMetaType::Int, {{
            { QMetaType::QString, 22 },
        }}),
        // Method 'cycle'
        QtMocHelpers::MethodData<void(const QString &, int)>(47, 6, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 22 }, { QMetaType::Int, 48 },
        }}),
        // Method 'removeWorn'
        QtMocHelpers::MethodData<void(const QString &)>(49, 6, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 22 },
        }}),
        // Method 'selectedIds'
        QtMocHelpers::MethodData<QStringList() const>(50, 6, QMC::AccessPublic, QMetaType::QStringList),
        // Method 'wornIds'
        QtMocHelpers::MethodData<QStringList() const>(51, 6, QMC::AccessPublic, QMetaType::QStringList),
        // Method 'applyAgentResult'
        QtMocHelpers::MethodData<int(const QString &, const QStringList &)>(52, 6, QMC::AccessPublic, QMetaType::Int, {{
            { QMetaType::QString, 53 }, { QMetaType::QStringList, 54 },
        }}),
    };
    QtMocHelpers::UintData qt_properties {
        // property 'characters'
        QtMocHelpers::PropertyData<QVariantList>(55, 0x80000000 | 12, QMC::DefaultPropertyFlags | QMC::EnumOrFlag, 0),
        // property 'categories'
        QtMocHelpers::PropertyData<QStringList>(56, QMetaType::QStringList, QMC::DefaultPropertyFlags, 0),
        // property 'currentCharacterId'
        QtMocHelpers::PropertyData<QString>(57, QMetaType::QString, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet, 1),
        // property 'currentCharacter'
        QtMocHelpers::PropertyData<QVariantMap>(58, 0x80000000 | 38, QMC::DefaultPropertyFlags | QMC::EnumOrFlag, 1),
        // property 'revision'
        QtMocHelpers::PropertyData<int>(59, QMetaType::Int, QMC::DefaultPropertyFlags, 0),
        // property 'outfit'
        QtMocHelpers::PropertyData<QVariantList>(60, 0x80000000 | 12, QMC::DefaultPropertyFlags | QMC::EnumOrFlag, 2),
        // property 'visiblePerCategory'
        QtMocHelpers::PropertyData<int>(61, QMetaType::Int, QMC::DefaultPropertyFlags | QMC::Constant),
    };
    QtMocHelpers::UintData qt_enums {
    };
    QtMocHelpers::UintData qt_constructors {};
    QtMocHelpers::ClassInfos qt_classinfo({
            {    1,    2 },
            {    3,    4 },
    });
    return QtMocHelpers::metaObjectData<AssetStore, void>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums, qt_constructors, qt_classinfo);
}
Q_CONSTINIT const QMetaObject AssetStore::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN10AssetStoreE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN10AssetStoreE_t>.data,
    qt_static_metacall,
    nullptr,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN10AssetStoreE_t>.metaTypes,
    nullptr
} };

void AssetStore::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<AssetStore *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->changed(); break;
        case 1: _t->currentCharacterChanged(); break;
        case 2: _t->outfitChanged(); break;
        case 3: _t->loadCharacterRequested((*reinterpret_cast<std::add_pointer_t<QUrl>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QVariantList>>(_a[2]))); break;
        case 4: _t->syncMessage((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<bool>>(_a[2]))); break;
        case 5: { QString _r = _t->addCharacter((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[2])),(*reinterpret_cast<std::add_pointer_t<QUrl>>(_a[3])),(*reinterpret_cast<std::add_pointer_t<QVariantList>>(_a[4])));
            if (_a[0]) *reinterpret_cast<QString*>(_a[0]) = std::move(_r); }  break;
        case 6: { QString _r = _t->addItem((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[2])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[3])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[4])),(*reinterpret_cast<std::add_pointer_t<QUrl>>(_a[5])),(*reinterpret_cast<std::add_pointer_t<QVariantList>>(_a[6])));
            if (_a[0]) *reinterpret_cast<QString*>(_a[0]) = std::move(_r); }  break;
        case 7: _t->refresh(); break;
        case 8: _t->addCategory((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 9: _t->removeCategory((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 10: { bool _r = _t->isDefaultCategory((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])));
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        case 11: { int _r = _t->categoryItemCount((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])));
            if (_a[0]) *reinterpret_cast<int*>(_a[0]) = std::move(_r); }  break;
        case 12: _t->updateItem((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[2])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[3])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[4])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[5]))); break;
        case 13: _t->removeItem((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 14: _t->updateCharacter((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[2])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[3]))); break;
        case 15: _t->removeCharacter((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 16: { int _r = _t->ownedItemCount((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])));
            if (_a[0]) *reinterpret_cast<int*>(_a[0]) = std::move(_r); }  break;
        case 17: { QVariantList _r = _t->itemsFor((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])));
            if (_a[0]) *reinterpret_cast<QVariantList*>(_a[0]) = std::move(_r); }  break;
        case 18: { QVariantMap _r = _t->character((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])));
            if (_a[0]) *reinterpret_cast<QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 19: { QVariantMap _r = _t->item((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])));
            if (_a[0]) *reinterpret_cast<QVariantMap*>(_a[0]) = std::move(_r); }  break;
        case 20: { int _r = _t->toggleSelected((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])));
            if (_a[0]) *reinterpret_cast<int*>(_a[0]) = std::move(_r); }  break;
        case 21: { int _r = _t->selectionNumber((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])));
            if (_a[0]) *reinterpret_cast<int*>(_a[0]) = std::move(_r); }  break;
        case 22: { bool _r = _t->isWorn((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])));
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        case 23: { int _r = _t->selectedCount((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])));
            if (_a[0]) *reinterpret_cast<int*>(_a[0]) = std::move(_r); }  break;
        case 24: { int _r = _t->showingCount((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])));
            if (_a[0]) *reinterpret_cast<int*>(_a[0]) = std::move(_r); }  break;
        case 25: { int _r = _t->activeNumber((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])));
            if (_a[0]) *reinterpret_cast<int*>(_a[0]) = std::move(_r); }  break;
        case 26: _t->cycle((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<int>>(_a[2]))); break;
        case 27: _t->removeWorn((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 28: { QStringList _r = _t->selectedIds();
            if (_a[0]) *reinterpret_cast<QStringList*>(_a[0]) = std::move(_r); }  break;
        case 29: { QStringList _r = _t->wornIds();
            if (_a[0]) *reinterpret_cast<QStringList*>(_a[0]) = std::move(_r); }  break;
        case 30: { int _r = _t->applyAgentResult((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QStringList>>(_a[2])));
            if (_a[0]) *reinterpret_cast<int*>(_a[0]) = std::move(_r); }  break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (AssetStore::*)()>(_a, &AssetStore::changed, 0))
            return;
        if (QtMocHelpers::indexOfMethod<void (AssetStore::*)()>(_a, &AssetStore::currentCharacterChanged, 1))
            return;
        if (QtMocHelpers::indexOfMethod<void (AssetStore::*)()>(_a, &AssetStore::outfitChanged, 2))
            return;
        if (QtMocHelpers::indexOfMethod<void (AssetStore::*)(const QUrl & , const QVariantList & )>(_a, &AssetStore::loadCharacterRequested, 3))
            return;
        if (QtMocHelpers::indexOfMethod<void (AssetStore::*)(const QString & , bool )>(_a, &AssetStore::syncMessage, 4))
            return;
    }
    if (_c == QMetaObject::ReadProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast<QVariantList*>(_v) = _t->characters(); break;
        case 1: *reinterpret_cast<QStringList*>(_v) = _t->categories(); break;
        case 2: *reinterpret_cast<QString*>(_v) = _t->currentCharacterId(); break;
        case 3: *reinterpret_cast<QVariantMap*>(_v) = _t->currentCharacter(); break;
        case 4: *reinterpret_cast<int*>(_v) = _t->revision(); break;
        case 5: *reinterpret_cast<QVariantList*>(_v) = _t->outfit(); break;
        case 6: *reinterpret_cast<int*>(_v) = _t->visiblePerCategory(); break;
        default: break;
        }
    }
    if (_c == QMetaObject::WriteProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 2: _t->setCurrentCharacterId(*reinterpret_cast<QString*>(_v)); break;
        default: break;
        }
    }
}

const QMetaObject *AssetStore::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *AssetStore::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN10AssetStoreE_t>.strings))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int AssetStore::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 31)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 31;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 31)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 31;
    }
    if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::BindableProperty
            || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 7;
    }
    return _id;
}

// SIGNAL 0
void AssetStore::changed()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void AssetStore::currentCharacterChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void AssetStore::outfitChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void AssetStore::loadCharacterRequested(const QUrl & _t1, const QVariantList & _t2)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 3, nullptr, _t1, _t2);
}

// SIGNAL 4
void AssetStore::syncMessage(const QString & _t1, bool _t2)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 4, nullptr, _t1, _t2);
}
QT_WARNING_POP
