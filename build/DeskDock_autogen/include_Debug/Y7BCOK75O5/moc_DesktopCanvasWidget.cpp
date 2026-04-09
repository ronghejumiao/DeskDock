/****************************************************************************
** Meta object code from reading C++ file 'DesktopCanvasWidget.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.10.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../../DeskDock/Controls/DesktopCanvasWidget.h"
#include <QtCore/qmetatype.h>
#include <QtCore/QList>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'DesktopCanvasWidget.h' doesn't include <QObject>."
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
struct qt_meta_tag_ZN19DesktopCanvasWidgetE_t {};
} // unnamed namespace

template <> constexpr inline auto DesktopCanvasWidget::qt_create_metaobjectdata<qt_meta_tag_ZN19DesktopCanvasWidgetE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "DesktopCanvasWidget",
        "newContainerDrawn",
        "",
        "QRect",
        "rect",
        "containerGeometryChanged",
        "QUuid",
        "id",
        "containerInteractionFinished",
        "containerClicked",
        "editRequested",
        "deleteRequested",
        "launchItemDeleteRequested",
        "containerId",
        "containerItemId",
        "tempLaunchItemDismissRequested",
        "filePath",
        "launchItemsReordered",
        "QList<QUuid>",
        "containerItemIds",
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
        "copy"
    };

    QtMocHelpers::UintData qt_methods {
        // Signal 'newContainerDrawn'
        QtMocHelpers::SignalData<void(const QRect &)>(1, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 3, 4 },
        }}),
        // Signal 'containerGeometryChanged'
        QtMocHelpers::SignalData<void(const QUuid &, const QRect &)>(5, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 6, 7 }, { 0x80000000 | 3, 4 },
        }}),
        // Signal 'containerInteractionFinished'
        QtMocHelpers::SignalData<void(const QUuid &, const QRect &)>(8, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 6, 7 }, { 0x80000000 | 3, 4 },
        }}),
        // Signal 'containerClicked'
        QtMocHelpers::SignalData<void(const QUuid &)>(9, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 6, 7 },
        }}),
        // Signal 'editRequested'
        QtMocHelpers::SignalData<void(const QUuid &)>(10, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 6, 7 },
        }}),
        // Signal 'deleteRequested'
        QtMocHelpers::SignalData<void(const QUuid &)>(11, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 6, 7 },
        }}),
        // Signal 'launchItemDeleteRequested'
        QtMocHelpers::SignalData<void(const QUuid &, const QUuid &)>(12, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 6, 13 }, { 0x80000000 | 6, 14 },
        }}),
        // Signal 'tempLaunchItemDismissRequested'
        QtMocHelpers::SignalData<void(const QUuid &, const QString &)>(15, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 6, 13 }, { QMetaType::QString, 16 },
        }}),
        // Signal 'launchItemsReordered'
        QtMocHelpers::SignalData<void(const QUuid &, const QVector<QUuid> &)>(17, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 6, 13 }, { 0x80000000 | 18, 19 },
        }}),
        // Signal 'launchItemChooseCustomIconRequested'
        QtMocHelpers::SignalData<void(const QUuid &, const QUuid &, const QString &)>(20, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 6, 13 }, { 0x80000000 | 6, 14 }, { QMetaType::QString, 21 },
        }}),
        // Signal 'launchItemClearCustomIconRequested'
        QtMocHelpers::SignalData<void(const QUuid &, const QUuid &)>(22, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 6, 13 }, { 0x80000000 | 6, 14 },
        }}),
        // Signal 'iconTransferRequested'
        QtMocHelpers::SignalData<void(const QUuid &, const QUuid &, const QUuid &, const QString &, const QString &, const QString &, const QString &, bool)>(23, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 6, 24 }, { 0x80000000 | 6, 25 }, { 0x80000000 | 6, 26 }, { QMetaType::QString, 16 },
            { QMetaType::QString, 27 }, { QMetaType::QString, 28 }, { QMetaType::QString, 29 }, { QMetaType::Bool, 30 },
        }}),
    };
    QtMocHelpers::UintData qt_properties {
    };
    QtMocHelpers::UintData qt_enums {
    };
    return QtMocHelpers::metaObjectData<DesktopCanvasWidget, qt_meta_tag_ZN19DesktopCanvasWidgetE_t>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums);
}
Q_CONSTINIT const QMetaObject DesktopCanvasWidget::staticMetaObject = { {
    QMetaObject::SuperData::link<QWidget::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN19DesktopCanvasWidgetE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN19DesktopCanvasWidgetE_t>.data,
    qt_static_metacall,
    nullptr,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN19DesktopCanvasWidgetE_t>.metaTypes,
    nullptr
} };

void DesktopCanvasWidget::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<DesktopCanvasWidget *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->newContainerDrawn((*reinterpret_cast<std::add_pointer_t<QRect>>(_a[1]))); break;
        case 1: _t->containerGeometryChanged((*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QRect>>(_a[2]))); break;
        case 2: _t->containerInteractionFinished((*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QRect>>(_a[2]))); break;
        case 3: _t->containerClicked((*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[1]))); break;
        case 4: _t->editRequested((*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[1]))); break;
        case 5: _t->deleteRequested((*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[1]))); break;
        case 6: _t->launchItemDeleteRequested((*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[2]))); break;
        case 7: _t->tempLaunchItemDismissRequested((*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[2]))); break;
        case 8: _t->launchItemsReordered((*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QList<QUuid>>>(_a[2]))); break;
        case 9: _t->launchItemChooseCustomIconRequested((*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[2])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[3]))); break;
        case 10: _t->launchItemClearCustomIconRequested((*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[2]))); break;
        case 11: _t->iconTransferRequested((*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[1])),(*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[2])),(*reinterpret_cast<std::add_pointer_t<QUuid>>(_a[3])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[4])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[5])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[6])),(*reinterpret_cast<std::add_pointer_t<QString>>(_a[7])),(*reinterpret_cast<std::add_pointer_t<bool>>(_a[8]))); break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (DesktopCanvasWidget::*)(const QRect & )>(_a, &DesktopCanvasWidget::newContainerDrawn, 0))
            return;
        if (QtMocHelpers::indexOfMethod<void (DesktopCanvasWidget::*)(const QUuid & , const QRect & )>(_a, &DesktopCanvasWidget::containerGeometryChanged, 1))
            return;
        if (QtMocHelpers::indexOfMethod<void (DesktopCanvasWidget::*)(const QUuid & , const QRect & )>(_a, &DesktopCanvasWidget::containerInteractionFinished, 2))
            return;
        if (QtMocHelpers::indexOfMethod<void (DesktopCanvasWidget::*)(const QUuid & )>(_a, &DesktopCanvasWidget::containerClicked, 3))
            return;
        if (QtMocHelpers::indexOfMethod<void (DesktopCanvasWidget::*)(const QUuid & )>(_a, &DesktopCanvasWidget::editRequested, 4))
            return;
        if (QtMocHelpers::indexOfMethod<void (DesktopCanvasWidget::*)(const QUuid & )>(_a, &DesktopCanvasWidget::deleteRequested, 5))
            return;
        if (QtMocHelpers::indexOfMethod<void (DesktopCanvasWidget::*)(const QUuid & , const QUuid & )>(_a, &DesktopCanvasWidget::launchItemDeleteRequested, 6))
            return;
        if (QtMocHelpers::indexOfMethod<void (DesktopCanvasWidget::*)(const QUuid & , const QString & )>(_a, &DesktopCanvasWidget::tempLaunchItemDismissRequested, 7))
            return;
        if (QtMocHelpers::indexOfMethod<void (DesktopCanvasWidget::*)(const QUuid & , const QVector<QUuid> & )>(_a, &DesktopCanvasWidget::launchItemsReordered, 8))
            return;
        if (QtMocHelpers::indexOfMethod<void (DesktopCanvasWidget::*)(const QUuid & , const QUuid & , const QString & )>(_a, &DesktopCanvasWidget::launchItemChooseCustomIconRequested, 9))
            return;
        if (QtMocHelpers::indexOfMethod<void (DesktopCanvasWidget::*)(const QUuid & , const QUuid & )>(_a, &DesktopCanvasWidget::launchItemClearCustomIconRequested, 10))
            return;
        if (QtMocHelpers::indexOfMethod<void (DesktopCanvasWidget::*)(const QUuid & , const QUuid & , const QUuid & , const QString & , const QString & , const QString & , const QString & , bool )>(_a, &DesktopCanvasWidget::iconTransferRequested, 11))
            return;
    }
}

const QMetaObject *DesktopCanvasWidget::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *DesktopCanvasWidget::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN19DesktopCanvasWidgetE_t>.strings))
        return static_cast<void*>(this);
    return QWidget::qt_metacast(_clname);
}

int DesktopCanvasWidget::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QWidget::qt_metacall(_c, _id, _a);
    if (_id < 0)
        return _id;
    if (_c == QMetaObject::InvokeMetaMethod) {
        if (_id < 12)
            qt_static_metacall(this, _c, _id, _a);
        _id -= 12;
    }
    if (_c == QMetaObject::RegisterMethodArgumentMetaType) {
        if (_id < 12)
            *reinterpret_cast<QMetaType *>(_a[0]) = QMetaType();
        _id -= 12;
    }
    return _id;
}

// SIGNAL 0
void DesktopCanvasWidget::newContainerDrawn(const QRect & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 0, nullptr, _t1);
}

// SIGNAL 1
void DesktopCanvasWidget::containerGeometryChanged(const QUuid & _t1, const QRect & _t2)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 1, nullptr, _t1, _t2);
}

// SIGNAL 2
void DesktopCanvasWidget::containerInteractionFinished(const QUuid & _t1, const QRect & _t2)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 2, nullptr, _t1, _t2);
}

// SIGNAL 3
void DesktopCanvasWidget::containerClicked(const QUuid & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 3, nullptr, _t1);
}

// SIGNAL 4
void DesktopCanvasWidget::editRequested(const QUuid & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 4, nullptr, _t1);
}

// SIGNAL 5
void DesktopCanvasWidget::deleteRequested(const QUuid & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 5, nullptr, _t1);
}

// SIGNAL 6
void DesktopCanvasWidget::launchItemDeleteRequested(const QUuid & _t1, const QUuid & _t2)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 6, nullptr, _t1, _t2);
}

// SIGNAL 7
void DesktopCanvasWidget::tempLaunchItemDismissRequested(const QUuid & _t1, const QString & _t2)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 7, nullptr, _t1, _t2);
}

// SIGNAL 8
void DesktopCanvasWidget::launchItemsReordered(const QUuid & _t1, const QVector<QUuid> & _t2)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 8, nullptr, _t1, _t2);
}

// SIGNAL 9
void DesktopCanvasWidget::launchItemChooseCustomIconRequested(const QUuid & _t1, const QUuid & _t2, const QString & _t3)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 9, nullptr, _t1, _t2, _t3);
}

// SIGNAL 10
void DesktopCanvasWidget::launchItemClearCustomIconRequested(const QUuid & _t1, const QUuid & _t2)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 10, nullptr, _t1, _t2);
}

// SIGNAL 11
void DesktopCanvasWidget::iconTransferRequested(const QUuid & _t1, const QUuid & _t2, const QUuid & _t3, const QString & _t4, const QString & _t5, const QString & _t6, const QString & _t7, bool _t8)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 11, nullptr, _t1, _t2, _t3, _t4, _t5, _t6, _t7, _t8);
}
QT_WARNING_POP
