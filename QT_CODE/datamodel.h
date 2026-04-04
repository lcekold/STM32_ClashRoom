#ifndef DATAMODEL_H
#define DATAMODEL_H

#include <QObject>
#include <QDateTime>
#include <QSqlDatabase>
#include <QList>

/* 传感器数据结构 */
struct SensorData {
    double temp   = 0;   // 温度
    double humi   = 0;   // 湿度
    double smoke  = 0;   // 烟雾浓度
    double vrms   = 0;   // 电压有效值
    double irms   = 0;   // 电流有效值
    double power  = 0;   // 有功功率
    double pf     = 0;   // 功率因数
    double freq   = 0;   // 频率
    double kwh    = 0;   // 累计电能
    int fan       = 0;   // 风扇状态
    int buzzer    = 0;   // 蜂鸣器状态
    QDateTime timestamp;
};

/* 数据模型 —— 管理传感器数据与历史记录 */
class DataModel : public QObject
{
    Q_OBJECT
public:
    explicit DataModel(QObject *parent = nullptr);
    ~DataModel();

    /* 初始化SQLite数据库 */
    bool initDatabase();

    /* 存储一条传感器数据记录 */
    void saveSensorData(const SensorData &data);

    /* 查询某日能耗数据 */
    QList<SensorData> queryDailyData(const QDate &date);

    /* 查询某月能耗数据（每天汇总） */
    QList<QPair<QDate, double>> queryMonthlyEnergy(int year, int month);

    /* 获取最新的传感器数据 */
    SensorData currentData() const { return m_currentData; }
    void setCurrentData(const SensorData &data);

signals:
    void dataUpdated(const SensorData &data);

private:
    QSqlDatabase m_db;
    SensorData m_currentData;
};

#endif // DATAMODEL_H
