#include "chartwidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLabel>
#include <limits>

ChartWidget::ChartWidget(DataModel *model, QWidget *parent)
    : QWidget(parent), m_model(model)
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    /* 工具栏 */
    QHBoxLayout *toolbar = new QHBoxLayout();
    m_modeCombo = new QComboBox();
    m_modeCombo->addItem("日视图");
    m_modeCombo->addItem("月视图");
    m_dateEdit = new QDateEdit(QDate::currentDate());
    m_dateEdit->setCalendarPopup(true);
    QPushButton *queryBtn = new QPushButton("查询");
    queryBtn->setStyleSheet("QPushButton { padding: 5px 15px; background-color: #2196F3; color: white; border-radius: 4px; }");

    toolbar->addWidget(new QLabel("模式:"));
    toolbar->addWidget(m_modeCombo);
    toolbar->addWidget(new QLabel("日期:"));
    toolbar->addWidget(m_dateEdit);
    toolbar->addWidget(queryBtn);
    toolbar->addStretch();

    /* 图表视图 */
    m_chart = new QChart();
    m_chart->setTitle("能耗数据分析");
    m_chart->setAnimationOptions(QChart::SeriesAnimations);
    m_chartView = new QChartView(m_chart);
    m_chartView->setRenderHint(QPainter::Antialiasing);

    mainLayout->addLayout(toolbar);
    mainLayout->addWidget(m_chartView);

    connect(queryBtn, &QPushButton::clicked, [this]() {
        if(m_modeCombo->currentIndex() == 0)
            onQueryDaily();
        else
            onQueryMonthly();
    });
}

void ChartWidget::onQueryDaily()
{
    showDailyChart(m_dateEdit->date());
}

void ChartWidget::onQueryMonthly()
{
    QDate date = m_dateEdit->date();
    showMonthlyChart(date.year(), date.month());
}

void ChartWidget::showDailyChart(const QDate &date)
{
    m_chart->removeAllSeries();
    /* 移除旧坐标轴 */
    for(QAbstractAxis *axis : m_chart->axes())
        m_chart->removeAxis(axis);

    QList<SensorData> data = m_model->queryDailyData(date);
    if(data.isEmpty()) {
        m_chart->setTitle(QString("%1 无可用数据").arg(date.toString("yyyy-MM-dd")));
        return;
    }

    QLineSeries *powerSeries = new QLineSeries();
    powerSeries->setName("功率 (W)");

    QLineSeries *voltageSeries = new QLineSeries();
    voltageSeries->setName("电压 (V)");

    qint64 minX = std::numeric_limits<qint64>::max();
    qint64 maxX = std::numeric_limits<qint64>::min();
    double minY = std::numeric_limits<double>::max();
    double maxY = std::numeric_limits<double>::lowest();

    for(int i = 0; i < data.size(); i++) {
        if(!data[i].timestamp.isValid()) {
            continue;
        }

        qreal x = data[i].timestamp.toMSecsSinceEpoch();
        powerSeries->append(x, data[i].power);
        voltageSeries->append(x, data[i].vrms);

        if(x < minX) minX = static_cast<qint64>(x);
        if(x > maxX) maxX = static_cast<qint64>(x);

        if(data[i].power < minY) minY = data[i].power;
        if(data[i].vrms < minY) minY = data[i].vrms;
        if(data[i].power > maxY) maxY = data[i].power;
        if(data[i].vrms > maxY) maxY = data[i].vrms;
    }

    if(powerSeries->count() == 0 && voltageSeries->count() == 0) {
        delete powerSeries;
        delete voltageSeries;
        m_chart->setTitle(QString("%1 时间数据无效").arg(date.toString("yyyy-MM-dd")));
        return;
    }

    m_chart->addSeries(powerSeries);
    m_chart->addSeries(voltageSeries);

    QDateTimeAxis *axisX = new QDateTimeAxis();
    axisX->setFormat("HH:mm");
    axisX->setTitleText("时间");
    if(minX == maxX) {
        minX -= 5 * 60 * 1000;
        maxX += 5 * 60 * 1000;
    }
    axisX->setRange(QDateTime::fromMSecsSinceEpoch(minX), QDateTime::fromMSecsSinceEpoch(maxX));
    m_chart->addAxis(axisX, Qt::AlignBottom);
    powerSeries->attachAxis(axisX);
    voltageSeries->attachAxis(axisX);

    QValueAxis *axisY = new QValueAxis();
    axisY->setTitleText("数值");
    if(minY >= maxY) {
        minY -= 1.0;
        maxY += 1.0;
    }
    const double yMargin = qMax(1.0, (maxY - minY) * 0.1);
    axisY->setRange(minY - yMargin, maxY + yMargin);
    m_chart->addAxis(axisY, Qt::AlignLeft);
    powerSeries->attachAxis(axisY);
    voltageSeries->attachAxis(axisY);

    m_chart->setTitle(QString("%1 能耗数据").arg(date.toString("yyyy-MM-dd")));
}

void ChartWidget::showMonthlyChart(int year, int month)
{
    m_chart->removeAllSeries();
    for(QAbstractAxis *axis : m_chart->axes())
        m_chart->removeAxis(axis);

    QList<QPair<QDate, double>> data = m_model->queryMonthlyEnergy(year, month);
    if(data.isEmpty()) {
        m_chart->setTitle(QString("%1年%2月 无可用数据").arg(year).arg(month));
        return;
    }

    QBarSeries *series = new QBarSeries();
    QBarSet *set = new QBarSet("日用电量 (kWh)");
    QStringList categories;
    double maxKwh = 0.0;

    for(const auto &pair : data) {
        *set << pair.second;
        categories << pair.first.toString("dd");
        if(pair.second > maxKwh) {
            maxKwh = pair.second;
        }
    }

    series->append(set);
    m_chart->addSeries(series);

    QBarCategoryAxis *axisX = new QBarCategoryAxis();
    axisX->append(categories);
    axisX->setTitleText("日期");
    m_chart->addAxis(axisX, Qt::AlignBottom);
    series->attachAxis(axisX);

    QValueAxis *axisY = new QValueAxis();
    axisY->setTitleText("用电量 (kWh)");
    axisY->setRange(0.0, qMax(1.0, maxKwh * 1.2));
    m_chart->addAxis(axisY, Qt::AlignLeft);
    series->attachAxis(axisY);

    m_chart->setTitle(QString("%1年%2月 能耗统计").arg(year).arg(month));
}
