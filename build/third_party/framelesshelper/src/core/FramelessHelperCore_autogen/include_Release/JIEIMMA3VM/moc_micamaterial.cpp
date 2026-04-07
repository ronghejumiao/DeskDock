/****************************************************************************
** Meta object code from reading C++ file 'micamaterial.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.10.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../../../../../../third_party/framelesshelper/include/FramelessHelper/Core/micamaterial.h"
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'micamaterial.h' doesn't include <QObject>."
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
struct qt_meta_tag_ZN11wangwenx19015FramelessHelper12MicaMaterialE_t {};
} // unnamed namespace

template <> constexpr inline auto wangwenx190::FramelessHelper::MicaMaterial::qt_create_metaobjectdata<qt_meta_tag_ZN11wangwenx19015FramelessHelper12MicaMaterialE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "wangwenx190::FramelessHelper::MicaMaterial",
        "__FRAMELESSHELPER__",
        "0x02050000",
        "tintColorChanged",
        "",
        "tintOpacityChanged",
        "fallbackColorChanged",
        "noiseOpacityChanged",
        "fallbackEnabledChanged",
        "shouldRedraw",
        "paint",
        "QPainter*",
        "painter",
        "QRect",
        "rect",
        "active",
        "QSize",
        "size",
        "QPoint",
        "pos",
        "tintColor",
        "QColor",
        "tintOpacity",
        "fallbackColor",
        "noiseOpacity",
        "fallbackEnabled"
    };

    QtMocHelpers::UintData qt_methods {
        // Signal 'tintColorChanged'
        QtMocHelpers::SignalData<void()>(3, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'tintOpacityChanged'
        QtMocHelpers::SignalData<void()>(5, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'fallbackColorChanged'
        QtMocHelpers::SignalData<void()>(6, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'noiseOpacityChanged'
        QtMocHelpers::SignalData<void()>(7, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'fallbackEnabledChanged'
        QtMocHelpers::SignalData<void()>(8, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'shouldRedraw'
        QtMocHelpers::SignalData<void()>(9, 4, QMC::AccessPublic, QMetaType::Void),
        // Slot 'paint'
        QtMocHelpers::SlotData<void(QPainter *, const QRect &, const bool)>(10, 4, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 11, 12 }, { 0x80000000 | 13, 14 }, { QMetaType::Bool, 15 },
        }}),
        // Slot 'paint'
        QtMocHelpers::SlotData<void(QPainter *, const QRect &)>(10, 4, QMC::AccessPublic | QMC::MethodCloned, QMetaType::Void, {{
            { 0x80000000 | 11, 12 }, { 0x80000000 | 13, 14 },
        }}),
        // Slot 'paint'
        QtMocHelpers::SlotData<void(QPainter *, const QSize &, const QPoint &, const bool)>(10, 4, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 11, 12 }, { 0x80000000 | 16, 17 }, { 0x80000000 | 18, 19 }, { QMetaType::Bool, 15 },
        }}),
        // Slot 'paint'
        QtMocHelpers::SlotData<void(QPainter *, const QSize &, const QPoint &)>(10, 4, QMC::AccessPublic | QMC::MethodCloned, QMetaType::Void, {{
            { 0x80000000 | 11, 12 }, { 0x80000000 | 16, 17 }, { 0x80000000 | 18, 19 },
        }}),
    };
    QtMocHelpers::UintData qt_properties {
        // property 'tintColor'
        QtMocHelpers::PropertyData<QColor>(20, 0x80000000 | 21, QMC::DefaultPropertyFlags | QMC::Writable | QMC::EnumOrFlag | QMC::StdCppSet | QMC::Final, 0),
        // property 'tintOpacity'
        QtMocHelpers::PropertyData<qreal>(22, QMetaType::QReal, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet | QMC::Final, 1),
        // property 'fallbackColor'
        QtMocHelpers::PropertyData<QColor>(23, 0x80000000 | 21, QMC::DefaultPropertyFlags | QMC::Writable | QMC::EnumOrFlag | QMC::StdCppSet | QMC::Final, 2),
        // property 'noiseOpacity'
        QtMocHelpers::PropertyData<qreal>(24, QMetaType::QReal, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet | QMC::Final, 3),
        // property 'fallbackEnabled'
        QtMocHelpers::PropertyData<bool>(25, QMetaType::Bool, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet | QMC::Final, 4),
    };
    QtMocHelpers::UintData qt_enums {
    };
    QtMocHelpers::UintData qt_constructors {};
    QtMocHelpers::ClassInfos qt_classinfo({
            {    1,    2 },
    });
    return QtMocHelpers::metaObjectData<MicaMaterial, qt_meta_tag_ZN11wangwenx19015FramelessHelper12MicaMaterialE_t>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums, qt_constructors, qt_classinfo);
}
Q_CONSTINIT const QMetaObject wangwenx190::FramelessHelper::MicaMaterial::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper12MicaMaterialE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper12MicaMaterialE_t>.data,
    qt_static_metacall,
    nullptr,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper12MicaMaterialE_t>.metaTypes,
    nullptr
} };

void wangwenx190::FramelessHelper::MicaMaterial::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<MicaMaterial *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->tintColorChanged(); break;
        case 1: _t->tintOpacityChanged(); break;
        case 2: _t->fallbackColorChanged(); break;
        case 3: _t->noiseOpacityChanged(); break;
        case 4: _t->fallbackEnabledChanged(); break;
        case 5: _t->shouldRedraw(); break;
        case 6: _t->paint((*reinterpret_cast<std::add_pointer_t<QPainter*>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QRect>>(_a[2])),(*reinterpret_cast<std::add_pointer_t<bool>>(_a[3]))); break;
        case 7: _t->paint((*reinterpret_cast<std::add_pointer_t<QPainter*>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QRect>>(_a[2]))); break;
        case 8: _t->paint((*reinterpret_cast<std::add_pointer_t<QPainter*>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QSize>>(_a[2])),(*reinterpret_cast<std::add_pointer_t<QPoint>>(_a[3])),(*reinterpret_cast<std::add_pointer_t<bool>>(_a[4]))); break;
        case 9: _t->paint((*reinterpret_cast<std::add_pointer_t<QPainter*>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QSize>>(_a[2])),(*reinterpret_cast<std::add_pointer_t<QPoint>>(_a[3]))); break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (MicaMaterial::*)()>(_a, &MicaMaterial::tintColorChanged, 0))
            return;
        if (QtMocHelpers::indexOfMethod<void (MicaMaterial::*)()>(_a, &MicaMaterial::tintOpacityChanged, 1))
            return;
        if (QtMocHelpers::indexOfMethod<void (MicaMaterial::*)()>(_a, &MicaMaterial::fallbackColorChanged, 2))
            return;
        if (QtMocHelpers::indexOfMethod<void (MicaMaterial::*)()>(_a, &MicaMaterial::noiseOpacityChanged, 3))
            return;
        if (QtMocHelpers::indexOfMethod<void (MicaMaterial::*)()>(_a, &MicaMaterial::fallbackEnabledChanged, 4))
            return;
        if (QtMocHelpers::indexOfMethod<void (MicaMaterial::*)()>(_a, &MicaMaterial::shouldRedraw, 5))
            return;
    }
    if (_c == QMetaObject::ReadProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast<QColor*>(_v) = _t->tintColor(); break;
        case 1: *reinterpret_cast<qreal*>(_v) = _t->tintOpacity(); break;
        case 2: *reinterpret_cast<QColor*>(_v) = _t->fallbackColor(); break;
        case 3: *reinterpret_cast<qreal*>(_v) = _t->noiseOpacity(); break;
        case 4: *reinterpret_cast<bool*>(_v) = _t->isFallbackEnabled(); break;
        default: break;
        }
    }
    if (_c == QMetaObject::WriteProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 0: _t->setTintColor(*reinterpret_cast<QColor*>(_v)); break;
        case 1: _t->setTintOpacity(*reinterpret_cast<qreal*>(_v)); break;
        case 2: _t->setFallbackColor(*reinterpret_cast<QColor*>(_v)); break;
        case 3: _t->setNoiseOpacity(*reinterpret_cast<qreal*>(_v)); break;
        case 4: _t->setFallbackEnabled(*reinterpret_cast<bool*>(_v)); break;
        default: break;
        }
    }
}

const QMetaObject *wangwenx190::FramelessHelper::MicaMaterial::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *wangwenx190::FramelessHelper::MicaMaterial::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper12MicaMaterialE_t>.strings))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int wangwenx190::FramelessHelper::MicaMaterial::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 10)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 10;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 10)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 10;
    }
    if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::BindableProperty
            || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 5;
    }
    return _id;
}

// SIGNAL 0
void wangwenx190::FramelessHelper::MicaMaterial::tintColorChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void wangwenx190::FramelessHelper::MicaMaterial::tintOpacityChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void wangwenx190::FramelessHelper::MicaMaterial::fallbackColorChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void wangwenx190::FramelessHelper::MicaMaterial::noiseOpacityChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 3, nullptr);
}

// SIGNAL 4
void wangwenx190::FramelessHelper::MicaMaterial::fallbackEnabledChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 4, nullptr);
}

// SIGNAL 5
void wangwenx190::FramelessHelper::MicaMaterial::shouldRedraw()
{
    QMetaObject::activate(this, &staticMetaObject, 5, nullptr);
}
QT_WARNING_POP
