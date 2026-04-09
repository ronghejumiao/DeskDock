/****************************************************************************
** Meta object code from reading C++ file 'DockContainerWidget.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.10.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../../DeskDock/Controls/DockContainerWidget.h"
#include <QtCore/qmetatype.h>
#include <QtCore/QList>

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
        "containerClicked",
        "editRequested",
        "deleteRequested",
        "launchItemDeleteRequested",
        "containerId",
        "containerItemId",
        "tempLaunchItemDismissRequested",
        "filePath",
        "launchItemChooseCustomIconRequested",
        "suggestedPath",
        "launchItemClearCustomIconRequested",
        "iconTransferRequested",
        "sourceContainerId",
        "sourceContainerItemId",
        "launchItemId",
        "arguments",
        "workingDirectory",
        "displayName",
        "copy",
        "launchItemsReordered",
        "QList<QUuid>",
        "containerItemIds"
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
        // Signal 'containerClicked'
        QtMocHelpers::SignalData<void(const QUuid &)>(8, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 3, 4 },
        }}),
        // Signal 'editRequested'
        QtMocHelpers::SignalData<void(const QUuid &)>(9, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 3, 4 },
        }}),
        // Signal 'deleteRequested'
        QtMocHelpers::SignalData<void(const QUuid &)>(10, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 3, 4 },
        }}),
        // Signal 'launchItemDeleteRequested'
        QtMocHelpers::SignalData<void(const QUuid &, const QUuid &)>(11, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 3, 12 }, { 0x80000000 | 3, 13 },
        }}),
        // Signal 'tempLaunchItemDismissRequested'
        QtMocHelpers::SignalData<void(const QUuid &, const QString &)>(14, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 3, 12 }, { QMetaType::QString, 15 },
        }}),
        // Signal 'launchItemChooseCustomIconRequested'
        QtMocHelpers::SignalData<void(const QUuid &, const QUuid &, const QString &)>(16, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 3, 12 }, { 0x80000000 | 3, 13 }, { QMetaType::QString, 17 },
        }}),
        // Signal 'launchItemClearCustomIconRequested'
        QtMocHelpers::SignalData<void(const QUuid &, const QUuid &)>(18, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 3, 12 }, { 0x80000000 | 3, 13 },
        }}),
        // Signal 'iconTransferRequested'
        QtMocHelpers::SignalData<void(const QUuid &, const QUuid &, const QUuid &, const QString &, const QString &, const QString &, const QString &, bool)>(19, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 3, 20 }, { 0x80000000 | 3, 21 }, { 0x80000000 | 3, 22 }, { QMetaType::QString, 15 },
            { QMetaType::QString, 23 }, { QMetaType::QString, 24 }, { QMetaType::QString, 25 }, { QMetaType::Bool, 26 },
        }}),
        // Signal 'launchItemsReordered'
        QtMocHelpers::SignalData<void(const QUuid &, const QVector<QUuid> &)>(27, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 3, 12 }, { 0x80000000 | 28, 29 },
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
        case 2: _t->containerClicked((*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[1]))); break;
        case 3: _t->editRequested((*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[1]))); break;
        case 4: _t->deleteRequested((*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[1]))); break;
        case 5: _t->launchItemDeleteRequested((*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[2]))); break;
        case 6: _t->tempLaunchItemDismissRequested((*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[2]))); break;
        case 7: _t->launchItemChooseCustomIconRequested((*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[2])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[3]))); break;
        case 8: _t->launchItemClearCustomIconRequested((*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[2]))); break;
        case 9: _t->iconTransferRequested((*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[2])),(*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[3])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[4])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[5])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[6])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[7])),(*reinterpret_cast<std::add_pointer_t<bool>>(_a[8]))); break;
        case 10: _t->launchItemsReordered((*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QList<QUuid>>>(_a[2]))); break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (DockContainerWidget::*)(const QUuid & , const QRect & )>(_a, &DockContainerWidget::containerGeometryChanged, 0))
            return;
        if (QtMocHelpers::indexOfMethod<void (DockContainerWidget::*)(const QUuid & , const QRect & )>(_a, &DockContainerWidget::containerInteractionFinished, 1))
            return;
        if (QtMocHelpers::indexOfMethod<void (DockContainerWidget::*)(const QUuid & )>(_a, &DockContainerWidget::containerClicked, 2))
            return;
        if (QtMocHelpers::indexOfMethod<void (DockContainerWidget::*)(const QUuid & )>(_a, &DockContainerWidget::editRequested, 3))
            return;
        if (QtMocHelpers::indexOfMethod<void (DockContainerWidget::*)(const QUuid & )>(_a, &DockContainerWidget::deleteRequested, 4))
            return;
        if (QtMocHelpers::indexOfMethod<void (DockContainerWidget::*)(const QUuid & , const QUuid & )>(_a, &DockContainerWidget::launchItemDeleteRequested, 5))
            return;
        if (QtMocHelpers::indexOfMethod<void (DockContainerWidget::*)(const QUuid & , const QString & )>(_a, &DockContainerWidget::tempLaunchItemDismissRequested, 6))
            return;
        if (QtMocHelpers::indexOfMethod<void (DockContainerWidget::*)(const QUuid & , const QUuid & , const QString & )>(_a, &DockContainerWidget::launchItemChooseCustomIconRequested, 7))
            return;
        if (QtMocHelpers::indexOfMethod<void (DockContainerWidget::*)(const QUuid & , const QUuid & )>(_a, &DockContainerWidget::launchItemClearCustomIconRequested, 8))
            return;
        if (QtMocHelpers::indexOfMethod<void (DockContainerWidget::*)(const QUuid & , const QUuid & , const QUuid & , const QString & , const QString & , const QString & , const QString & , bool )>(_a, &DockContainerWidget::iconTransferRequested, 9))
            return;
        if (QtMocHelpers::indexOfMethod<void (DockContainerWidget::*)(const QUuid & , const QVector<QUuid> & )>(_a, &DockContainerWidget::launchItemsReordered, 10))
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
        if (_id < 11)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 11;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 11)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 11;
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
void DockContainerWidget::containerClicked(const QUuid & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 2, nullptr, _t1);
}

// SIGNAL 3
void DockContainerWidget::editRequested(const QUuid & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 3, nullptr, _t1);
}

// SIGNAL 4
void DockContainerWidget::deleteRequested(const QUuid & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 4, nullptr, _t1);
}

// SIGNAL 5
void DockContainerWidget::launchItemDeleteRequested(const QUuid & _t1, const QUuid & _t2)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 5, nullptr, _t1, _t2);
}

// SIGNAL 6
void DockContainerWidget::tempLaunchItemDismissRequested(const QUuid & _t1, const QString & _t2)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 6, nullptr, _t1, _t2);
}

// SIGNAL 7
void DockContainerWidget::launchItemChooseCustomIconRequested(const QUuid & _t1, const QUuid & _t2, const QString & _t3)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 7, nullptr, _t1, _t2, _t3);
}

// SIGNAL 8
void DockContainerWidget::launchItemClearCustomIconRequested(const QUuid & _t1, const QUuid & _t2)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 8, nullptr, _t1, _t2);
}

// SIGNAL 9
void DockContainerWidget::iconTransferRequested(const QUuid & _t1, const QUuid & _t2, const QUuid & _t3, const QString & _t4, const QString & _t5, const QString & _t6, const QString & _t7, bool _t8)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 9, nullptr, _t1, _t2, _t3, _t4, _t5, _t6, _t7, _t8);
}

// SIGNAL 10
void DockContainerWidget::launchItemsReordered(const QUuid & _t1, const QVector<QUuid> & _t2)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 10, nullptr, _t1, _t2);
}
QT_WARNING_POP
