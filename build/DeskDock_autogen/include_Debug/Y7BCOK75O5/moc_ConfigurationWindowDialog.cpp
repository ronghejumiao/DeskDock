/****************************************************************************
** Meta object code from reading C++ file 'ConfigurationWindowDialog.h'
**
** Created by: The Qt Meta Object Compiler version 69 (Qt 6.10.2)
**
** WARNING! All changes made in this file will be lost!
*****************************************************************************/

#include "../../../../DeskDock/Controls/ConfigurationWindowDialog.h"
#include <QtCore/qmetatype.h>
#include <QtCore/QList>

#include <QtCore/qtmochelpers.h>

#include <memory>


#include <QtCore/qxptype_traits.h>
#if !defined(Q_MOC_OUTPUT_REVISION)
#error "The header file 'ConfigurationWindowDialog.h' doesn't include <QObject>."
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
struct qt_meta_tag_ZN25ConfigurationWindowDialogE_t {};
} // unnamed namespace

template <> constexpr inline auto ConfigurationWindowDialog::qt_create_metaobjectdata<qt_meta_tag_ZN25ConfigurationWindowDialogE_t>()
{
    namespace QMC = QtMocConstants;
    QtMocHelpers::StringRefStorage qt_stringData {
        "ConfigurationWindowDialog",
        "configurationSaved",
        "",
        "configurationCancelled",
        "dialogHidden",
        "previewLaunchItemsChanged",
        "QList<Models::LaunchItem>",
        "items"
    };

    QtMocHelpers::UintData qt_methods {
        // Signal 'configurationSaved'
        QtMocHelpers::SignalData<void()>(1, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'configurationCancelled'
        QtMocHelpers::SignalData<void()>(3, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'dialogHidden'
        QtMocHelpers::SignalData<void()>(4, 2, QMC::AccessPublic, QMetaType::Void),
        // Signal 'previewLaunchItemsChanged'
        QtMocHelpers::SignalData<void(const QVector<Models::LaunchItem> &)>(5, 2, QMC::AccessPublic, QMetaType::Void, {{
            { 0x80000000 | 6, 7 },
        }}),
    };
    QtMocHelpers::UintData qt_properties {
    };
    QtMocHelpers::UintData qt_enums {
    };
    return QtMocHelpers::metaObjectData<ConfigurationWindowDialog, qt_meta_tag_ZN25ConfigurationWindowDialogE_t>(QMC::MetaObjectFlag{}, qt_stringData,
            qt_methods, qt_properties, qt_enums);
}
Q_CONSTINIT const QMetaObject ConfigurationWindowDialog::staticMetaObject = { {
    QMetaObject::SuperData::link<QDialog::staticMetaObject>(),
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN25ConfigurationWindowDialogE_t>.stringdata,
    qt_staticMetaObjectStaticContent<qt_meta_tag_ZN25ConfigurationWindowDialogE_t>.data,
    qt_static_metacall,
    nullptr,
    qt_staticMetaObjectRelocatingContent<qt_meta_tag_ZN25ConfigurationWindowDialogE_t>.metaTypes,
    nullptr
} };

void ConfigurationWindowDialog::qt_static_metacall(QObject *_o, QMetaObject::Call _c, int _id, void **_a)
{
    auto *_t = static_cast<ConfigurationWindowDialog *>(_o);
    if (_c == QMetaObject::InvokeMetaMethod) {
        switch (_id) {
        case 0: _t->configurationSaved(); break;
        case 1: _t->configurationCancelled(); break;
        case 2: _t->dialogHidden(); break;
        case 3: _t->previewLaunchItemsChanged((*reinterpret_cast<std::add_pointer_t<QList<Models::LaunchItem>>>(_a[1]))); break;
        default: ;
        }
    }
    if (_c == QMetaObject::IndexOfMethod) {
        if (QtMocHelpers::indexOfMethod<void (ConfigurationWindowDialog::*)()>(_a, &ConfigurationWindowDialog::configurationSaved, 0))
            return;
        if (QtMocHelpers::indexOfMethod<void (ConfigurationWindowDialog::*)()>(_a, &ConfigurationWindowDialog::configurationCancelled, 1))
            return;
        if (QtMocHelpers::indexOfMethod<void (ConfigurationWindowDialog::*)()>(_a, &ConfigurationWindowDialog::dialogHidden, 2))
            return;
        if (QtMocHelpers::indexOfMethod<void (ConfigurationWindowDialog::*)(const QVector<Models::LaunchItem> & )>(_a, &ConfigurationWindowDialog::previewLaunchItemsChanged, 3))
            return;
    }
}

const QMetaObject *ConfigurationWindowDialog::metaObject() const
{
    return QObject::d_ptr->metaObject ? QObject::d_ptr->dynamicMetaObject() : &staticMetaObject;
}

void *ConfigurationWindowDialog::qt_metacast(const char *_clname)
{
    if (!_clname) return nullptr;
    if (!strcmp(_clname, qt_staticMetaObjectStaticContent<qt_meta_tag_ZN25ConfigurationWindowDialogE_t>.strings))
        return static_cast<void*>(this);
    return QDialog::qt_metacast(_clname);
}

int ConfigurationWindowDialog::qt_metacall(QMetaObject::Call _c, int _id, void **_a)
{
    _id = QDialog::qt_metacall(_c, _id, _a);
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

// SIGNAL 0
void ConfigurationWindowDialog::configurationSaved()
{
    QMetaObject::activate(this, &staticMetaObject, 0, nullptr);
}

// SIGNAL 1
void ConfigurationWindowDialog::configurationCancelled()
{
    QMetaObject::activate(this, &staticMetaObject, 1, nullptr);
}

// SIGNAL 2
void ConfigurationWindowDialog::dialogHidden()
{
    QMetaObject::activate(this, &staticMetaObject, 2, nullptr);
}

// SIGNAL 3
void ConfigurationWindowDialog::previewLaunchItemsChanged(const QVector<Models::LaunchItem> & _t1)
{
    QMetaObject::activate<void>(this, &staticMetaObject, 3, nullptr, _t1);
}
QT_WARNING_POP
