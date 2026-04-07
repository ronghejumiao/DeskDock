/****************************************************************************
** Meta object code from reading C++ file 'DockContainerWidget.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.10.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../../DeskDock/Controls/DockContainerWidget.h"
#include <QtCore/qmetatype.h>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'DockContainerWidget.h' doesn't include <QObject>."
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
struct qt_meta_tag_ZN19DockContainerWidgetE_t {};
} // unnamed namespace

template <> constexpr inline auto DockContainerWidget::qt_create_metaobjectdata<qt_meta_tag_ZN19DockContainerWidgetE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "DockContainerWidget",
        "containerGeometryChanged",
        "",
        "QUuid",
        "id",
        "QRect",
        "rect",
        "containerInteractionFinished",
        "editRequested",
        "deleteRequested",
        "launchItemDeleteRequested",
        "containerId",
        "containerItemId"
    };

    QtMocHelpers::UintData qt_methods {
        // Signal 'containerGeometryChanged'
        QtMocHelpers::SignalData<void(const QUuid &, const QRect &)>(1, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 3, 4 }, { 0x80000000 | 5, 6 },
        }}),
        // Signal 'containerInteractionFinished'
        QtMocHelpers::SignalData<void(const QUuid &, const QRect &)>(7, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 3, 4 }, { 0x80000000 | 5, 6 },
        }}),
        // Signal 'editRequested'
        QtMocHelpers::SignalData<void(const QUuid &)>(8, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 3, 4 },
        }}),
        // Signal 'deleteRequested'
        QtMocHelpers::SignalData<void(const QUuid &)>(9, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 3, 4 },
        }}),
        // Signal 'launchItemDeleteRequested'
        QtMocHelpers::SignalData<void(const QUuid &, const QUuid &)>(10, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 3, 11 }, { 0x80000000 | 3, 12 },
        }}),
    };
    QtMocHelpers::UintData qt_properties {
    };
    QtMocHelpers::UintData qt_enums {
    };
    return QtMocHelpers::metaObjectData<DockContainerWidget, qt_meta_tag_ZN19DockContainerWidgetE_t>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums);
}
Q_CONSTINIT const QMetaObject DockContainerWidget::staticMetaObject = { {
    QMetaObject::SuperData::link<QWidget::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN19DockContainerWidgetE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN19DockContainerWidgetE_t>.data,
    qt_static_metacall,
    nullptr,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN19DockContainerWidgetE_t>.metaTypes,
    nullptr
} };

void DockContainerWidget::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<DockContainerWidget *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->containerGeometryChanged((*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QRect>>(_a[2]))); break;
        case 1: _t->containerInteractionFinished((*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QRect>>(_a[2]))); break;
        case 2: _t->editRequested((*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[1]))); break;
        case 3: _t->deleteRequested((*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[1]))); break;
        case 4: _t->launchItemDeleteRequested((*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[2]))); break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (DockContainerWidget::*)(const QUuid & , const QRect & )>(_a, &DockContainerWidget::containerGeometryChanged, 0))
            return;
        if (QtMocHelpers::indexOfMethod<void (DockContainerWidget::*)(const QUuid & , const QRect & )>(_a, &DockContainerWidget::containerInteractionFinished, 1))
            return;
        if (QtMocHelpers::indexOfMethod<void (DockContainerWidget::*)(const QUuid & )>(_a, &DockContainerWidget::editRequested, 2))
            return;
        if (QtMocHelpers::indexOfMethod<void (DockContainerWidget::*)(const QUuid & )>(_a, &DockContainerWidget::deleteRequested, 3))
            return;
        if (QtMocHelpers::indexOfMethod<void (DockContainerWidget::*)(const QUuid & , const QUuid & )>(_a, &DockContainerWidget::launchItemDeleteRequested, 4))
            return;
    }
}

const QMetaObject *DockContainerWidget::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *DockContainerWidget::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN19DockContainerWidgetE_t>.strings))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int DockContainerWidget::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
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
    return _id;
}

// SIGNAL 0
void DockContainerWidget::containerGeometryChanged(const QUuid & _t1, const QRect & _t2)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 0, nullptr, _t1, _t2);
}

// SIGNAL 1
void DockContainerWidget::containerInteractionFinished(const QUuid & _t1, const QRect & _t2)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 1, nullptr, _t1, _t2);
}

// SIGNAL 2
void DockContainerWidget::editRequested(const QUuid & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 2, nullptr, _t1);
}

// SIGNAL 3
void DockContainerWidget::deleteRequested(const QUuid & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 3, nullptr, _t1);
}

// SIGNAL 4
void DockContainerWidget::launchItemDeleteRequested(const QUuid & _t1, const QUuid & _t2)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 4, nullptr, _t1, _t2);
}
QT_WARNING_POP
