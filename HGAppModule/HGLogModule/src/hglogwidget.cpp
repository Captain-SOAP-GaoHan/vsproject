#include "hglogwidget.h"
#include <QHeaderView>
#include "common.h"
#include <fstream>
#include <algorithm>
#include <QMessageBox>
#include <QTextDocument>
#include <QTextCursor>
#include <QTextCharFormat>
#include <QtConcurrent>
#include <QProgressDialog>
#include <QApplication>


HGLogWidget::HGLogWidget(std::string lang,QWidget *parent) : QWidget(parent),
m_lang(lang),
m_curDisplayIndex(-1),
m_searchResultPageSize(100),  // 每页显示100条
m_searchResultCurrentPage(0),
m_isSearching(false)
{
    RWDb::writeAuditTrailLog(loadTranslation(m_lang,"Enter")+loadTranslation(m_lang,"Log"));
    m_auditLogTableNames = RWDb::getAllAuditLogTables();
    m_searchCondition.Clear();

    m_layout=new QGridLayout();
    this->setLayout(m_layout);

    m_inputsearchConditionW=NULL;
    m_inputsearchConditionW=new HGInputSearchConditionWidget(HG_MAX_SEARCH_RANGE,m_lang);
    connect(m_inputsearchConditionW,SIGNAL(signalKeyWord(QString)),this,SLOT(slotKeyWord(QString)));
    connect(m_inputsearchConditionW,SIGNAL(signalTimeFrom(QString)),this,SLOT(slotTimeFrom(QString)));
    connect(m_inputsearchConditionW,SIGNAL(signalTimeTo(QString)),this,SLOT(slotTimeTo(QString)));
    connect(m_inputsearchConditionW,SIGNAL(signalSearch()),this,SLOT(slotSearch()));
    connect(m_inputsearchConditionW,SIGNAL(signalClearSearch()),this,SLOT(slotClearSearch()));

    m_manipulateGroup=new QGroupBox(QString::fromStdString(loadTranslation(m_lang,"manipulate")));//"操作");
    m_manipulateGroup->setStyleSheet("QGroupBox { font-size: 12pt; font-weight:bold;}");
    m_manipulateLayout=new QGridLayout();

    // m_exportLabel=new HGQLabel(false,getPath("/resources/V1/@1xiconPark-export 1.png"));
    m_pageLabel=new QLabel("第"+QString::number(m_curDisplayIndex)+"页");
    m_saveLabel=new HGQLabel(false,getPath("/resources/V1/@1xmb-save 1.png")); 
    m_nextLabel=new HGQLabel(false,getPath("/resources/V1/@1xze-arrow 1.png")); 
    m_preLabel=new HGQLabel(false,getPath("/resources/V1/@1xze-arrow-left 1.png")); 
    connect(m_saveLabel,SIGNAL(leftClicked()),this,SLOT(slotSaveSearchLog()));
    connect(m_nextLabel,SIGNAL(leftClicked()),this,SLOT(slotNext()));
    connect(m_preLabel,SIGNAL(leftClicked()),this,SLOT(slotPre()));

    m_tableW=new QTableWidget(0,3);
    QStringList headers={"时间",/*,"通道","采样电位","日志类型",*/"日志内容","操作员"};
    m_tableW->setHorizontalHeaderLabels(headers);
    m_tableW->horizontalHeader()->setSectionResizeMode(QHeaderView::Stretch);
    m_tableW->verticalHeader()->setSectionResizeMode(QHeaderView::ResizeToContents);
    m_tableW->setVerticalScrollBarPolicy(Qt::ScrollBarAsNeeded);
    m_tableW->resizeRowsToContents();
    m_tableW->setEditTriggers(QAbstractItemView::NoEditTriggers);
    
    m_logTypeLabel=new QLabel(QString::fromStdString(loadTranslation(m_lang,"LogType")));//"日志类型");
    m_logTypeComboBox=new QComboBox();
    m_logTypeComboBox->addItems({QString::fromStdString(loadTranslation(m_lang,"AuditTrail")),
                                 QString::fromStdString(loadTranslation(m_lang,"RunLog"))});
    m_logTypeComboBox->setCurrentIndex(0);
    connect(m_logTypeComboBox,SIGNAL(currentIndexChanged(int)),this,SLOT(slotLogTypeChanged(int)));
    slotLogTypeChanged(0);

    // m_manipulateLayout->addWidget(m_exportLabel,0,1);
    m_manipulateLayout->addWidget(m_saveLabel,0,2);
    m_manipulateLayout->addWidget(m_preLabel,0,3);
    m_manipulateLayout->addWidget(m_nextLabel,0,4);
    m_manipulateLayout->addWidget(m_pageLabel,0,5);
    m_manipulateLayout->addWidget(m_tableW,1,0,1,10);
    m_manipulateGroup->setLayout(m_manipulateLayout);

    m_layout->addWidget(m_inputsearchConditionW,0,1,1,3);
    m_layout->addWidget(m_logTypeLabel,0,6,1,1);
    m_layout->addWidget(m_logTypeComboBox,0,7,1,1);
    m_layout->addWidget(m_manipulateGroup,1,1,1,15);
    fnReadDB("");
}

bool HGLogWidget::closeWindow()
{
    if (m_inputsearchConditionW){
        if (m_inputsearchConditionW->closeWindow()){
            SAFE_DELETE(m_inputsearchConditionW);
        }
    }
    return true;
}
HGLogWidget::~HGLogWidget()
{
    
}
void HGLogWidget::slotNext(){
    if (m_isSearching) {
        // 搜索模式下的分页
        int totalPages = (m_searchResults.size() + m_searchResultPageSize - 1) / m_searchResultPageSize;
        if (m_searchResultCurrentPage < totalPages - 1) {
            m_searchResultCurrentPage++;
            displaySearchResults();
        } else {
            QMessageBox::warning(this, QString::fromStdString(HG_DEVICE_NAME),
                             "已经是最后一页");
        }
        return;
    }
    
    // 普通模式下的分页
    if (m_curDisplayIndex < 0) return;
    if (m_curDisplayIndex < int(m_auditLogTableNames.size())-1) m_curDisplayIndex++;
    else {
        QMessageBox::warning(this, QString::fromStdString(HG_DEVICE_NAME),
                         "已经是最后一页");
        m_curDisplayIndex=m_auditLogTableNames.size()-1;
    }
    std::string dbName=m_auditLogTableNames[m_curDisplayIndex];
    fnReadDB(dbName);
}
void HGLogWidget::slotPre(){
    if (m_isSearching) {
        // 搜索模式下的分页
        if (m_searchResultCurrentPage > 0) {
            m_searchResultCurrentPage--;
            displaySearchResults();
        } else {
            QMessageBox::warning(this, QString::fromStdString(HG_DEVICE_NAME),
                             "已经是第一页");
        }
        return;
    }
    
    // 普通模式下的分页
    if (m_curDisplayIndex < 0) {
        QMessageBox::warning(this, QString::fromStdString(HG_DEVICE_NAME),
                         "已经是第一页");
        m_curDisplayIndex=0;
    } else {
        m_curDisplayIndex--;
    }
    std::string dbName=m_auditLogTableNames[m_curDisplayIndex];
    fnReadDB(dbName);
}
int HGLogWidget::getTableNameIndex(const std::string &tableName){
    for (int i=0;i<int(m_auditLogTableNames.size());i++){
        if (m_auditLogTableNames[i] == tableName) {
            m_curDisplayIndex = i;
            break;
        }
    }
    if (tableName=="") m_curDisplayIndex=m_auditLogTableNames.size()-1;
    return m_curDisplayIndex;
}

bool HGLogWidget::matchesTimeRange(const std::string& timeStr) {
    if (m_searchCondition.timeRangeFrom == "" && m_searchCondition.timeRangeTo == "") {
        return true;
    }
    
    HGExactTime testTimer = HGExactTime::currentTime();
    TIME_STRUECT timeS;
    decodeStandardTime(timeStr, timeS);
    testTimer.tm_year = timeS.year; 
    testTimer.tm_mon = timeS.month; 
    testTimer.tm_mday = timeS.day; 
    
    if (m_searchCondition.timeRangeFrom != "" && testTimer < m_searchCondition.timeFrom)
        return false;
    if (m_searchCondition.timeRangeTo != "" && testTimer > m_searchCondition.timeTo)
        return false;
    
    return true;
}

bool HGLogWidget::matchesSearchCondition(const std::map<std::string,std::string>& logEntry) {
    // 检查时间范围
    auto timeIt = logEntry.find("Time");
    if (timeIt != logEntry.end()) {
        if (!matchesTimeRange(timeIt->second)) {
            return false;
        }
    }
    
    // 检查关键词
    if (m_searchCondition.key != "") {
        bool found = false;
        std::string keyword = m_searchCondition.key;
        
        // 转换为小写进行不区分大小写的搜索
        std::string lowerKeyword = keyword;
        std::transform(lowerKeyword.begin(), lowerKeyword.end(), lowerKeyword.begin(), ::tolower);
        
        for (const auto& field : {"Time", "Operator", "LogContent"}) {
            auto it = logEntry.find(field);
            if (it != logEntry.end()) {
                std::string lowerValue = it->second;
                std::transform(lowerValue.begin(), lowerValue.end(), lowerValue.begin(), ::tolower);
                if (lowerValue.find(lowerKeyword) != std::string::npos) {
                    found = true;
                    break;
                }
            }
        }
        
        if (!found) return false;
    }
    
    return true;
}

void HGLogWidget::performGlobalSearch() {
    m_searchResults.clear();
    m_searchResultCurrentPage = 0;
    
    // 创建进度对话框
    QProgressDialog progress(QString::fromStdString(loadTranslation(m_lang,"Searching")), 
                            QString::fromStdString(loadTranslation(m_lang,"Cancel")), 
                            0, m_auditLogTableNames.size(), this);
    progress.setWindowModality(Qt::WindowModal);
    progress.setMinimumDuration(0);
    
    // 从最新的表开始搜索
    for (int i = int(m_auditLogTableNames.size()) - 1; i >= 0; i--) {
        progress.setValue(m_auditLogTableNames.size() - 1 - i);
        QApplication::processEvents();
        
        if (progress.wasCanceled()) {
            break;
        }
        
        const std::string& tableName = m_auditLogTableNames[i];
        
        // 先检查表中的时间范围是否可能匹配（优化：根据表名快速筛选）
        // 表名格式: AuditTrailLog_YYYYMMDD
        if (m_searchCondition.timeRangeFrom != "" || m_searchCondition.timeRangeTo != "") {
            size_t pos = tableName.find_last_of('_');
            if (pos != std::string::npos) {
                std::string tableDate = tableName.substr(pos + 1);
                if (tableDate.length() == 8) {
                    int tableYear = atoi(tableDate.substr(0, 4).c_str());
                    int tableMonth = atoi(tableDate.substr(4, 2).c_str());
                    int tableDay = atoi(tableDate.substr(6, 2).c_str());
                    
                    HGExactTime tableTime = HGExactTime::currentTime();
                    tableTime.tm_year = tableYear;
                    tableTime.tm_mon = tableMonth;
                    tableTime.tm_mday = tableDay;
                    
                    // 如果表的时间早于搜索起始时间，跳过（因为表是按时间倒序的）
                    if (m_searchCondition.timeRangeFrom != "") {
                        HGExactTime fromTime = m_searchCondition.timeFrom;
                        fromTime.tm_hour = 0;
                        fromTime.tm_min = 0;
                        fromTime.tm_sec = 0;
                        if (tableTime < fromTime) {
                            continue;
                        }
                    }
                    
                    // 如果表的时间晚于搜索结束时间，继续检查（可能包含匹配的数据）
                    if (m_searchCondition.timeRangeTo != "") {
                        HGExactTime toTime = m_searchCondition.timeTo;
                        toTime.tm_hour = 23;
                        toTime.tm_min = 59;
                        toTime.tm_sec = 59;
                        if (tableTime > toTime) {
                            // 表时间晚于搜索结束时间，但可能包含匹配的数据，继续检查
                        }
                    }
                }
            }
        }
        
        // 读取表数据
        std::vector<std::map<std::string,std::string>> loginfos = RWDb::readAuditTrailLog(tableName);
        
        // 筛选匹配的记录
        for (const auto& loginfo : loginfos) {
            if (matchesSearchCondition(loginfo)) {
                LogEntry entry;
                auto it = loginfo.find("Time");
                if (it != loginfo.end()) entry.time = it->second;
                
                it = loginfo.find("LogContent");
                if (it != loginfo.end()) entry.logContent = it->second;
                
                it = loginfo.find("Operator");
                if (it != loginfo.end()) entry.operatorName = it->second;
                
                entry.tableName = tableName;
                m_searchResults.push_back(entry);
            }
        }
    }
    
    progress.setValue(m_auditLogTableNames.size());
    m_isSearching = true;
}

void HGLogWidget::highlightKeyword(QTableWidgetItem* item, const std::string& text, const std::string& keyword) {
    if (keyword.empty() || text.empty()) {
        item->setText(QString::fromStdString(text));
        return;
    }
    
    // 使用HTML高亮关键词
    QString qText = QString::fromStdString(text);
    QString qKeyword = QString::fromStdString(keyword);
    
    // 不区分大小写的高亮
    QString lowerText = qText.toLower();
    QString lowerKeyword = qKeyword.toLower();
    
    QString highlightedText;
    int lastPos = 0;
    int pos = 0;
    
    while ((pos = lowerText.indexOf(lowerKeyword, lastPos)) != -1) {
        // 添加高亮前的文本
        highlightedText += qText.mid(lastPos, pos - lastPos);
        // 添加高亮的关键词
        highlightedText += "<span style='background-color: yellow; color: red; font-weight: bold;'>" 
                        + qText.mid(pos, qKeyword.length()) 
                        + "</span>";
        lastPos = pos + qKeyword.length();
    }
    // 添加剩余文本
    highlightedText += qText.mid(lastPos);
    
    item->setText(highlightedText);
}

void HGLogWidget::displaySearchResults() {
    m_tableW->clearContents();
    m_tableW->setRowCount(0);
    
    if (m_searchResults.empty()) {
        m_pageLabel->setText("第0/0页 (共0条)");
        return;
    }
    
    int totalPages = (m_searchResults.size() + m_searchResultPageSize - 1) / m_searchResultPageSize;
    int startIdx = m_searchResultCurrentPage * m_searchResultPageSize;
    int endIdx = std::min(startIdx + m_searchResultPageSize, (int)m_searchResults.size());
    
    // 禁用更新以提高性能
    m_tableW->setUpdatesEnabled(false);
    
    // 预分配行数
    m_tableW->setRowCount(endIdx - startIdx);
    
    for (int i = startIdx; i < endIdx; i++) {
        int row = i - startIdx;
        const LogEntry& entry = m_searchResults[i];
        
        // 时间列
        QTableWidgetItem* timeItem = new QTableWidgetItem();
        highlightKeyword(timeItem, entry.time, m_searchCondition.key);
        m_tableW->setItem(row, 0, timeItem);
        
        // 日志内容列
        QTableWidgetItem* contentItem = new QTableWidgetItem();
        highlightKeyword(contentItem, entry.logContent, m_searchCondition.key);
        m_tableW->setItem(row, 1, contentItem);
        
        // 操作员列
        QTableWidgetItem* operatorItem = new QTableWidgetItem();
        highlightKeyword(operatorItem, entry.operatorName, m_searchCondition.key);
        m_tableW->setItem(row, 2, operatorItem);
    }
    
    m_tableW->setUpdatesEnabled(true);
    
    // 更新页码显示
    m_pageLabel->setText(QString("第%1/%2页 (共%3条)")
                        .arg(m_searchResultCurrentPage + 1)
                        .arg(totalPages)
                        .arg(m_searchResults.size()));
}

void HGLogWidget::fnReadDB(const std::string &tableName){
    m_tableW->setRowCount(0);
    HGExactTime start,end,start1,end1;
    std::vector<std::map<std::string,std::string>> loginfos;
    m_tableW->setUpdatesEnabled(false);  // 禁用更新
    switch (m_logTypeComboBox->currentIndex()){
        case 0:
        {
            const int MAXROW = 1000;
            m_tableW->setRowCount(MAXROW);
            start =HGExactTime::currentTime();
            int auditTrailLogCount=RWDb::readAuditTrailLogCount(tableName);
            if (auditTrailLogCount > 10000){
                if (m_searchCondition.isInit()){
                    QMessageBox::warning(this, QString::fromStdString(HG_DEVICE_NAME),
                                     QString::fromStdString(loadTranslation(m_lang,"TooManagLogFiles")));
                    return;
                }
            }
            loginfos=RWDb::readAuditTrailLog(tableName);
            getTableNameIndex(tableName);
            m_pageLabel->setText("第"+QString::number(m_curDisplayIndex+1)+"页");
            int traillogIndex = 0;
            m_tableW->setRowCount(MAXROW > int(loginfos.size()) ? MAXROW : int(loginfos.size()));
            for (int i =int(loginfos.size())-1;i>=0;i--){
                if (!m_searchCondition.isInit()){
                    std::string timeStr = loginfos[i]["Time"];
                    HGExactTime testTimer = HGExactTime::currentTime();
                    TIME_STRUECT timeS;
                    decodeStandardTime(timeStr, timeS);
                    testTimer.tm_year = timeS.year; 
                    testTimer.tm_mon = timeS.month; 
                    testTimer.tm_mday = timeS.day; 
                    if (testTimer < m_searchCondition.timeFrom)
                        continue;
                    if (testTimer > m_searchCondition.timeTo)
                        continue;
                    
                    if (m_searchCondition.key!=""){
                        if (!(loginfos[i]["Time"].find(m_searchCondition.key)!=std::string::npos
                            ||loginfos[i]["Operator"].find(m_searchCondition.key)!=std::string::npos
                            ||loginfos[i]["LogContent"].find(m_searchCondition.key)!=std::string::npos)){
                            continue;
                        }
                    }
                }
                for (auto info:loginfos[i]){
                    int nameColIndex=m_logContentMap[info.first];
                    if (nameColIndex<0||nameColIndex>=m_tableW->columnCount())
                        continue;
                    m_tableW->setItem(traillogIndex,nameColIndex,new QTableWidgetItem(QString::fromStdString(info.second)));
                }
                traillogIndex++;
            }
            break;
        }
        case 1:
        {
            std::vector<FileInfo> fileList;
            HGGetFilesNoBytes("/app/log/",".log",fileList);
            // printf("log count:%d\n",int(fileList.size()));
            // 按创建时间排序（从旧到新）
            std::sort(fileList.begin(), fileList.end(), [](const FileInfo& a, const FileInfo& b) {
                return a.createtime < b.createtime;
            });
            bool beyondMaxFileCount=false;
            if (fileList.size() > 100){
                if (m_searchCondition.isInit()){
                    beyondMaxFileCount=true;
                    QMessageBox::warning(this, QString::fromStdString(HG_DEVICE_NAME),
                                     QString::fromStdString(loadTranslation(m_lang,"TooManagLogFiles")));
                    return;
                }
            }
            // printf("search fileList\n");
            for (int i = int(fileList.size()-1); i < int(fileList.size()); i++)
            {
                if (beyondMaxFileCount)
                {
                    int timepos = fileList[i].filename.find_last_of("/");
                    std::string filename = fileList[i].filename.substr(timepos + 1, fileList[i].filename.length() - timepos - 1);
                    timepos = filename.find_first_of("_");
                    std::string timestr = filename.substr(0, timepos);
                    HGExactTime testTimer = HGExactTime::currentTime();
                    testTimer.tm_year = atoi(timestr.substr(0, 4).c_str());
                    testTimer.tm_mon = atoi(timestr.substr(4, 2).c_str());
                    testTimer.tm_mday = atoi(timestr.substr(6, 2).c_str());

                    if (testTimer < m_searchCondition.timeFrom)
                        continue;
                    if (testTimer > m_searchCondition.timeTo)
                        continue;
                }
                std::ifstream file(fileList[i].filename); // 打开文件
                if (!file.is_open())
                { // 检查文件是否成功打开
                    // std::cerr << "无法打开文件: " << filename << std::endl;
                    continue;
                }

                std::string line;
                while (std::getline(file, line))
                {                                   // 逐行读取文件
                    if (m_searchCondition.key.length()>0){
                        if (line.find(m_searchCondition.key)==std::string::npos &&
                            GlobalSingleton::instance().getSystemInfo("loginName").find(m_searchCondition.key)!=std::string::npos)
                            continue;
                    } 
                    m_tableW->insertRow(m_tableW->rowCount());
                    int pos=line.find_first_of(">");
                    m_tableW->setItem(m_tableW->rowCount()-1, 0, new QTableWidgetItem(QString::fromStdString(line.substr(0,pos-1))));
                    m_tableW->setItem(m_tableW->rowCount()-1, 1, new QTableWidgetItem(QString::fromStdString(line.substr(pos+1,line.length()-pos-1))));
                    m_tableW->setItem(m_tableW->rowCount()-1, 2, new QTableWidgetItem(QString::fromStdString(GlobalSingleton::instance().getSystemInfo("loginName"))));
                }

                file.close(); // 关闭文件
            }
            break;
        }
        default:{
            break;
        }
    }
    m_tableW->setUpdatesEnabled(true);   // 恢复更新
}
void HGLogWidget::slotLogTypeChanged(int index){
    m_tableW->clear();
    m_tableW->setRowCount(0);
    m_logContentMap["Time"]=0;
    m_logContentMap["LogContent"]=1;
    m_logContentMap["Operator"]=2;
    
    // 重置搜索状态
    m_isSearching = false;
    m_searchResults.clear();
    m_searchResultCurrentPage = 0;
    
    switch (index){
        case 0:{
        QStringList headers={QString::fromStdString(loadTranslation(m_lang,"Time")),
                             QString::fromStdString(loadTranslation(m_lang,"LogContent")),
                             QString::fromStdString(loadTranslation(m_lang,"Operator"))};
        m_tableW->setColumnCount(headers.size());
        m_tableW->setHorizontalHeaderLabels(headers);
        m_tableW->horizontalHeaderItem(0)->setToolTip("Time");
        m_tableW->horizontalHeaderItem(1)->setToolTip("LogContent");
        m_tableW->horizontalHeaderItem(2)->setToolTip("Operator");
        break;
        }
        case 1:{
        QStringList headers1={QString::fromStdString(loadTranslation(m_lang,"Time")),
                                // "通道","采样电位","日志类型",
                                QString::fromStdString(loadTranslation(m_lang,"LogContent")),
                                QString::fromStdString(loadTranslation(m_lang,"Operator"))};
        m_tableW->setColumnCount(headers1.size());
        m_tableW->setHorizontalHeaderLabels(headers1);
        m_tableW->horizontalHeaderItem(0)->setToolTip("Time");
        m_tableW->horizontalHeaderItem(1)->setToolTip("LogContent");
        m_tableW->horizontalHeaderItem(2)->setToolTip("Operator");
        break;
        }
        default:
        break;
    }
    fnReadDB("");
}
void HGLogWidget::slotKeyWord(QString text){
    m_searchCondition.key=text.toStdString();
}
void HGLogWidget::slotTimeFrom(QString text){
    m_searchCondition.timeRangeFrom=text.toStdString();
    m_searchCondition.timeFrom=HGExactTime::currentTime();
    m_searchCondition.timeFrom.tm_year = atoi(m_searchCondition.timeRangeFrom.substr(0, 4).c_str());
    m_searchCondition.timeFrom.tm_mon = atoi(m_searchCondition.timeRangeFrom.substr(4, 2).c_str());
    m_searchCondition.timeFrom.tm_mday = atoi(m_searchCondition.timeRangeFrom.substr(6, 2).c_str());
    m_searchCondition.timeFrom.tm_hour = 0;
    m_searchCondition.timeFrom.tm_min = 0;
    m_searchCondition.timeFrom.tm_sec = 0;

}
void HGLogWidget::slotTimeTo(QString text){
    m_searchCondition.timeRangeTo=text.toStdString();
    m_searchCondition.timeTo=HGExactTime::currentTime();
    m_searchCondition.timeTo.tm_year = atoi(m_searchCondition.timeRangeTo.substr(0, 4).c_str());
    m_searchCondition.timeTo.tm_mon = atoi(m_searchCondition.timeRangeTo.substr(4, 2).c_str());
    m_searchCondition.timeTo.tm_mday = atoi(m_searchCondition.timeRangeTo.substr(6, 2).c_str());
    m_searchCondition.timeTo.tm_hour = 23;
    m_searchCondition.timeTo.tm_min = 59;
    m_searchCondition.timeTo.tm_sec = 59;
}
void HGLogWidget::slotSearch(){
    if (m_logTypeComboBox->currentIndex() != 0) {
        // 运行日志模式，使用原来的方式
        m_tableW->setRowCount(0);
        fnReadDB(m_auditLogTableNames[m_curDisplayIndex]);
        return;
    }
    
    // 审计日志模式，执行全局搜索
    performGlobalSearch();
    displaySearchResults();
}
void HGLogWidget::slotClearSearch(){ 
    m_searchCondition.Clear();
    m_isSearching = false;
    m_searchResults.clear();
    m_searchResultCurrentPage = 0;
    fnReadDB(m_auditLogTableNames[m_curDisplayIndex]);
}
void HGLogWidget::slotSaveSearchLog(){
    if (m_tableW->rowCount()==0){
        QMessageBox::warning(this, QString::fromStdString(HG_DEVICE_NAME),
                             QString::fromStdString(loadTranslation(m_lang,"NoData")));
        return;
    }

    QDialog dialog(this);
    dialog.setWindowTitle(QString::fromStdString(loadTranslation(m_lang,"InputSaveName")));
    dialog.setWindowModality(Qt::ApplicationModal);
    QLabel* saveLabel=new QLabel(QString::fromStdString(loadTranslation(m_lang,"LogSaveType")));
    QComboBox* saveCombox=new QComboBox();
    saveCombox->addItems({"txt","csv","pdf"});
    enum {
        SAVE_TEXT,
        SAVE_CSV,
        SAVE_PDF
    };
    int logsavetype=SAVE_TEXT;
    connect(saveCombox,&QComboBox::currentTextChanged,[&](QString text){
        if (text=="txt"){
            logsavetype=SAVE_TEXT;
            // saveLabel->setText(QString::fromStdString(loadTranslation(m_lang,"LogSaveName")));
        }else if (text=="csv"){
            logsavetype=SAVE_CSV;
        } else{
            logsavetype=SAVE_PDF;
            // saveLabel->setText(QString::fromStdString(loadTranslation(m_lang,"LogSaveName")));
        }
    });
    QPushButton *okBtn=new QPushButton(QString::fromStdString(loadTranslation(m_lang,"Ok")));
    QPushButton *cancelBtn=new QPushButton(QString::fromStdString(loadTranslation(m_lang,"Cancel")));
    connect(okBtn,&QPushButton::clicked,[&](){
        std::vector<std::map<std::string,std::string>> logList;
        for (int i=0;i<m_tableW->rowCount();i++){
            std::map<std::string,std::string> log;
            for (int j=0;j<m_tableW->columnCount();j++){
                std::string key=m_tableW->horizontalHeaderItem(j)->text().toStdString();
                if (m_tableW->item(i,j)==nullptr) continue;
                // 去除HTML标签
                QString text = m_tableW->item(i,j)->text();
                text.remove(QRegExp("<[^>]*>"));
                log[key]=text.toStdString();
            }
            logList.push_back(log);
        }
        std::string outlogPath=FileConfig::getDirPath()+"/outlog/";
        HGMkDir(outlogPath);
        HGExactTime curTime = HGExactTime::currentTime();
        std::string syncslice = curTime.toStringFromYearToSec();
        std::string logname=outlogPath+syncslice;
        switch (logsavetype){
            case SAVE_TEXT:{
                logname+=".txt";
                saveTableToTxt(logList,logname);
                break;
            }
            case SAVE_CSV:{
                logname+=".csv";
                saveTableToCsv(logList,logname);
                break;
            }
            case SAVE_PDF:{
                logname+=".pdf";
                saveTableToPdf(logList,logname,getPath("/resources/simhei.ttf"));
                break;
            }
            default:{
                break;
            }
        }
        dialog.close();
    });
    connect(cancelBtn,&QPushButton::clicked,[&](){
        dialog.close();
    });
    QGridLayout *layout=new QGridLayout(&dialog);
    layout->addWidget(saveLabel,0,0);
    layout->addWidget(saveCombox,0,1);
    layout->addWidget(okBtn,1,0);
    layout->addWidget(cancelBtn,1,1);
    dialog.setLayout(layout);
    dialog.exec();
}
