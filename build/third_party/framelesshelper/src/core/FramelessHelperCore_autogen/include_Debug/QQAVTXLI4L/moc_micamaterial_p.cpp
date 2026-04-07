/****************************************************************************
** Meta object code from reading C++ file 'micamaterial_p.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.10.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../../../../../../third_party/framelesshelper/include/FramelessHelper/Core/private/micamaterial_p.h"
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'micamaterial_p.h' doesn't include <QObject>."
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
struct qt_meta_tag_ZN11wangwenx19015FramelessHelper19MicaMaterialPrivateE_t {};
} // unnamed namespace

template <> constexpr inline auto wangwenx190::FramelessHelper::MicaMaterialPrivate::qt_create_metaobjectdata<qt_meta_tag_ZN11wangwenx19015FramelessHelper19MicaMaterialPrivateE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "wangwenx190::FramelessHelper::MicaMaterialPrivate",
        "__FRAMELESSHELPER__",
        "0x02050000",
        "maybeGenerateBlurredWallpaper",
        "",
        "force",
        "updateMaterialBrush",
        "forceRebuildWallpaper"
    };

    QtMocHelpers::UintData qt_methods {
        // Slot 'maybeGenerateBlurredWallpaper'
        QtMocHelpers::SlotData<void(const bool)>(3, 4, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Bool, 5 },
        }}),
        // Slot 'maybeGenerateBlurredWallpaper'
        QtMocHelpers::SlotData<void()>(3, 4, QMC::AccessPublic | QMC::MethodCloned, QMetaType::Void),
        // Slot 'updateMaterialBrush'
        QtMocHelpers::SlotData<void()>(6, 4, QMC::AccessPublic, QMetaType::Void),
        // Slot 'forceRebuildWallpaper'
        QtMocHelpers::SlotData<void()>(7, 4, QMC::AccessPublic, QMetaType::Void),
    };
    QtMocHelpers::UintData qt_properties {
    };
    QtMocHelpers::UintData qt_enums {
    };
    QtMocHelpers::UintData qt_constructors {};
    QtMocHelpers::ClassInfos qt_classinfo({
            {    1,    2 },
    });
    return QtMocHelpers::metaObjectData<MicaMaterialPrivate, qt_meta_tag_ZN11wangwenx19015FramelessHelper19MicaMaterialPrivateE_t>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums, qt_constructors, qt_classinfo);
}
Q_CONSTINIT const QMetaObject wangwenx190::FramelessHelper::MicaMaterialPrivate::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper19MicaMaterialPrivateE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper19MicaMaterialPrivateE_t>.data,
    qt_static_metacall,
    nullptr,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper19MicaMaterialPrivateE_t>.metaTypes,
    nullptr
} };

void wangwenx190::FramelessHelper::MicaMaterialPrivate::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<MicaMaterialPrivate *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->maybeGenerateBlurredWallpaper((*reinterpret_cast<std::add_pointer_t<bool>>(_a[1]))); break;
        case 1: _t->maybeGenerateBlurredWallpaper(); break;
        case 2: _t->updateMaterialBrush(); break;
        case 3: _t->forceRebuildWallpaper(); break;
        default: ;
        }
    }
}

const QMetaObject *wangwenx190::FramelessHelper::MicaMaterialPrivate::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *wangwenx190::FramelessHelper::MicaMaterialPrivate::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper19MicaMaterialPrivateE_t>.strings))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int wangwenx190::FramelessHelper::MicaMaterialPrivate::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 4)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 4;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 4)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 4;
    }
    return _id;
}
namespace {
struct qt_meta_tag_ZN11wangwenx19015FramelessHelper15WallpaperThreadE_t {};
} // unnamed namespace

template <> constexpr inline auto wangwenx190::FramelessHelper::WallpaperThread::qt_create_metaobjectdata<qt_meta_tag_ZN11wangwenx19015FramelessHelper15WallpaperThreadE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "wangwenx190::FramelessHelper::WallpaperThread",
        "__FRAMELESSHELPER__",
        "0x02050000",
        "imageUpdated",
        ""
    };

    QtMocHelpers::UintData qt_methods {
        // Signal 'imageUpdated'
        QtMocHelpers::SignalData<void()>(3, 4, QMC::AccessPublic, QMetaType::Void),
    };
    QtMocHelpers::UintData qt_properties {
    };
    QtMocHelpers::UintData qt_enums {
    };
    QtMocHelpers::UintData qt_constructors {};
    QtMocHelpers::ClassInfos qt_classinfo({
            {    1,    2 },
    });
    return QtMocHelpers::metaObjectData<WallpaperThread, qt_meta_tag_ZN11wangwenx19015FramelessHelper15WallpaperThreadE_t>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums, qt_constructors, qt_classinfo);
}
Q_CONSTINIT const QMetaObject wangwenx190::FramelessHelper::WallpaperThread::staticMetaObject = { {
    QMetaObject::SuperData::link<FramelessHelperThreadClass::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper15WallpaperThreadE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper15WallpaperThreadE_t>.data,
    qt_static_metacall,
    nullptr,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper15WallpaperThreadE_t>.metaTypes,
    nullptr
} };

void wangwenx190::FramelessHelper::WallpaperThread::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<WallpaperThread *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->imageUpdated(); break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (WallpaperThread::*)()>(_a, &WallpaperThread::imageUpdated, 0))
            return;
    }
}

const QMetaObject *wangwenx190::FramelessHelper::WallpaperThread::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *wangwenx190::FramelessHelper::WallpaperThread::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper15WallpaperThreadE_t>.strings))
        return static_cast<void*>(this);
    return FramelessHelperThreadClass::qt_metacast(_clname);
}

int wangwenx190::FramelessHelper::WallpaperThread::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = FramelessHelperThreadClass::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 1)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 1;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 1)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 1;
    }
    return _id;
}

// SIGNAL 0
void wangwenx190::FramelessHelper::WallpaperThread::imageUpdated()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}
QT_WARNING_POP
