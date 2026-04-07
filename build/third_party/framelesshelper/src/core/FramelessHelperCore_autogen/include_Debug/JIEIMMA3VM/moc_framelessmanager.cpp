/****************************************************************************
** Meta object code from reading C++ file 'framelessmanager.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.10.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../../../../../../third_party/framelesshelper/include/FramelessHelper/Core/framelessmanager.h"
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'framelessmanager.h' doesn't include <QObject>."
#elif Q_MOC_OUTPUT_REVISION != 69
#error "This file was generated using the moc from 6.10.2. It"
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
struct qt_meta_tag_ZN11wangwenx19015FramelessHelper16FramelessManagerE_t {};
} // unnamed namespace

template <> constexpr inline auto wangwenx190::FramelessHelper::FramelessManager::qt_create_metaobjectdata<qt_meta_tag_ZN11wangwenx19015FramelessHelper16FramelessManagerE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "wangwenx190::FramelessHelper::FramelessManager",
        "__FRAMELESSHELPER__",
        "0x02050000",
        "systemThemeChanged",
        "",
        "wallpaperChanged",
        "addWindow",
        "const QObject*",
        "window",
        "WId",
        "windowId",
        "removeWindow",
        "setOverrideTheme",
        "Global::SystemTheme",
        "theme",
        "systemTheme",
        "systemAccentColor",
        "QColor",
        "wallpaper",
        "wallpaperAspectStyle",
        "Global::WallpaperAspectStyle"
    };

    QtMocHelpers::UintData qt_methods {
        // Signal 'systemThemeChanged'
        QtMocHelpers::SignalData<void()>(3, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'wallpaperChanged'
        QtMocHelpers::SignalData<void()>(5, 4, QMC::AccessPublic, QMetaType::Void),
        // Slot 'addWindow'
        QtMocHelpers::SlotData<bool(const QObject *, const WId)>(6, 4, QMC::AccessPublic, QMetaType::Bool, {{
            { 0x80000000 | 7, 8 }, { 0x80000000 | 9, 10 },
        }}),
        // Slot 'removeWindow'
        QtMocHelpers::SlotData<bool(const QObject *)>(11, 4, QMC::AccessPublic, QMetaType::Bool, {{
            { 0x80000000 | 7, 8 },
        }}),
        // Slot 'setOverrideTheme'
        QtMocHelpers::SlotData<void(const Global::SystemTheme)>(12, 4, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 13, 14 },
        }}),
    };
    QtMocHelpers::UintData qt_properties {
        // property 'systemTheme'
        QtMocHelpers::PropertyData<Global::SystemTheme>(15, 0x80000000 | 13, QMC::DefaultPropertyFlags | QMC::Writable | QMC::EnumOrFlag | QMC::Final, 0),
        // property 'systemAccentColor'
        QtMocHelpers::PropertyData<QColor>(16, 0x80000000 | 17, QMC::DefaultPropertyFlags | QMC::EnumOrFlag | QMC::Final, 0),
        // property 'wallpaper'
        QtMocHelpers::PropertyData<QString>(18, QMetaType::QString, QMC::DefaultPropertyFlags | QMC::Final, 1),
        // property 'wallpaperAspectStyle'
        QtMocHelpers::PropertyData<Global::WallpaperAspectStyle>(19, 0x80000000 | 20, QMC::DefaultPropertyFlags | QMC::EnumOrFlag | QMC::Final, 1),
    };
    QtMocHelpers::UintData qt_enums {
    };
    QtMocHelpers::UintData qt_constructors {};
    QtMocHelpers::ClassInfos qt_classinfo({
            {    1,    2 },
    });
    return QtMocHelpers::metaObjectData<FramelessManager, qt_meta_tag_ZN11wangwenx19015FramelessHelper16FramelessManagerE_t>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums, qt_constructors, qt_classinfo);
}
Q_CONSTINIT static const QMetaObject::SuperData qt_meta_extradata_ZN11wangwenx19015FramelessHelper16FramelessManagerE[] = {
    QMetaObject::SuperData::link<wangwenx190::FramelessHelper::Global::staticMetaObject>(),
    nullptr
};

Q_CONSTINIT const QMetaObject wangwenx190::FramelessHelper::FramelessManager::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper16FramelessManagerE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper16FramelessManagerE_t>.data,
    qt_static_metacall,
    qt_meta_extradata_ZN11wangwenx19015FramelessHelper16FramelessManagerE,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper16FramelessManagerE_t>.metaTypes,
    nullptr
} };

void wangwenx190::FramelessHelper::FramelessManager::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<FramelessManager *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->systemThemeChanged(); break;
        case 1: _t->wallpaperChanged(); break;
        case 2: { bool _r = _t->addWindow((*reinterpret_cast<std::add_pointer_t<const QObject*>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<WId>>(_a[2])));
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        case 3: { bool _r = _t->removeWindow((*reinterpret_cast<std::add_pointer_t<const QObject*>>(_a[1])));
            if (_a[0]) *reinterpret_cast<bool*>(_a[0]) = std::move(_r); }  break;
        case 4: _t->setOverrideTheme((*reinterpret_cast<std::add_pointer_t<Global::SystemTheme>>(_a[1]))); break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (FramelessManager::*)()>(_a, &FramelessManager::systemThemeChanged, 0))
            return;
        if (QtMocHelpers::indexOfMethod<void (FramelessManager::*)()>(_a, &FramelessManager::wallpaperChanged, 1))
            return;
    }
    if (_c == QMetaObject::ReadProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast<Global::SystemTheme*>(_v) = _t->systemTheme(); break;
        case 1: *reinterpret_cast<QColor*>(_v) = _t->systemAccentColor(); break;
        case 2: *reinterpret_cast<QString*>(_v) = _t->wallpaper(); break;
        case 3: *reinterpret_cast<Global::WallpaperAspectStyle*>(_v) = _t->wallpaperAspectStyle(); break;
        default: break;
        }
    }
    if (_c == QMetaObject::WriteProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 0: _t->setOverrideTheme(*reinterpret_cast<Global::SystemTheme*>(_v)); break;
        default: break;
        }
    }
}

const QMetaObject *wangwenx190::FramelessHelper::FramelessManager::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *wangwenx190::FramelessHelper::FramelessManager::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper16FramelessManagerE_t>.strings))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int wangwenx190::FramelessHelper::FramelessManager::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 5)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 5;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 5)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 5;
    }
    if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::BindableProperty
            || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 4;
    }
    return _id;
}

// SIGNAL 0
void wangwenx190::FramelessHelper::FramelessManager::systemThemeChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void wangwenx190::FramelessHelper::FramelessManager::wallpaperChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}
QT_WARNING_POP
