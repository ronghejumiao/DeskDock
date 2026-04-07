/****************************************************************************
** Meta object code from reading C++ file 'framelesswidgetshelper.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.10.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../../../../../../third_party/framelesshelper/include/FramelessHelper/Widgets/framelesswidgetshelper.h"
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'framelesswidgetshelper.h' doesn't include <QObject>."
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
struct qt_meta_tag_ZN11wangwenx19015FramelessHelper22FramelessWidgetsHelperE_t {};
} // unnamed namespace

template <> constexpr inline auto wangwenx190::FramelessHelper::FramelessWidgetsHelper::qt_create_metaobjectdata<qt_meta_tag_ZN11wangwenx19015FramelessHelper22FramelessWidgetsHelperE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "wangwenx190::FramelessHelper::FramelessWidgetsHelper",
        "__FRAMELESSHELPER__",
        "0x02050000",
        "extendsContentIntoTitleBarChanged",
        "",
        "titleBarWidgetChanged",
        "windowFixedSizeChanged",
        "blurBehindWindowEnabledChanged",
        "windowChanged",
        "ready",
        "extendsContentIntoTitleBar",
        "value",
        "setTitleBarWidget",
        "QWidget*",
        "widget",
        "setSystemButton",
        "Global::SystemButtonType",
        "buttonType",
        "setHitTestVisible",
        "visible",
        "QRect",
        "rect",
        "object",
        "showSystemMenu",
        "QPoint",
        "pos",
        "windowStartSystemMove2",
        "windowStartSystemResize2",
        "Qt::Edges",
        "edges",
        "moveWindowToDesktopCenter",
        "bringWindowToFront",
        "setWindowFixedSize",
        "setBlurBehindWindowEnabled",
        "titleBarWidget",
        "windowFixedSize",
        "blurBehindWindowEnabled",
        "window"
    };

    QtMocHelpers::UintData qt_methods {
        // Signal 'extendsContentIntoTitleBarChanged'
        QtMocHelpers::SignalData<void()>(3, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'titleBarWidgetChanged'
        QtMocHelpers::SignalData<void()>(5, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'windowFixedSizeChanged'
        QtMocHelpers::SignalData<void()>(6, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'blurBehindWindowEnabledChanged'
        QtMocHelpers::SignalData<void()>(7, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'windowChanged'
        QtMocHelpers::SignalData<void()>(8, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'ready'
        QtMocHelpers::SignalData<void()>(9, 4, QMC::AccessPublic, QMetaType::Void),
        // Slot 'extendsContentIntoTitleBar'
        QtMocHelpers::SlotData<void(const bool)>(10, 4, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Bool, 11 },
        }}),
        // Slot 'extendsContentIntoTitleBar'
        QtMocHelpers::SlotData<void()>(10, 4, QMC::AccessPublic | QMC::MethodCloned, QMetaType::Void),
        // Slot 'setTitleBarWidget'
        QtMocHelpers::SlotData<void(QWidget *)>(12, 4, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 13, 14 },
        }}),
        // Slot 'setSystemButton'
        QtMocHelpers::SlotData<void(QWidget *, const Global::SystemButtonType)>(15, 4, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 13, 14 }, { 0x80000000 | 16, 17 },
        }}),
        // Slot 'setHitTestVisible'
        QtMocHelpers::SlotData<void(QWidget *, const bool)>(18, 4, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 13, 14 }, { QMetaType::Bool, 19 },
        }}),
        // Slot 'setHitTestVisible'
        QtMocHelpers::SlotData<void(QWidget *)>(18, 4, QMC::AccessPublic | QMC::MethodCloned, QMetaType::Void, {{
            { 0x80000000 | 13, 14 },
        }}),
        // Slot 'setHitTestVisible'
        QtMocHelpers::SlotData<void(const QRect &, const bool)>(18, 4, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 20, 21 }, { QMetaType::Bool, 19 },
        }}),
        // Slot 'setHitTestVisible'
        QtMocHelpers::SlotData<void(const QRect &)>(18, 4, QMC::AccessPublic | QMC::MethodCloned, QMetaType::Void, {{
            { 0x80000000 | 20, 21 },
        }}),
        // Slot 'setHitTestVisible'
        QtMocHelpers::SlotData<void(QObject *, const bool)>(18, 4, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QObjectStar, 22 }, { QMetaType::Bool, 19 },
        }}),
        // Slot 'setHitTestVisible'
        QtMocHelpers::SlotData<void(QObject *)>(18, 4, QMC::AccessPublic | QMC::MethodCloned, QMetaType::Void, {{
            { QMetaType::QObjectStar, 22 },
        }}),
        // Slot 'showSystemMenu'
        QtMocHelpers::SlotData<void(const QPoint &)>(23, 4, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 24, 25 },
        }}),
        // Slot 'windowStartSystemMove2'
        QtMocHelpers::SlotData<void(const QPoint &)>(26, 4, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 24, 25 },
        }}),
        // Slot 'windowStartSystemResize2'
        QtMocHelpers::SlotData<void(const Qt::Edges, const QPoint &)>(27, 4, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 28, 29 }, { 0x80000000 | 24, 25 },
        }}),
        // Slot 'moveWindowToDesktopCenter'
        QtMocHelpers::SlotData<void()>(30, 4, QMC::AccessPublic, QMetaType::Void),
        // Slot 'bringWindowToFront'
        QtMocHelpers::SlotData<void()>(31, 4, QMC::AccessPublic, QMetaType::Void),
        // Slot 'setWindowFixedSize'
        QtMocHelpers::SlotData<void(const bool)>(32, 4, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Bool, 11 },
        }}),
        // Slot 'setBlurBehindWindowEnabled'
        QtMocHelpers::SlotData<void(const bool)>(33, 4, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Bool, 11 },
        }}),
    };
    QtMocHelpers::UintData qt_properties {
        // property 'titleBarWidget'
        QtMocHelpers::PropertyData<QWidget*>(34, 0x80000000 | 13, QMC::DefaultPropertyFlags | QMC::Writable | QMC::EnumOrFlag | QMC::StdCppSet | QMC::Final, 1),
        // property 'windowFixedSize'
        QtMocHelpers::PropertyData<bool>(35, QMetaType::Bool, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet | QMC::Final, 2),
        // property 'blurBehindWindowEnabled'
        QtMocHelpers::PropertyData<bool>(36, QMetaType::Bool, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet | QMC::Final, 3),
        // property 'window'
        QtMocHelpers::PropertyData<QWidget*>(37, 0x80000000 | 13, QMC::DefaultPropertyFlags | QMC::EnumOrFlag | QMC::Final, 4),
        // property 'extendsContentIntoTitleBar'
        QtMocHelpers::PropertyData<bool>(10, QMetaType::Bool, QMC::DefaultPropertyFlags | QMC::Writable | QMC::Final, 0),
    };
    QtMocHelpers::UintData qt_enums {
    };
    QtMocHelpers::UintData qt_constructors {};
    QtMocHelpers::ClassInfos qt_classinfo({
            {    1,    2 },
    });
    return QtMocHelpers::metaObjectData<FramelessWidgetsHelper, qt_meta_tag_ZN11wangwenx19015FramelessHelper22FramelessWidgetsHelperE_t>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums, qt_constructors, qt_classinfo);
}
Q_CONSTINIT const QMetaObject wangwenx190::FramelessHelper::FramelessWidgetsHelper::staticMetaObject = { {
    QMetaObject::SuperData::link<QObject::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper22FramelessWidgetsHelperE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper22FramelessWidgetsHelperE_t>.data,
    qt_static_metacall,
    nullptr,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper22FramelessWidgetsHelperE_t>.metaTypes,
    nullptr
} };

void wangwenx190::FramelessHelper::FramelessWidgetsHelper::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<FramelessWidgetsHelper *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->extendsContentIntoTitleBarChanged(); break;
        case 1: _t->titleBarWidgetChanged(); break;
        case 2: _t->windowFixedSizeChanged(); break;
        case 3: _t->blurBehindWindowEnabledChanged(); break;
        case 4: _t->windowChanged(); break;
        case 5: _t->ready(); break;
        case 6: _t->extendsContentIntoTitleBar((*reinterpret_cast<std::add_pointer_t<bool>>(_a[1]))); break;
        case 7: _t->extendsContentIntoTitleBar(); break;
        case 8: _t->setTitleBarWidget((*reinterpret_cast<std::add_pointer_t<QWidget*>>(_a[1]))); break;
        case 9: _t->setSystemButton((*reinterpret_cast<std::add_pointer_t<QWidget*>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<Global::SystemButtonType>>(_a[2]))); break;
        case 10: _t->setHitTestVisible((*reinterpret_cast<std::add_pointer_t<QWidget*>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<bool>>(_a[2]))); break;
        case 11: _t->setHitTestVisible((*reinterpret_cast<std::add_pointer_t<QWidget*>>(_a[1]))); break;
        case 12: _t->setHitTestVisible((*reinterpret_cast<std::add_pointer_t<QRect>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<bool>>(_a[2]))); break;
        case 13: _t->setHitTestVisible((*reinterpret_cast<std::add_pointer_t<QRect>>(_a[1]))); break;
        case 14: _t->setHitTestVisible((*reinterpret_cast<std::add_pointer_t<QObject*>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<bool>>(_a[2]))); break;
        case 15: _t->setHitTestVisible((*reinterpret_cast<std::add_pointer_t<QObject*>>(_a[1]))); break;
        case 16: _t->showSystemMenu((*reinterpret_cast<std::add_pointer_t<QPoint>>(_a[1]))); break;
        case 17: _t->windowStartSystemMove2((*reinterpret_cast<std::add_pointer_t<QPoint>>(_a[1]))); break;
        case 18: _t->windowStartSystemResize2((*reinterpret_cast<std::add_pointer_t<Qt::Edges>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QPoint>>(_a[2]))); break;
        case 19: _t->moveWindowToDesktopCenter(); break;
        case 20: _t->bringWindowToFront(); break;
        case 21: _t->setWindowFixedSize((*reinterpret_cast<std::add_pointer_t<bool>>(_a[1]))); break;
        case 22: _t->setBlurBehindWindowEnabled((*reinterpret_cast<std::add_pointer_t<bool>>(_a[1]))); break;
        default: ;
        }
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        switch (_id) {
        default: *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType(); break;
        case 8:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType(); break;
            case 0:
                *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType::fromType< QWidget* >(); break;
            }
            break;
        case 9:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType(); break;
            case 0:
                *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType::fromType< QWidget* >(); break;
            }
            break;
        case 10:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType(); break;
            case 0:
                *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType::fromType< QWidget* >(); break;
            }
            break;
        case 11:
            switch (*reinterpret_cast<int*>(_a[1])) {
            default: *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType(); break;
            case 0:
                *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType::fromType< QWidget* >(); break;
            }
            break;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (FramelessWidgetsHelper::*)()>(_a, &FramelessWidgetsHelper::extendsContentIntoTitleBarChanged, 0))
            return;
        if (QtMocHelpers::indexOfMethod<void (FramelessWidgetsHelper::*)()>(_a, &FramelessWidgetsHelper::titleBarWidgetChanged, 1))
            return;
        if (QtMocHelpers::indexOfMethod<void (FramelessWidgetsHelper::*)()>(_a, &FramelessWidgetsHelper::windowFixedSizeChanged, 2))
            return;
        if (QtMocHelpers::indexOfMethod<void (FramelessWidgetsHelper::*)()>(_a, &FramelessWidgetsHelper::blurBehindWindowEnabledChanged, 3))
            return;
        if (QtMocHelpers::indexOfMethod<void (FramelessWidgetsHelper::*)()>(_a, &FramelessWidgetsHelper::windowChanged, 4))
            return;
        if (QtMocHelpers::indexOfMethod<void (FramelessWidgetsHelper::*)()>(_a, &FramelessWidgetsHelper::ready, 5))
            return;
    }
    if (_c == QMetaObject::RegisterPropertyMetaType) {
        switch (_id) {
        default: *reinterpret_cast<int*>(_a[0]) = -1; break;
        case 3:
        case 0:
            *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< QWidget* >(); break;
        }
    }
    if (_c == QMetaObject::ReadProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast<QWidget**>(_v) = _t->titleBarWidget(); break;
        case 1: *reinterpret_cast<bool*>(_v) = _t->isWindowFixedSize(); break;
        case 2: *reinterpret_cast<bool*>(_v) = _t->isBlurBehindWindowEnabled(); break;
        case 3: *reinterpret_cast<QWidget**>(_v) = _t->window(); break;
        case 4: *reinterpret_cast<bool*>(_v) = _t->isContentExtendedIntoTitleBar(); break;
        default: break;
        }
    }
    if (_c == QMetaObject::WriteProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 0: _t->setTitleBarWidget(*reinterpret_cast<QWidget**>(_v)); break;
        case 1: _t->setWindowFixedSize(*reinterpret_cast<bool*>(_v)); break;
        case 2: _t->setBlurBehindWindowEnabled(*reinterpret_cast<bool*>(_v)); break;
        case 4: _t->extendsContentIntoTitleBar(*reinterpret_cast<bool*>(_v)); break;
        default: break;
        }
    }
}

const QMetaObject *wangwenx190::FramelessHelper::FramelessWidgetsHelper::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *wangwenx190::FramelessHelper::FramelessWidgetsHelper::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper22FramelessWidgetsHelperE_t>.strings))
        return static_cast<void*>(this);
    return QObject::qt_metacast(_clname);
}

int wangwenx190::FramelessHelper::FramelessWidgetsHelper::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QObject::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 23)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 23;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 23)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 23;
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
void wangwenx190::FramelessHelper::FramelessWidgetsHelper::extendsContentIntoTitleBarChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void wangwenx190::FramelessHelper::FramelessWidgetsHelper::titleBarWidgetChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void wangwenx190::FramelessHelper::FramelessWidgetsHelper::windowFixedSizeChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void wangwenx190::FramelessHelper::FramelessWidgetsHelper::blurBehindWindowEnabledChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 3, nullptr);
}

// SIGNAL 4
void wangwenx190::FramelessHelper::FramelessWidgetsHelper::windowChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 4, nullptr);
}

// SIGNAL 5
void wangwenx190::FramelessHelper::FramelessWidgetsHelper::ready()
{
    QMetaObject::activate(this, &staticMetaObject, 5, nullptr);
}
QT_WARNING_POP
