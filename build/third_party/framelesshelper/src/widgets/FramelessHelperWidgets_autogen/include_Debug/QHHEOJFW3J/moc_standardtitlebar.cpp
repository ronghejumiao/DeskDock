/****************************************************************************
** Meta object code from reading C++ file 'standardtitlebar.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.10.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../../../../../../third_party/framelesshelper/include/FramelessHelper/Widgets/standardtitlebar.h"
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'standardtitlebar.h' doesn't include <QObject>."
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
struct qt_meta_tag_ZN11wangwenx19015FramelessHelper16StandardTitleBarE_t {};
} // unnamed namespace

template <> constexpr inline auto wangwenx190::FramelessHelper::StandardTitleBar::qt_create_metaobjectdata<qt_meta_tag_ZN11wangwenx19015FramelessHelper16StandardTitleBarE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "wangwenx190::FramelessHelper::StandardTitleBar",
        "__FRAMELESSHELPER__",
        "0x02050000",
        "extendedChanged",
        "",
        "titleLabelAlignmentChanged",
        "hideWhenCloseChanged",
        "titleLabelVisibleChanged",
        "windowIconSizeChanged",
        "windowIconVisibleChanged",
        "titleFontChanged",
        "titleLabelAlignment",
        "Qt::Alignment",
        "minimizeButton",
        "StandardSystemButton*",
        "maximizeButton",
        "closeButton",
        "extended",
        "hideWhenClose",
        "chromePalette",
        "ChromePalette*",
        "titleLabelVisible",
        "windowIconSize",
        "QSize",
        "windowIconVisible",
        "titleFont",
        "QFont"
    };

    QtMocHelpers::UintData qt_methods {
        // Signal 'extendedChanged'
        QtMocHelpers::SignalData<void()>(3, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'titleLabelAlignmentChanged'
        QtMocHelpers::SignalData<void()>(5, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'hideWhenCloseChanged'
        QtMocHelpers::SignalData<void()>(6, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'titleLabelVisibleChanged'
        QtMocHelpers::SignalData<void()>(7, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'windowIconSizeChanged'
        QtMocHelpers::SignalData<void()>(8, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'windowIconVisibleChanged'
        QtMocHelpers::SignalData<void()>(9, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'titleFontChanged'
        QtMocHelpers::SignalData<void()>(10, 4, QMC::AccessPublic, QMetaType::Void),
    };
    QtMocHelpers::UintData qt_properties {
        // property 'titleLabelAlignment'
        QtMocHelpers::PropertyData<Qt::Alignment>(11, 0x80000000 | 12, QMC::DefaultPropertyFlags | QMC::Writable | QMC::EnumOrFlag | QMC::StdCppSet | QMC::Final, 1),
        // property 'minimizeButton'
        QtMocHelpers::PropertyData<StandardSystemButton*>(13, 0x80000000 | 14, QMC::DefaultPropertyFlags | QMC::EnumOrFlag | QMC::Constant | QMC::Final),
        // property 'maximizeButton'
        QtMocHelpers::PropertyData<StandardSystemButton*>(15, 0x80000000 | 14, QMC::DefaultPropertyFlags | QMC::EnumOrFlag | QMC::Constant | QMC::Final),
        // property 'closeButton'
        QtMocHelpers::PropertyData<StandardSystemButton*>(16, 0x80000000 | 14, QMC::DefaultPropertyFlags | QMC::EnumOrFlag | QMC::Constant | QMC::Final),
        // property 'extended'
        QtMocHelpers::PropertyData<bool>(17, QMetaType::Bool, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet | QMC::Final, 0),
        // property 'hideWhenClose'
        QtMocHelpers::PropertyData<bool>(18, QMetaType::Bool, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet | QMC::Final, 2),
        // property 'chromePalette'
        QtMocHelpers::PropertyData<ChromePalette*>(19, 0x80000000 | 20, QMC::DefaultPropertyFlags | QMC::EnumOrFlag | QMC::Constant | QMC::Final),
        // property 'titleLabelVisible'
        QtMocHelpers::PropertyData<bool>(21, QMetaType::Bool, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet | QMC::Final, 3),
        // property 'windowIconSize'
        QtMocHelpers::PropertyData<QSize>(22, 0x80000000 | 23, QMC::DefaultPropertyFlags | QMC::Writable | QMC::EnumOrFlag | QMC::StdCppSet | QMC::Final, 4),
        // property 'windowIconVisible'
        QtMocHelpers::PropertyData<bool>(24, QMetaType::Bool, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet | QMC::Final, 5),
        // property 'titleFont'
        QtMocHelpers::PropertyData<QFont>(25, 0x80000000 | 26, QMC::DefaultPropertyFlags | QMC::Writable | QMC::EnumOrFlag | QMC::StdCppSet | QMC::Final, 6),
    };
    QtMocHelpers::UintData qt_enums {
    };
    QtMocHelpers::UintData qt_constructors {};
    QtMocHelpers::ClassInfos qt_classinfo({
            {    1,    2 },
    });
    return QtMocHelpers::metaObjectData<StandardTitleBar, qt_meta_tag_ZN11wangwenx19015FramelessHelper16StandardTitleBarE_t>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums, qt_constructors, qt_classinfo);
}
Q_CONSTINIT const QMetaObject wangwenx190::FramelessHelper::StandardTitleBar::staticMetaObject = { {
    QMetaObject::SuperData::link<QWidget::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper16StandardTitleBarE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper16StandardTitleBarE_t>.data,
    qt_static_metacall,
    nullptr,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper16StandardTitleBarE_t>.metaTypes,
    nullptr
} };

void wangwenx190::FramelessHelper::StandardTitleBar::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<StandardTitleBar *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->extendedChanged(); break;
        case 1: _t->titleLabelAlignmentChanged(); break;
        case 2: _t->hideWhenCloseChanged(); break;
        case 3: _t->titleLabelVisibleChanged(); break;
        case 4: _t->windowIconSizeChanged(); break;
        case 5: _t->windowIconVisibleChanged(); break;
        case 6: _t->titleFontChanged(); break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (StandardTitleBar::*)()>(_a, &StandardTitleBar::extendedChanged, 0))
            return;
        if (QtMocHelpers::indexOfMethod<void (StandardTitleBar::*)()>(_a, &StandardTitleBar::titleLabelAlignmentChanged, 1))
            return;
        if (QtMocHelpers::indexOfMethod<void (StandardTitleBar::*)()>(_a, &StandardTitleBar::hideWhenCloseChanged, 2))
            return;
        if (QtMocHelpers::indexOfMethod<void (StandardTitleBar::*)()>(_a, &StandardTitleBar::titleLabelVisibleChanged, 3))
            return;
        if (QtMocHelpers::indexOfMethod<void (StandardTitleBar::*)()>(_a, &StandardTitleBar::windowIconSizeChanged, 4))
            return;
        if (QtMocHelpers::indexOfMethod<void (StandardTitleBar::*)()>(_a, &StandardTitleBar::windowIconVisibleChanged, 5))
            return;
        if (QtMocHelpers::indexOfMethod<void (StandardTitleBar::*)()>(_a, &StandardTitleBar::titleFontChanged, 6))
            return;
    }
    if (_c == QMetaObject::RegisterPropertyMetaType) {
        switch (_id) {
        default: *reinterpret_cast<int*>(_a[0]) = -1; break;
        case 6:
            *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< ChromePalette* >(); break;
        case 3:
        case 2:
        case 1:
            *reinterpret_cast<int*>(_a[0]) = qRegisterMetaType< StandardSystemButton* >(); break;
        }
    }
    if (_c == QMetaObject::ReadProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast<Qt::Alignment*>(_v) = _t->titleLabelAlignment(); break;
        case 1: *reinterpret_cast<StandardSystemButton**>(_v) = _t->minimizeButton(); break;
        case 2: *reinterpret_cast<StandardSystemButton**>(_v) = _t->maximizeButton(); break;
        case 3: *reinterpret_cast<StandardSystemButton**>(_v) = _t->closeButton(); break;
        case 4: *reinterpret_cast<bool*>(_v) = _t->isExtended(); break;
        case 5: *reinterpret_cast<bool*>(_v) = _t->isHideWhenClose(); break;
        case 6: *reinterpret_cast<ChromePalette**>(_v) = _t->chromePalette(); break;
        case 7: *reinterpret_cast<bool*>(_v) = _t->titleLabelVisible(); break;
        case 8: *reinterpret_cast<QSize*>(_v) = _t->windowIconSize(); break;
        case 9: *reinterpret_cast<bool*>(_v) = _t->windowIconVisible(); break;
        case 10: *reinterpret_cast<QFont*>(_v) = _t->titleFont(); break;
        default: break;
        }
    }
    if (_c == QMetaObject::WriteProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 0: _t->setTitleLabelAlignment(*reinterpret_cast<Qt::Alignment*>(_v)); break;
        case 4: _t->setExtended(*reinterpret_cast<bool*>(_v)); break;
        case 5: _t->setHideWhenClose(*reinterpret_cast<bool*>(_v)); break;
        case 7: _t->setTitleLabelVisible(*reinterpret_cast<bool*>(_v)); break;
        case 8: _t->setWindowIconSize(*reinterpret_cast<QSize*>(_v)); break;
        case 9: _t->setWindowIconVisible(*reinterpret_cast<bool*>(_v)); break;
        case 10: _t->setTitleFont(*reinterpret_cast<QFont*>(_v)); break;
        default: break;
        }
    }
}

const QMetaObject *wangwenx190::FramelessHelper::StandardTitleBar::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *wangwenx190::FramelessHelper::StandardTitleBar::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper16StandardTitleBarE_t>.strings))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int wangwenx190::FramelessHelper::StandardTitleBar::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 7)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 7;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 7)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 7;
    }
    if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::BindableProperty
            || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 11;
    }
    return _id;
}

// SIGNAL 0
void wangwenx190::FramelessHelper::StandardTitleBar::extendedChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void wangwenx190::FramelessHelper::StandardTitleBar::titleLabelAlignmentChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void wangwenx190::FramelessHelper::StandardTitleBar::hideWhenCloseChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void wangwenx190::FramelessHelper::StandardTitleBar::titleLabelVisibleChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 3, nullptr);
}

// SIGNAL 4
void wangwenx190::FramelessHelper::StandardTitleBar::windowIconSizeChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 4, nullptr);
}

// SIGNAL 5
void wangwenx190::FramelessHelper::StandardTitleBar::windowIconVisibleChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 5, nullptr);
}

// SIGNAL 6
void wangwenx190::FramelessHelper::StandardTitleBar::titleFontChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 6, nullptr);
}
QT_WARNING_POP
