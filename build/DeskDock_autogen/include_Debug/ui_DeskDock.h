/********************************************************************************
** Form generated from reading UI file 'DeskDock.ui'
**
** Created by: Qt User Interface Compiler version 6.10.2
**
** WARNING! All changes made in this file will be lost when recompiling UI file!
********************************************************************************/

#ifndef UI_DESKDOCK_H
#define UI_DESKDOCK_H

#include <QtCore/QVariant>
#include <QtWidgets/QApplication>
#include <QtWidgets/QMainWindow>
#include <QtWidgets/QMenuBar>
#include <QtWidgets/QStatusBar>
#include <QtWidgets/QToolBar>
#include <QtWidgets/QWidget>

QT_BEGIN_NAMESPACE

class Ui_DeskDockClass
{
public:
    QMenuBar *menuBar;
    QToolBar *mainToolBar;
    QWidget *centralWidget;
    QStatusBar *statusBar;

    void setupUi(QMainWindow *DeskDockClass)
    {
        if (DeskDockClass->objectName().isEmpty())
            DeskDockClass->setObjectName("DeskDockClass");
        DeskDockClass->resize(600, 400);
        menuBar = new QMenuBar(DeskDockClass);
        menuBar->setObjectName("menuBar");
        DeskDockClass->setMenuBar(menuBar);
        mainToolBar = new QToolBar(DeskDockClass);
        mainToolBar->setObjectName("mainToolBar");
        DeskDockClass->addToolBar(mainToolBar);
        centralWidget = new QWidget(DeskDockClass);
        centralWidget->setObjectName("centralWidget");
        DeskDockClass->setCentralWidget(centralWidget);
        statusBar = new QStatusBar(DeskDockClass);
        statusBar->setObjectName("statusBar");
        DeskDockClass->setStatusBar(statusBar);

        retranslateUi(DeskDockClass);

        QMetaObject::connectSlotsByName(DeskDockClass);
    } // setupUi

    void retranslateUi(QMainWindow *DeskDockClass)
    {
        DeskDockClass->setWindowTitle(QCoreApplication::translate("DeskDockClass", "DeskDock", nullptr));
    } // retranslateUi

};

namespace Ui {
    class DeskDockClass: public Ui_DeskDockClass {};
} // namespace Ui

QT_END_NAMESPACE

#endif // UI_DESKDOCK_H
