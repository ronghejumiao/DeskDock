/****************************************************************************
** Meta object code from reading C++ file 'standardsystembutton.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.10.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../../../../../../third_party/framelesshelper/include/FramelessHelper/Widgets/standardsystembutton.h"
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'standardsystembutton.h' doesn't include <QObject>."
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
struct qt_meta_tag_ZN11wangwenx19015FramelessHelper20StandardSystemButtonE_t {};
} // unnamed namespace

template <> constexpr inline auto wangwenx190::FramelessHelper::StandardSystemButton::qt_create_metaobjectdata<qt_meta_tag_ZN11wangwenx19015FramelessHelper20StandardSystemButtonE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "wangwenx190::FramelessHelper::StandardSystemButton",
        "__FRAMELESSHELPER__",
        "0x02050000",
        "buttonTypeChanged",
        "",
        "glyphChanged",
        "hoverColorChanged",
        "pressColorChanged",
        "normalColorChanged",
        "activeForegroundColorChanged",
        "inactiveForegroundColorChanged",
        "activeChanged",
        "glyphSizeChanged",
        "setButtonType",
        "Global::SystemButtonType",
        "value",
        "setGlyph",
        "glyph",
        "setHoverColor",
        "QColor",
        "setPressColor",
        "setNormalColor",
        "setActiveForegroundColor",
        "setInactiveForegroundColor",
        "setActive",
        "setGlyphSize",
        "buttonType",
        "hoverColor",
        "pressColor",
        "normalColor",
        "activeForegroundColor",
        "inactiveForegroundColor",
        "active",
        "glyphSize"
    };

    QtMocHelpers::UintData qt_methods {
        // Signal 'buttonTypeChanged'
        QtMocHelpers::SignalData<void()>(3, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'glyphChanged'
        QtMocHelpers::SignalData<void()>(5, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'hoverColorChanged'
        QtMocHelpers::SignalData<void()>(6, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'pressColorChanged'
        QtMocHelpers::SignalData<void()>(7, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'normalColorChanged'
        QtMocHelpers::SignalData<void()>(8, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'activeForegroundColorChanged'
        QtMocHelpers::SignalData<void()>(9, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'inactiveForegroundColorChanged'
        QtMocHelpers::SignalData<void()>(10, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'activeChanged'
        QtMocHelpers::SignalData<void()>(11, 4, QMC::AccessPublic, QMetaType::Void),
        // Signal 'glyphSizeChanged'
        QtMocHelpers::SignalData<void()>(12, 4, QMC::AccessPublic, QMetaType::Void),
        // Slot 'setButtonType'
        QtMocHelpers::SlotData<void(const Global::SystemButtonType)>(13, 4, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 14, 15 },
        }}),
        // Slot 'setGlyph'
        QtMocHelpers::SlotData<void(const QString &)>(16, 4, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::QString, 17 },
        }}),
        // Slot 'setHoverColor'
        QtMocHelpers::SlotData<void(const QColor &)>(18, 4, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 19, 15 },
        }}),
        // Slot 'setPressColor'
        QtMocHelpers::SlotData<void(const QColor &)>(20, 4, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 19, 15 },
        }}),
        // Slot 'setNormalColor'
        QtMocHelpers::SlotData<void(const QColor &)>(21, 4, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 19, 15 },
        }}),
        // Slot 'setActiveForegroundColor'
        QtMocHelpers::SlotData<void(const QColor &)>(22, 4, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 19, 15 },
        }}),
        // Slot 'setInactiveForegroundColor'
        QtMocHelpers::SlotData<void(const QColor &)>(23, 4, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 19, 15 },
        }}),
        // Slot 'setActive'
        QtMocHelpers::SlotData<void(const bool)>(24, 4, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Bool, 15 },
        }}),
        // Slot 'setGlyphSize'
        QtMocHelpers::SlotData<void(const int)>(25, 4, QMC::AccessPublic, QMetaType::Void, {{
            { QMetaType::Int, 15 },
        }}),
    };
    QtMocHelpers::UintData qt_properties {
        // property 'buttonType'
        QtMocHelpers::PropertyData<Global::SystemButtonType>(26, 0x80000000 | 14, QMC::DefaultPropertyFlags | QMC::Writable | QMC::EnumOrFlag | QMC::StdCppSet | QMC::Final, 0),
        // property 'glyph'
        QtMocHelpers::PropertyData<QString>(17, QMetaType::QString, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet | QMC::Final, 1),
        // property 'hoverColor'
        QtMocHelpers::PropertyData<QColor>(27, 0x80000000 | 19, QMC::DefaultPropertyFlags | QMC::Writable | QMC::EnumOrFlag | QMC::StdCppSet | QMC::Final, 2),
        // property 'pressColor'
        QtMocHelpers::PropertyData<QColor>(28, 0x80000000 | 19, QMC::DefaultPropertyFlags | QMC::Writable | QMC::EnumOrFlag | QMC::StdCppSet | QMC::Final, 3),
        // property 'normalColor'
        QtMocHelpers::PropertyData<QColor>(29, 0x80000000 | 19, QMC::DefaultPropertyFlags | QMC::Writable | QMC::EnumOrFlag | QMC::StdCppSet | QMC::Final, 4),
        // property 'activeForegroundColor'
        QtMocHelpers::PropertyData<QColor>(30, 0x80000000 | 19, QMC::DefaultPropertyFlags | QMC::Writable | QMC::EnumOrFlag | QMC::StdCppSet | QMC::Final, 5),
        // property 'inactiveForegroundColor'
        QtMocHelpers::PropertyData<QColor>(31, 0x80000000 | 19, QMC::DefaultPropertyFlags | QMC::Writable | QMC::EnumOrFlag | QMC::StdCppSet | QMC::Final, 6),
        // property 'active'
        QtMocHelpers::PropertyData<bool>(32, QMetaType::Bool, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet | QMC::Final, 7),
        // property 'glyphSize'
        QtMocHelpers::PropertyData<int>(33, QMetaType::Int, QMC::DefaultPropertyFlags | QMC::Writable | QMC::StdCppSet | QMC::Final, 8),
    };
    QtMocHelpers::UintData qt_enums {
    };
    QtMocHelpers::UintData qt_constructors {};
    QtMocHelpers::ClassInfos qt_classinfo({
            {    1,    2 },
    });
    return QtMocHelpers::metaObjectData<StandardSystemButton, qt_meta_tag_ZN11wangwenx19015FramelessHelper20StandardSystemButtonE_t>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums, qt_constructors, qt_classinfo);
}
Q_CONSTINIT static const QMetaObject::SuperData qt_meta_extradata_ZN11wangwenx19015FramelessHelper20StandardSystemButtonE[] = {
    QMetaObject::SuperData::link<wangwenx190::FramelessHelper::Global::staticMetaObject>(),
    nullptr
};

Q_CONSTINIT const QMetaObject wangwenx190::FramelessHelper::StandardSystemButton::staticMetaObject = { {
    QMetaObject::SuperData::link<QPushButton::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper20StandardSystemButtonE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper20StandardSystemButtonE_t>.data,
    qt_static_metacall,
    qt_meta_extradata_ZN11wangwenx19015FramelessHelper20StandardSystemButtonE,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper20StandardSystemButtonE_t>.metaTypes,
    nullptr
} };

void wangwenx190::FramelessHelper::StandardSystemButton::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<StandardSystemButton *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->buttonTypeChanged(); break;
        case 1: _t->glyphChanged(); break;
        case 2: _t->hoverColorChanged(); break;
        case 3: _t->pressColorChanged(); break;
        case 4: _t->normalColorChanged(); break;
        case 5: _t->activeForegroundColorChanged(); break;
        case 6: _t->inactiveForegroundColorChanged(); break;
        case 7: _t->activeChanged(); break;
        case 8: _t->glyphSizeChanged(); break;
        case 9: _t->setButtonType((*reinterpret_cast<std::add_pointer_t<Global::SystemButtonType>>(_a[1]))); break;
        case 10: _t->setGlyph((*reinterpret_cast<std::add_pointer_t<QString>>(_a[1]))); break;
        case 11: _t->setHoverColor((*reinterpret_cast<std::add_pointer_t<QColor>>(_a[1]))); break;
        case 12: _t->setPressColor((*reinterpret_cast<std::add_pointer_t<QColor>>(_a[1]))); break;
        case 13: _t->setNormalColor((*reinterpret_cast<std::add_pointer_t<QColor>>(_a[1]))); break;
        case 14: _t->setActiveForegroundColor((*reinterpret_cast<std::add_pointer_t<QColor>>(_a[1]))); break;
        case 15: _t->setInactiveForegroundColor((*reinterpret_cast<std::add_pointer_t<QColor>>(_a[1]))); break;
        case 16: _t->setActive((*reinterpret_cast<std::add_pointer_t<bool>>(_a[1]))); break;
        case 17: _t->setGlyphSize((*reinterpret_cast<std::add_pointer_t<int>>(_a[1]))); break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (StandardSystemButton::*)()>(_a, &StandardSystemButton::buttonTypeChanged, 0))
            return;
        if (QtMocHelpers::indexOfMethod<void (StandardSystemButton::*)()>(_a, &StandardSystemButton::glyphChanged, 1))
            return;
        if (QtMocHelpers::indexOfMethod<void (StandardSystemButton::*)()>(_a, &StandardSystemButton::hoverColorChanged, 2))
            return;
        if (QtMocHelpers::indexOfMethod<void (StandardSystemButton::*)()>(_a, &StandardSystemButton::pressColorChanged, 3))
            return;
        if (QtMocHelpers::indexOfMethod<void (StandardSystemButton::*)()>(_a, &StandardSystemButton::normalColorChanged, 4))
            return;
        if (QtMocHelpers::indexOfMethod<void (StandardSystemButton::*)()>(_a, &StandardSystemButton::activeForegroundColorChanged, 5))
            return;
        if (QtMocHelpers::indexOfMethod<void (StandardSystemButton::*)()>(_a, &StandardSystemButton::inactiveForegroundColorChanged, 6))
            return;
        if (QtMocHelpers::indexOfMethod<void (StandardSystemButton::*)()>(_a, &StandardSystemButton::activeChanged, 7))
            return;
        if (QtMocHelpers::indexOfMethod<void (StandardSystemButton::*)()>(_a, &StandardSystemButton::glyphSizeChanged, 8))
            return;
    }
    if (_c == QMetaObject::ReadProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 0: *reinterpret_cast<Global::SystemButtonType*>(_v) = _t->buttonType(); break;
        case 1: *reinterpret_cast<QString*>(_v) = _t->glyph(); break;
        case 2: *reinterpret_cast<QColor*>(_v) = _t->hoverColor(); break;
        case 3: *reinterpret_cast<QColor*>(_v) = _t->pressColor(); break;
        case 4: *reinterpret_cast<QColor*>(_v) = _t->normalColor(); break;
        case 5: *reinterpret_cast<QColor*>(_v) = _t->activeForegroundColor(); break;
        case 6: *reinterpret_cast<QColor*>(_v) = _t->inactiveForegroundColor(); break;
        case 7: *reinterpret_cast<bool*>(_v) = _t->isActive(); break;
        case 8: *reinterpret_cast<int*>(_v) = _t->glyphSize(); break;
        default: break;
        }
    }
    if (_c == QMetaObject::WriteProperty) {
        void *_v = _a[0];
        switch (_id) {
        case 0: _t->setButtonType(*reinterpret_cast<Global::SystemButtonType*>(_v)); break;
        case 1: _t->setGlyph(*reinterpret_cast<QString*>(_v)); break;
        case 2: _t->setHoverColor(*reinterpret_cast<QColor*>(_v)); break;
        case 3: _t->setPressColor(*reinterpret_cast<QColor*>(_v)); break;
        case 4: _t->setNormalColor(*reinterpret_cast<QColor*>(_v)); break;
        case 5: _t->setActiveForegroundColor(*reinterpret_cast<QColor*>(_v)); break;
        case 6: _t->setInactiveForegroundColor(*reinterpret_cast<QColor*>(_v)); break;
        case 7: _t->setActive(*reinterpret_cast<bool*>(_v)); break;
        case 8: _t->setGlyphSize(*reinterpret_cast<int*>(_v)); break;
        default: break;
        }
    }
}

const QMetaObject *wangwenx190::FramelessHelper::StandardSystemButton::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *wangwenx190::FramelessHelper::StandardSystemButton::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN11wangwenx19015FramelessHelper20StandardSystemButtonE_t>.strings))
        return static_cast<void*>(this);
    return QPushButton::qt_metacast(_clname);
}

int wangwenx190::FramelessHelper::StandardSystemButton::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QPushButton::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 18)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 18;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 18)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 18;
    }
    if (_c == QMetaObject::ReadProperty || _c == QMetaObject::WriteProperty
            || _c == QMetaObject::ResetProperty || _c == QMetaObject::BindableProperty
            || _c == QMetaObject::RegisterPropertyMetaType) {
        qt_static_metacall(this, _c, _id, _a);
        _id -= 9;
    }
    return _id;
}

// SIGNAL 0
void wangwenx190::FramelessHelper::StandardSystemButton::buttonTypeChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void wangwenx190::FramelessHelper::StandardSystemButton::glyphChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void wangwenx190::FramelessHelper::StandardSystemButton::hoverColorChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void wangwenx190::FramelessHelper::StandardSystemButton::pressColorChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 3, nullptr);
}

// SIGNAL 4
void wangwenx190::FramelessHelper::StandardSystemButton::normalColorChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 4, nullptr);
}

// SIGNAL 5
void wangwenx190::FramelessHelper::StandardSystemButton::activeForegroundColorChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 5, nullptr);
}

// SIGNAL 6
void wangwenx190::FramelessHelper::StandardSystemButton::inactiveForegroundColorChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 6, nullptr);
}

// SIGNAL 7
void wangwenx190::FramelessHelper::StandardSystemButton::activeChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 7, nullptr);
}

// SIGNAL 8
void wangwenx190::FramelessHelper::StandardSystemButton::glyphSizeChanged()
{
    QMetaObject::activate(this, &staticMetaObject, 8, nullptr);
}
QT_WARNING_POP
