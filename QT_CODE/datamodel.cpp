#include "datamodel.h"
#include <QCoreApplication>
#include <QDir>
#include <QFileInfo>
#include <QSqlQuery>
#include <QSqlError>
#include <QDebug>

namespace {
QString findWorkspaceQtDb(const QString &startDir)
{
    QDir dir(startDir);
    for(int depth = 0; depth < 8; ++depth) {
        const QString candidate = dir.absoluteFilePath("QT_CODE/clashroom.db");
        if(QFileInfo::exists(candidate)) {
            return QFileInfo(candidate).absoluteFilePath();
        }
        if(!dir.cdUp()) {
            break;
        }
    }
    return QString();
}
}

DataModel::DataModel(QObject *parent) : QObject(parent)
{
    initDatabase();
}

DataModel::~DataModel()
{
    if(m_db.isOpen())
        m_db.close();
}

bool DataModel::initDatabase()
{
    m_db = QSqlDatabase::addDatabase("QSQLITE");

    const QString appDir = QCoreApplication::applicationDirPath();
    QString dbPath = findWorkspaceQtDb(appDir);

    if(dbPath.isEmpty()) {
        dbPath = findWorkspaceQtDb(QDir::currentPath());
    }

    if(dbPath.isEmpty()) {
        const QString localDb = QDir(appDir).absoluteFilePath("clashroom.db");
        if(QFileInfo::exists(localDb)) {
            dbPath = QFileInfo(localDb).absoluteFilePath();
        }
    }

    if(dbPath.isEmpty()) {
        dbPath = QDir(appDir).absoluteFilePath("clashroom.db");
    }

    m_db.setDatabaseName(dbPath);

    if(!m_db.open()) {
        qWarning() << "数据库打开失败:" << m_db.lastError().text();
        return false;
    }

    qInfo() << "使用数据库:" << QFileInfo(dbPath).absoluteFilePath();

    QSqlQuery query;
    query.exec("CREATE TABLE IF NOT EXISTS sensor_data ("
               "id INTEGER PRIMARY KEY AUTOINCREMENT,"
               "timestamp DATETIME DEFAULT CURRENT_TIMESTAMP,"
               "temp REAL, humi REAL, smoke REAL,"
               "vrms REAL, irms REAL, power REAL,"
               "pf REAL, freq REAL, kwh REAL,"
               "fan INTEGER, buzzer INTEGER)");

    return true;
}

void DataModel::saveSensorData(const SensorData &data)
{
    QSqlQuery query;
    query.prepare("INSERT INTO sensor_data (temp,humi,smoke,vrms,irms,power,pf,freq,kwh,fan,buzzer) "
                  "VALUES (?,?,?,?,?,?,?,?,?,?,?)");
    query.addBindValue(data.temp);
    query.addBindValue(data.humi);
    query.addBindValue(data.smoke);
    query.addBindValue(data.vrms);
    query.addBindValue(data.irms);
    query.addBindValue(data.power);
    query.addBindValue(data.pf);
    query.addBindValue(data.freq);
    query.addBindValue(data.kwh);
    query.addBindValue(data.fan);
    query.addBindValue(data.buzzer);
    query.exec();
}

void DataModel::setCurrentData(const SensorData &data)
{
    m_currentData = data;
    m_currentData.timestamp = QDateTime::currentDateTime();
    saveSensorData(m_currentData);
    emit dataUpdated(m_currentData);
}

QList<SensorData> DataModel::queryDailyData(const QDate &date)
{
    QList<SensorData> result;
    QSqlQuery query;
    query.prepare("SELECT * FROM sensor_data WHERE date(timestamp) = ? ORDER BY timestamp ASC");
    query.addBindValue(date.toString("yyyy-MM-dd"));
    query.exec();

    while(query.next()) {
        SensorData d;
        const QVariant tsValue = query.value("timestamp");
        d.timestamp = tsValue.toDateTime();
        if(!d.timestamp.isValid()) {
            const QString tsText = tsValue.toString();
            d.timestamp = QDateTime::fromString(tsText, "yyyy-MM-dd HH:mm:ss");
            if(!d.timestamp.isValid()) {
                d.timestamp = QDateTime::fromString(tsText, Qt::ISODate);
            }
        }
        if(!d.timestamp.isValid()) {
            d.timestamp = QDateTime(date, QTime(0, 0)).addSecs(result.size() * 600);
        }
        d.temp = query.value("temp").toDouble();
        d.humi = query.value("humi").toDouble();
        d.smoke = query.value("smoke").toDouble();
        d.vrms = query.value("vrms").toDouble();
        d.irms = query.value("irms").toDouble();
        d.power = query.value("power").toDouble();
        d.pf = query.value("pf").toDouble();
        d.freq = query.value("freq").toDouble();
        d.kwh = query.value("kwh").toDouble();
        d.fan = query.value("fan").toInt();
        d.buzzer = query.value("buzzer").toInt();
        result.append(d);
    }
    return result;
}

QList<QPair<QDate, double>> DataModel::queryMonthlyEnergy(int year, int month)
{
    QList<QPair<QDate, double>> result;
    QSqlQuery query;
    query.prepare("SELECT date(timestamp) as day, MAX(kwh) - MIN(kwh) as daily_kwh "
                  "FROM sensor_data "
                  "WHERE strftime('%Y', timestamp) = ? AND strftime('%m', timestamp) = ? "
                  "GROUP BY date(timestamp) ORDER BY day");
    query.addBindValue(QString::number(year));
    query.addBindValue(QString("%1").arg(month, 2, 10, QChar('0')));
    query.exec();

    while(query.next()) {
        QDate day = QDate::fromString(query.value("day").toString(), "yyyy-MM-dd");
        double kwh = query.value("daily_kwh").toDouble();
        result.append(qMakePair(day, kwh));
    }
    return result;
}
