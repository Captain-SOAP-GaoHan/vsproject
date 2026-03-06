#ifndef HGLOGWIDGET_H
#define HGLOGWIDGET_H

#include <QWidget>
#include "hgqlabel.h"
#include <QSplitter>
#include <QPushButton>
#include <QTableWidget>
#include <QGroupBox>
#include <QGridLayout>
#include <QComboBox>
#include <QLineEdit>
#include "hginputsearchconditionwidget.h"

// 日志条目结构
struct LogEntry {
    std::string time;
    std::string logContent;
    std::string operatorName;
    std::string tableName;  // 来源表名
};

class HGLogWidget : public QWidget
{
    Q_OBJECT
public:
    explicit HGLogWidget(std::string,QWidget *parent = nullptr);
    bool closeWindow();
    ~HGLogWidget();

signals:

private slots:
    void slotLogTypeChanged(int);
    void slotKeyWord(QString);
    void slotTimeFrom(QString);
    void slotTimeTo(QString);
    void slotSearch();
    void slotSaveSearchLog();
    void slotNext();
    void slotPre();
    void slotClearSearch();

private:
    void fnReadDB(const std::string &tableName);
    int getTableNameIndex(const std::string& dbName);
    
    // 搜索相关函数
    void performGlobalSearch();  // 执行全局搜索
    void displaySearchResults(); // 显示搜索结果（分页）
    void highlightKeyword(QTableWidgetItem* item, const std::string& text, const std::string& keyword);
    bool matchesSearchCondition(const std::map<std::string,std::string>& logEntry);
    bool matchesTimeRange(const std::string& timeStr);
    
    // 异步搜索
    void searchAllTablesAsync();

private:
    QLabel* m_pageLabel;
    HGQLabel *m_saveLabel, *m_exportLabel;
    HGQLabel* m_nextLabel, *m_preLabel;
    QGroupBox *m_manipulateGroup;
    QGridLayout *m_manipulateLayout, *m_layout;
    QLabel* m_logTypeLabel;
    QComboBox* m_logTypeComboBox;
    HGInputSearchConditionWidget* m_inputsearchConditionW;
    QTableWidget* m_tableW;
    std::string m_lang;

    SearchCondition m_searchCondition;
    
    std::map<std::string, int> m_logContentMap;
    int m_curDisplayIndex;
    std::vector<std::string> m_auditLogTableNames;
    
    // 搜索结果相关
    std::vector<LogEntry> m_searchResults;  // 所有搜索结果
    int m_searchResultPageSize;             // 每页显示条数
    int m_searchResultCurrentPage;          // 当前页码
    bool m_isSearching;                     // 是否处于搜索模式
};

#endif // HGLOGWIDGET_H
