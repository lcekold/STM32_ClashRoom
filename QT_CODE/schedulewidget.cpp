#include "schedulewidget.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QFileDialog>
#include <QFile>
#include <QTextStream>
#include <QMessageBox>
#include <QHeaderView>

ScheduleWidget::ScheduleWidget(QWidget *parent) : QWidget(parent)
{
    QVBoxLayout *mainLayout = new QVBoxLayout(this);

    /* 工具栏 */
    QHBoxLayout *toolbar = new QHBoxLayout();
    m_importBtn = new QPushButton("导入课表 (CSV)");
    m_importBtn->setStyleSheet("QPushButton { padding: 8px 20px; background-color: #4CAF50; color: white; border-radius: 4px; font-size: 14px; }");
    m_statusLabel = new QLabel("请导入CSV格式的课表文件");
    toolbar->addWidget(m_importBtn);
    toolbar->addWidget(m_statusLabel);
    toolbar->addStretch();

    /* 课表表格 */
    m_table = new QTableWidget(0, 8);
    m_table->setHorizontalHeaderLabels({"时间", "周一", "周二", "周三", "周四", "周五", "周六", "周日"});
    m_table->horizontalHeader()->setStretchLastSection(true);
    m_table->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_table->setStyleSheet("QTableWidget { font-size: 14px; } "
                           "QHeaderView::section { background-color: #E3F2FD; padding: 5px; font-weight: bold; }");

    mainLayout->addLayout(toolbar);
    mainLayout->addWidget(m_table);

    connect(m_importBtn, &QPushButton::clicked, this, &ScheduleWidget::onImportCSV);
}

void ScheduleWidget::onImportCSV()
{
    QString filePath = QFileDialog::getOpenFileName(this, "导入课表", "", "CSV文件 (*.csv);;所有文件 (*)");
    if(!filePath.isEmpty()) {
        loadCSV(filePath);
    }
}

void ScheduleWidget::loadCSV(const QString &filePath)
{
    QFile file(filePath);
    if(!file.open(QIODevice::ReadOnly | QIODevice::Text)) {
        QMessageBox::warning(this, "错误", "无法打开文件: " + filePath);
        return;
    }

    QTextStream in(&file);
    in.setCodec("UTF-8");
    m_table->setRowCount(0);

    bool firstLine = true;
    while(!in.atEnd()) {
        QString line = in.readLine().trimmed();
        if(line.isEmpty()) continue;

        QStringList fields = line.split(",");

        /* 第一行作为表头 */
        if(firstLine) {
            if(fields.size() > 0) {
                m_table->setColumnCount(fields.size());
                m_table->setHorizontalHeaderLabels(fields);
            }
            firstLine = false;
            continue;
        }

        int row = m_table->rowCount();
        m_table->insertRow(row);
        for(int col = 0; col < fields.size() && col < m_table->columnCount(); col++) {
            m_table->setItem(row, col, new QTableWidgetItem(fields[col].trimmed()));
        }
    }

    file.close();
    m_statusLabel->setText(QString("已导入课表，共 %1 行").arg(m_table->rowCount()));
}
