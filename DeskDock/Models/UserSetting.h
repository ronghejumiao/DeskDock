#pragma once

#include <QDateTime>
#include <QString>
#include <QUuid>

namespace Models
{
    struct UserSetting
    {
        QUuid id;
        QString settingKey;
        QString settingValue;
        QString settingType;
        QString category;
        QString description;
        QDateTime createdAt;
        QDateTime updatedAt;
    };
}

