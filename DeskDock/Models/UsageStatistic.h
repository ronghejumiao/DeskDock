#pragma once

#include <QDate>
#include <QDateTime>
#include <QUuid>

namespace Models
{
    struct UsageStatistic
    {
        QUuid id;
        QUuid launchItemId;
        QDate launchDate;
        int launchCount = 0;
        qint64 totalUsageTime = 0;
        QDateTime lastLaunchedAt;
    };
}

