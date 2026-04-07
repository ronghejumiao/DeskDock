/****************************************************************************
** Meta object code from reading C++ file 'windowborderpainter.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.10.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../../../../../../third_party/framelesshelper/include/FramelessHelper/Core/windowborderpainter.h"
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'windowborderpainter.h' doesn't include <QObject>."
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
struct qt_meta_tag_ZN11wangwenx19015FramelessHelper19WindowBorderPainterE_t {};
} // unnamed namespace

template <> constexpr inline auto wangwenx190::FramelessHelper::WindowBorderPainter::qt_create_metaobjectdata<qt_meta_tag_ZN11wangwenx19015FramelessHelper19WindowBorderPainterE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "wangwenx190::FramelessHelper::WindowBorderPainter",
        "__FRAMELESSHELPER__",
        "0x02050000",
        "thicknessChanged",
        "",
        "edgesChanged",
        "activeColorChanged",
        "inactiveColorChanged",
        "nativeBorderChanged",
        "shouldRepaint",
        "paint",
        "QPainter*",
        "painter",
        "QSize",
        "size",
        "active",
        "setThickness",
        "value",
        "setEdges",
        "Global::WindowEdges",
        "setActiveColor",
        "QColor",
        "setInactiveColor",
        "thickness",
        "edges",
        "activeColor",
        "inactiveColor",
        "nativeThickness",
        "nativeEdges",
        "nativeActiveColor",
        "nativeInactiveColor"
    };

    QtMocHelpers::UintData qt_methods {
        // Signal 'thicknessChanged'
        QtMocHelpers::SignalData<void()>(3, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'edgesChanged'
        QtMocHelpers::SignalData<void()>(5, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'activeColorChanged'
        QtMocHelpers::SignalData<void()>(6, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'inactiveColorChanged'
        QtMocHelpers::SignalData<void()>(7, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'nativeBorderChanged'
        QtMocHelpers::SignalData<void()>(8, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'shouldRepaint'
        QtMocHelpers::SignalData<void()>(9, 4, QMC::AccessPublic, QMetaType::Void),
        // Slot 'paint'
        QtMocHelpers::SlotData<void(QPainter *, const QSize &, const bool)>(10, 4, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 11, 12 }, { 0x80000000 | 13, 14 }, { QMetaType::Bool, 15 },
        }}),
        // Slot 'setThickness'
        QtMocHelpers::SlotData<void(const int)>(16, 4, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 17 },
        }}),
        // Slot 'setEdges'
        QtMocHelpers::SlotData<void(const Global::WindowEdges)>(18, 4, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 19, 17 },
        }}),
        // Slot 'setActiveColor'
        QtMocHelpers::SlotData<void(const QColor &)>(20, 4, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 21, 17 },
        }}),
        // Slot 'setInactiveColor'
        QtMocHelpers::SlotData<void(const QColor &)>(22, 4, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 21, 17 },
        }}),
    };
    QtMocHelpers::UintData qt_properties {
        // property 'thickness'
        QtMocHelpers::PropertyData<int>(23, QMetaType::Int, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet | QMC::Final, 0),
        // property 'edges'
        QtMocHelpers::PropertyData<Global::WindowEdges>(24, 0x80000000 | 19, QMC::DefaultPropertyFlags | QMC::Writable | QMC::EnumOrFlag | QMC::StdCppSet | QMC::Final, 1),
        // property 'activeColor'
        QtMocHelpers::PropertyData<QColor>(25, 0x80000000 | 21, QMC::DefaultPropertyFlags | QMC::Writable | QMC::EnumOrFlag | QMC::StdCppSet | QMC::Final, 2),
        // property 'inactiveColor'
        QtMocHelpers::PropertyData<QColor>(26, 0x80000000 | 21, QMC::DefaultPropertyFlags | QMC::Writable | QMC::EnumOrFlag | QMC::StdCppSet | QMC::Final, 3),
        // property 'nativeThickness'
        QtMocHelpers::PropertyData<int>(27, QMetaType::Int, QMC::DefaultPropertyFlags | QMC::Final, 4),
        // property 'nativeEdges'
        QtMocHelpers::PropertyData<Global::WindowEdges>(28, 0x80000000 | 19, QMC::DefaultPropertyFlags | QMC::EnumOrFlag | QMC::Final, 4),
        // property 'nativeActiveColor'
        QtMocHelpers::PropertyData<QColor>(29, 0x80000000 | 21, QMC::DefaultPropertyFlags | QMC::EnumOrFlag | QMC::Final, 4),
        // property 'nativeInactiveColor'
        QtMocHelpers::PropertyData<QColor>(30, 0x80000000 | 21, QMC::DefaultPropertyFlags | QMC::EnumOrFlag | QMC::Final, 4),
    };
    QtMocHelpers::UintData qt_enums {
    };
    QtMocHelpers::UintData qt_constructors {};
    QtMocHelpers::ClassInfos qt_classinfo({
            {    1,    2 },
    });
    return QtMocHelpers::metaObjectData<WindowBorderPainter, qt_meta_tag_ZN11wangwenx19015FramelessHelper19WindowBorderPainterE_t>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums, qt_constructors, qt_classinfo);
}
Q_CONSTINIT static const QMetaObject::SuperData qt_meta_extradata_ZN11wangwenx19015FramelessHelper19WindowBorderPainterE[] = {
    QMetaObject::SuperData::link<wangwenx190::FramelessHelper::Global::staticMetaObject>(),
    nullptr
};

Q_CONSTINIT const QMetaObject wangwenx190::FramelessHelper::WindowBorderPainter::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper19WindowBorderPainterE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper19WindowBorderPainterE_t>.data,
    qt_static_metacall,
    qt_meta_extradata_ZN11wangwenx19015FramelessHelper19WindowBorderPainterE,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper19WindowBorderPainterE_t>.metaTypes,
    nullptr
} };

void wangwenx190::FramelessHelper::WindowBorderPainter::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<WindowBorderPainter *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->thicknessChanged(); break;
        case 1: _t->edgesChanged(); break;
        case 2: _t->activeColorChanged(); break;
        case 3: _t->inactiveColorChanged(); break;
        case 4: _t->nativeBorderChanged(); break;
        case 5: _t->shouldRepaint(); break;
        case 6: _t->paint((*reinterpret_cast<std::add_pointer_t<QPainter*>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QSize>>(_a[2])),(*reinterpret_cast<std::add_pointer_t<bool>>(_a[3]))); break;
        case 7: _t->setThickness((*reinterpret_cast<std::add_pointer_t<int>>(_a[1]))); break;
        case 8: _t->setEdges((*reinterpret_cast<std::add_pointer_t<Global::WindowEdges>>(_a[1]))); break;
        case 9: _t->setActiveColor((*reinterpret_cast<std::add_pointer_t<QColor>>(_a[1]))); break;
        case 10: _t->setInactiveColor((*reinterpret_cast<std::add_pointer_t<QColor>>(_a[1]))); break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (WindowBorderPainter::*)()>(_a, &WindowBorderPainter::thicknessChanged, 0))
            return;
        if (QtMocHelpers::indexOfMethod<void (WindowBorderPainter::*)()>(_a, &WindowBorderPainter::edgesChanged, 1))
            return;
        if (QtMocHelpers::indexOfMethod<void (WindowBorderPainter::*)()>(_a, &WindowBorderPainter::activeColorChanged, 2))
            return;
        if (QtMocHelpers::indexOfMethod<void (WindowBorderPainter::*)()>(_a, &WindowBorderPainter::inactiveColorChanged, 3))
            return;
        if (QtMocHelpers::indexOfMethod<void (WindowBorderPainter::*)()>(_a, &WindowBorderPainter::nativeBorderChanged, 4))
            return;
        if (QtMocHelpers::indexOfMethod<void (WindowBorderPainter::*)()>(_a, &WindowBorderPainter::shouldRepaint, 5))
            return;
    }
    if (_c == QMetaObject::ReadProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast<int*>(_v) = _t->thickness(); break;
        case 1: *reinterpret_cast<Global::WindowEdges*>(_v) = _t->edges(); break;
        case 2: *reinterpret_cast<QColor*>(_v) = _t->activeColor(); break;
        case 3: *reinterpret_cast<QColor*>(_v) = _t->inactiveColor(); break;
        case 4: *reinterpret_cast<int*>(_v) = _t->nativeThickness(); break;
        case 5: *reinterpret_cast<Global::WindowEdges*>(_v) = _t->nativeEdges(); break;
        case 6: *reinterpret_cast<QColor*>(_v) = _t->nativeActiveColor(); break;
        case 7: *reinterpret_cast<QColor*>(_v) = _t->nativeInactiveColor(); break;
        default: break;
        }
    }
    if (_c == QMetaObject::WriteProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 0: _t->setThickness(*reinterpret_cast<int*>(_v)); break;
        case 1: _t->setEdges(*reinterpret_cast<Global::WindowEdges*>(_v)); break;
        case 2: _t->setActiveColor(*reinterpret_cast<QColor*>(_v)); break;
        case 3: _t->setInactiveColor(*reinterpret_cast<QColor*>(_v)); break;
        default: break;
        }
    }
}

const QMetaObject *wangwenx190::FramelessHelper::WindowBorderPainter::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *wangwenx190::FramelessHelper::WindowBorderPainter::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper19WindowBorderPainterE_t>.strings))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int wangwenx190::FramelessHelper::WindowBorderPainter::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 11)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 11;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 11)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 11;
    }
    if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::BindableProperty
            || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 8;
    }
    return _id;
}

// SIGNAL 0
void wangwenx190::FramelessHelper::WindowBorderPainter::thicknessChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void wangwenx190::FramelessHelper::WindowBorderPainter::edgesChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void wangwenx190::FramelessHelper::WindowBorderPainter::activeColorChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void wangwenx190::FramelessHelper::WindowBorderPainter::inactiveColorChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 3, nullptr);
}

// SIGNAL 4
void wangwenx190::FramelessHelper::WindowBorderPainter::nativeBorderChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 4, nullptr);
}

// SIGNAL 5
void wangwenx190::FramelessHelper::WindowBorderPainter::shouldRepaint()
{
    QMetaObject::activate(this, &staticMetaObject, 5, nullptr);
}
QT_WARNING_POP
