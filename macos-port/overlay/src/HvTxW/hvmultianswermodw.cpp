#include "../ftflow_paths.h"
#include "manual_ui261.h"
#include "ft_timing251.h"
#include <cmath>
#include <QSplitter>
/* MSHV MultiAnswerModW
 * Copyright 2018 Hrisimir Hristov, LZ2HV
 * May be used under the terms of the GNU General Public License (GPL)
 */
#include "hvmultianswermodw.h"
#include "../feature_access165.h"
#include "sv5byp_asia.h"
#include "../config.h"
#include <QVBoxLayout>
#include <QGridLayout>
#include <QGroupBox>
#include <QSettings>
#include "../windows251.h"
#include <QPlainTextEdit>
#include <QListWidget>
#include <QDialogButtonBox>
#include <QLabel>
#include <QTabBar>
#include <QTimer>
#include <algorithm>
#include <QPainter>
#include <QDateTime>
#include <QSignalBlocker>
#include <QCryptographicHash>
#include <limits>
#include <QRegularExpression>
#include "../config_str_color.h"
//#include <QtGui>

ListA::ListA(int ident,bool f,QWidget *parent)
        : QTreeView(parent)
{
    list_ident = ident;
    dsty = f;
    setMinimumSize(50,50);
    setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
    //setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Ignored);
    //qDebug()<<this->sizePolicy().horizontalPolicy()<<this->sizePolicy().verticalPolicy();

    setRootIsDecorated(false);

    setModel(&model);
    THvHeader = new QHeaderView(Qt::Horizontal);
    s_auto_sort = 0;
    s_order_1 = Qt::DescendingOrder;
    s_order_3 = Qt::DescendingOrder;
    model.SetValidSortColumns(1,3);
    if (ident==0) connect(THvHeader,SIGNAL(sortIndicatorChanged(int,Qt::SortOrder)),this,SLOT(SortChanged(int,Qt::SortOrder)));

    setHeader(THvHeader);
    setAllColumnsShowFocus(true);  // za da o4ertae delia row

    //setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    if (ident==0)//Queue   for LNow 5 slots no need scrollbar
        setVerticalScrollBarPolicy(Qt::ScrollBarAlwaysOn);

    setSelectionBehavior(QAbstractItemView::SelectRows);

    setDragDropMode(QAbstractItemView::NoDragDrop);//QAbstractItemView::InternalMove
    setDragEnabled (false);
    // setAcceptDrops(true);
    setVerticalScrollMode(QAbstractItemView::ScrollPerItem);// tova e za na mi6kata whella i dragdrop QAbstractItemView::ScrollPerPixel
    setAutoScroll(false); // s tova tarsi samo v 1 colona i za scroll pri drag

    QPalette PaletteL = palette();
    PaletteL.setColor(QPalette::Shadow, QColor(120,120,120));// zaradi bordera okantovaneto na lista
    setPalette(PaletteL);

    QStringList list_A;
    if (ident==0)//Queue
        list_A <<tr("Call")<<"dB"<<"Rx dB"<<tr("Dist")<<"Grid"<<"Freq"<<"Time"<<"IDrpt"<<"TTry"<<"GinTxT"<<"s"<<"e";
    else
        list_A <<tr("Call")<<"dB"<<"Rx dB"<<"Dist"<<"Grid"<<"Freq"<<"Time"<<"IDrpt"<<"TTry"<<"GinTxT"<<"s"<<"e";

    model.setHorizontalHeaderLabels(list_A);

    THvHeader->setSectionResizeMode(QHeaderView::Fixed);//qt5

    //THvHeader->setResizeMode(2, QHeaderView::Fixed);
    THvHeader->resizeSection(0, 50);//call
    THvHeader->resizeSection(1, 55);//Tx db
    THvHeader->resizeSection(2, 35);//Rx db
    THvHeader->resizeSection(3, 60);//Dist
    THvHeader->resizeSection(4, 50);//Grid

    if (ident==0)//Queue
        THvHeader->resizeSection(5, 55);//Freq
    else  // Now
        THvHeader->resizeSection(5, 60);//Freq

    THvHeader->resizeSection(6, 50);//Time
    THvHeader->resizeSection(7, 25);//Nrpt
    THvHeader->resizeSection(8, 40);//TTry
    THvHeader->resizeSection(9, 20);//GinTxT
    THvHeader->resizeSection(10, 20);//s
    THvHeader->resizeSection(11, 20);//e

    if (ident==0)//Queue
    {
        //HideSections();
        //THvHeader->resizeSection(0, 50);//call
        THvHeader->hideSection(1);//Tx db
        THvHeader->hideSection(2);//Rx db
        //THvHeader->hideSection(3);//Dist
        THvHeader->hideSection(4);//Grid
        THvHeader->hideSection(5);//Freq
        THvHeader->hideSection(6);//Time
        THvHeader->hideSection(7);//Nrpt
        THvHeader->hideSection(8);//TTry
        THvHeader->hideSection(9);//GinTxT
        THvHeader->hideSection(10);//s
        THvHeader->hideSection(11);//e
    }
    else
    {
        //THvHeader->resizeSection(0, 50);//call
        THvHeader->hideSection(1);//Tx db
        THvHeader->hideSection(2);//Rx db
        THvHeader->hideSection(3);//Dist
        THvHeader->hideSection(4);//Grid
        //THvHeader->hideSection(5);//Freq
        THvHeader->hideSection(6);//Time
        THvHeader->hideSection(7);//Nrpt
        THvHeader->hideSection(8);//TTry
        THvHeader->hideSection(9);//GinTxT
        THvHeader->hideSection(10);//s
        THvHeader->hideSection(11);//e
    }

    THvHeader->setSectionResizeMode(0, QHeaderView::Stretch);//qt5

    m_right_c = new QMenu(this);
    //QAction *ac_spot = new QAction(QPixmap(":pic/spot_dx.png"),"Spot Receiving Text", this);//"Spot DX Cluster" Spot Receiving Text

    QAction *ac_clrall = new QAction(QPixmap(":pic/clr_all.png"),tr("CLR All"), this);
    if (ident==0 || ident==1)//Queue and Now
    {
        QAction *ac_clrsel = new QAction(QPixmap(":pic/clr_sel.png"),tr("CLR Selected"), this);
        m_right_c->addAction(ac_clrsel);
        m_right_c->addAction(ac_clrall);
        connect(ac_clrsel, SIGNAL(triggered()), this, SLOT(DeleteSel()));
    }
    connect(ac_clrall, SIGNAL(triggered()), this, SIGNAL(EmitClear_List()));
    //connect(ac_clrall, SIGNAL(triggered()), this, SLOT(Clear_List()));

    if (ident==0)//ls Queue
    {
        setSelectionMode(QAbstractItemView::ExtendedSelection);
        setSortingEnabled(true);
        connect(&model,SIGNAL(EmitSortEnd()),this,SLOT(HideSections()));//2.57
    }
    else         //ls Now
    {
        setSelectionMode(QAbstractItemView::ExtendedSelection);
    }
    //2.31 false for "\n" jt6m=6 jtms=1
    setUniformRowHeights(true);//2.30 fast wiev
    //qDebug()<<"BBBAutoSortDist="<<ident<<THvHeader->sortIndicatorOrder();
}
ListA::~ListA()
{}
void ListA::SortChanged(int col,Qt::SortOrder ord)
{
    if (col==1) s_order_1 = ord;
    if (col==3) s_order_3 = ord;
    //qDebug()<<s_order_1<<s_order_3;
}
void ListA::SetAutoSort(int i)
{
    s_auto_sort = i;
    if (s_auto_sort==1)//dist
    {
        sortByColumn(3,s_order_3);//move sort inicator
        model.sort(3,s_order_3);
        THvHeader->hideSection(1);
        THvHeader->showSection(3);
    }
    else if (s_auto_sort==2)//snr
    {
        sortByColumn(1,s_order_1);//move sort inicator
        model.sort(1,s_order_1);
        THvHeader->hideSection(3);
        THvHeader->showSection(1);
    }
    else//0 sort off
    {
        //sortByColumn(-1,s_order_1);//Note that not all models support this and may even crash in this case.
        THvHeader->hideSection(1);
        THvHeader->showSection(3);
    }   //qDebug()<<"SetAutoSort"<<s_auto_sort;
}
void ListA::HideSections()
{
    if (s_auto_sort==0 || s_auto_sort==1) THvHeader->hideSection(1);//Tx db
    if (s_auto_sort==2) THvHeader->hideSection(3);//Dist
    THvHeader->hideSection(2);//Rx db
    THvHeader->hideSection(4);//Grid
    THvHeader->hideSection(5);//Freq
    THvHeader->hideSection(6);//Time
    THvHeader->hideSection(7);//Nrpt
    THvHeader->hideSection(8);//TTry
    THvHeader->hideSection(9);//GinTxT
    THvHeader->hideSection(10);//s
    THvHeader->hideSection(11);//e //qDebug()<<"HideSections"<<s_auto_sort;
}
void ListA::SetFont(QFont f)
{
    setFont(f);
    THvHeader->setFont(f);
}
void ListA::AutoSortDist(int i)
{
    if (i==1) model.sort(i,s_order_1);
    if (i==3) model.sort(i,s_order_3); //model.sort(i,THvHeader->sortIndicatorOrder());
}
void ListA::SetItem(int row,int col,QString str)//2.57 remove new QStandardItem
{
    // end bug qt5.7 if setItem 0 row show hiden columns
    bool isHidenCol = THvHeader->isSectionHidden(col);
    QStandardItem *item = model.itemFromIndex(model.index(row,col));
    item->setText(str);

    if (col==3 || col==5 || col==1) item->setTextAlignment(Qt::AlignCenter);//freq and dist

    model.setItem(row,col,item);
    // end bug qt5.7 if setItem 0 row show hiden columns
    if (isHidenCol) THvHeader->hideSection(col);

    if 		(s_auto_sort==1 && THvHeader->sortIndicatorSection()==3 && col==3) AutoSortDist(3);//only LsQueue and distance
    else if (s_auto_sort==2 && THvHeader->sortIndicatorSection()==1 && col==1) AutoSortDist(1);
}
void ListA::SetRowItems(int row,const QVector<QPair<int,QString>> &fields)
{
    if(row<0||row>=model.rowCount())return;
    // The custom sort rewrites row contents, so neither a numeric row nor a
    // persistent QModelIndex retains station identity during intermediate sorts.
    const int sorting=s_auto_sort;s_auto_sort=0;
    for(const auto &field:fields)
        if(field.first>=0&&field.first<model.columnCount())SetItem(row,field.first,field.second);
    s_auto_sort=sorting;
    if(sorting==1&&THvHeader->sortIndicatorSection()==3)AutoSortDist(3);
    else if(sorting==2&&THvHeader->sortIndicatorSection()==1)AutoSortDist(1);
    else model.ApplyPriority();
}
void ListA::InsertItem_hv(QStringList list)
{
    if (!list.isEmpty())
    {
        QList<QStandardItem *> qlsi;
        int k = 0;
        for (QStringList::iterator it =  list.begin(); it != list.end(); ++it)
        {
            QStandardItem *item = new QStandardItem(QString(*it));
            if (k==3 || k==5 || k==1) item->setTextAlignment(Qt::AlignCenter);//freq and dist
            item->setEditable(false);
            /*if (!f_row_color)
                item->setBackground(QColor(255,255,255));
            else
                item->setBackground(QColor(212,222,242)); //rgb*/
            qlsi.append(item);
            k++;
        }
        //model.insertRow(model.rowCount(), qlsi);
        model.appendRow(qlsi);

        emit ListCountChange(model.rowCount());

        if 		(s_auto_sort==1 && THvHeader->sortIndicatorSection()==3) AutoSortDist(3);//only LsQueue and distance
        else if (s_auto_sort==2 && THvHeader->sortIndicatorSection()==1) AutoSortDist(1);
        else model.ApplyPriority();
    }
    //this->setCurrentIndex(model.index(model.rowCount(), 1, QModelIndex()));
}
int ListA::FindCallOrBaseCallRow(QString c)
{
    int row = -1;
    for (int i = 0; i < model.rowCount(); ++i)
    {
        QString call = model.item(i, 0)->text();
        if(c==call)return i; // Accept the complete portable call before comparing its components.
        QStringList	calls = call.split("/");
        for (int j = 0; j < calls.count(); ++j)
        {
            if (c==calls.at(j))
            {
                row = i;
                return row;//break;
            }
        }
    }
    return row;
}
void ListA::RemoveRow(int i)
{
    model.removeRow(i);
    emit ListCountChange(model.rowCount());
}
void ListA::RemoveRows(int pos,int cou)// no need to save temp all go to Now List
{
    model.removeRows(pos,cou);
    emit ListCountChange(model.rowCount());
}
void ListA::Clear_List()
{
    for (int i = model.rowCount()-1; i >= 0; --i)
        model.removeRow(i);
    emit ListCountChange(model.rowCount());
}
void ListA::DeleteSel()
{
    if (list_ident==1)
    {
        // The owner removes the rows and schedules the next outgoing group.
        QStringList calls;
        for (const QModelIndex &index : selectionModel()->selectedRows(0))
            calls.append(model.item(index.row(),0)->text());
        if (!calls.isEmpty()) emit EmitClearSelected(calls);
        return;
    }
    if (!selectionModel()->selection().empty())
    {
        //setAutoScroll(false); // za da ne skrolira pri iztrivane kam poslednia markiran
        QItemSelection selection( selectionModel()->selection() );

        QList<int> rows;
        foreach( const QModelIndex & index, selection.indexes() )
        {
            rows.append( index.row() );
        }
        //q_Sort( rows );
        std::sort(rows.begin(),rows.end());
        int prev = -1;
        for ( int i = rows.count() - 1; i >= 0; i -= 1 )
        {
            int current = rows[i];
            if ( current != prev )
            {
                model.removeRows(current,1);
                prev = current;
            }
        }
        //setAutoScroll(true);  // za da ne skrolira pri iztrivane kam poslednia markiran
        emit ListCountChange(model.rowCount());
    }
}
void ListA::paintEvent(QPaintEvent *event)
{
    QPainter painter(viewport());
    //QModelIndex index = model.index(ActiveIndex, 1, QModelIndex());
    //painter.fillRect(QRect(0,visualRect(index).y(),width(),visualRect(index).height()), ActiveRowBackg);
    QTreeView::paintEvent(event);

    painter.save();
    QColor cc = QColor(200,200,200);
    if (dsty) cc = QColor(80,80,80);
    painter.setPen(QPen(cc, 1, Qt::DashLine));

    //qDebug()<<model.columnCount();
    for (int i = 1; i<model.columnCount(); ++i)
        painter.drawLine(header()->sectionPosition(i),1,header()->sectionPosition(i),height());

    painter.restore();
}
void ListA::mousePressEvent(QMouseEvent * event)
{
    QTreeView::mousePressEvent(event);
    //if (event->button() == Qt::RightButton)
    //SendRightClick();

    //if (s_ident==0)//ls Queue
    //{
    QModelIndex index = indexAt(event->pos());
    if (event->button() == Qt::RightButton && !(index.row() == -1))
    {
        if (!selectionModel()->isRowSelected(index.row(),QModelIndex()))
            selectionModel()->select(index,QItemSelectionModel::ClearAndSelect | QItemSelectionModel::Rows);
        m_right_c->exec(QCursor::pos());
    }
    //}
    /*if (s_ident==1)//ls now
    {
        QModelIndex index = indexAt(event->pos());
        if (event->button() == Qt::RightButton && !(index.row() == -1))
            m_right_cn->exec(QCursor::pos());
    }*/
}

HvSpinLE::HvSpinLE(QWidget * parent )
        : QLineEdit(parent)
{}
HvSpinLE::~HvSpinLE()
{}
void HvSpinLE::mouseDoubleClickEvent(QMouseEvent *event)
{
    if (event->button() == Qt::LeftButton)
    {
        emit EmitDoubleClick();
        return;
    }
    QLineEdit::mouseDoubleClickEvent(event);
}
HvSpinBoxMTP::HvSpinBoxMTP(QWidget * parent )
        : QSpinBox(parent)
{
    f_sb_mtp = false;
    HvSpinLE *le = new HvSpinLE();
    setLineEdit(le);
    le->setReadOnly(true);
    setContextMenuPolicy(Qt::NoContextMenu);
    setSingleStep(1);
    setValue(2);
    setRange(1,30);//2.73 old=10
    setPrefix(tr("Max Time")+":  ");
    setSuffix("  "+tr("min"));
    setStyleSheet("QSpinBox{selection-color:black;selection-background-color:white;}");
    setToolTip(tr("Double Click for changing to\nMax Time or Max Periods"));
    connect(le, SIGNAL(EmitDoubleClick()), this, SLOT(SetDoubleClick()));
}
HvSpinBoxMTP::~HvSpinBoxMTP()
{}
void HvSpinBoxMTP::SetDoubleClick()
{
    if (f_sb_mtp)
    {
        f_sb_mtp = false;
        setPrefix(tr("Max Time")+":  ");
        setSuffix("  "+tr("min"));
    }
    else
    {
        f_sb_mtp = true;
        setPrefix(tr("Max Periods")+":  ");
        setSuffix(" ");
    }
}
HvSpinBoxSlots::HvSpinBoxSlots(QWidget * parent )//2.76
        :
        QSpinBox(parent)
{
    s_msf = false;
}
HvSpinBoxSlots::~HvSpinBoxSlots()
{}
void HvSpinBoxSlots::SetMsfS5(bool f)
{
    s_msf = f;
}
int HvSpinBoxSlots::valueS()
{
    if (s_msf) return 5;
    else return value();
}
int HvSpinBoxSlots::maximumS()
{
    if (s_msf) return 5;
    else return maximum();
}

#define _CONT_NAME_
#include "../config_str_con.h"

#include "config_rpt_all.h"

#define MAXB_DB 60 //2.70 old=20
static int backup_db_pos_write;
static QString backup_db_[MAXB_DB+5][6+4];
static QString str_macros_mam_[7];//2.47 for win10
MultiAnswerModW::MultiAnswerModW(bool f,QWidget * parent )
        : QTabWidget(parent)
{
    dsty = f;
    id_mshf = 0;//2.76sf
    s_msf_ftmsg = false;//2.76sf Freetext msg;
    c_sf_rpt=0;
    c_sf_r73=0;
    g_block_stop_auto = false;//2.52
    f_auto_on = false;
    gg_frest = false;
    for (int i = 0; i<MAXB_DB; ++i)
    {
        for (int j = 0; j<6; ++j) backup_db_[i][j] = "";
    }
    backup_db_pos_write = 0;
    current_msg = "";
    s_man_adding = false;

    s_qrg = "237";
    s_last_bccall_tolog_excp = "NONE_";
    f_cfm73 = true;
    s_le_his_call = "";
    //this->setFixedHeight(160);
    //this->setFixedHeight(158);
    setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Ignored);// inportent 1.81
    //setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Ignored);
    this->setStyleSheet("QTabBar::tab{height:22px}");
    s_co_type = 0;
    s_co_id = 0;
    //lis_macros_mam_<<"%T %M %G4"<<"%T %M %R"<<"%T %M R%R"<<"%T %M RR73"<<"%T %M RR73"<<"CQ %M %G4";
    str_macros_mam_[0]="%T %M %G4";//2.47
    str_macros_mam_[1]="%T %M %R";
    str_macros_mam_[2]="%T %M R%R";
    str_macros_mam_[3]="%T %M RR73";
    str_macros_mam_[4]="%T %M RR73";
    str_macros_mam_[5]="CQ %M %G4";
    s_txsn_v2 = 1;
    QWidget *queue =new QWidget();
    LsQueue = new ListA(0,dsty);
    LsQueue->model.priority_rank=[this](const QString &call){return PriorityScore(call);};
    QVBoxLayout *V_lq = new QVBoxLayout();
    V_lq->setContentsMargins (0,0,0,0);
    V_lq->setSpacing(0);
    queue->setLayout(V_lq);
    queueCount227=new QLabel(tr("Queue")+" 0");queueCount227->setObjectName("queueCount227");
    queueCount227->setToolTip(tr("Queue: stations waiting for an available transmit slot. The number is the current queue size."));
    V_lq->addWidget(queueCount227);
    V_lq->addWidget(LsQueue);

    QWidget *now_work =new QWidget();
    LsNow = new ListA(1,dsty);
    auto publishDecode=[this](){PublishDecodeFrequencies145();};
    connect(&LsNow->model,&QAbstractItemModel::rowsInserted,this,publishDecode);
    connect(&LsNow->model,&QAbstractItemModel::rowsRemoved,this,publishDecode);
    connect(&LsNow->model,&QAbstractItemModel::modelReset,this,publishDecode);
    connect(&LsNow->model,&QAbstractItemModel::dataChanged,this,
        [publishDecode](const QModelIndex &first,const QModelIndex &last,const QVector<int>&){
            if(first.column()==0||(first.column()<=5&&last.column()>=5))publishDecode();
        });
    // Membership changes are synchronous; report/period updates do not rescan Now.
    auto publishActive=[this]() {
        QStringList calls;
        for(int row=0;row<LsNow->model.rowCount();++row)
            if(auto item=LsNow->model.item(row,0))calls<<item->text();
        emit MapActiveCallsChanged(calls);
    };
    auto publishListed=[this]() {
        if(map_state_pending)return;
        map_state_pending=true;
        QTimer::singleShot(0,this,[this]() {
            map_state_pending=false;QStringList calls;
            for(auto list:{LsNow,LsQueue})for(int row=0;row<list->model.rowCount();++row)
                if(auto item=list->model.item(row,0))calls<<item->text();
            emit MapListedCallsChanged(calls);
        });
    };
    auto membershipChanged=[publishActive,publishListed](){publishActive();publishListed();};
    connect(&LsNow->model,&QAbstractItemModel::rowsInserted,this,membershipChanged);
    connect(&LsNow->model,&QAbstractItemModel::rowsRemoved,this,membershipChanged);
    connect(&LsNow->model,&QAbstractItemModel::modelReset,this,membershipChanged);
    connect(&LsNow->model,&QAbstractItemModel::dataChanged,this,
        [membershipChanged](const QModelIndex &first,const QModelIndex &last,const QVector<int>&){
            if(first.column()==0&&last.column()>=0)membershipChanged();
        });
    connect(&LsQueue->model,&QAbstractItemModel::rowsInserted,this,publishListed);
    connect(&LsQueue->model,&QAbstractItemModel::rowsRemoved,this,publishListed);
    connect(&LsQueue->model,&QAbstractItemModel::modelReset,this,publishListed);
    connect(&LsQueue->model,&QAbstractItemModel::dataChanged,this,
        [publishListed](const QModelIndex &first,const QModelIndex &last,const QVector<int>&){
            if(first.column()==0&&last.column()>=0)publishListed();
        });
    QVBoxLayout *V_ln = new QVBoxLayout();
    V_ln->setContentsMargins (0, 0, 0, 0);
    V_ln->setSpacing(0);
    now_work->setLayout(V_ln);
    nowCount227=new QLabel(tr("Now")+" 0");nowCount227->setObjectName("nowCount227");
    nowCount227->setToolTip(tr("Now: stations currently being worked. The number is the active station count."));
    V_ln->addWidget(nowCount227);
    V_ln->addWidget(LsNow);

    QWidget *settings =new QWidget();

    SBqueueLimit = new QSpinBox();
    SBqueueLimit->setSingleStep(1);
    SBqueueLimit->setValue(5);
    //SBqueueLimit->setRange(1,50);//1.78 100
    SBqueueLimit->setRange(0,50);//2.39 0
    SBqueueLimit->setPrefix(tr("Queue Limit")+":  ");
    //SBqueueLimit->setReadOnly(true);
    SBqueueLimit->findChild<QLineEdit*>()->setReadOnly(true);
    SBqueueLimit->setContextMenuPolicy(Qt::NoContextMenu);
    SBqueueLimit->setStyleSheet("QSpinBox{selection-color:black;selection-background-color:white;}");

    //SBslots = new QSpinBox();
    SBslots = new HvSpinBoxSlots();
    SBslots->setSingleStep(1);
    SBslots->setValue(1);
    SBslots->setRange(1,2); // user-selectable TX slots
    SBslots->setPrefix(tr("TX Slots")+":  ");
    //SBslots->setReadOnly(true);
    SBslots->findChild<QLineEdit*>()->setReadOnly(true);
    SBslots->setContextMenuPolicy(Qt::NoContextMenu);
    SBslots->setStyleSheet("QSpinBox{selection-color:black;selection-background-color:white;}");

    /*SBmaxtime = new QSpinBox();
    SBmaxtime->setSingleStep(1);
    SBmaxtime->setValue(2);
    SBmaxtime->setRange(1,10);
    SBmaxtime->setPrefix(tr("Max Time")+":  ");
    SBmaxtime->setSuffix("  "+tr("min"));
    SBmaxtime->findChild<QLineEdit*>()->setReadOnly(true);
    SBmaxtime->setStyleSheet("QSpinBox {selection-color: black; selection-background-color: white;}");*/
    period_time_sec = 15.0;
    SBmaxTP = new HvSpinBoxMTP();

    QVBoxLayout *V_sb = new QVBoxLayout();
    V_sb->setContentsMargins(0, 0, 0, 0);
    V_sb->setSpacing(1);
    V_sb->addWidget(SBqueueLimit);
    V_sb->addWidget(SBslots);
    V_sb->addWidget(SBmaxTP);

    Cbcqtype = new QComboBox();
    QStringList lst_m;  //2.68 "CQ MDX" = MADX
    /*lst_m<<"CQ"<<"CQ MDX"<<"CQ DX"<<"CQ UP"<<"CQ AF"<<"CQ AN"<<"CQ AS"<<"CQ EU"<<"CQ NA"<<"CQ OC"
    <<"CQ SA"<<"CQ JA"//<<"CQ 0"<<"CQ 1"<<"CQ 2"<<"CQ 3"<<"CQ 4"<<"CQ 5"<<"CQ 6"<<"CQ 7"<<"CQ 8"<<"CQ 9"<<"CQ MACQ"
    <<"CQ QRG"<<"CQ END"<<"TIME"<<"Free Msg";*/
    lst_m<<"CQ"<<"CQ MDX"<<"CQ DX"<<"CQ UP"
    <<"CQ IOTA"<<"CQ POTA"<<"CQ SOTA"<<"CQ BOTA"<<"CQ WWFF"//<<"CQ COTA"<<"CQ LOTA"<<"CQ AOTA"//<<"CQ GOTA"<<"CQ JOTA"<<"CQ YOTA"
    <<"CQ AF"<<"CQ AN"<<"CQ AS"<<"CQ EU"<<"CQ NA"<<"CQ OC"<<"CQ SA"<<"CQ JA"
    //<<"CQ 0"<<"CQ 1"<<"CQ 2"<<"CQ 3"<<"CQ 4"<<"CQ 5"<<"CQ 6"<<"CQ 7"<<"CQ 8"<<"CQ 9"<<"CQ MACQ"
    <<"CQ QRG"<<"CQ END"<<"TIME"<<"Free Msg";

    Cbcqtype->setFocusPolicy(Qt::NoFocus);
    int fHeight = 21;
    Cbcqtype->setFixedHeight(fHeight);

    LeFreeCQ = new HvLeWithSpace();
    //LeFreeCQ->setMaximumWidth(165);
    //LeFreeCQ->setMinimumWidth(165);
    //LeFreeCQ->setFixedWidth(165);
    LeFreeCQ->setFixedHeight(fHeight);
    LeFreeCQ->setMaxLength(26);
    //LeFreeCQ->setText("CQ");
    LeFreeCQ->setEnabled(false);
    //LeFreeCQ->setContentsMargins(1, 1, 0, 1);
    //LeFreeCQ->setFocusPolicy(Qt::TabFocus);
    //LeFreeCQ->setFocusPolicy(Qt::NoFocus);
    //Cbcqtype->setEditable(true);
    f_block_free_cq = false;
    pb_use_free_cq =new QPushButton(tr("USE"));
    QHBoxLayout *H_fmsg = new QHBoxLayout();
    H_fmsg->setContentsMargins(1, 0, 0, 0);
    H_fmsg->setSpacing(2);
    H_fmsg->addWidget(LeFreeCQ);
    H_fmsg->addWidget(pb_use_free_cq);
    pb_use_free_cq->setEnabled(false);
    pb_use_free_cq->setFixedSize(45,20);

    Cbcqtype->addItems(lst_m);
    Cbcqtype->setCurrentIndex(0);
    QString tip1 = "CQ MDX, MSHV "+tr("recommended\nidentification for DXpeditions");
    Cbcqtype->setItemData(1,tip1,Qt::ToolTipRole);
    tip1.prepend(tr("CQ Type")+":\n");
    Cbcqtype->setToolTip(tip1);

    CbcqtypeSF = new QComboBox();
    lst_m.clear();
    lst_m<<"CQ"<<"QSY To"<<"QRM QSY To"<<"Call From To"<<"QRX"<<"QRT"<<"Free Msg";
    CbcqtypeSF->addItems(lst_m);
    CbcqtypeSF->setCurrentIndex(0);
    CbcqtypeSF->setFixedHeight(fHeight);
    CbcqtypeSF->setHidden(true);

    cb_tx_cq_on_free_slot = new QCheckBox(tr("CQ on free slot"));
    cb_tx_cq_on_free_slot->setToolTip(tr("TX CQ on free slot"));//2.13 special msg
    cb_tx_cq_on_free_slot->setChecked(false);
    QHBoxLayout *H_l4 = new QHBoxLayout();
    H_l4->setContentsMargins(1, 0, 1, 0);
    H_l4->setSpacing(2);
    H_l4->addWidget(Cbcqtype);
    H_l4->addWidget(CbcqtypeSF);
    H_l4->addWidget(cb_tx_cq_on_free_slot);

    //cb_no_dupes = new QCheckBox(tr("No Dupe"));
    Cb_dupes = new QComboBox();
    Cb_dupes->setFixedHeight(fHeight);
    //Cb_dupes->setToolTip(tr("Dupe function\nMax QSOs per Call in Log"));
    //Cb_dupes->setToolTip(tr("Maximum QSOs per Call in the log"));
    //Cb_dupes->setToolTip(tr("Maximum QSOs per Call\nFiltered by Call, Band, Mode"));
    s_txt_mark_b = true;//2.66 inportet default all is marked HV 1.26 here and in hvtxtcolor.cpp
    s_txt_mark_m = true;//2.66 inportet default all is marked HV 1.26 here and in hvtxtcolor.cpp
    SetTextMark(s_txt_mark_b,s_txt_mark_m);
    QStringList lst_d;
    //lst_d<<tr("No Dupe")<<tr("No Dupe")<<tr("One Dupe")<<tr("Two Dupe");
    lst_d<<tr("No Limit")<<tr("1 QSO")<<tr("2 QSOs")<<tr("3 QSOs");
    Cb_dupes->addItems(lst_d);
    /*Cb_dupes->addItem("No Limit");
    Cb_dupes->addItem("1 QSO");
    Cb_dupes->addItem("2 QSOs");
    Cb_dupes->addItem("3 QSOs");*/

    cb_tx_sm = new QCheckBox("SM");//cb_tx_sm = new QCheckBox("SMsg");//2.10 special msg
    cb_tx_sm->setStyleSheet("QCheckBox{spacing:3px;}");
    cb_cont_ns = new QCheckBox(tr("CNS"));
    cb_cont_ns->setStyleSheet("QCheckBox{spacing:3px;}");
    cb_cont_ns->setHidden(true);
    /*cb_cont_ns = new QCheckBox();//cb_cont_ns->setToolTip("Continue non-stop");
    cb_cont_ns->setToolTip("CNS");   
    cb_cont_ns->setHidden(true);    
    cb_tx_sm_std = new QCheckBox("SMsg");//2.10 special msg
    cb_tx_sm_std->setHidden(true);
    QHBoxLayout *H_ns_smsg = new QHBoxLayout();
    H_ns_smsg->setContentsMargins(0, 0, 0, 0);
    H_ns_smsg->setSpacing(0);
    H_ns_smsg->addWidget(cb_tx_sm_std);
    H_ns_smsg->addWidget(cb_cont_ns);*/

    //cb_tx_sm->setToolTip("No TX special msgs");//2.10 special msg
    cb_tx_sm->setToolTip(tr("TX Special MSG:\nA2AA RR73; B2BB <C2CC> +05"));//2.10 special msg
    cb_tx_sm->setChecked(false);//default no emit
    //cb_tx_sm_std->setToolTip(tr("TX Special MSG:\nA2AA RR73; B2BB <C2CC> +05"));//2.10 special msg
    //cb_tx_sm_std->setChecked(false);//default no emit

    /*cb_a_sort = new QCheckBox(tr("Auto Sort"));
    cb_a_sort->setToolTip(tr("Auto sorting of Queued is activated\nif Dist column header is marked"));//2.10 special msg
    cb_a_sort->setChecked(false);//default no emit*/
    Cb_sort = new QComboBox();
    //Cb_sort->setToolTip(tr("Methods for automatic sorting of Queued list\nif Dist or dB column header is marked"));
    Cb_sort->setToolTip(tr("Auto sorting of Queued is activated\nif Dist or dB column header is marked"));
    Cb_sort->setFixedHeight(fHeight);
    lst_d.clear();
    lst_d<<tr("Sort Off")<<tr("Distance")<<tr("S/N (dB)");
    Cb_sort->addItems(lst_d);
    //Cb_sort->setItemData(1,tr("Auto sorting of Queued is activated\nif Dist column header is marked"),Qt::ToolTipRole);
    //Cb_sort->setItemData(2,tr("Auto sorting of Queued is activated\nif dB column header is marked"),Qt::ToolTipRole);

    cb_otp_mamd_key = new QCheckBox("OTP");
    cb_otp_mamd_key->setStyleSheet("QCheckBox{spacing:3px;}");
    //cb_otp_mamd_key->setToolTip(tr("TX on free slot\nOTP Key MA DXpedition"));
    cb_otp_mamd_key->setToolTip(tr("TX OTP Key on free slot\nMA DXpedition"));
    cb_otp_mamd_key->setChecked(false);
    connect(cb_otp_mamd_key,SIGNAL(toggled(bool)),this,SLOT(cb_otp_mamd_key_toggled()));
    QHBoxLayout *H_l3 = new QHBoxLayout();
    H_l3->setContentsMargins(0,0,0,0);
    H_l3->setSpacing(0);
    H_l3->addWidget(cb_cont_ns);
    H_l3->addWidget(cb_tx_sm);
    H_l3->addWidget(cb_otp_mamd_key);
    //f_vsf_ = false;//2.76sf for remove

    QVBoxLayout *V_cb = new QVBoxLayout();
    V_cb->setContentsMargins(0,0,0,0);
    V_cb->setSpacing(2);
    V_cb->addWidget(Cb_dupes);
    V_cb->addLayout(H_l3);
    //V_cb->addWidget(cb_tx_sm);
    //V_cb->addWidget(cb_cont_ns);
    //V_cb->addLayout(H_ns_smsg);
    V_cb->addWidget(Cb_sort);

    QHBoxLayout *H_l2 = new QHBoxLayout();
    H_l2->setContentsMargins(1,0,1,0);
    H_l2->setSpacing(4);
    H_l2->addLayout(V_sb);
    H_l2->addLayout(V_cb);

    pb_clr_queue = new QPushButton(tr("CLR QUEUE"));
    pb_clr_queue->setFixedHeight(fHeight);
    pb_clr_now = new QPushButton(tr("CLR NOW"));
    pb_clr_now->setFixedHeight(fHeight);
    QHBoxLayout *H_lb = new QHBoxLayout();
    H_lb->setContentsMargins(1,0,0,0);
    H_lb->setSpacing(4);
    H_lb->addWidget(pb_clr_queue);
    H_lb->addWidget(pb_clr_now);
    //H_lb->setAlignment(Qt::AlignCenter);
    //V_lq->addWidget(pb_clr_queue);
    //V_ln->addWidget(pb_clr_now);

    QVBoxLayout *V_ls = new QVBoxLayout();
    V_ls->setContentsMargins(2, 2, 2, 2);
    //V_ls->setContentsMargins(0, 0, 0, 0);
    V_ls->setSpacing(1);
    settings->setLayout(V_ls);

    V_ls->addLayout(H_l2);
    //V_ls->addWidget(Cbcqtype);
    V_ls->addLayout(H_l4);

    V_ls->addLayout(H_fmsg);
    //V_ls->setAlignment(LeFreeCQ,Qt::AlignCenter);
    V_ls->addLayout(H_lb);
    //V_ls->setAlignment(H_lb,Qt::AlignCenter);
    V_ls->setAlignment(Qt::AlignTop | Qt::AlignHCenter); //setAlignment(Box_dt,Qt::AlignRight);

    auto *queueNow227=new QSplitter(Qt::Horizontal,this);
    queueNow227->setObjectName("queueNow227");queueNow227->setChildrenCollapsible(false);
    queueNow227->setHandleWidth(5);queueNow227->addWidget(now_work);queueNow227->addWidget(queue);
    queueNow227->setStretchFactor(0,1);queueNow227->setStretchFactor(1,1);
    queue->setMinimumHeight(60);now_work->setMinimumHeight(60);
    QSettings splitSettings(FtFlowPaths::dataRoot()+"/settings/ftflow_queue_now242.ini",QSettings::IniFormat);
    Windows251::defaults(queueNow227,{1,1});
    const QVariantList widths=splitSettings.value("horizontal242/weights").toList();
    if(widths.size()==2&&widths[0].toInt()>0&&widths[1].toInt()>0)queueNow227->setSizes({widths[0].toInt(),widths[1].toInt()});
    connect(queueNow227,&QSplitter::splitterMoved,this,[queueNow227](int,int){
        const auto sizes=queueNow227->sizes();if(sizes.size()!=2||sizes[0]<=0||sizes[1]<=0)return;
        QSettings settings(FtFlowPaths::dataRoot()+"/settings/ftflow_queue_now242.ini",QSettings::IniFormat);
        settings.setValue("horizontal242/weights",QVariantList{sizes[0],sizes[1]});
    });
    Windows251::bind(queueNow227,"main/queueNow");
    const QString queueNowHelp=tr("Queue / Now: active stations (Now) are on the left and waiting stations (Queue) are on the right. Each list has its own counter. Drag the divider to adjust their widths; the choice is saved.");
    queueNow227->setToolTip(queueNowHelp);queueNow227->handle(1)->setToolTip(queueNowHelp);
    addTab(queueNow227,tr("Now / Queue"));setTabToolTip(indexOf(queueNow227),queueNowHelp);
    addTab(settings, tr("Settings"));//Settings
    const QString help1=tr("<qt><b>Filter1 - Continents</b><br/>Prioritizes selected continents in Auto CQ / Auto Call (FT8/FT4). Other stations remain eligible. No boxes checked means the filter is inactive.</qt>");
    const QString help2=tr("<qt><b>Filter2 - Callsigns / prefixes</b><br/>Prioritizes calls beginning with a saved entry, for example SV, YP0. Separate entries with commas and press Apply to save. Clear disables this filter. Filter2 outranks Filter1. An extra slot is allowed only for an exact full callsign.</qt>").replace("</qt>","<br/>"+tr("Auto CQ hunts only exact full callsigns; prefixes prioritize callers. Auto Call also prioritizes outgoing prefix matches. Only exact full callsign matches may use a temporary extra slot, up to 2 total.")+"</qt>");
    QString help3=tr("<qt><b>Scheduler - Band schedule</b><br/>Start, stop and daily band schedule for FT8/FT4/FT2 MA Standard. FTFlow must remain open. Start up at arms PTT in the selected automatic mode; no Windows task is installed. Enter a time and check the box. Local time / UTC applies to every row. The band changes after active QSOs finish and transmission stops.</qt>");
    QWidget *filters = new QWidget(this);
    filters->setToolTip(help1);
    filters->setObjectName(QStringLiteral("multiAnswerFilters"));
    QVBoxLayout *filtersLayout = new QVBoxLayout(filters);
    filtersLayout->setContentsMargins(3,2,3,2);
    QGroupBox *continents = new QGroupBox(tr("Continent priority"), filters);
    QGridLayout *continentLayout = new QGridLayout(continents);
    continentLayout->setContentsMargins(5,2,5,2);
    continentLayout->setVerticalSpacing(0);
    const QStringList codes = {"AF","AN","AS1","AS2","EU","NA","OC","SA"};
    const QStringList names = {tr("Africa"),tr("Antarctica"),tr("Asia 1"),tr("Asia 2"),tr("Europe"),tr("North America"),tr("Oceania"),tr("South America")};
    QSettings filterSettings(FtFlowPaths::dataRoot()+"/settings/sv5byp_filters.ini",QSettings::IniFormat);
    auto_call_report_first=filterSettings.value("auto_call_report_first",false).toBool();
    for(const QString &c:filterSettings.value("auto_call_exclusions285/calls").toStringList())exclusions285.calls.insert(AutoCallExclusions285::normalized(c));
    for(const QString &c:filterSettings.value("auto_call_exclusions285/countries").toStringList())exclusions285.countries.insert(c.trimmed());
    QStringList savedContinents=filterSettings.value("priority_continents").toStringList();
    if(savedContinents.removeAll("AS")){
        if(!savedContinents.contains("AS1"))savedContinents.append("AS1");
        if(!savedContinents.contains("AS2"))savedContinents.append("AS2");
        filterSettings.setValue("priority_continents",savedContinents);
    }
    for (int i=0; i<codes.size(); ++i)
    {
        const QString code=codes.at(i);
        QCheckBox *box=new QCheckBox(names.at(i),continents);
        box->setObjectName("priorityContinent"+code);
        box->setToolTip(help1);
        if(code=="AS1")box->setToolTip(tr("Asia 1: Western/Central Asia, Middle East, Caucasus and Asiatic Russia CQ zones 16,17,18,23. Priority only; other stations remain eligible."));
        if(code=="AS2")box->setToolTip(tr("Asia 2: Eastern/Southern Asia and Asiatic Russia CQ zone 19. Both Asia boxes give priority to all Asia. Priority only; other stations remain eligible."));
        box->setChecked(savedContinents.contains(code));
        if (box->isChecked()) preferred_continents.insert(code);
        continentLayout->addWidget(box,i/2,i%2);
        connect(box,&QCheckBox::toggled,this,[this,code](bool checked) {
            if (checked) preferred_continents.insert(code);
            else preferred_continents.remove(code);
            QSettings settings(FtFlowPaths::dataRoot()+"/settings/sv5byp_filters.ini",QSettings::IniFormat);
            settings.setValue("priority_continents",QStringList(preferred_continents.values()));
            UpdateFilterTabColors();
            // Removing the last preference must immediately release queued callers,
            // including callers collected by an earlier decoder phase.
            if (!CollectingPriorityCandidates() && !f_tx_rx && f_auto_on) RefreshLists(0);
        });
    }
    filtersLayout->addWidget(continents);
    filtersLayout->addStretch();
    addTab(filters, tr("Filter1"));
    QWidget *callFilters=new QWidget(this);
    callFilters->setObjectName("multiAnswerFilter2");
    callFilters->setToolTip(help2);
    QVBoxLayout *callLayout=new QVBoxLayout(callFilters);
    callLayout->setContentsMargins(5,0,5,0);
    callLayout->setSpacing(1);
    callFilters->setMinimumSize(0,0);
    callLayout->setSizeConstraint(QLayout::SetNoConstraint);
    QLabel *callHeading=new QLabel(tr("Callsigns / prefixes (comma separated)"),callFilters);
    callHeading->setAlignment(Qt::AlignHCenter);
    callLayout->addWidget(callHeading);
    QPlainTextEdit *callEditor=new QPlainTextEdit(callFilters);
    callEditor->setObjectName("priorityCallEditor");
    callEditor->setMinimumSize(0,0);
    callEditor->setMinimumHeight(60);
    callEditor->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Expanding);
    callEditor->setPlaceholderText("SV5BY, SV, YP0");
    // Apply the requested replacement once on upgrade, preserving other entries
    // and allowing deliberate future edits to the callsign list.
    const bool migrateCall=!filterSettings.value("filter2_sv5by_migration_done",false).toBool();
    const QRegularExpression validEntry("^[A-Z0-9]+(?:/[A-Z0-9]+)*$");
    for (QString entry : filterSettings.value("priority_call_prefixes").toStringList())
    {
        entry=entry.trimmed().toUpper();
        if (migrateCall && entry=="SV5AZK") entry="SV5BY";
        if (validEntry.match(entry).hasMatch() && !preferred_call_prefixes.contains(entry))
            preferred_call_prefixes.append(entry);
    }
    if (migrateCall)
    {
        if (filterSettings.contains("priority_call_prefixes"))
            filterSettings.setValue("priority_call_prefixes",preferred_call_prefixes);
        filterSettings.setValue("filter2_sv5by_migration_done",true);
    }
    callEditor->setPlainText(preferred_call_prefixes.join(", "));
    callLayout->addWidget(callEditor,1);
    QLabel *callStatus=new QLabel(tr("Saved entries: %1").arg(preferred_call_prefixes.size()),callFilters);
    callStatus->setObjectName("priorityCallStatus");
    callStatus->setWordWrap(true);
    QHBoxLayout *callButtons=new QHBoxLayout();
    QPushButton *applyCalls=new QPushButton(tr("Apply"),callFilters);
    applyCalls->setObjectName("priorityCallApply");
    QPushButton *clearCalls=new QPushButton(tr("Clear"),callFilters);
    clearCalls->setObjectName("priorityCallClear");
    // Compact padding leaves more height for the editor without changing fonts
    // or the surrounding operating row. Both actions remain below the editor.
    for(QPushButton *button:{applyCalls,clearCalls})
        button->setStyleSheet("QPushButton { padding: 1px 6px; }");
    callButtons->addWidget(callStatus,1);
    callButtons->addWidget(applyCalls);
    callButtons->addWidget(clearCalls);
    callLayout->addLayout(callButtons);
    connect(applyCalls,&QPushButton::clicked,this,[this,callEditor,callStatus]() {
        QString error;
        if (!ApplyCallPriorityText(callEditor->toPlainText(),error)) { callStatus->setText(error); return; }
        callEditor->setPlainText(preferred_call_prefixes.join(", "));
        callStatus->setText(tr("Saved entries: %1").arg(preferred_call_prefixes.size()));
    });
    connect(clearCalls,&QPushButton::clicked,this,[this,callEditor,callStatus]() {
        QString error; ApplyCallPriorityText(QString(),error);
        callEditor->clear(); callStatus->setText(tr("Saved entries: %1").arg(0));
    });
    connect(callEditor,&QPlainTextEdit::textChanged,this,[this,callStatus]() { callStatus->setText(tr("Press Apply to save changes")); });
    auto exclusionsButton285=new QPushButton(AutoCallExclusions285::text("Auto Call exclusions...","Αποκλεισμοί Auto Call…"),callFilters);
    exclusionsButton285->setObjectName("autoCallExclusions285");
    exclusionsButton285->setToolTip(AutoCallExclusions285::text("Block DXCC entities and callsigns in Auto Call, independently of display and priority filters.","Αποκλεισμός χωρών DXCC και διακριτικών στο Auto Call, ανεξάρτητα από τα φίλτρα εμφάνισης και προτεραιότητας."));
    callLayout->addWidget(exclusionsButton285);
    connect(exclusionsButton285,&QPushButton::clicked,this,[this]{EditAutoCallExclusions285();});
    addTab(callFilters,tr("Filter2"));
    setStyleSheet("QTabWidget::tab-bar { alignment: center; }");
    bandSchedule=new Sv5bypBandSchedule(this);
    addTab(bandSchedule,tr("Scheduler"));
    alerts221=new Alerts221::Panel(this);addTab(alerts221,tr("Alerts"));alerts221->rulesChanged=[this]{const QColor active=dsty?QColor("#8DCE82"):QColor("#1D6D25");if(indexOf(alerts221)>=0)tabBar()->setTabTextColor(indexOf(alerts221),alerts221->hasRules()?active:QColor());};setTabToolTip(indexOf(alerts221),tr("Alerts: voice and screen notifications. Green means at least one alert criterion is enabled."));
    const int helpTitleEnd=help3.indexOf("</b>");
    if(helpTitleEnd>0){QString title=help3.left(helpTitleEnd);title.replace('4','3');help3=title+help3.mid(helpTitleEnd);}
    bandSchedule->setToolTip(help3);
    setTabToolTip(2,help1);setTabToolTip(3,help2);setTabToolTip(indexOf(bandSchedule),help3);
    connect(bandSchedule,&Sv5bypBandSchedule::EnabledStateChanged,this,&MultiAnswerModW::UpdateFilterTabColors);
    UpdateFilterTabColors();
    bandSchedule->SetFilterFont(findChild<QCheckBox*>("priorityContinentAF")->font());
    setCurrentIndex(0);// Queue and Now share one page
    QTimer::singleShot(0,this,[this](){bandSchedule->SetFilterFont(findChild<QCheckBox*>("priorityContinentAF")->font());});

    /*QString tabStyle = "QTabBar::tab:top:!selected{margin-top:2px;}"
    				   "QTabBar::tab:top:selected{margin-top:2px;}"
    				   "QTabBar::tab:left:!selected{margin-right:2px;}"
    				   "QTabBar::tab:left:selected{margin-right:2px;}";
    setStyleSheet(tabStyle);*/
    allq65 = false;
    s_mode = 2;
    info_dupe_qso = true;//2.51 default
    //s_txt_mark_b = true;//2.66 inportet default all is marked HV 1.26 here and in hvtxtcolor.cpp
    //s_txt_mark_m = true;//2.66 inportet default all is marked HV 1.26 here and in hvtxtcolor.cpp
    f_multi_answer_mod_std = false;
    s_start_qso_from_tx2 = false;

    list_macros<<""<<""<<""<<""<<""<<""<<""<<""<<""<<""<<""<<""<<""<<""<<""<<"";
    s_my_base_call = "_NONE_";
    //s_my_call_is_std = true;
    f_con_only_sdtc = false;
    my_call_have_slash = false;
    f_km_mi = false;//km

    f_tx_rx = false;
    s_count_nw_i3b = 0;
    for (int i = 0; i <MAXSL; ++i) t_list_i3b[i]=""; //max slots 5
    s_pos_nw_i3b = 0;
    gen_in_tx_time = "0";//1tx 0rx

    f_aseqmaxdist = false;//2.66
    is_LastTxRptCq = false;//2.66
    s_dist_points = -1;//2.66

    connect(pb_clr_queue, SIGNAL(clicked(bool)), this, SLOT(ClrQueue()));
    connect(pb_clr_now, SIGNAL(clicked(bool)), this, SLOT(ClrNow()));
    connect(LsQueue, SIGNAL(ListCountChange(int)), this, SLOT(LQueueCountChange(int)));
    connect(LsNow, SIGNAL(ListCountChange(int)), this, SLOT(LNowCountChange(int)));
    connect(Cbcqtype, SIGNAL(currentIndexChanged(QString)), this, SLOT(CbCQChanged(QString)));
    connect(CbcqtypeSF, SIGNAL(currentIndexChanged(QString)), this, SLOT(CbCQChanged(QString)));
    connect(LsQueue, SIGNAL(EmitClear_List()), this, SLOT(ClrQueue()));
    connect(LsNow, SIGNAL(EmitClear_List()), this, SLOT(ClrNow()));
    const auto priorityChanged=[this](){if(!priority_waiting.isEmpty()||!unanswered_outgoing.isEmpty()||!manual_priority_call.isEmpty())priority_dirty=true;};
    connect(&LsQueue->model,&QAbstractItemModel::rowsRemoved,this,priorityChanged);connect(&LsQueue->model,&QAbstractItemModel::modelReset,this,priorityChanged);
    connect(&LsNow->model,&QAbstractItemModel::rowsRemoved,this,priorityChanged);connect(&LsNow->model,&QAbstractItemModel::modelReset,this,priorityChanged);
    connect(&LsQueue->model,&QAbstractItemModel::dataChanged,this,[this](const QModelIndex &,const QModelIndex &,const QVector<int> &roles){if((roles.isEmpty()||roles.contains(Qt::DisplayRole)||roles.contains(Qt::EditRole))&&!priority_waiting.isEmpty())priority_dirty=true;});
    connect(LsNow, SIGNAL(EmitClearSelected(QStringList)), this, SLOT(ClrSelectedNow(QStringList)));
    connect(SBslots, SIGNAL(valueChanged(int)), this, SLOT(SBslotsValueChanged(int)));
    QSettings slotSettings(FtFlowPaths::dataRoot()+"/settings/ftflow_slot_access.ini",QSettings::IniFormat);
    slot_granted_at=slotSettings.value("issued_utc",0).toLongLong();
    slot_expires_at=slotSettings.value("expires_utc",0).toLongLong();
    slot_access_timer=new QTimer(this);slot_access_timer->setSingleShot(true);
    connect(slot_access_timer,&QTimer::timeout,this,&MultiAnswerModW::RefreshSlotAccess);
    if(SlotAccessUnlocked())RefreshSlotAccess();
    connect(LeFreeCQ, SIGNAL(textChanged(QString)), this, SLOT(LeFreeCQtextChanged(QString)));
    connect(pb_use_free_cq, SIGNAL(clicked(bool)), this, SLOT(UseFreeCq()));
    connect(Cb_sort, SIGNAL(currentIndexChanged(int)), LsQueue, SLOT(SetAutoSort(int)));
    connect(cb_tx_cq_on_free_slot, SIGNAL(toggled(bool)), this, SLOT(CbTxCqOnFreeSlotChanged(bool)));

    //SetDefaultMacros();
}
MultiAnswerModW::~MultiAnswerModW()
{
    // destroy
}
void MultiAnswerModW::SetFont(QFont f)
{
    setFont(f);
    LsNow->SetFont(f);
    LsQueue->SetFont(f);
    SBqueueLimit->setFont(f);
    SBslots->setFont(f);
    SBmaxTP->setFont(f);
    Cbcqtype->setFont(f);
    CbcqtypeSF->setFont(f);
    //2.16 no need for the moment
    //for (int i = 0; i < Cbcqtype->count(); ++i)
    //Cbcqtype->setItemData(i,f,Qt::FontRole);
    //qDebug()<<Cbcqtype->count();
    //cb_no_dupes->setFont(f);
    Cb_dupes->setFont(f);
    cb_tx_sm->setFont(f);
    cb_otp_mamd_key->setFont(f);
    cb_cont_ns->setFont(f);
    Cb_sort->setFont(f);
    cb_tx_cq_on_free_slot->setFont(f);
    LeFreeCQ->setFont(f);
    pb_use_free_cq->setFont(f);
    pb_clr_queue->setFont(f);
    pb_clr_now->setFont(f);
    bandSchedule->SetFilterFont(findChild<QCheckBox*>("priorityContinentAF")->font());
    //LsQueue->setFixedHeight(height());
    QTimer::singleShot(0,this,[this](){bandSchedule->SetFilterFont(findChild<QCheckBox*>("priorityContinentAF")->font());});
    //LsNow->setFixedHeight(height());
}
bool MultiAnswerModW::ValidSlotGrant(qint64 issued,qint64 expires,qint64 now)
{
    return issued>0 && expires>issued && expires-issued==qint64(90)*24*60*60 && now>=issued && now<expires;
}
bool MultiAnswerModW::SlotAccessUnlocked(qint64 now) const
{
    if(now<0)now=QDateTime::currentSecsSinceEpoch();
    if(QFileInfo::exists(FeatureAccess165::path()))return FeatureAccess165::level(FeatureAccess165::path(),now)>=1;
    return ValidSlotGrant(slot_granted_at,slot_expires_at,now);
}
int MultiAnswerModW::SlotCeiling() const
{
    if(id_mshf==2)return 5; // Existing specialized waveform, not ordinary slots.
    if((s_mode==11||s_mode==13||s_mode==18)&&s_co_type==0&&id_mshf==0)
        return SlotAccessUnlocked()?3:(slot_second?1:2);
    return 2;
}
bool MultiAnswerModW::UnlockTxSlots(const QString &password)
{
    if(f_tx_rx||FeatureAccess165::passwordLevel(password)!=1||!FeatureAccess165::unlock(password))return false;
    ReloadTierAccess165();return true;
}
void MultiAnswerModW::ReloadTierAccess165()
{
    QSettings s(FeatureAccess165::path(),QSettings::IniFormat);slot_granted_at=s.value("issued_utc",0).toLongLong();slot_expires_at=s.value("expires_utc",0).toLongLong();
    slot_preferred_first=slot_preferred_second=2;ConfigRestrictW();SBslots->setValue(qMin(2,SBslots->maximum()));RefreshSlotAccess();
}
void MultiAnswerModW::RefreshSlotAccess()
{
    if(!slot_access_timer)return;
    slot_access_timer->stop();
    if(SlotAccessUnlocked()){
        const qint64 remaining=(slot_expires_at-QDateTime::currentSecsSinceEpoch())*1000;
        slot_access_timer->start(int(qMin(remaining,qint64(std::numeric_limits<int>::max()))));
        return;
    }
    if(f_tx_rx){slot_expiry_pending=true;now_refresh_deferred=true;return;}
    slot_expiry_pending=false;
    {QSignalBlocker blocker(SBslots);ConfigRestrictW();}
    LimitActiveSlots();
    RefreshLists(0);
}
void MultiAnswerModW::LimitActiveSlots()
{
    if(f_tx_rx||id_mshf!=0||s_co_type!=0||(s_mode!=11&&s_mode!=13&&s_mode!=18))return;
    const int ceiling=SlotCeiling();
    // Preserve complete QSO rows, even when the ordinary queue is full.
    // Pending contacts remain available instead of being dropped on expiry.
    while(LsNow->GetRowCount()>ceiling){
        const int index=LsNow->GetRowCount()-1;QStringList row;
        for(int col=0;col<LsNow->GetColumnCount();++col)row<<LsNow->model.item(index,col)->text();
        if(LsQueue->FindCallOrBaseCallRow(row[0])<0)LsQueue->InsertItem_hv(row);
        LsNow->RemoveRow(index);
    }
}
void MultiAnswerModW::SetReriodTime(float d)
{
    period_time_sec = d;
}
void MultiAnswerModW::SetSettings(QString s)
{
    QStringList ls = s.split("#");
    if (ls.count()<12) return;  //ls<<"0"<<"1"<<"1"<<"0"; //not possyble -> support for old ver
    SBqueueLimit->setValue(ls.at(0).toInt());
    const int storedSlots=ls.at(1).toInt();
    SBslots->setValue(storedSlots>=3 ? 2 : storedSlots);
    slot_preferred_first=slot_preferred_second=qBound(1,storedSlots,2);
    SBmaxTP->setValue(ls.at(2).toInt());
    Cb_dupes->setCurrentIndex(ls.at(3).toInt());
    if (ls.at(4)=="1") cb_tx_sm->setChecked(true);
    else cb_tx_sm->setChecked(false);
    //if (ls.at(11)=="1") cb_tx_sm_std->setChecked(true);
    //else cb_tx_sm_std->setChecked(false);
    if (ls.at(9) =="0") LsQueue->s_order_1 = Qt::AscendingOrder;
    if (ls.at(10)=="0") LsQueue->s_order_3 = Qt::AscendingOrder;
    Cb_sort->setCurrentIndex(ls.at(5).toInt());
    if (ls.at(6)=="1") cb_tx_cq_on_free_slot->setChecked(true);
    else cb_tx_cq_on_free_slot->setChecked(false);
    if (ls.at(7)=="1") cb_cont_ns->setChecked(true);
    else cb_cont_ns->setChecked(false);
    if (ls.at(8)=="1") SBmaxTP->SetDoubleClick();
    if (ls.at(11)=="1") cb_otp_mamd_key->setChecked(true);
    bool valid_interval = false;
    const int minutes = ls.value(12).toInt(&valid_interval);
    SetCqPeriodWaitMinutes(valid_interval && minutes>=1 && minutes<=5 ? minutes : 5);
}
void MultiAnswerModW::LQueueCountChange(int n)
{
    queueCount227->setText(tr("Queue")+" "+QString::number(n));
}
void MultiAnswerModW::LNowCountChange(int n)
{
    nowCount227->setText(tr("Now")+" "+QString::number(n));
}
#include "../pfx_sfx.h"
bool MultiAnswerModW::is_pfx(QString s)
{
    bool res = false;
    for (int i = 0; i < NZ; i++)
    {
        if (s==pfx[i])
        {
            res = true;
            break;
        }
    }
    return res;
}
bool MultiAnswerModW::is_sfx(QString s)
{
    bool res = false;
    for (int i = 0; i < NZ2; i++)
    {
        if (s==(QString)sfx[i])
        {
            res = true;
            break;
        }
    }
    return res;
}
bool MultiAnswerModW::FormatTxIfSlash6CharCall(QString &s,int tx_id,bool &f_pfx_sfx)
{
    bool have_slash = false;
    f_pfx_sfx = false;
    if (s.contains("/"))
    {
        bool call_0 = false;
        bool call_1 = false;
        bool fpfx   = false;
        QStringList l_s = s.split("/"); //qDebug()<<l_my.count();
        int cls0 = l_s.at(0).count();
        int cls1 = l_s.at(1).count();
        if (cls0>6) cls0 = 6;
        if (cls1>6) cls1 = 6;

        if (is_pfx(l_s.at(0))) fpfx   = true;
        if (!is_pfx(l_s.at(0)) && THvQthLoc.isValidCallsign(l_s.at(0))) call_0 = true;
        if (!is_pfx(l_s.at(1)) && THvQthLoc.isValidCallsign(l_s.at(1))) call_1 = true;

        if (call_0 && call_1) s = l_s.at(1).mid(0,cls1);
        else if (call_0 && !call_1)
        {
            if (tx_id==0 || tx_id==6)
            {
                if (is_sfx(l_s.at(1)))
                {
                    have_slash= true;
                    s = l_s.at(0).mid(0,cls0)+"/"+l_s.at(1);
                }
                else
                    s = l_s.at(0).mid(0,cls0);
            }
            else
            {
                if (is_sfx(l_s.at(1))) f_pfx_sfx = true;
                have_slash= true;
                s = l_s.at(0).mid(0,cls0)+"/"+l_s.at(1).mid(0,cls1);
            }
        }
        else if (fpfx && !call_0 && call_1)
        {
            f_pfx_sfx = true;
            have_slash= true;
            s = l_s.at(0).mid(0,cls0)+"/"+l_s.at(1).mid(0,cls1);
        }
        else if (!call_0 && call_1)//1.74 w1/kh7z corr
        {
            //s = s;
            s = l_s.at(1).mid(0,cls1);
            //have_slash= true;
        }
        else
            s = l_s.at(0).mid(0,cls0);
    }
    else
    {
        int cs = s.count();
        if (cs>6) cs = 6;
        s = s.mid(0,cs);
    } //qDebug()<<s;

    return have_slash;
}
QString MultiAnswerModW::FindBase6CharCallRemAllSlash(QString str)// nay be need flag only 6
{
    int cres = str.count();
    if (cres>6) cres = 6;
    QString res = str.mid(0,cres);
    if (str.contains("/"))
    {
        QStringList list_str = str.split("/");
        int cls0 = list_str.at(0).count();
        int cls1 = list_str.at(1).count();
        if (cls0>6) cls0 = 6;
        if (cls1>6) cls1 = 6;

        if (list_str.count() >= 3) res = list_str.at(1).mid(0,cls1); //2.00//more then 2 shlashes SP9/LZ2HV/QRP
        else
        {// only 2 count
            bool call_0 = false;
            bool call_1 = false;
            if (!is_pfx(list_str.at(0)) && THvQthLoc.isValidCallsign(list_str.at(0))) call_0 = true;
            if (!is_pfx(list_str.at(1)) && THvQthLoc.isValidCallsign(list_str.at(1))) call_1 = true;

            if (call_0 && call_1)       //bin=11 int=3
                res = list_str.at(1).mid(0,cls1);
            else if (call_0 && !call_1) //bin=10 int=2
                res = list_str.at(0).mid(0,cls0);
            else if (!call_0 && call_1) //bin=01 int=1
                res = list_str.at(1).mid(0,cls1);
            else
                res = list_str.at(0).mid(0,cls0);   //bin=00 int=0
        }
    }
    return res;
}
QString MultiAnswerModW::FindBaseFullCallRemAllSlash(QString str)
{
    QString res = str;
    if (str.contains("/"))
    {
        QStringList list_str = str.split("/");

        if (list_str.count() >= 3) //more then 2 shlashes SP9/LZ2HV/QRP
            res = list_str.at(1);
        else
        {// only 2 count
            bool call_0 = false;
            bool call_1 = false;

            if (THvQthLoc.isValidCallsign(list_str.at(0)))//if (!is_pfx(list_str.at(0)) && isValidCallsign(list_str.at(0)))
                call_0 = true;
            if (THvQthLoc.isValidCallsign(list_str.at(1)))//if (!is_pfx(list_str.at(1)) && isValidCallsign(list_str.at(1)))
                call_1 = true;

            if (call_0 && call_1)    //bin=11 int=3
                res = list_str.at(1);//res = list_str.at(1).mid(0,6);
            else if (call_0 && !call_1) //bin=10 int=2
                res = list_str.at(0);//res = list_str.at(0).mid(0,6);
            else if (!call_0 && call_1) //bin=01 int=1
                res = list_str.at(1);//res = list_str.at(1).mid(0,6);
            else
                res = list_str.at(0);//res = list_str.at(0).mid(0,6);   //bin=00 int=0
        }
    }
    return res;
}
void MultiAnswerModW::SetHisCallChanged(QString s)
{
    s_le_his_call = s; //qDebug()<<"e="<<s_le_his_call;
}
void MultiAnswerModW::DetectTextInMsg(QString str, QString &hisCall_inmsg,QString &hisLoc_inmsg,QString &myCall_inmsg,
                                      QString &rpt_inmsg,QString &cont_r_inmsg,QString &rr73_inmsg,
                                      int &row_queue,int &row_now,QString &sn_inmsg,QString &arrl_exch_imsg)
{
    //str="LZ2HVG RR73; LZ2HVV <...> +06"; //fox exception
    //str="TU; <...> LZ2HV R 589 NY";      //RU exception
    //str="TU; LZ2HV <...> R 589 0041";    //RU exception
    //str="<...> LZ33MM +05";              //v2 exception
    //str="LZ33MM <...> +07";              //v2 exception
    QString hisCallFromLe = "";//inportent only one slot needed     nowcall,//"" <- corr for eu VHF
    if (f_multi_answer_mod_std)//no problem bez tova-> && s_id_con==3
    {
        if (LsNow->GetRowCount()>0) hisCallFromLe = LsNow->model.item(0,0)->text();// <- importent
    }
    else hisCallFromLe = s_le_his_call;// || f_multi_answer_mod is a problem for eu vhf contest
    //qDebug()<<"e="<<str<<hisCallFromLe;

    bool is_fox_msg_for_me_as2call_ft8 = false;
    //??? We're in RTTY contest and have "nextCall" queued up: send a "TU; ..." message
    QString str0 = str+"xxxx";
    if (str0.mid(0,4)=="TU; ") str.remove("TU; ");
    int cst0 = str0.count(); //bool tu0 = false;
    if (cst0>6)
    {
        if (str0.mid(cst0-7,3)==" TU") str.remove(cst0-7,3);//2.76.5 str.remove(" TU");
    }
    str.remove("<");
    str.remove(">");
    str.remove(";");

    bool some_digits = false;
    //QString his_call_23 = ""; //2.71 LZ2HV 4UNR KN23, CQ 095 4UNR
    int pos_loc_call_as_grig = 100; //2.13 exeprion call_as_grig PA70, PA70X, PA70XX

    QStringList ls_text = str.split(" ");
    for (int i = ls_text.count()-1; i>=0; --i)
    {
        //"TA2NC RR73 SP9HWY <...> +00"
        //<...> LZ33MM +00              v2 exception
        //LZ33MM <...> +00              v2 exception
        //"TU; LZ2HV <...> R 589 NY"    TU;<-removed
        //"TU; <...> LZ2HV R 589 0001"  TU;<-removed
        //str="<...> +07";              msk144 +sh
        //ft8+msk144 + fox exeption for call no exist and v2 non-standard calls
        if ((s_mode==0 || s_mode==11 || s_mode==13 || s_mode==18 || allq65) && i>0 && ls_text.at(i)=="...") hisCall_inmsg="...";//ft4
        if (rr73_inmsg.isEmpty() && ls_text.at(i)=="RR73") rr73_inmsg = "RR73";//2.75
        else if (i!=0 && i!=1 && hisLoc_inmsg.isEmpty() && THvQthLoc.isValidLocator(ls_text.at(i)))//2.75 (i!=0 && i!=1)
        {
            hisLoc_inmsg = ls_text.at(i);
            pos_loc_call_as_grig = i;//2.13 exeprion call_as_grig PA70, PA70X, PA70XX
        }
        else if (hisCall_inmsg.isEmpty() && THvQthLoc.isValidCallsign(ls_text.at(i)))
            /*2.75 not good idea click on my TX mycall=hiscall->&& FindBaseFullCallRemAllSlash(ls_text.at(i))!=s_my_base_call*/
        {
            hisCall_inmsg = ls_text.at(i);
            if (!hisCall_inmsg.isEmpty())
            {   //my be all is digits
                bool all_dig = true;
                for (int j = 0; j < hisCall_inmsg.count(); ++j)
                {
                    if (hisCall_inmsg.at(j).isLetter())
                    {
                        all_dig = false;
                        break;
                    }
                }
                if (all_dig)// all is digits
                {
                    int rptsn = hisCall_inmsg.toInt(); //qDebug()<<hisCall_inmsg<<hisCall_inmsg.count()<<rptsn;
                    if (rptsn>=520001 && rptsn<=592047)//new ->2047  sn_inmsg.isEmpty() &&
                    {
                        rpt_inmsg = hisCall_inmsg.mid(0,2);
                        sn_inmsg = hisCall_inmsg.mid(2,4);//2.39 old EU VHF -> hisCall_inmsg = hisCallFromLe;
                        hisCall_inmsg = "";//2.39 new EU VHF
                    }
                    else if (rptsn>=1000 && rptsn<=7999)//1000-4095  RU DX SN     hisCall_inmsg.count() == 4 &&
                    {
                        sn_inmsg = hisCall_inmsg;
                        hisCall_inmsg = "";
                    }
                    else if (rptsn>=529 && rptsn<=599)//hisCall_inmsg.count() == 3 &&
                    {
                        rpt_inmsg = hisCall_inmsg;
                        hisCall_inmsg = "";
                    }
                    else
                    {
                        some_digits = true;//100-10000000000 exception
                        hisCall_inmsg = "";
                    }
                }
                else//2.01 exception no call frm to 10A-32A ARRL Field Day category
                {
                    if (hisCall_inmsg.count() == 3)//10A-32F  t1>="A" and t1<="F"
                    {
                        int t1 = (int)hisCall_inmsg.at(2).toLatin1();
                        int dg = hisCall_inmsg.midRef(0,2).toInt();
                        if (t1>=(int)'A' && t1<=(int)'F' && dg>=10 && dg<=32)//no need 01a-nocall -> && hisCall_inmsg.mid(0,2).toInt()>0
                        {
                            arrl_exch_imsg = hisCall_inmsg;
                            hisCall_inmsg = "";
                        }
                    }
                }
            }
            if (i==0 && !hisCall_inmsg.isEmpty())//1.73 exception lz2hv/qrp 73
            {
                if (FindBaseFullCallRemAllSlash(hisCall_inmsg)==s_my_base_call)
                {
                    if (my_call_have_slash) hisCall_inmsg = hisCallFromLe;//no_pfx_sfx_have_slash problem is-> no pfx no sfx but have slash     && !hisCallFromLe.isEmpty()
                    else hisCall_inmsg = "";
                    myCall_inmsg = ls_text.at(i);//qDebug()<<"1.73 exception lz2hv/qrp 73"<<"myCall_inmsg="<<myCall_inmsg<<"hisCall_inmsg="<<hisCall_inmsg;
                }
            }//end 1.73 exception lz2hv/qrp 73
            if (s_mode==12)// rpt_ms hisCall exception //////////////////// new MSK144MS //////////////////
            {
                bool is_rpt_ms = false;
                for (int x = 0; x < COUNT_RPT_MS; ++x)
                {
                    QString r_rpt = "R"+rpt_ms_p[x];
                    if (r_rpt == hisCall_inmsg)
                    {
                        is_rpt_ms = true;
                        break;
                    }
                }
                if (is_rpt_ms)
                {
                    rpt_inmsg = hisCall_inmsg;//no needed
                    hisCall_inmsg = "";
                }
            }////////////////////end new MSK144MS //////////////////
            /*if (ls_text.count()==3 && i==2 && !hisCall_inmsg.isEmpty())//2.71 LZ2HV 4UNR KN23, CQ 095 4UNR
            {
            	his_call_23 = hisCall_inmsg;
            	hisCall_inmsg="";            
            }*/
        }
        else if (myCall_inmsg.isEmpty() &&  THvQthLoc.isValidCallsign(ls_text.at(i)) &&
                 FindBaseFullCallRemAllSlash(ls_text.at(i))==s_my_base_call)//1.70
        {
            myCall_inmsg = ls_text.at(i);
            if ((s_mode==11 || s_mode==13 || s_mode==18 || allq65) && i>0) is_fox_msg_for_me_as2call_ft8 = true;//ft8 ft4 + fox exeption my call no first 1.69
        }
        else if (cont_r_inmsg.isEmpty() && ls_text.at(i)=="R") cont_r_inmsg = ls_text.at(i);//msk144 ft8 contest mode
        else if (/*i>1 && i<4 && */ls_text.at(i).count()==2)//ARRL Field Day category 1A-9F  t1>="A" and t1<="F"
        {
            QString s0 = ls_text.at(i);
            int t1 = (int)s0.at(1).toLatin1();
            int dg = s0.midRef(0,1).toInt();
            if (t1>=(int)'A' && t1<=(int)'F' && dg>=1 && dg<=9) arrl_exch_imsg = s0;//(int)s0.at(0).toLatin1()>0
        }
        else if (ls_text.at(i).count()==4)//RU DX SN 0001-0999
        {
            int rptsn = ls_text.at(i).toInt();
            if (rptsn>=1 && rptsn<=999) sn_inmsg = ls_text.at(i);
        }
        /*else if (ls_text.at(i)=="DE" && myCall_inmsg.isEmpty())//exeption DE SP9HWY/QRP R-09 and DE SP9HWY/QRP 73
             myCall_inmsg = list_macros.at(0);*/
    }
    /*if (!his_call_23.isEmpty() && hisCall_inmsg.isEmpty())//2.71 LZ2HV 4UNR KN23, CQ 095 4UNR
    {
    	hisCall_inmsg = his_call_23;	
    	his_call_23 = "";	
    }*/
    //qDebug().nospace()<<"hisCall="<<hisCall_inmsg<<" hisLoc="<<hisLoc_inmsg<<" myCall="<<myCall_inmsg<<" pos_loc="<<pos_loc_call_as_grig;
    /*if (pos_loc_call_as_grig==1)//2.14 exeption fox to me as pos=1 call msg //2.13 exeprion call_as_grig PA70, PA70X, PA70XX
       {
           hisCall_inmsg = hisLoc_inmsg;
           hisLoc_inmsg = "";
       }
       else if (pos_loc_call_as_grig==0)//2.14 exeption fox to me as pos=0 call msg
       {
           if (FindBaseFullCallRemAllSlash(hisLoc_inmsg)==s_my_base_call) myCall_inmsg = hisLoc_inmsg;
           hisLoc_inmsg = "";
       }
       else*/
    if (pos_loc_call_as_grig==3 && ls_text.count()==5)//2.75
    {   //SMsg->"KK2HV RR73; LZ2HV <RP79GD> +06", LZ2HV <...> R 589 NY", <...> LZ2HV R 589 0001", WA9XYZ KA1ABC R 16A EMA
        //<RP9DD> <RP79GD> R 590057 KN23SF, <RP9DD> <RP79GD> 590057 KN23SF
        if (FindBaseFullCallRemAllSlash(hisCall_inmsg)==s_my_base_call)
        {
            myCall_inmsg = hisCall_inmsg;//pos->hisCall_inmsg>0, pos myCall_inmsg is >0, no need->"&& i>0"
            if (s_mode==11 || s_mode==13 || s_mode==18 || allq65) is_fox_msg_for_me_as2call_ft8 = true;
        }
        hisCall_inmsg = hisLoc_inmsg;//Double click or RX fox=call_as_grig
        hisLoc_inmsg = "";
    }
    //2.13 END exeprion call_as_grig PA70, PA70X, PA70XX

    //1.73 exeption DE SP9HWY/QRP R-09 and DE SP9HWY/QRP 73
    if (row_queue==-1)// -1=ident find mam -2=no find mam
    {
        QString his_base_call = FindBaseFullCallRemAllSlash(hisCall_inmsg);
        row_queue = LsQueue->FindCallOrBaseCallRow(his_base_call);
        row_now   = LsNow->FindCallOrBaseCallRow(his_base_call);//qDebug()<<"MAMP== FIND"<<hisCall_inmsg<<row_queue<<row_now;
    }
    if (ls_text.at(0)=="DE" && myCall_inmsg.isEmpty() && !hisCall_inmsg.isEmpty())
    {
        if (row_queue==-2)// -1=ident find mam -2=no find mam
        {
            if (FindBaseFullCallRemAllSlash(hisCall_inmsg)==FindBaseFullCallRemAllSlash(hisCallFromLe))
                myCall_inmsg = list_macros.at(0);
            //qDebug()<<"NORM== exeption DE SP9HWY/QRP R-09 and DE SP9HWY/QRP 73";
        }
        else if (row_queue>-1 || row_now>-1)
        {
            myCall_inmsg = list_macros.at(0);
            //qDebug()<<"MAMP== exeption DE SP9HWY/QRP R-09 and DE SP9HWY/QRP 73";
        }
    }
    //qDebug()<<"EEE xeption DE SP9HWY/QRP R-09 and DE SP9HWY/QRP 73"<<row_queue<<row_now;
    //end 1.73 exeption DE SP9HWY/QRP R-09 and DE SP9HWY/QRP 73

    //qDebug()<<"1111="<<rpt_inmsg<<str<<myCall_inmsg<<hisCall_inmsg;
    QString trpt = ls_text.at(ls_text.count()-1); //2.71 LZ2HV 4UNR kn23, CQ 095 4UNR
    //old if (hisLoc_inmsg.isEmpty() && trpt!=hisCall_inmsg && trpt!=myCall_inmsg && !some_digits/* && his_call_23.isEmpty()*/)//1.70 for slash only calls
    if (hisLoc_inmsg.isEmpty() && rr73_inmsg.isEmpty() && trpt!=hisCall_inmsg && trpt!=myCall_inmsg && !some_digits)//2.75
    {   //rpt= +12,-12,R+12,R-12,R26,26,73,RRR,599,59
        bool arrl_sec = false;
        if (trpt!="RRR" && trpt!="73" && trpt.count()>1 && trpt.count()<4)
        {
            arrl_sec = true;
            for (int j = 0; j < trpt.count(); ++j)
            {
                if (trpt.at(j).isDigit())
                {
                    arrl_sec = false;
                    break;
                }
            }
            if (arrl_sec)//arrl section
            {
                if (arrl_exch_imsg.isEmpty()) arrl_exch_imsg = trpt;//arrl section Roundup
                else arrl_exch_imsg.append(" "+trpt);//arrl section Field Day
            }
        }
        if (!arrl_sec && rpt_inmsg.isEmpty()) rpt_inmsg = trpt;
        //if (tu0) rr73_inmsg = "RR73";
    }
    if (s_mode==0 || s_mode==11 || s_mode==13 || s_mode==18 || allq65)//ft4 ft8+msk144 + fox exeption for call no exist and v2 non-standard calls
    {	//"TA2NC RR73 SP9HWY <...> +00", <...> LZ2HV +00, LZ33MM <...> +00   v2 exception
        if (is_fox_msg_for_me_as2call_ft8)
        {
            rpt_inmsg = ls_text.at(ls_text.count()-1);
            rr73_inmsg = "";//RR73 not for me
        }
        if (hisCall_inmsg=="...") hisCall_inmsg="";//1.69 big exeption for fox msg
    }
    //2.75 "LZ2HV/B KN23" "W0A/B KN23"
    if (ls_text.count() == 2/*&& THvQthLoc.isValidCallsign(ls_text.at(0))*/)
    {
        int idx = ls_text.at(0).indexOf("/B");
        if (idx>2 && THvQthLoc.isValidLocator(hisCall_inmsg))
        {
            hisLoc_inmsg = hisCall_inmsg;
            hisCall_inmsg = ls_text.at(0);
        }
    }
    /*qDebug().nospace()<<"hisCall="<<hisCall_inmsg<<" hisLoc="<<hisLoc_inmsg<<" myCall="<<myCall_inmsg<<
    " rpt="<<rpt_inmsg<<" contest_mode="<<cont_r_inmsg<<" rr73="<<rr73_inmsg<<" sn_inmsg="<<sn_inmsg<<
    " arrl_exch_imsg="<<arrl_exch_imsg;*/
}
QString MultiAnswerModW::format_rpt_ma(QString s)
{
    QString ss;
    if (s_mode==0 || s_mode==11 || s_mode==13 || s_mode==18 || allq65)//msk144 ft8 ft4
    {
        if (f_multi_answer_mod_std && s_co_type==3)////52-59 for  v2
        {
            if (s[0].toLatin1()=='-' || s[0].toLatin1()=='+')
                ss="59";
            else
                ss=s;
        }
        else if (f_multi_answer_mod_std && s_co_type==5)//529-599
        {
            if (s[0].toLatin1()=='-' || s[0].toLatin1()=='+')
                ss="599";
            else
                ss=s;
        }
        else
        {
            if (s[0].toLatin1()!='-' && s[0].toLatin1()!='+')
            {
                s="+"+s;
            }
            if (s.toInt()==0)
                s.replace('-','+');
            ss=s[0];
            ss.append(QString("%1").arg(abs(s.toInt()),2,10,QChar('0')));
        }
    }
    else
        ss=s;
    return ss;
}
void MultiAnswerModW::SetDistUnit(bool f_)
{
    f_km_mi = f_;
}
QString MultiAnswerModW::CalcDistance(QString h, bool fkmmi)
{
    QString dist;
    QString c_test_loc = THvQthLoc.CorrectLocator(h);
    QString c_my_loc = THvQthLoc.CorrectLocator(list_macros.at(1));
    double dlong1 = THvQthLoc.getLon(c_my_loc);
    double dlat1  = THvQthLoc.getLat(c_my_loc);
    double dlong2 = THvQthLoc.getLon(c_test_loc);
    double dlat2 = THvQthLoc.getLat(c_test_loc);
    int dist_km = THvQthLoc.getDistanceKilometres(dlong1,dlat1,dlong2,dlat2);
    /*if (!fkmmi) dist = QString("%1").arg(dist_km,5,10,QChar(' '));//for sorting
    else dist = QString("%1").arg(THvQthLoc.getDistanceMilles(dlong1,dlat1,dlong2,dlat2),4,10,QChar(' '));//for sorting*/
    if (!fkmmi) dist = QString("%1").arg(dist_km);//2.70 no need for sorting ->' '
    else dist = QString("%1").arg(THvQthLoc.getDistanceMilles(dlong1,dlat1,dlong2,dlat2));//2.70 no need for sorting ->' '
    return dist;
}
bool MultiAnswerModW::isStandardCall(QString w)//,bool nobc
{
    //static QRegularExpression standard_call_re {
    //  R"(
    //      ^\s*				# optional leading spaces
    //      ( [A-Z]{0,2} | [A-Z][0-9] | [0-9][A-Z] )  # part 1
    //      ( [0-9][A-Z]{0,3} )                       # part 2
    //      (/R | /P)?			# optional suffix
    //      \s*$				# optional trailing spaces
    //  )", QRegularExpression::CaseInsensitiveOption | QRegularExpression::ExtendedPatternSyntaxOption};
    //return standard_call_re.match (w).hasMatch ();
    QRegExp rx("^\\s*([A-Z]{0,2}|[A-Z][0-9]|[0-9][A-Z])([0-9][A-Z]{0,3})(/R|/P)?\\s*$");
    rx.setCaseSensitivity(Qt::CaseInsensitive);
    bool res0 = rx.exactMatch(w); //qDebug()<<w<<res0;
    if (id_mshf==2 && !res0)//2.76.2    && !nobc
    {
        QString bc = FindBaseFullCallRemAllSlash(w);
        res0 = rx.exactMatch(bc);
    } //printf(" id_mshf= %d Call= %s isStd= %s\n",id_mshf,qPrintable(w),res0 ? "true" : "false");
    return res0; //return pomAll.isStandardCall(w);
}
void MultiAnswerModW::isStandardCalls(QString c1,QString c2,bool &fc1,bool &fc2,uint8_t &noQSO)
{
    fc1 = isStandardCall(c1);
    fc2 = isStandardCall(c2); //qDebug()<<"-------->"<<"MyC="<<fc1<<c1<<"HisC="<<fc2<<c2;
    noQSO = 0;
    if (s_co_type==0 || s_co_id==16 || s_co_id==17)//2.74 || s_co_type==6 s_co_id==16 ?
    {
        if (id_mshf!=2)
        {
            int c1c = c1.count();
            int c2c = c2.count();
            QString c1end = c1.mid(c1c-2,2);
            QString c2end = c2.mid(c2c-2,2);
            if (fc1 && fc2)// lz2hv/r  (lz2020hv lz2hv/p)
            {
                if ((c1end=="/P" && c2end=="/R") || (c1end=="/R" && c2end=="/P"))
                {
                    fc1 = false;
                    fc2 = false;
                }
            }
            else if (fc1 && !fc2) //LZ2HV LZ2HV/P  NOSTD->  LZ2HV/QRP LZ2020HV LZ2020HV/P, R5WM/R LZ2HV/QRP, R5WM/R LZ2222HV, R5WM LZ2HV/QRP
            {
                if (c1end=="/P" || c1end=="/R")
                {
                    QString bc2 = FindBaseFullCallRemAllSlash(c2);
                    if (!isStandardCall(bc2)) noQSO = 1;//lz2hv/p lz22hv
                    else noQSO = 2; //lz2hv/p lz2hv/mm
                    fc1 = false;
                }
            }
            else if (!fc1 && fc2) // LZ2HV/QRP R5WM/R, LZ2222HV R5WM/R, LZ2HV/QRP R5WM
            {
                if (c2end=="/P" || c2end=="/R")
                {
                    QString bc1 = FindBaseFullCallRemAllSlash(c1);
                    if (!isStandardCall(bc1)) noQSO = 3;//lz22hv lz2hv/p
                    else  noQSO = 4;//lz2hv/mm lz2hv/p
                    fc2 = false;
                }
            }
            else if (!fc1 && !fc2)// NOSTD->  LZ2HV/QRP LZ2020HV LZ2020HV/P
            {
                QString bc1 = FindBaseFullCallRemAllSlash(c1);
                QString bc2 = FindBaseFullCallRemAllSlash(c2);
                if 		( isStandardCall(bc1) &&  isStandardCall(bc2)) noQSO = 0;//lz2hv/mm lz3hv/gg
                else if (!isStandardCall(bc1) &&  isStandardCall(bc2)) noQSO = 5;//lz22hv   lz2hv/gg
                else if ( isStandardCall(bc1) && !isStandardCall(bc2)) noQSO = 6;//lz2hv/gg	lz22hv
                else if (!isStandardCall(bc1) && !isStandardCall(bc2)) noQSO = 7;//lz22hv	lz33hv
                //else noQSO = true;
            }
        }
        if (id_mshf>0)//2.76.2
        {
            if (id_mshf==2)//2.76.2 me_sfox his Basecall need to be std // && !fc2
            {
                QString bc2 = FindBaseFullCallRemAllSlash(c2);
                if (!isStandardCall(bc2)) noQSO = 100;
                else noQSO = 0;
            }
            if (id_mshf==1)//2.76.2 me_shound my Basecall need to be std // && !fc1
            {
                QString bc1 = FindBaseFullCallRemAllSlash(c1);
                if (!isStandardCall(bc1)) noQSO = 100;
                else noQSO = 0;
            }
        }
    }
    else
    {// if (!fc1 && !fc2) // for contests no use new logic eventual exception  //2.39 old EU VHF
        if (!fc1 && !fc2 && s_co_type!=3) noQSO = 100; //2.39 for new EU VHF
    } //qDebug()<<"MyC="<<fc1<<c1<<"HisC="<<fc2<<c2<<"BlockQSO="<<noQSO;
    //printf("id_mshf= %d\nMyCall= %s isStd= %s\nHiCall= %s isStd= %s\nnoQSO= %s\n--------\n",id_mshf,qPrintable(c1),fc1 ? "true" : "false",qPrintable(c2),fc2 ? "true" : "false",noQSO ? "true" : "false");
}
void MultiAnswerModW::SetTxSnV2(int v)
{
    s_txsn_v2 = v; //qDebug()<<"s_txsn_v2"<<s_txsn_v2;
}
QString MultiAnswerModW::MakeSMsg(QString hc0,QString hc1,QString mc,QString rpt)//2.76.2
{
    QString res;
    QString hbc0 = FindBaseFullCallRemAllSlash(hc0);
    QString hbc1 = FindBaseFullCallRemAllSlash(hc1);
    QString mbc  = mc;
    QString rp0  = rpt;
    if (rpt.isEmpty()) rp0 = "-10";
    if (id_mshf==2) mbc = FindBaseFullCallRemAllSlash(mc);
    res = hbc0+" RR73; "+hbc1+" <"+mbc+"> "+rp0;
    return res;
}
QString MultiAnswerModW::DecodeMacros(int row, QString id)//row from listNow id msg id
{
    int tx_id = id.toInt();//"Call"<<"dB"<<"Rx dB"<<"Dist"<<"Grid"<<"Freq"<<"Time"<<"IDrpt"<<"TTry"<<"GinTxT";
    QString str_out = str_macros_mam_[tx_id];
    //V2
    //9 click to someone else             %H %M %G4   //2.22
    //0 SP9HWY LZ2HV +00                  %H %M %R
    //1 SP9HWY LZ2HV R+00                 %H %M R%R   5b4aif
    //2 SP9HWY LZ2HV RR73                 %H %M RR73
    //3 TA2NC RR73; SP9HWY <LZ2HV> +00
    //4 CQ +??+ LZ2HV KN23				  CQ %M %G4
    QString my_call = list_macros.at(0);
    QString his_call = LsNow->model.item(row,0)->text();
    //bool his_call_is_std = true;//isStandardCall(his_call);
    bool my_call_is_std,his_call_is_std;
    uint8_t noQSO;
    isStandardCalls(my_call,his_call,my_call_is_std,his_call_is_std,noQSO);

    bool f_sf4r = false;//2.76sf
    //bool f_sfft = false;//2.76sf Free Text msg
    uint8_t nslot = SBslots->valueS();//2.76sf
    if (id_mshf==2)
    {
        nslot = 4;
        if (c_sf_rpt>=4) f_sf4r = true;//2.76sf
        if (s_msf_ftmsg) f_sf4r = true;//CbcqtypeSF->currentText()=="Free Msg" && !f_block_free_cq
    }

    if (tx_id==0) //click to someone else
    {
        if (!his_call_is_std && !my_call_is_std && noQSO!=100) str_out ="<"+his_call+"> "+my_call;
        else if (!his_call_is_std) his_call = "<"+his_call+">";
        else if (!my_call_is_std) str_out ="<"+his_call+"> "+my_call;
    }
    else if (tx_id==1 || tx_id==2) //1=rpt 2=R+rpt
    {
        if (s_co_type==3)//2.39
        {
            //his_call = "<"+FindBaseFullCallRemAllSlash(his_call)+">";
            //my_call  = "<"+s_my_base_call+">";
            //2.41 new new EU Contest, no base calls
            his_call = "<"+his_call+">";
            my_call  = "<"+my_call+">";
        }
        else if (!his_call_is_std && !my_call_is_std)
        {
            if (noQSO==0 || noQSO==1 || noQSO==2 || noQSO==6)
            {
                his_call = "<"+his_call+">";
                my_call = s_my_base_call;
            }
            if (noQSO==3 || noQSO==4 || noQSO==5)
            {
                his_call = FindBaseFullCallRemAllSlash(his_call);
                my_call = "<"+my_call+">";
            }
            if (noQSO==7)
            {
                his_call = "<"+his_call+">";
                my_call  = "<"+my_call+">";
            }
        }
        else if (!his_call_is_std && my_call_is_std) his_call = "<"+his_call+">";
        else if (his_call_is_std && !my_call_is_std) my_call  = "<"+my_call+">";
        c_sf_rpt++;
    }
    else if (tx_id==3 || tx_id==4) //3=RR73    id=="4" <- importent need to be here
    {
        QString next_queued = "";
        QString next_queued_tx_id = "";
        if (LsQueue->GetRowCount()>0)
        {
            next_queued = LsQueue->model.item(0,0)->text();
            next_queued_tx_id = LsQueue->model.item(0,7)->text();//2.69
        } //qDebug()<<next_queued<<next_queued_tx_id;
        bool f_tx_sm = false;//2.70
        if (!f_multi_answer_mod_std && (cb_tx_sm->isChecked() || id_mshf==2)) f_tx_sm = true; //2.70 //2.76
        //if (f_multi_answer_mod_std && cb_tx_sm_std->isChecked() && s_co_type==0) f_tx_sm = true; //2.71
        if (f_tx_sm && !f_tx_rx && !next_queued.isEmpty() && his_call_is_std && //2.70 added f_tx_sm, SBslots->valueS()>1 &&
                isStandardCall(next_queued) && LsNow->GetRowCount() >= nslot/*SBslots->valueS()-sfoxslot*/ &&
                (next_queued_tx_id == "1" || next_queued_tx_id == "2") && !f_sf4r) //not a good idea-> || next_queued_tx_id == "2"
        {
            bool exist = false;
            for (int i = 0; i<MAXSL; ++i)//max slots 5
            {
                if (t_list_i3b[i]==his_call)
                {
                    exist = true;
                    break;
                }
            }
            if (!exist)
            {
                t_list_i3b[s_count_nw_i3b]=his_call; //qDebug()<<"1-t_list_i3b Need Only ?="<<his_call;
                s_count_nw_i3b++;
                RefreshLists(s_count_nw_i3b);
            }
            int nw_i3b = LsNow->GetRowCount()-s_count_nw_i3b+s_pos_nw_i3b; //qDebug()<<"2------"<<row<<id<<nw_i3b<<LsNow->GetRowCount();
            //QString rptt = LsNow->model.item(nw_i3b,1)->text();
            //if (rptt.isEmpty()) rptt = "-10";//2.69 protection
            //str_out = his_call+" RR73; "+LsNow->model.item(nw_i3b,0)->text()+" <"+my_call+"> "+rptt;//2.76.2 stop
            str_out = MakeSMsg(his_call,LsNow->model.item(nw_i3b,0)->text(),my_call,LsNow->model.item(nw_i3b,1)->text());

            //qDebug()<<"2="<<s_count_nw_i3b<<LsNow->GetRowCount()<<nw_i3b<<next_queued<<str_out;
            s_pos_nw_i3b++;
            c_sf_rpt++;
        }//else if (LsNow->GetRowCount()-s_count_nw_i3b+s_pos_nw_i3b<LsNow->GetRowCount())
        else if (s_pos_nw_i3b-s_count_nw_i3b<0 && !f_sf4r && his_call_is_std)//2.76.2 added->his_call_is_std /*&& isStandardCall(next_queued)*/
        {
            int nw_i3b = LsNow->GetRowCount()-s_count_nw_i3b+s_pos_nw_i3b;//qDebug()<<"3000------"<<his_call<<his_call_is_std<<next_queued<<isStandardCall(next_queued);
            //QString rptt = LsNow->model.item(nw_i3b,1)->text();
            //if (rptt.isEmpty()) rptt = "-10";//2.69 protection
            //str_out = his_call+" RR73; "+LsNow->model.item(nw_i3b,0)->text()+" <"+my_call+"> "+rptt;//2.76.2 stop
            str_out = MakeSMsg(his_call,LsNow->model.item(nw_i3b,0)->text(),my_call,LsNow->model.item(nw_i3b,1)->text());

            //qDebug()<<"several more"<<s_count_nw_i3b<<LsNow->GetRowCount()<<nw_i3b;
            s_pos_nw_i3b++;
            c_sf_rpt++; //qDebug()<<"3------"<<row<<id<<his_call<<his_call_is_std<<next_queued<<LsNow->model.item(nw_i3b,0)->text();
        }
        /*else if (his_call_is_std && s_my_call_is_std)
            res = his_call+" "+s_my_base_call+" RR73";*/
        /*else if (!his_call_is_std && !my_call_is_std)
        {
            his_call = FindBaseFullCallRemAllSlash(his_call);
            my_call = s_my_base_call;
        }
        else if (!his_call_is_std && my_call_is_std)
            my_call  = "<"+my_call+">";
        else if (his_call_is_std && !my_call_is_std)
            his_call  = "<"+his_call+">";*/
        if (!his_call_is_std && !my_call_is_std)
        {
            if (noQSO==0 || noQSO==1 || noQSO==2 || noQSO==5 || noQSO==6 || noQSO==7) my_call  = "<"+my_call+">";
            else if (noQSO==3 || noQSO==4) his_call = "<"+his_call+">";
            else
            {
                his_call = FindBaseFullCallRemAllSlash(his_call);
                my_call = s_my_base_call;
            }
        }
        else if (!his_call_is_std && my_call_is_std) my_call  = "<"+my_call+">";
        else if (his_call_is_std && !my_call_is_std) his_call  = "<"+his_call+">";

        c_sf_r73++;//2.76sf 5=RR73 and 4=RPT
        if (id_mshf==2 && c_sf_rpt>=4 && c_sf_r73<5 && !s_msf_ftmsg)//exception 9-slots
        {
            if (LsQueue->GetRowCount()>0)
            {
                next_queued = LsQueue->model.item(0,0)->text();
                next_queued_tx_id = LsQueue->model.item(0,7)->text();
            }
            if (!f_tx_rx && LsQueue->GetRowCount()>0 && !next_queued.isEmpty() && isStandardCall(next_queued) &&
                    LsNow->GetRowCount() >= 8/*SBslots->valueS()+3 <-8*/ && next_queued_tx_id=="3")
            {
                bool exist = false;
                for (int i = 0; i<MAXSL; ++i)//max slots 5-6
                {
                    if (t_list_i3b[i]==next_queued)
                    {
                        exist = true;
                        break;
                    }
                } //qDebug()<<"exist---exeption------------->"<<next_queued<<exist;
                if (!exist)
                {
                    t_list_i3b[s_count_nw_i3b]=next_queued; //qDebug()<<"2-t_list_i3b Need Only ?="<<next_queued;
                    s_count_nw_i3b++;
                    RefreshLists(s_count_nw_i3b);
                    int nw_i3b = LsNow->GetRowCount()-s_count_nw_i3b+s_pos_nw_i3b;
                    str_out.append("#"+LsNow->model.item(nw_i3b,0)->text()+" "+my_call+" RR73");
                    s_pos_nw_i3b++;
                    c_sf_r73++;
                    //s_count_nw_i3b--;//2.76sf ???
                    if (LsNow->model.item(nw_i3b, 9)->text().isEmpty()) LsNow->SetItem(nw_i3b,9,gen_in_tx_time);//2.76sf
                    //qDebug()<<"Prev Call="<<his_call<<row<<"Nex NEW Msg="<<next_queued<<nw_i3b<<"c_rpt="<<c_sf_rpt<<"c_r73="<<c_sf_r73;
                    //for (int i = 0; i<MAXSL; ++i) qDebug()<<t_list_i3b[i];
                }
            }
        }
        //gen_in_tx_time->find decoded in tx period,and gen in tx period and no emited yet,important for RR73 removing msgs
        if (LsNow->model.item(row, 9)->text().isEmpty()) LsNow->SetItem(row,9,gen_in_tx_time);
    }

    str_out.replace(QString("%T"), his_call);
    str_out.replace(QString("%M"), my_call);
    /* ???
    str_out.replace(QString("%H"), DetectSufix(his_call,false));
    str_out.replace(QString("%O"), DetectSufix(my_call,false));
    str_out.replace(QString("%SH"), DetectSufix(his_call,true));
    str_out.replace(QString("%SO"), DetectSufix(my_call,true));
    */
    str_out.replace(QString("%R"), LsNow->model.item(row,1)->text());//my tx rpt
    str_out.replace(QString("%G4"), list_macros.at(1).mid(0,4));//my loc4
    str_out.replace(QString("%G6"), list_macros.at(1));//my loc6
    str_out.replace(QString("%N"), QString("%1").arg(s_txsn_v2,4,10,QChar('0')));//new s 0001

    //bool f = false; //str_out = "K3TT RR73; K7TT <LZ2HV> -04#<K8TT/QRP> <LZ2HV/QRP> RR73";
    //if (str_out.contains('/') || str_out.contains('<')) {qDebug()<<"IN ="<<str_out; f=true;}
    //qDebug()<<"IN ="<<str_out;
    if (id_mshf==2)//2.76.2 CQ +??+ LZ2HV KN23 //1 SP9HWY LZ2HV R+00
    {
        QStringList l0 = str_out.split('#');
        str_out.clear();
        for (int i = 0; i < l0.count(); ++i)//IN = "K3TT RR73; K7TT <LZ2HV> -04#K8TT LZ2HV RR73"
        {
            QString s0 = l0.at(i);//IN = "K1TT/P RR73; K6TT/R <SV2/LZ2HV> +14"
            if (s0.indexOf("RR73;")<0)
            {
                if (s0.indexOf('<')>-1)
                {
                    s0.remove('<');
                    s0.remove('>');
                }
                if (s0.indexOf('/')>-1)//K8TT/P LZ2HV RR73, K8TT/R LZ2HV RR73, <K8TT/QRP> LZ2HV RR73
                {
                    QStringList l = s0.split(' ');
                    if (l.count()>1)
                    {
                        s0.replace(l.at(0),FindBaseFullCallRemAllSlash(l.at(0)));
                        s0.replace(l.at(1),FindBaseFullCallRemAllSlash(l.at(1)));
                    }
                }
            }
            str_out.append(s0);
            if (i<l0.count()-1) str_out.append("#");
        }
    } //qDebug()<<"OUT="<<str_out; qDebug()<<"--------------------------";
    //qDebug()<<"c_rpt="<<c_sf_rpt<<"c_r73="<<c_sf_r73<<his_call<<tx_id<<str_out;
    return str_out;
}
void MultiAnswerModW::SetAuto(bool f) //2.35
{
    f_auto_on = f;
    if (!f)
    {
        ClearRecentFinal73();
        ClearAutoHuntReplies();
    }
    ResetCqPeriodWait();
}

bool MultiAnswerModW::AutoCallBlocked285(const QString &call)
{
 if(!IsAutoHuntActive()||call.isEmpty()||(exclusions285.calls.isEmpty()&&exclusions285.countries.isEmpty()))return false;
 QString prefix,country,continent;priority_country_db.FilndDbPfx(AutoCallExclusions285::normalized(call),prefix,country,continent);
 return exclusions285.blocked(call,FindBaseFullCallRemAllSlash(AutoCallExclusions285::normalized(call)),country);
}
bool MultiAnswerModW::SetAutoCallExclusions285(const QStringList &calls,const QStringList &countries,QString &error)
{
 error.clear();
 if(f_tx_rx){error=AutoCallExclusions285::text("Stop transmission before changing Auto Call exclusions.","Σταμάτησε την εκπομπή πριν αλλάξεις τους αποκλεισμούς Auto Call.");return false;}
 AutoCallExclusions285::Policy next;
 for(const QString &raw:calls){const QString c=AutoCallExclusions285::normalized(raw);if(c.isEmpty())continue;
  if(!THvQthLoc.isValidCallsign(c)||c.contains("...")||!QRegularExpression("^[A-Z0-9]+(?:/[A-Z0-9]+)*$").match(c).hasMatch()){
   error=AutoCallExclusions285::text("Invalid callsign: %1","Μη έγκυρο διακριτικό: %1").arg(raw);return false;}
  next.calls.insert(c);
 }
 const QStringList known=priority_country_db.GetCountries();
 for(const QString &raw:countries){const QString c=raw.trimmed();if(!known.contains(c)){error=AutoCallExclusions285::text("Unknown DXCC entity: %1","Άγνωστη χώρα DXCC: %1").arg(raw);return false;}next.countries.insert(c);}
 QSettings settings(FtFlowPaths::dataRoot()+"/settings/sv5byp_filters.ini",QSettings::IniFormat);
 settings.setValue("auto_call_exclusions285/calls",next.callList());settings.setValue("auto_call_exclusions285/countries",next.countryList());settings.sync();
 if(settings.status()!=QSettings::NoError){error=AutoCallExclusions285::text("Could not save Auto Call exclusions. Previous active exclusions remain.","Δεν αποθηκεύτηκαν οι αποκλεισμοί Auto Call. Οι προηγούμενοι ενεργοί αποκλεισμοί διατηρούνται.");return false;}
 exclusions285=next;PurgeAutoCallExclusions285();RefreshLists(0);return true;
}
void MultiAnswerModW::PurgeAutoCallExclusions285()
{
 if(f_tx_rx||!IsAutoHuntActive())return;
 QSet<QString> removed;
 for(ListA *list:{LsNow,LsQueue})for(int r=list->GetRowCount()-1;r>=0;--r){const QString call=list->model.item(r,0)->text();if(AutoCallBlocked285(call)){removed.insert(call);list->RemoveRow(r);}}
 for(const QString &call:removed){
  priority_waiting.remove(call);directed_waiting219.remove(call);unanswered_outgoing.remove(call);
  auto_hunt_replies.remove(FindBaseFullCallRemAllSlash(call));manual_targets233.remove(ManualKey233(call));
  recent_final73.remove(call);final73_rows.remove(call);final73_sent_rows.remove(call);
  if(manual_priority_call==call)manual_priority_call.clear();
 }
 if(!removed.isEmpty())c_sf_rpt=0;
}
void MultiAnswerModW::EditAutoCallExclusions285()
{
 if(f_tx_rx){QMessageBox::information(this,AutoCallExclusions285::text("Auto Call exclusions","Αποκλεισμοί Auto Call"),AutoCallExclusions285::text("Stop transmission before changing Auto Call exclusions.","Σταμάτησε την εκπομπή πριν αλλάξεις τους αποκλεισμούς Auto Call."));return;}
 QDialog dialog(this);dialog.setObjectName("autoCallExclusionsDialog285");dialog.setWindowTitle(AutoCallExclusions285::text("Auto Call exclusions","Αποκλεισμοί Auto Call"));dialog.setWindowFlags(dialog.windowFlags()&~Qt::WindowContextHelpButtonHint);dialog.resize(560,500);
 auto layout=new QVBoxLayout(&dialog);auto intro=new QLabel(AutoCallExclusions285::text("Excluded stations are never called in Auto Call. Normal and Auto CQ are unchanged.","Οι αποκλεισμένοι σταθμοί δεν καλούνται στο Auto Call. Τα Normal και Auto CQ δεν αλλάζουν."),&dialog);intro->setWordWrap(true);layout->addWidget(intro);
 layout->addWidget(new QLabel(AutoCallExclusions285::text("DXCC entities — select the countries to exclude:","Χώρες DXCC — επίλεξε όσες θέλεις να αποκλείσεις:"),&dialog));
 auto entities=new QListWidget(&dialog);entities->setObjectName("excludedCountries285");QStringList names=priority_country_db.GetCountries();names.sort();
 for(const QString &name:names){auto item=new QListWidgetItem(name,entities);item->setFlags(item->flags()|Qt::ItemIsUserCheckable);item->setCheckState(exclusions285.countries.contains(name)?Qt::Checked:Qt::Unchecked);}layout->addWidget(entities,1);
 layout->addWidget(new QLabel(AutoCallExclusions285::text("Excluded callsigns — separated by commas, spaces or new lines:","Αποκλεισμένα διακριτικά — χωρισμένα με κόμμα, κενό ή αλλαγή γραμμής:"),&dialog));auto calls=new QPlainTextEdit(&dialog);calls->setObjectName("excludedCalls285");calls->setMaximumHeight(100);calls->setPlainText(exclusions285.callList().join(", "));layout->addWidget(calls);
 auto note=new QLabel(AutoCallExclusions285::text("A base callsign also excludes its portable forms. A full portable entry excludes that exact call. Country identification uses the installed CTY database. Changes apply before the next transmission.","Το βασικό διακριτικό αποκλείει και τις φορητές μορφές του. Μια πλήρης φορητή καταχώριση αποκλείει μόνο αυτή τη μορφή. Η αναγνώριση χώρας χρησιμοποιεί τη βάση CTY. Οι αλλαγές ισχύουν πριν από την επόμενη εκπομπή."),&dialog);note->setWordWrap(true);layout->addWidget(note);
 auto buttons=new QDialogButtonBox(QDialogButtonBox::Ok|QDialogButtonBox::Cancel,&dialog);layout->addWidget(buttons);connect(buttons,&QDialogButtonBox::rejected,&dialog,&QDialog::reject);
 connect(buttons,&QDialogButtonBox::accepted,&dialog,[this,&dialog,entities,calls]{
  QStringList countries;for(int i=0;i<entities->count();++i)if(entities->item(i)->checkState()==Qt::Checked)countries<<entities->item(i)->text();QString error;
  if(!SetAutoCallExclusions285(calls->toPlainText().split(QRegularExpression("[,;\\s]+"),Qt::SkipEmptyParts),countries,error)){QMessageBox::warning(&dialog,AutoCallExclusions285::text("Auto Call exclusions","Αποκλεισμοί Auto Call"),error);return;}dialog.accept();
 });dialog.exec();
}

bool MultiAnswerModW::IsAutoHuntActive() const
{
    return auto_hunt && f_multi_answer_mod_std && (s_mode==11 || s_mode==13 || s_mode==18) && s_co_type==0 && id_mshf==0;
}
bool MultiAnswerModW::IsAutoHuntIdle() const
{
    return IsAutoHuntActive() && LsNow->GetRowCount()==0 && ReadyQueueCount()==0;
}
void MultiAnswerModW::SetAutoHunt(bool enabled)
{
    if (auto_hunt != enabled) ClearAutoHuntReplies();
    auto_hunt=enabled;
    if (enabled && IsAutoHuntActive() && SBqueueLimit->value()==0) SBqueueLimit->setValue(5);
    ResetCqPeriodWait();
    gen_msg();
}
void MultiAnswerModW::PublishDecodeFrequencies145()
{
    QStringList list;
    for(int row=0;row<LsNow->model.rowCount();++row){
        auto *call=LsNow->model.item(row,0);auto *item=LsNow->model.item(row,5);
        if(!call||call->text().isEmpty()||!item)continue;
        bool ok=false;double frequency=item->text().toDouble(&ok);
        if(ok&&qIsFinite(frequency)&&frequency>0&&frequency<=6000)list<<QString::number(frequency,'f',1);
    }
    list.removeDuplicates();
    if(list==last_decode_frequencies145)return;
    last_decode_frequencies145=list;emit NowDecodeFrequencies145(list);
}
void MultiAnswerModW::ExpireAutoHuntRows()
{
    if (!IsAutoHuntActive()) return;
    PruneExpiredTargets211();
}
void MultiAnswerModW::PruneExpiredTargets211(){
 if(f_tx_rx)return;const qint64 now=QDateTime::currentSecsSinceEpoch(),ms=QDateTime::currentMSecsSinceEpoch();const uint limit=SBmaxTP->GetMTP()?uint(period_time_sec*2.0*SBmaxTP->value()):uint(SBmaxTP->value()*60);bool changed=false;
 for(int i=LsNow->GetRowCount()-1;i>=0;--i){const auto call=LsNow->model.item(i,0)->text(),key=ManualKey233(call);bool expired=now-LsNow->model.item(i,8)->text().toLongLong()>=qint64(limit)&&!HasAutoHuntReply(call);
 if(!key.isEmpty()&&!manual_targets233.value(key).answered){auto t=manual_targets233.value(key);expired=t.attempts>=ManualAttemptLimit233()&&t.lastTx>0&&ms-t.lastTx>=qint64(period_time_sec*2000.0);}
 if(expired){SetBackupDB(call,LsNow->model.item(i,1)->text(),LsNow->model.item(i,2)->text(),LsNow->model.item(i,4)->text(),LsNow->model.item(i,10)->text(),LsNow->model.item(i,11)->text());LsNow->RemoveRow(i);if(!key.isEmpty())manual_targets233.remove(key);changed=true;}}
 if(changed){c_sf_rpt=0;RefreshLists(0);}
}
bool MultiAnswerModW::HasAutoHuntReply(const QString &call)
{
    return !auto_hunt_replies.isEmpty() && auto_hunt_replies.contains(FindBaseFullCallRemAllSlash(call));
}
bool MultiAnswerModW::RecordAutoHuntReply(const QString &call, const QString &message,
                                         bool directed, qint64 deadline)
{
    const QString base = FindBaseFullCallRemAllSlash(call);
    if(directed){const auto key=ManualKey233(call);if(!key.isEmpty())manual_targets233[key].answered=true;}
    if (!directed)
    {
        const QStringList words=message.simplified().toUpper().split(' ');
        if (words.size()!=3) return false;
        QString recipient=words[0], sender=words[1];
        recipient.remove('<'); recipient.remove('>');
        sender.remove('<'); sender.remove('>');
        if (!IsAutoHuntActive() && !IsPreferredCall(sender)) return false;
        // FT8/FT4 messages put the transmitting station second. Unknown hashes,
        // CQ, DE and free text are not evidence of a contact with somebody else.
        if (!THvQthLoc.isValidCallsign(recipient) || !THvQthLoc.isValidCallsign(sender) ||
            recipient.contains("...") || sender.contains("...") ||
            recipient=="CQ" || recipient=="DE" || recipient=="QRZ") return false;
        const QString receiver_base=FindBaseFullCallRemAllSlash(recipient);
        if (FindBaseFullCallRemAllSlash(sender)!=base || receiver_base==s_my_base_call ||
            base==s_my_base_call || receiver_base==base) return false;
        const QString payload=words[2];
        static const QRegularExpression report("^R?[+-][0-9]{2}$");
        if (!(payload=="RRR" || payload=="RR73" || payload=="73" ||
              (payload.size()==4 && THvQthLoc.isValidLocator(payload)) || report.match(payload).hasMatch())) return false;
    }

    AutoHuntReply &reply = auto_hunt_replies[base];
    if (deadline > reply.deadline)
    {
        reply.deadline = deadline;
        reply.directed = directed;
    }
    else if (deadline == reply.deadline && directed) reply.directed = true;
    return !directed;
}

QStringList MultiAnswerModW::ReleaseAutoHuntBusyStations(qint64 now)
{
    QStringList released;
    if (!f_auto_on || f_tx_rx) return released;
    for (auto it = auto_hunt_replies.begin(); it != auto_hunt_replies.end();)
    {
        if (it->deadline > now)
        {
            ++it;
            continue;
        }
        const QString call = it.key();
        const bool directed = it->directed;
        it = auto_hunt_replies.erase(it);
        if (directed) continue;
        if(IsManualPriority233(call))continue; // Explicitly selected targets retain their full real-TX attempt budget.

        const int active = LsNow->FindCallOrBaseCallRow(call);
        const int queued = LsQueue->FindCallOrBaseCallRow(call);
        if (active < 0 && queued < 0) continue;
        // No reply to us arrived during the receive period or its late decode pass.
        if (queued >= 0) LsQueue->RemoveRow(queued);
        if (active >= 0) LsNow->RemoveRow(active);
        released.append(call);
    }
    if (!released.isEmpty())
    {
        c_sf_rpt = 0;
        RefreshLists(0);
    }
    return released;
}
void MultiAnswerModW::ResetCqPeriodWait()
{
    cq_period_wait.invalidate();
}
bool MultiAnswerModW::IsUnansweredAutoCQ() const
{
    return !IsDraining() && !IsAutoHuntActive() && f_auto_on && f_multi_answer_mod_std && (s_mode==11 || s_mode==13 || s_mode==18) && s_co_type==0 && id_mshf==0 &&
           LsNow->GetRowCount()==0 && ReadyQueueCount()==0 && current_msg.startsWith("CQ ");
}
void MultiAnswerModW::SetCqPeriodWaitMinutes(int minutes)
{
    if (minutes<1 || minutes>5 || minutes==cq_period_wait_minutes) return;
    cq_period_wait_minutes = minutes;
    ResetCqPeriodWait(); // A changed setting starts a fresh interval with the next CQ.
}
void MultiAnswerModW::CheckCqPeriodWait(qint64 elapsed_ms)
{
    if (!IsUnansweredAutoCQ())
    {
        ResetCqPeriodWait();
        return;
    }
    // Change parity only after transmission has ended, never during an active QSO.
    if (!f_tx_rx && cq_period_wait.isValid() && elapsed_ms>=qint64(cq_period_wait_minutes)*60*1000)
    {
        ResetCqPeriodWait();
        emit EmitSwitchCQPeriod();
    }
}
qint64 MultiAnswerModW::CqPeriodRemainingMs(qint64 elapsed_ms) const
{
    if (!IsUnansweredAutoCQ() || !cq_period_wait.isValid()) return -1;
    if (elapsed_ms<0) elapsed_ms=cq_period_wait.elapsed();
    return qMax(qint64(0),qint64(cq_period_wait_minutes)*60000-elapsed_ms);
}
int MultiAnswerModW::FindExactFinal73Row(const QString &call) const
{
    // The general base-call lookup does not match a full portable callsign.
    // Closing confirmations belong to one exact completed contact, not a base.
    for(int row=0;row<LsNow->GetRowCount();++row)
        if(LsNow->model.item(row,0)->text().compare(call,Qt::CaseInsensitive)==0)return row;
    return -1;
}
void MultiAnswerModW::PruneRecentFinal73(bool removeRows)
{
    if(!final73_clock.isValid())return;
    const qint64 now=final73_clock.elapsed();
    for(auto i=recent_final73.begin();i!=recent_final73.end();){
        // Hard limit from the original completion; requests/replies never renew it.
        if(now-i.value().completed>=300000)i=recent_final73.erase(i);else ++i;
    }
    if(removeRows&&!f_tx_rx)for(const QString &call:final73_rows.values()){
        int row=FindExactFinal73Row(call);
        if(row<0){final73_rows.remove(call);final73_sent_rows.remove(call);continue;}
        if(!recent_final73.contains(call)||recent_final73.value(call).confirmed){
            LsNow->RemoveRow(row);final73_rows.remove(call);final73_sent_rows.remove(call);
        }
    }
}
void MultiAnswerModW::RememberFinal73(int row)
{
    if(!f_auto_on||!f_multi_answer_mod_std||!FtTiming251::supported(s_mode)||s_co_type!=0||id_mshf!=0)return;
    if(!final73_clock.isValid())final73_clock.start();
    PruneRecentFinal73(false);
    while(recent_final73.size()>=64){
        auto oldest=recent_final73.begin();for(auto i=recent_final73.begin();i!=recent_final73.end();++i)if(i.value().completed<oldest.value().completed)oldest=i;
        recent_final73.erase(oldest);
    }
    RecentFinal73 entry;for(int j=0;j<LsNow->GetColumnCount();++j)entry.row<<LsNow->model.item(row,j)->text();
    entry.ownCall=list_macros.value(0).toUpper();entry.completed=final73_clock.elapsed();
    entry.replyId=entry.row.value(7)=="4" ? 4 : 3; // Repeat the final we actually sent.
    recent_final73.insert(entry.row.value(0),entry);
}
bool MultiAnswerModW::HandleRecentFinal73(const QString &message,const QString &decodeStamp,qint64 decodeAgeMs)
{
    if(!f_auto_on||!f_multi_answer_mod_std||!FtTiming251::supported(s_mode)||s_co_type!=0||id_mshf!=0||recent_final73.isEmpty())return false;
    QString normalized=message.simplified().toUpper();normalized.remove('<');normalized.remove('>');
    const QStringList words=normalized.split(' ');
    if(words.size()!=3||words[0]!=list_macros.value(0).toUpper())return false;
    const QString &payload=words[2];
    bool reportAck=false;
    if(payload.size()==4&&payload[0]==QLatin1Char('R')&&
       (payload[1]==QLatin1Char('+')||payload[1]==QLatin1Char('-'))&&
       payload[2]>=QLatin1Char('0')&&payload[2]<=QLatin1Char('9')&&
       payload[3]>=QLatin1Char('0')&&payload[3]<=QLatin1Char('9')){
        int report=(payload[2].unicode()-'0')*10+payload[3].unicode()-'0';
        if(payload[1]==QLatin1Char('-'))report=-report;
        reportAck=report>=-50&&report<=49;
    }
    const bool needsAck=reportAck||payload=="RRR";
    if(!needsAck&&payload!="73"&&payload!="RR73")return false;
    PruneRecentFinal73(false);auto found=recent_final73.find(words[1]);if(found==recent_final73.end()||found->ownCall!=words[0])return false;
    const int row=FindExactFinal73Row(words[1]);
    if(row>=0&&!final73_rows.contains(words[1]))return false; // A genuine new/manual QSO keeps its sequence.
    if(AutoCallBlocked285(words[1]))return true;
    if(found->confirmed||decodeStamp.isEmpty())return true;
    // A late decoder stage from before QSO completion is not a new request.
    if(decodeAgeMs>=0&&decodeAgeMs>final73_clock.elapsed()-found->completed)return true;
    const int originalReplyId=found->row.value(7)=="4" ? 4 : 3;
    // 73 acknowledges either final. RR73 also acknowledges our original RR73,
    // but requests another 73 if that was our original final. Keep the original
    // snapshot until its hard deadline so delayed R-reports cannot reopen it.
    if(payload=="73"||(payload=="RR73"&&originalReplyId==3)){
        found->confirmed=true;found->pending=false;found->lastStamp=decodeStamp;
        if(!f_tx_rx&&row>=0){
            LsNow->RemoveRow(row);final73_rows.remove(words[1]);final73_sent_rows.remove(words[1]);
            RefreshLists(0);
        }
        return true;
    }
    if(found->replies>=2||IsDraining())return true;
    if(found->lastStamp==decodeStamp)return true; // Repeated decoder stages are one request.
    found->lastStamp=decodeStamp;
    if(final73_rows.contains(words[1]))return true;
    found->replyId=originalReplyId;
    found->pending=true;
    if(!f_tx_rx)gen_msg(); // The on-air waveform is never changed by a late decode.
    return true;
}
void MultiAnswerModW::AdmitRecentFinal73()
{
    if(f_tx_rx||(recent_final73.isEmpty()&&final73_rows.isEmpty()))return;
    PruneRecentFinal73();
    if(!f_auto_on||!f_multi_answer_mod_std||!FtTiming251::supported(s_mode)||s_co_type!=0||id_mshf!=0||IsDraining()||CollectingPriorityCandidates()||LsNow->GetRowCount()>=SelectedSlots())return;
    bool waiting=false;
    for(auto i=recent_final73.cbegin();i!=recent_final73.cend();++i)
        if(i.value().pending&&!i.value().confirmed&&i.value().replies<2){waiting=true;break;}
    if(!waiting)return;
    // Rare exact targets and freshly ready held contacts keep their priority.
    // Ordinary Queue traffic must not continually take every newly free slot.
    for(int r=0;r<LsQueue->GetRowCount();++r){
        const QString call=LsQueue->model.item(r,0)->text();
        if(FindExactFinal73Row(call)>=0)continue;
        auto held=priority_waiting.constFind(call);
        if(held!=priority_waiting.cend()&&!held.value().ready)continue;
        if(IsExactPreferredCall(call)||held!=priority_waiting.cend())return;
    }
    for(const QString &call:recent_final73.keys()){
        if(LsNow->GetRowCount()>=SelectedSlots())break;
        RecentFinal73 &entry=recent_final73[call];
        if(AutoCallBlocked285(call))continue;
        if(!entry.pending||entry.confirmed||entry.replies>=2||entry.ownCall!=list_macros.value(0).toUpper()||FindExactFinal73Row(call)>=0)continue;
        QStringList row=entry.row;row[7]=QString::number(entry.replyId);row[8]=QString::number(QDateTime::currentSecsSinceEpoch());row[9]="0";
        entry.pending=false;final73_rows.insert(call);LsNow->InsertItem_hv(row);
    }
}
void MultiAnswerModW::ClearRecentFinal73()
{
    recent_final73.clear();
    for(const QString &call:final73_rows.values())if(!pending_clear_now_calls.contains(call))pending_clear_now_calls.append(call);
    if(!f_tx_rx&&RemovePendingNowCalls()){final73_rows.clear();RefreshLists(0);}
}
void MultiAnswerModW::gen_msg()
{
    PurgeAutoCallExclusions285();
    if(f_tx_rx && (now_refresh_deferred || !manual_priority_call.isEmpty()))return;
    AdmitRecentFinal73();
    int rwc = qMin(LsNow->GetRowCount() - s_count_nw_i3b, SlotCeiling());
    /*if (s_msf)//???
    {
    	if ((c_sf_rpt + c_sf_r73)>=9) rwc++;    
    }*/  //qDebug()<<"rwc="<<rwc;
    //if (SBslots->valueS()==1 && rwc>1) rwc = 1;//2.71 stop for hiscalls 2.69 ? protection for exeption 1-slot but emitting 2
    //if (rwc>MAXSL) rwc = MAXSL;//2.71 stop for hiscalls 2.69 protection never emit more than 5 slots  //max slots 5
    QString prev_current_msg = current_msg; //qDebug()<<SBslots->valueS();
    current_msg = "";
    s_pos_nw_i3b = 0;

    if ((IsAutoHuntActive() || IsDraining()) && rwc<=0)
    {
        if (prev_current_msg!=current_msg) emit MamEmitMessage(current_msg,false,false,true);
        return; // Keep Auto armed and receive; hunting never sends unsolicited CQ.
    }

    if (rwc<=0)//start cq
    {
        if (!g_block_stop_auto && f_multi_answer_mod_std && (!cb_cont_ns->isChecked() || id_mshf==1))//2.52 ->!g_block_stop_auto eventual->!f_tx_rx &&
            emit EmitStopAuto(); // from set_macros stop auto and clar lists
        if (f_block_free_cq)
        {
            QString Myloc4 = list_macros.at(1).mid(0,4);
            current_msg = "CQ "+list_macros.at(0)+" "+Myloc4;
        }
        else current_msg = LeFreeCQ->text();
        if (id_mshf==2)//2.76sf ok
        {
            if (s_msf_ftmsg)//!f_block_free_cq && CbcqtypeSF->currentText()=="Free Msg" current_msg = "";
            {
                QString Myloc4 = list_macros.at(1).mid(0,4);
                current_msg = "CQ "+list_macros.at(0)+" "+Myloc4;
            }
        } //qDebug()<<"s_msf_ftmsg="<<s_msf_ftmsg<<current_msg;
        emit EmitQSOProgressMAM(5,true);//2.51
    }
    else
    {
        c_sf_rpt=0;
        c_sf_r73=0;
        for (int i = 0; i < rwc; ++i)
        {
            //only first  "Call"<<"dB"<<"Rx dB"<<"Dist"<<"Grid"<<"Freq"<<"Time"<<"IDrpt"<<"TTry"<<"GinTxT";
            current_msg.append(DecodeMacros(i,LsNow->model.item(i,7)->text()));
            if (i<rwc-1) current_msg.append("#");
            if (i==0) emit EmitDxParm(LsNow->model.item(i,0)->text(),LsNow->model.item(i,1)->text(),LsNow->model.item(i,4)->text());
        } //qDebug()<<"gen_msg() end-"<<"c_rpt="<<c_sf_rpt<<"c_r73="<<c_sf_r73;
        // Standard FT8/FT4 can use one spare slot for CQ at any occupancy.
        // Keep the original one-contact limit for the other protocols.
        const bool standard_ft_cq=f_multi_answer_mod_std && (s_mode==11 || s_mode==13 || s_mode==18) && s_co_type==0 && id_mshf==0;
        if (!IsDraining() && !IsAutoHuntActive() && cb_tx_cq_on_free_slot->isChecked() &&
            (standard_ft_cq || rwc < 2) && rwc < SBslots->valueS() && id_mshf!=2)
        {
            current_msg.append("#"); //QString Myloc4 = list_macros.at(1).mid(0,4);
            if (f_block_free_cq)
            {
                QString Myloc4 = list_macros.at(1).mid(0,4);
                current_msg.append("CQ "+list_macros.at(0)+" "+Myloc4);
            }
            else current_msg.append(LeFreeCQ->text());
        }
        int identif = LsNow->model.item(0,7)->text().toInt();//2.51
        emit EmitQSOProgressMAM(identif,true);//2.51
    }
    //V1
    //0 SP9HWY LZ2HV +00                  %H %M %R
    //1 SP9HWY LZ2HV R+00                 %H %M R%R   5b4aif
    //2 SP9HWY LZ2HV RR73                 %H %M RR73
    //3 "TA2NC RR73;" SP9HWY <LZ2HV> +00
    //4 CQ +??+ LZ2HV KN23				  CQ %M %G4
    if (prev_current_msg != current_msg)//2.35
    {
        //qDebug()<<"Msg="<<current_msg<<"Count="<<current_msg.count("#")+1;//2.59 +ft4 f_tx_rx &&
        if ((s_mode==11 || s_mode==13 || s_mode==18 || allq65) && f_auto_on && SBslots->valueS()==1 && LsNow->GetRowCount()<=1) emit MamEmitMessage(current_msg,false,true,true);
        else emit MamEmitMessage(current_msg,false,false,true); //qDebug()<<"Msg="<<current_msg.count();
    }
}
void MultiAnswerModW::SetSFMATxAll()//2.76sf
{
    static QString s0 = "-";
    QString s;
    s = LeFreeCQ->text();
    if (CbcqtypeSF->currentIndex()>0 && !f_block_free_cq)//if (CbcqtypeSF->currentText()=="Free Msg" && !f_block_free_cq)
    {
        s.append("#1");
        s_msf_ftmsg = true;
    }
    else
    {
        s.append("#0");
        s_msf_ftmsg = false;
    } //qDebug()<<"s_msf_ftmsg="<<s_msf_ftmsg;
    if (cb_tx_cq_on_free_slot->isChecked()) s.append("#1");//s.append("#"+QString("%1").arg(cb_tx_cq_on_free_slot->isChecked()));
    else s.append("#0");

    QString call6 = s_my_base_call;
    call6 = call6.left(6);
    call6 = call6.trimmed();
    s.append("#"+call6);
    bool madx = false;
    if (!f_multi_answer_mod_std && !isHidden()) madx = true;
    s.append("#"+QString("%1").arg(madx)); //qDebug()<<"MAM="<<f_multi_answer_mod_std<<isHidden();

    if (cb_otp_mamd_key->isChecked()) s.append("#1");//s.append("#"+QString("%1").arg(cb_otp_mamd_key->isChecked()));
    else s.append("#0");
    s.append("#"+QString("%1").arg(SBslots->valueS()));//for mamdx no TX OTP if slots is full

    if (s0==s) return;
    s0=s; //qDebug()<<s0.split("#")<<s0.split("#").count()<<"MADX Slots Limit="<<s0.split("#").at(6);
    s.append("#0#0");//protect
    emit EmitSFMATxAll(s);
}
void MultiAnswerModW::cb_otp_mamd_key_toggled()
{
    SetSFMATxAll();//2.76sf
}
void MultiAnswerModW::CbTxCqOnFreeSlotChanged(bool)
{
    SetSFMATxAll();//2.76sf, if SF no need refresh->!s_msf, otherwise it makes a bad message
    if (SBslots->valueS()>1 && id_mshf!=2) gen_msg();//need to upd CQ on free slot`1
}
void MultiAnswerModW::GetCurrentMsg()
{
    emit MamEmitMessage(current_msg,false,false,true);
}
void MultiAnswerModW::SBslotsValueChanged(int)
{
    c_sf_rpt=0; //qDebug()<<"SBslotsValueChanged RefreshLists0";
    RefreshLists(0);
    SetSFMATxAll();//2.76sf for mamdx no TX OTP if slots is full
}
int MultiAnswerModW::FindCallBackupDB(QString call)
{
    int res = -1;
    if (call.isEmpty()) return res;
    for (int i = 0; i<MAXB_DB; ++i)
    {
        if (backup_db_[i][0] == call)
        {
            res = i;
            break;
        }
    }
    return res;
}
void MultiAnswerModW::SetBackupDB(QString call,QString txr,QString rxr,QString g,QString s,QString e)
{
    //"Call"<<"Tx dB"<<"Rx dB"<<"Dist"<<"Grid"<<"Freq"<<"Time"<<"IDrpt"<<"TTry"<<"GinTxT"<<"s"<<"e";
    //"Call"<<"Tx dB"<<"Rx dB"        <<"Grid"                                           <<"s"<<"e";
    //"Call"=0
    //"Tx dB"=1
    //"Rx dB"=2
    //"Grid"=3
    //"s"=4
    //"e"=5
    if (call.isEmpty()) return;
    if (s_mode==0 || s_mode==11 || s_mode==13 || s_mode==18 || allq65)
    {
        if (txr.isEmpty() && rxr.isEmpty() && g.isEmpty() && s.isEmpty() && e.isEmpty()) return;
    }
    else
    {
        if (g.isEmpty()) return;
    }

    int pos_c = FindCallBackupDB(call);
    if (!s.isEmpty())
    {
        int sn = s.toInt();
        s = QString("%1").arg(sn);
    }
    if (pos_c != -1)
    {		// existing call
        if (!g.isEmpty()) backup_db_[pos_c][3] = g;
        if (s_mode==0 || s_mode==11 || s_mode==13 || s_mode==18 || allq65)
        {
            if (!txr.isEmpty()) backup_db_[pos_c][1] = txr;
            if (!rxr.isEmpty()) backup_db_[pos_c][2] = rxr;
            if (!s.isEmpty())   backup_db_[pos_c][4] = s;
            if (!e.isEmpty())   backup_db_[pos_c][5] = e;
        }
    }
    else
    {		// new call
        backup_db_[backup_db_pos_write][0] = call;
        backup_db_[backup_db_pos_write][3] = g;
        if (s_mode==0 || s_mode==11 || s_mode==13 || s_mode==18 || allq65)
        {
            backup_db_[backup_db_pos_write][1] = txr;
            backup_db_[backup_db_pos_write][2] = rxr;
            backup_db_[backup_db_pos_write][4] = s;
            backup_db_[backup_db_pos_write][5] = e;
        }
        else
        {   //overwrite some existing call (reset)
            backup_db_[backup_db_pos_write][1] = "";
            backup_db_[backup_db_pos_write][2] = "";
            backup_db_[backup_db_pos_write][4] = "";
            backup_db_[backup_db_pos_write][5] = "";
        }
        backup_db_pos_write++;
        if (backup_db_pos_write > (MAXB_DB-1)) backup_db_pos_write = 0;
    }

    /*for (int i = 0; i<backup_db_pos_write; ++i)
    {
        QString sss;
        for (int j = 0; j<6; ++j)
        {
            if (j==0) sss.append(" "+backup_db_[i][j].leftJustified(10,' '));
            else if (j==3) sss.append(" "+backup_db_[i][j].leftJustified(6,' '));
            else sss.append(" "+backup_db_[i][j].leftJustified(4,' '));
            if (j<5)sss.append("|");
        }
        qDebug()<<sss;
    }
    qDebug()<<"---------------------------------------------"<<backup_db_pos_write;*/
    //printf("backup_db_pos_writec=%d\n",backup_db_pos_write);
}
void MultiAnswerModW::GetBackupDB(int pos,QString &txr,QString &rxr,QString &g,QString &s,QString &e)
{
    g = backup_db_[pos][3];
    if (s_mode==0 || s_mode==11 || s_mode==13 || s_mode==18 || allq65)
    {
        txr = backup_db_[pos][1];
        rxr = backup_db_[pos][2];
        s   = backup_db_[pos][4];
        e   = backup_db_[pos][5];
    }
    else
    {
        txr = "";
        rxr = "";
        s   = "";
        e   = "";
    }
}
void MultiAnswerModW::ClrQueue()
{
    for(int row=0;row<LsQueue->GetRowCount();++row)manual_targets233.remove(ManualKey233(LsQueue->model.item(row,0)->text()));
    manual_priority_call.clear();
    for(int row=0;row<LsQueue->GetRowCount();++row)unanswered_outgoing.remove(LsQueue->model.item(row,0)->text());
    priority_waiting.clear();directed_waiting219.clear();priority_wait_order.clear();
    LsQueue->Clear_List();
}
void MultiAnswerModW::ClearContactsOnAutoOff()
{
    manual_targets233.clear();manual_payload_counted233=false;
    ClearAutoHuntReplies();
    manual_priority_call.clear();
    priority_waiting.clear();directed_waiting219.clear();priority_wait_order.clear();unanswered_outgoing.clear();priority_dirty=false;
    recent_final73.clear();final73_rows.clear();final73_sent_rows.clear();
    pending_clear_now_calls.clear();
    cancelled_now_during_tx.clear();
    now_refresh_deferred=false;
    // Clear both lists before generating a message: no waiting caller may
    // be promoted, and no cancelled attempt may reach the TX-end logger.
    LsQueue->Clear_List();
    LsNow->Clear_List();
    s_count_nw_i3b=0;
    c_sf_rpt=0; c_sf_r73=0;
    for (int i=0;i<MAXSL;++i) t_list_i3b[i]="";
    const bool oldBlock=g_block_stop_auto;
    g_block_stop_auto=true;
    gen_msg();
    g_block_stop_auto=oldBlock;
    QStringList empty;
    emit EmitHisCalls(empty);
    emit EmitMAMCalls(empty);
}
void MultiAnswerModW::RefreshBackupDbAll()//2.59
{
    for (int i = LsNow->model.rowCount()-1; i >= 0; --i)
    {
        SetBackupDB(LsNow->model.item(i,0)->text(),
                    LsNow->model.item(i,1)->text(),
                    LsNow->model.item(i,2)->text(),
                    LsNow->model.item(i,4)->text(),
                    LsNow->model.item(i,10)->text(),
                    LsNow->model.item(i,11)->text());
    }
}
void MultiAnswerModW::ClrNow()
{
    for(int row=0;row<LsNow->GetRowCount();++row)manual_targets233.remove(ManualKey233(LsNow->model.item(row,0)->text()));
    recent_final73.clear();final73_rows.clear();final73_sent_rows.clear();
    pending_clear_now_calls.clear();
    bool f_clr = false;
    if (LsNow->GetRowCount()>0) f_clr = true;
    if(f_tx_rx){
        now_refresh_deferred=true;
        for(int row=0;row<LsNow->GetRowCount();++row)
            cancelled_now_during_tx.insert(FindBaseFullCallRemAllSlash(LsNow->model.item(row,0)->text()));
    }
    RefreshBackupDbAll();
    LsNow->Clear_List();
    if(f_tx_rx){
        ResetCqPeriodWait();
        emit EmitMAMCalls(QStringList());
        if(f_clr)emit EmitHisCalls(QStringList());
        return;
    }
    if (LsQueue->GetRowCount()<=0)
    {
        gen_msg();//need to upd CQ
        QStringList l;
        l.clear();
        if (f_clr) emit EmitHisCalls(l);//2.71  2.72 no needed -> g_hf_b
        if (f_multi_answer_mod_std && f_clr && SBslots->valueS()<2) emit EmitMAFirstTX(false);//2.71
    }
    else
    {
        c_sf_rpt=0; //qDebug()<<"ClrNow RefreshLists0";
        RefreshLists(0);
    }
}
void MultiAnswerModW::ClrNowUserDoubleClick()
{
    recent_final73.clear();final73_rows.clear();final73_sent_rows.clear();
    pending_clear_now_calls.clear();
    RefreshBackupDbAll();
    LsNow->Clear_List();
}
void MultiAnswerModW::ClrSelectedNow(QStringList calls)
{
    if(RemoveSelectedNowCalls(calls) && !f_tx_rx)RefreshLists(0);
}
bool MultiAnswerModW::RemovePendingNowCalls()
{
    QStringList calls;
    calls.swap(pending_clear_now_calls);
    return RemoveSelectedNowCalls(calls);
}
bool MultiAnswerModW::RemoveSelectedNowCalls(const QStringList &calls)
{
    bool changed=false;
    for (int row=LsNow->GetRowCount()-1;row>=0;--row)
    {
        if (!calls.contains(LsNow->model.item(row,0)->text())) continue;
        const QString cancelled=LsNow->model.item(row,0)->text();
        if(f_tx_rx){
            now_refresh_deferred=true;
            cancelled_now_during_tx.insert(FindBaseFullCallRemAllSlash(cancelled));
        }
        pending_clear_now_calls.removeAll(cancelled);
        recent_final73.remove(cancelled);final73_rows.remove(cancelled);final73_sent_rows.remove(cancelled);
        SetBackupDB(LsNow->model.item(row,0)->text(),LsNow->model.item(row,1)->text(),
                    LsNow->model.item(row,2)->text(),LsNow->model.item(row,4)->text(),
                    LsNow->model.item(row,10)->text(),LsNow->model.item(row,11)->text());
        LsNow->RemoveRow(row);
        changed=true;
    }
    if (changed)
    {
        if(!f_tx_rx){
            s_count_nw_i3b=0;
            c_sf_rpt=0; c_sf_r73=0;
            for (int i=0;i<MAXSL;++i) t_list_i3b[i]="";
        }
        ResetCqPeriodWait();
        QStringList remaining;
        for (int row=0;row<LsNow->GetRowCount();++row) remaining.append(LsNow->model.item(row,0)->text());
        emit EmitMAMCalls(remaining);
    }
    return changed;
}
void MultiAnswerModW::BlockFrreCq(bool f)
{
    f_block_free_cq = f;

    if (f_block_free_cq)
    {
        if (dsty)
        {
            LeFreeCQ->setStyleSheet("QLineEdit{background-color:rgb(55,55,55);color:rgb(255,200,0)}");
            pb_use_free_cq->setStyleSheet("QPushButton{color:rgb(255,200,0)}");
        }
        else
        {
            LeFreeCQ->setStyleSheet("QLineEdit{background-color:"+ColorStr_[3]+";color:"+ColorStr_[1]+"}");
            pb_use_free_cq->setStyleSheet("QPushButton{color:"+ColorStr_[1]+"}");
        }
    }
    else
    {
        LeFreeCQ->setStyleSheet("QLineEdit{background-color:palette(Base);}");
        pb_use_free_cq->setStyleSheet("QPushButton{background-color:palette(Button);}");
    }
}
void MultiAnswerModW::SetStartFromTx2Tx1(bool f)
{
    s_start_qso_from_tx2 = f;
}
static bool g_block_setx = false;
static bool g_hf_b = false;
void MultiAnswerModW::ConfigRestrictW()
{
    const bool sv5byp_ft_std = f_multi_answer_mod_std && (s_mode==11 || s_mode==13 || s_mode==18) && s_co_type==0 && id_mshf==0;
    const bool restrict_second = g_hf_b && g_block_setx && !sv5byp_ft_std;
    if (f_multi_answer_mod_std)//(s_mode==11 || s_mode==13 || s_mode==18) &&
    {
        if ((gg_frest && !sv5byp_ft_std) || allq65) SBslots->setRange(1,1);// || s_mode==18
        else
        {
            if (s_co_type==0) SBslots->setRange(1,2);
            else SBslots->setRange(1,1);//<- importent eu vhf only 1 slot needed
        }
        cb_tx_sm->setHidden(true);
        cb_otp_mamd_key->setHidden(true);
        cb_cont_ns->setHidden(false);
        if (id_mshf==1) cb_cont_ns->setEnabled(false);
        else cb_cont_ns->setEnabled(true);
        SBslots->setHidden(false);//2.76
    }
    else
    {
        if (gg_frest || allq65) SBslots->setRange(1,1);// || s_mode==18
        else
        {
            if (s_mode==13) SBslots->setRange(1,2);//2.71 old=3
            else if (s_mode==18) SBslots->setRange(1,2);//2.71 old=3
            else SBslots->setRange(1,2); // user-selectable TX slots
        }

        cb_cont_ns->setHidden(true);
        //cb_tx_sm->setHidden(false);
        if (id_mshf==2)//2.76
        {
            SBslots->setHidden(true);
            cb_tx_sm->setHidden(true);
            cb_otp_mamd_key->setHidden(true);
        }
        else
        {
            SBslots->setHidden(false);
            cb_tx_sm->setHidden(false);
            if (s_mode==11)cb_otp_mamd_key->setHidden(false); //2.76sf for remove un comment
            //if (f_vsf_ && s_mode==11) cb_otp_mamd_key->setHidden(false);//2.76sf for remove
            else cb_otp_mamd_key->setHidden(true);
        }
    }

    const bool ordinary=(s_mode==11||s_mode==13||s_mode==18)&&s_co_type==0&&id_mshf==0;
    if(ordinary && (sv5byp_ft_std || (!gg_frest && !allq65)))SBslots->setRange(1,SlotCeiling());
    if (SBslots->maximumS()==1) SBslots->setEnabled(false);
    else SBslots->setEnabled(!restrict_second);

    if (s_mode!=11 && s_mode!=13 && s_mode!=18 && !allq65) emit EmitMAFirstTX(false);//2.76.4
    else
    {//2.71
        if (sv5byp_ft_std) emit EmitMAFirstTX(false);
        else if (restrict_second && f_multi_answer_mod_std && SBslots->valueS()>1) SBslots->setValue(1);
        else if (g_hf_b && f_multi_answer_mod_std && SBslots->valueS()>1/*||LsNow->GetRowCount()>1*/) emit EmitMAFirstTX(true);
        else if (f_multi_answer_mod_std && LsNow->GetRowCount()<2) emit EmitMAFirstTX(false);
        else emit EmitMAFirstTX(true);
    }
    //qDebug()<<g_hf_b<<g_block_setx<<f_multi_answer_mod_std<<SBslots->valueS();
    //qDebug()<<"valueS="<<SBslots->valueS()<<"value="<<SBslots->value();
    //printf("valueS=%d maximumS=%d\n",SBslots->valueS(),SBslots->maximumS());
}
void MultiAnswerModW::SetMsfS5SMsg(uint8_t mshf)//2.76
{
    if (mshf > 0 && s_mode==11)
    {
        id_mshf = mshf;
        if (mshf == 2) SBslots->SetMsfS5(true);
        else SBslots->SetMsfS5(false);
    }
    else
    {
        id_mshf = 0;
        SBslots->SetMsfS5(false);
    } //qDebug()<<"mode="<<s_mode<<"id_mshf="<<id_mshf;
    ConfigRestrictW();
    if (id_mshf==2)
    {
        Cbcqtype->setHidden(true);
        CbcqtypeSF->setHidden(false);
    }
    else
    {
        CbcqtypeSF->setHidden(true);
        Cbcqtype->setHidden(false);
    }
    CbCQChanged("");//2.76 for reset CQ to default CQ DX not possyble //printf("id_mshf=%d\n",s_msf);
    SetSFMATxAll();//2.76sf madx use isHidden() for sending OTP key, in MADX mod only, to msplayer
}
void MultiAnswerModW::RestrictSeTX(bool f)//2.71
{
    const bool changed=slot_second!=f;
    if(changed){if(slot_second)slot_preferred_second=SBslots->value();else slot_preferred_first=SBslots->value();}
    slot_second=f;
    g_block_setx = f;
    if(changed){
        QSignalBlocker blocker(SBslots);ConfigRestrictW();
        SBslots->setValue(qMin(SBslots->maximum(),f?slot_preferred_second:slot_preferred_first));
    }
    const bool sv5byp_ft_std = f_multi_answer_mod_std && (s_mode==11 || s_mode==13 || s_mode==18) && s_co_type==0 && id_mshf==0;
    SBslots->setEnabled(SBslots->maximumS()>1 && !(g_hf_b && f && !sv5byp_ft_std));
}
void MultiAnswerModW::setHfBand(bool f)
{
    g_hf_b = f;
    if (s_mode==11 || s_mode==13 || s_mode==18 || allq65) ConfigRestrictW();
    //ClrQueue();
    //ClrNow();
    //printf(" Hf Band =%s Mode =%d\n",f ? "true " : "false",s_mode);
}
void MultiAnswerModW::RefreshLRestrict_pub(bool f)
{
    ResetCqPeriodWait();
    gg_frest = f;
    if (f)
    {
        bool f_msg = false;
        if (SBslots->valueS()>1) f_msg = true;
        ConfigRestrictW();
        if (f_msg && SBslots->valueS()<2 && !isHidden())
        {
            QMessageBox msgBox(this);
            msgBox.setWindowTitle("MSHV");
            msgBox.setIcon(QMessageBox::Information);
            msgBox.setText(tr("In Settings MA, TX Slots: It Is Set To ONE.\n"
                              "Please choose another dial frequency.\n"
                              "MSHV will not operate on more than one slot\n"
                              "in the standard FT8 and FT4 HF sub-bands."));
            msgBox.setStandardButtons(QMessageBox::Ok);
            msgBox.button(QMessageBox::Ok)->animateClick(8000);//after 15sec auto close
            msgBox.button(QMessageBox::Ok)->setFixedWidth(85);
            msgBox.exec();
        }
    }
    else ConfigRestrictW();
}
void MultiAnswerModW::RefreshLRestrict()//2.23
{
    ResetCqPeriodWait();
    if (s_mode==11 || s_mode==13 || s_mode==18 || allq65)//clr for ft8 ft4
    {
        ClrQueue();
        ClrNow();
        ConfigRestrictW();
        s_last_bccall_tolog_excp = "_NONE_";//reset
    }
}
void MultiAnswerModW::SetMAStd(bool f)
{
    f_multi_answer_mod_std = f;
    // SV5BYP FT8/FT4 Standard operation resumes CQ when the active QSO list empties.
    // CNS remains user-selectable; neither this setting nor CQ generation turns Auto on.
    if (f && FtTiming251::supported(s_mode) && s_co_type==0 && id_mshf==0)
        cb_cont_ns->setChecked(true);
    RefreshLRestrict();
    // Keep the selected slot count, including one, when Standard is enabled.
    CbCQChanged("");
    QStringList l;
    l.clear();
    emit EmitHisCalls(l);//2.71
}
void MultiAnswerModW::SetBand()//for reset
{
    RefreshLRestrict();
}
void MultiAnswerModW::SetMode(int m)
{
    if (m == 14 || m == 15 || m == 16 || m == 17) allq65 = true;
    else allq65 = false;
    s_mode = m;
    RefreshLRestrict();
    if (s_mode!=11 && s_mode!=13 && s_mode!=18 && !allq65) emit EmitMAFirstTX(false);//2.71
}
void MultiAnswerModW::SetMacros(QStringList listm,int id_c0,int type_c0)
{
    //2.65 if Makros and RadioAndNet is closed and no changes
    //2.65 problem is if I TXing msg will be resetted
    if (list_macros==listm && s_co_type==type_c0 && s_co_id==id_c0) return;

    g_block_stop_auto = true;//2.52
    s_co_type = type_c0;
    s_co_id = id_c0;
    RefreshLRestrict();
    list_macros = listm; //qDebug()<<list_macros;

    QString my_c = list_macros.at(0);
    s_my_base_call = FindBaseFullCallRemAllSlash(my_c);
    //s_my_call_is_std = true;//isStandardCall(my_c);
    if (my_c.contains("/"))
    {
        my_call_have_slash = true;
    }
    else
    {
        //list_macros.replace(0, my_c.mid(0,6));//2.00 strip to 6char
        my_call_have_slash = false;
    }//qDebug()<<"TX RX ====="<<s_my_base_call<<my_call_have_slash;

    CbCQChanged("");
    BlockFrreCq(false);
    SetSFMATxAll();//2.76sf for my call
    gen_msg();
    g_block_stop_auto = false;//2.52
}
void MultiAnswerModW::SetQRG(QString s)
{
    if (s.isEmpty() || s.at(0).isLetter() || s.at(1).isLetter() || s.at(2).isLetter()) s_qrg = s;
    else s_qrg = QString("%1").arg(s.toInt(),3,10,QChar('0'));
    CbCQChanged("");
}
QString MultiAnswerModW::DetectCQTypeFromMacros(QString s)
{
    QString cqq = "CQ";
    int mci = s.indexOf(" %M");//my call  CQ XXXX %M
    QString cqq0 = s+"xxx";
    if (cqq0.mid(0,3)=="CQ " && mci > 3 && mci < 8)
    {
        bool islet = true;
        for (int i = 3; i < mci; ++i)
        {
            if (!s.at(i).isLetter()) islet = false;
        }
        if (islet) cqq = s.mid(0,mci);
    }
    return cqq;
}
void MultiAnswerModW::CbCQChanged(QString)
{
    if (s_co_type > 0 && f_multi_answer_mod_std)
    {
        for (int i = 0; i <6; ++i)
        {
            if (i==3) str_macros_mam_[i]="%T %M RR73";
            else
            {	//2.66 protection from sufix Macros
                QString s = list_macros.at(i+2);
                s.replace(QString("%H"),"%T");
                s.replace(QString("%O"),"%M");
                s.replace(QString("%SH"),"%T");
                s.replace(QString("%SO"),"%M");
                str_macros_mam_[i]=s;
            }
        }
    }
    else if (s_co_type == 0 && f_multi_answer_mod_std)//2.72
    {
        str_macros_mam_[0]="%T %M %G4";
        str_macros_mam_[1]="%T %M %R";
        str_macros_mam_[2]="%T %M R%R";
        str_macros_mam_[3]="%T %M RR73";
        str_macros_mam_[4]="%T %M 73";//2.72 new
        str_macros_mam_[5]="CQ %M %G4";
    }
    else//DXpedition no report -> 73
    {
        str_macros_mam_[0]="%T %M %G4";//2.47
        str_macros_mam_[1]="%T %M %R";
        str_macros_mam_[2]="%T %M R%R";
        str_macros_mam_[3]="%T %M RR73";
        str_macros_mam_[4]="%T %M RR73";
        str_macros_mam_[5]="CQ %M %G4";
    }//qDebug()<<str_macros_mam_[0]<<str_macros_mam_[1]<<str_macros_mam_[2]<<str_macros_mam_[3]<<str_macros_mam_[4]<<str_macros_mam_[5];

    if (s_co_type == 0 || !f_multi_answer_mod_std) Cbcqtype->setItemText(0,"CQ");//2.76
    else Cbcqtype->setItemText(0,DetectCQTypeFromMacros(str_macros_mam_[5]));

    if (!Cbcqtype->isHidden())
    {
        QString sc = Cbcqtype->currentText();//QString sr = Cbcqtype->itemText(0);//reset
        if (sc=="Free Msg")
        {
            LeFreeCQ->setEnabled(true);
            pb_use_free_cq->setEnabled(true);
            if (LeFreeCQ->text()=="PSE SYNC TIME")
            {
                QString sr = Cbcqtype->itemText(0);//reset
                QString Myloc4 = list_macros.at(1).mid(0,4);
                LeFreeCQ->setText(sr+" "+list_macros.at(0)+" "+Myloc4);//reset
                BlockFrreCq(false);
            }
        }
        else
        {
            LeFreeCQ->setEnabled(false);
            pb_use_free_cq->setEnabled(false);
            QString Myloc4 = list_macros.at(1).mid(0,4);

            if (sc=="TIME") LeFreeCQ->setText("PSE SYNC TIME");
            else if (!isStandardCall(list_macros.at(0))) LeFreeCQ->setText("CQ "+list_macros.at(0));
            else
            {
                sc.replace(QString("QRG"),s_qrg);//2.33
                LeFreeCQ->setText(sc+" "+list_macros.at(0)+" "+Myloc4);
            }
        }
    }
    if (!CbcqtypeSF->isHidden())//2.76
    {
        QString sc = CbcqtypeSF->currentText();//QString sr = CbcqtypeSF->itemText(0);
        if (CbcqtypeSF->currentIndex()>0)
        {
            LeFreeCQ->setEnabled(true);
            pb_use_free_cq->setEnabled(true);
            if 		(sc=="QSY To") 		 LeFreeCQ->setText("QSY TO 14092 KHZ");
            else if (sc=="QRM QSY To") 	 LeFreeCQ->setText("QRM QSY TO 14092 KHZ");
            else if (sc=="Call From To") LeFreeCQ->setText("CALL FROM 200 TO 3200 HZ");
            else if (sc=="QRX") 		 LeFreeCQ->setText("QRX 10 MIN");
            else if (sc=="QRT") 		 LeFreeCQ->setText("QRT 73 TO ALL");
            else if (sc=="Free Msg") 	 LeFreeCQ->setText("TYPE MESSAGE");
        }
        else
        {
            LeFreeCQ->setEnabled(false);
            pb_use_free_cq->setEnabled(false);
            QString Myloc4 = list_macros.at(1).mid(0,4);
            if (!isStandardCall(list_macros.at(0))) LeFreeCQ->setText("CQ "+list_macros.at(0));//2.76.2
            else LeFreeCQ->setText(sc+" "+list_macros.at(0)+" "+Myloc4);
        }
        SetSFMATxAll();//2.76sf
    }
    //ok Cbcqtype->clearFocus(); //ok->Qt::NoFocus if cq box noting happend Ctrl+` kyboard shortcut
    //setFocus();//if cq box noting happend Ctrl+` kyboard shortcut
}
void MultiAnswerModW::LeFreeCQtextChanged(QString)
{
    if (!Cbcqtype->isHidden())
    {
        if (Cbcqtype->currentText()=="Free Msg") BlockFrreCq(true);
        else BlockFrreCq(false);
    }
    if (!CbcqtypeSF->isHidden())//2.76sf
    {
        if (CbcqtypeSF->currentIndex()>0) BlockFrreCq(true);//if (CbcqtypeSF->currentText()=="Free Msg") BlockFrreCq(true);
        else BlockFrreCq(false);
        SetSFMATxAll();//2.76sf
    }
    if (LsNow->GetRowCount()<=0) gen_msg();//need to upd CQ
}
QString MultiAnswerModW::RemWSpacesInsideAndBegEnd(QString str)
{
    QString s;
    //int msg_count = 0;
    //RemWSpacesInside
    for (int i = 0; i<str.count(); i++) str.replace("  "," ");
    //RemBegEndWSpaces //2.64 stop
    /*for (msg_count = str.count()-1; msg_count>=0; msg_count--)
    {
        if (str.at(msg_count)!=' ')
            break;
    }
    s = str.mid(0,msg_count+1);
    msg_count = 0;
    for (msg_count = 0; msg_count<s.count(); msg_count++)
    {
        if (s.at(msg_count)!=' ')
            break;
    }
    s = s.mid(msg_count,(s.count()-msg_count));*/
    s = str.trimmed();
    return s;
}
/*bool MultiAnswerModW::IsMsgHaveValidCall(QString s)
{
    QStringList	msg = s.split(" ");
    bool loc_once = false;
    for (int i = msg.count()-1; i >= 0; --i)
    {
        if (!loc_once && THvQthLoc.isValidLocator(msg.at(i)))
        {
            loc_once = true;
        }
        else if (THvQthLoc.isValidCallsign(msg.at(i)))
            return true;
    }

    return false;
}*/
void MultiAnswerModW::UseFreeCq()
{
    /*if (!IsMsgHaveValidCall(LeFreeCQ->text()))//no emit empty text
    {
        QString text = "Message does not contains with valid call sign";
        QMessageBox::critical(this, "  Warning  ", text, QMessageBox::Ok);
        return;
    }*/
    QString str = LeFreeCQ->text();
    str = RemWSpacesInsideAndBegEnd(str);
    LeFreeCQ->setText(str);
    BlockFrreCq(false);
    SetSFMATxAll();//2.76sf
    if (LsNow->GetRowCount()<=0) gen_msg();//need to upd CQ
}
void MultiAnswerModW::SetTxRxMsg(bool f)
{
    f_tx_rx = f;
    if(!f)manual_payload_counted233=false;
    if (f)
    {
        gen_in_tx_time = "1";//1 tx 0 rx
        // Expiry is resolved before PTT; never erase the selected waveform here.
        final73_sent_rows=final73_rows;
        if (IsUnansweredAutoCQ())
        {
            if (!cq_period_wait.isValid()) cq_period_wait.start();
        }
        else ResetCqPeriodWait();
    }
    else
    {
        gen_in_tx_time = "0";
        if(slot_expiry_pending || (slot_expires_at>0&&!SlotAccessUnlocked()))RefreshSlotAccess();
        // The manual removals are already visible. The next message and
        // Queue promotion are prepared once the current transmission ends.
        const bool refresh=now_refresh_deferred || !manual_priority_call.isEmpty();
        now_refresh_deferred=false;
        cancelled_now_during_tx.clear();
        if(refresh)c_sf_r73=0;
        SetTxMsgEnd(RemovePendingNowCalls() || refresh);
        if(std::any_of(recent_final73.cbegin(),recent_final73.cend(),[](const RecentFinal73 &entry){return entry.pending;}))RefreshLists(0);
        if (cq_period_wait.isValid()) CheckCqPeriodWait(cq_period_wait.elapsed());
    }
}
void MultiAnswerModW::SetLastBcCallToLog(QString call)
{
    s_last_bccall_tolog_excp = call;
}
void MultiAnswerModW::SetTxMsgEnd(bool refresh)
{
    if(f_tx_rx && now_refresh_deferred)return;
    bool is_change = refresh;
    //qDebug()<<"TXing END====="<<f_tx_rx<<f_cfm73;
    //if (!f_tx_rx)//2.69 ???
    //{
    s_count_nw_i3b = 0;
    for (int i = 0; i <MAXSL; ++i) t_list_i3b[i]=""; //max slots 5
    //}

    for (int i = LsNow->GetRowCount()-1; i >=0; --i)
    {
        const QString finalCall=LsNow->model.item(i,0)->text();
        if(final73_rows.contains(finalCall)){
            // Confirmation-only rows never reach AddToLog or renew the QSO window.
            const bool sent=final73_sent_rows.contains(finalCall);
            const bool confirmed=recent_final73.contains(finalCall)&&recent_final73.value(finalCall).confirmed;
            if(!f_tx_rx&&(sent||confirmed)){
                if(sent&&recent_final73.contains(finalCall)){
                    RecentFinal73 &entry=recent_final73[finalCall];
                    if(++entry.replies>=2)entry.pending=false;
                }
                final73_rows.remove(finalCall);final73_sent_rows.remove(finalCall);LsNow->RemoveRow(i);is_change=true;
            }
            continue;
        }
        QString id_rpt = LsNow->model.item(i,7)->text();
        QString g_tx_t = LsNow->model.item(i,9)->text();
        bool f_id_rpt = false;//2.72
        if (id_rpt=="3" || id_rpt=="4") f_id_rpt = true;//2.72
        if (f_multi_answer_mod_std && s_co_id==15 && id_rpt=="2")
        {
            g_tx_t = "0";
            f_id_rpt = true;
        }
        //qDebug()<<"TXing-END== "<<"id_rpt="<<id_rpt<<"g_tx_t="<<g_tx_t<<f_id_rpt;
        if (f_id_rpt && g_tx_t=="0")//2.72
        {
            //gen_in_tx_time->find decoded in tx period,and gen in tx period and no emited yet,important for RR73 removing msgs
            //log_data_start & log_time_start, his_call, his_loc, rst_tx,  rst_rx
            //"Call"<<"dB"<<"Rx dB"<<"Dist"<<"Grid"<<"Freq"<<"Time"<<"IDrpt"<<"TTry"<<"GinTxT"
            QString comm = "MADX QSO";
            QString cont_id = "0";
            QString rxsn = "";
            QString rxex = "";
            bool f_addtolog = true;
            if (f_multi_answer_mod_std)
            {
                QString hisBaseCall_inmsg = FindBaseFullCallRemAllSlash(LsNow->model.item(i,0)->text());
                if (hisBaseCall_inmsg == s_last_bccall_tolog_excp) f_addtolog = false;
                if (f_addtolog)
                {
                    //s_last_bccall_tolog_excp = hisBaseCall_inmsg;
                    comm = "MASTD QSO";
                    if (s_co_type>1)
                    {
                        //All=2 and up
                        comm = s_cont_name[s_co_id];
                        cont_id = QString("%1").arg(s_co_id);
                        if (s_co_type==3)
                        {
                            QString s = LsNow->model.item(i,10)->text();
                            if (!s.isEmpty())
                            {
                                int sn = s.toInt();
                                rxsn = QString("%1").arg(sn);
                            }
                        }
                        else if (s_co_type==4)
                        {
                            rxex = LsNow->model.item(i,11)->text();
                        }
                        else if (s_co_type==5)
                        {
                            rxex = LsNow->model.item(i,11)->text();
                            QString s = LsNow->model.item(i,10)->text();
                            if (!s.isEmpty())
                            {
                                int sn = s.toInt();
                                rxsn = QString("%1").arg(sn);
                            }
                        }
                    }
                }
            }
            if (f_addtolog)
            {
                RememberFinal73(i);
                QStringList l;
                l<<LsNow->model.item(i,6)->text()<<LsNow->model.item(i,0)->text()
                <<LsNow->model.item(i,4)->text()<<LsNow->model.item(i,1)->text()
                <<LsNow->model.item(i,2)->text()
                <<comm<<rxsn<<rxex<<cont_id; //qDebug()<<"AddtoLog"<<LsNow->model.item(i,0)->text();
                emit AddToLog(l);
            }
            LsNow->RemoveRow(i);
            is_change = true;
        }
        //else if (id_rpt==wait_for && g_tx_t=="1")//exeption
        //else if (id_rpt=="3" && g_tx_t=="1")//exeption
        else if (f_id_rpt && g_tx_t=="1")//2.72 exeption
        {
            //gen_in_tx_time->find decoded in tx period,and gen in tx period and no emited yet,important for RR73 removing msgs
            LsNow->SetItem(i,9,"0");
        }
    }
    if (is_change)
    {
        c_sf_rpt=0; //qDebug()<<"SetTxMsgEnd RefreshLists0";
        RefreshLists(0);
    }
}
QString MultiAnswerModW::ManualKey233(QString call) const {
 call=call.trimmed().toUpper();call.remove('<');call.remove('>');if(manual_targets233.contains(call))return call;auto self=const_cast<MultiAnswerModW*>(this);auto base=self->FindBaseFullCallRemAllSlash(call);for(auto it=manual_targets233.cbegin();it!=manual_targets233.cend();++it)if(self->FindBaseFullCallRemAllSlash(it.key())==base)return it.key();return QString();
}
bool MultiAnswerModW::IsManualPriority233(QString call) const {return !ManualKey233(call).isEmpty();}
int MultiAnswerModW::ManualAttemptLimit233() const {int n=SBmaxTP->value();if(!SBmaxTP->GetMTP())n=int(std::ceil(n*60.0/qMax(0.1,period_time_sec*2.0)));return qMax(5,n);}
void MultiAnswerModW::MarkManualPriority233(QString call){
 call=call.trimmed().toUpper();call.remove('<');call.remove('>');if(call.isEmpty()||!HasAutoHuntCall(call))return;if(PriorityRow(call)>=0)manual_priority_call=call;if(IsManualPriority233(call)){priority_dirty=true;return;}if(manual_targets233.size()>=128)return;ManualTarget233 t;int row=LsNow->FindCallOrBaseCallRow(call);if(row>=0&&LsNow->model.item(row,7)->text().toInt()>1&&!unanswered_outgoing.contains(call))t.answered=true;manual_targets233.insert(call,t);priority_dirty=true;
}
void MultiAnswerModW::TrimManualQueue233(QString keep){
 const int cap=qMax(1,SBqueueLimit->value());while(LsQueue->GetRowCount()>cap){int pick=-1,score=100000;for(int row=0;row<LsQueue->GetRowCount();++row){const auto call=LsQueue->model.item(row,0)->text();if(call==keep)continue;int rank=PriorityScore(call);if(rank<score){score=rank;pick=row;}}if(pick<0)break;DropPriorityCall(LsQueue->model.item(pick,0)->text());}
}
void MultiAnswerModW::ExpireManualBeforeTx233(){
 if(f_tx_rx)return;bool changed=false;for(int row=LsNow->GetRowCount()-1;row>=0;--row){const auto call=LsNow->model.item(row,0)->text(),key=ManualKey233(call);if(key.isEmpty())continue;const auto state=manual_targets233.value(key);if(!state.answered&&state.attempts>=ManualAttemptLimit233()){SetBackupDB(call,LsNow->model.item(row,1)->text(),LsNow->model.item(row,2)->text(),LsNow->model.item(row,4)->text(),LsNow->model.item(row,10)->text(),LsNow->model.item(row,11)->text());LsNow->RemoveRow(row);manual_targets233.remove(key);changed=true;}}if(changed){c_sf_rpt=0;RefreshLists(0);}
}
void MultiAnswerModW::RecordManualTransmission233(const QString &payload){
 if(manual_payload_counted233||!f_tx_rx)return;manual_payload_counted233=true;QString text=payload.toUpper();text.remove('<');text.remove('>');for(auto it=manual_targets233.begin();it!=manual_targets233.end();++it){if(it.value().answered||LsNow->FindCallOrBaseCallRow(it.key())<0)continue;const QRegularExpression token("(?:^|[^A-Z0-9/])"+QRegularExpression::escape(it.key())+"(?:$|[^A-Z0-9/])");if(token.match(text).hasMatch()){++it.value().attempts;it.value().lastTx=QDateTime::currentMSecsSinceEpoch();}}
}
int MultiAnswerModW::PriorityRow(const QString &call) const
{
    for(int row=0;row<LsQueue->GetRowCount();++row)if(LsQueue->model.item(row,0)->text()==call)return row;return -1;
}
int MultiAnswerModW::PriorityWaitingCount(bool first) const
{
    int n=0;for(auto it=priority_waiting.cbegin();it!=priority_waiting.cend();++it)if(it.value().first==first)++n;return n;
}
int MultiAnswerModW::ReadyQueueCount() const
{
    int n=LsQueue->GetRowCount();for(auto it=priority_waiting.cbegin();it!=priority_waiting.cend();++it)if(!it.value().ready)--n;return qMax(0,n);
}
bool MultiAnswerModW::IsPriorityWaiting(const QString &call,bool first) const
{
    return priority_waiting.contains(call)&&priority_waiting.value(call).first==first;
}
void MultiAnswerModW::InvalidatePriorityReadiness()
{
    for(auto it=priority_waiting.begin();it!=priority_waiting.end();++it)it.value().ready=false;
    priority_dirty=true;
}
void MultiAnswerModW::RefreshPriorityVisuals()
{
    for(int row=0;row<LsQueue->GetRowCount();++row){auto item=LsQueue->model.item(row,0);const QString call=item->text();
        if(priority_waiting.contains(call)){
            const bool first=priority_waiting.value(call).first;QPixmap pixmap(18,18);pixmap.fill(QColor("#936D20"));QPainter painter(&pixmap);painter.setPen(Qt::white);painter.drawText(pixmap.rect(),Qt::AlignCenter,first?"1":"2");painter.end();
            item->setData(QIcon(pixmap),Qt::DecorationRole);item->setForeground(QColor("#C59438"));item->setData(true,Qt::UserRole+70);
            item->setToolTip(tr("Priority retry: %1. Waiting for a fresh CQ or direct call.").arg(first?"TX FIRST":"TX SECOND"));
        }else if(item->data(Qt::UserRole+70).toBool()){item->setData(QVariant(),Qt::DecorationRole);item->setData(QVariant(),Qt::ForegroundRole);item->setToolTip(QString());item->setData(false,Qt::UserRole+70);}
    }
}
void MultiAnswerModW::PrunePriorityState()
{
    for(auto i=directed_waiting219.begin();i!=directed_waiting219.end();)if(PriorityRow(*i)<0)i=directed_waiting219.erase(i);else ++i;
    for(auto it=manual_targets233.begin();it!=manual_targets233.end();)if(!HasAutoHuntCall(it.key()))it=manual_targets233.erase(it);else ++it;
    if(!priority_dirty)return;priority_dirty=false;
    if(!manual_priority_call.isEmpty() && PriorityRow(manual_priority_call)<0)manual_priority_call.clear();
    for(auto it=priority_waiting.begin();it!=priority_waiting.end();)if(PriorityRow(it.key())<0)it=priority_waiting.erase(it);else ++it;
    for(auto it=unanswered_outgoing.begin();it!=unanswered_outgoing.end();)if(!HasAutoHuntCall(*it))it=unanswered_outgoing.erase(it);else ++it;
    for(int i=priority_wait_order.size()-1;i>=0;--i)if(!priority_waiting.contains(priority_wait_order[i]))priority_wait_order.removeAt(i);
    RefreshPriorityVisuals();
}
void MultiAnswerModW::DropPriorityCall(const QString &call)
{
    const int row=PriorityRow(call);priority_waiting.remove(call);priority_wait_order.removeAll(call);unanswered_outgoing.remove(call);if(row>=0)LsQueue->RemoveRow(row);priority_dirty=true;PrunePriorityState();
}
void MultiAnswerModW::ClearPriorityWaiting()
{
    const QStringList calls=priority_waiting.keys();for(const QString &call:calls)DropPriorityCall(call);
}
bool MultiAnswerModW::PreparePriorityRetry(const QString &call,bool first)
{
    if(!IsPriorityWaiting(call,first)||f_tx_rx)return false;
    const int row=PriorityRow(call);if(row<0){priority_waiting.remove(call);return false;}
    // Discard the old report and timestamp. The fresh decoded packet will create a new row.
    LsQueue->RemoveRow(row);priority_waiting[call].ready=true;return true;
}
void MultiAnswerModW::UpdateFilterTabColors()
{
    if (count()<6) return; // Constructor callbacks cannot touch incomplete tabs.
    LsQueue->model.ApplyPriority();
    const QColor active=dsty ? QColor("#8DCE82") : QColor("#1D6D25");
    tabBar()->setTabTextColor(2,preferred_continents.isEmpty()?QColor():active);
    tabBar()->setTabTextColor(3,preferred_call_prefixes.isEmpty()?QColor():active);
    tabBar()->setTabTextColor(indexOf(bandSchedule),bandSchedule->HasEnabledSchedule()?active:QColor());
    if(alerts221)if(indexOf(alerts221)>=0)tabBar()->setTabTextColor(indexOf(alerts221),alerts221->hasRules()?active:QColor());
}
bool MultiAnswerModW::HasContinentPriority() const
{
    return !preferred_continents.isEmpty() && f_multi_answer_mod_std &&
           FtTiming251::supported(s_mode) && s_co_type==0 && id_mshf==0;
}
bool MultiAnswerModW::IsPreferredContinent(const QString &call) const
{
    if (!HasContinentPriority()) return false;
    QString prefix,country,continent;
    int cqZone=0;
    if(!priority_country_db.FilndDbPfx(call.trimmed().toUpper(),prefix,country,continent,&cqZone))return false;
    if(continent!="AS")return preferred_continents.contains(continent);
    // Both boxes reproduce the old whole-Asia preference, even for unknown regions.
    if(preferred_continents.contains("AS")||
       (preferred_continents.contains("AS1")&&preferred_continents.contains("AS2")))return true;
    const QString region=Sv5bypAsia::Group(country,cqZone);
    return !region.isEmpty()&&preferred_continents.contains(region);
}
bool MultiAnswerModW::HasPriorityFilters() const
{
    return (!preferred_continents.isEmpty() || !preferred_call_prefixes.isEmpty()) &&
           f_multi_answer_mod_std && (s_mode==11 || s_mode==13 || s_mode==18) && s_co_type==0 && id_mshf==0;
}
bool MultiAnswerModW::IsPreferredCall(const QString &call) const
{
    if (!HasPriorityFilters()) return false;
    const QString normalized=call.trimmed().toUpper();
    if (normalized.isEmpty() || normalized.contains("...")) return false;
    for (const QString &entry : preferred_call_prefixes)
        if (normalized.startsWith(entry)) return true;
    return false;
}
int MultiAnswerModW::PriorityScore(const QString &call) const
{
    if(!manual_priority_call.isEmpty() && call==manual_priority_call)return 200;
    if(IsManualPriority233(call))return 100;
    // Exact rare calls outrank broad prefixes, which still outrank continents.
    return (directed_waiting219.contains(call)?20:0)+int(IsPreferredContinent(call))+(priority_waiting.contains(call)?6:IsExactPreferredCall(call)?4:2*int(IsPreferredCall(call)));
}
bool MultiAnswerModW::IsExactPreferredCall(const QString &call) const
{
    if(IsManualPriority233(call))return true;
    return HasPriorityFilters() && (preferred_call_prefixes.contains(call.trimmed().toUpper()));
}
void MultiAnswerModW::SetAutoCallReportFirst(bool enabled)
{
    auto_call_report_first=enabled;
    QSettings settings(FtFlowPaths::dataRoot()+"/settings/sv5byp_filters.ini",QSettings::IniFormat);
    settings.setValue("auto_call_report_first",enabled);
    // Changing the preference never regenerates an active or on-air message.
}
bool MultiAnswerModW::ApplyCallPriorityText(const QString &text,QString &error)
{
    QStringList entries;
    const QRegularExpression validEntry("^[A-Z0-9]+(?:/[A-Z0-9]+)*$");
    for (QString entry : text.split(','))
    {
        entry=entry.trimmed().toUpper();
        if (entry.isEmpty()) continue;
        if (!validEntry.match(entry).hasMatch())
        {
            error=tr("Invalid entry: %1 (use commas)").arg(entry.left(40));
            return false; // Keep the last applied list unchanged.
        }
        if (!entries.contains(entry)) entries.append(entry);
    }
    preferred_call_prefixes=entries;
    QSettings settings(FtFlowPaths::dataRoot()+"/settings/sv5byp_filters.ini",QSettings::IniFormat);
    settings.setValue("priority_call_prefixes",preferred_call_prefixes);
    UpdateFilterTabColors();
    error.clear();
    if (!CollectingPriorityCandidates() && !f_tx_rx && f_auto_on) RefreshLists(0);
    return true;
}
void MultiAnswerModW::SetPriorityDecodeBusy(bool busy)
{
    priority_decode_busy=busy;
    if (!busy && (HasPriorityFilters()||!recent_final73.isEmpty()) && !f_tx_rx && f_auto_on) RefreshLists(0);
}
QString MultiAnswerModW::PrepareNextTxMessage()
{
    if(f_tx_rx||!f_auto_on||!f_multi_answer_mod_std||!FtTiming251::supported(s_mode)||s_co_type!=0||id_mshf!=0)return QString();
    PruneExpiredTargets211();
    RefreshSlotAccess();
    // The TX boundary closes candidate collection for this waveform only.
    // Rank everything decoded so far, even if a deep pass is still running.
    // Keep the actual decoder-busy state intact for later received messages.
    priority_tx_snapshot=true;
    RefreshLists(0);
    priority_tx_snapshot=false;
    return current_msg;
}
void MultiAnswerModW::RefreshLists(int c_plus)
{
    PurgeAutoCallExclusions285();
    if(f_tx_rx && (now_refresh_deferred || !manual_priority_call.isEmpty()))return;
    PrunePriorityState();
    const bool collecting=CollectingPriorityCandidates();
    const bool manualWaiting=!manual_priority_call.isEmpty() && PriorityRow(manual_priority_call)>=0;
    if(c_plus==0 && !manualWaiting)AdmitRecentFinal73();
    bool is_need_rfresh_lists = true; //qDebug()<<"RefreshLists==="<<c_plus<<LsNow->GetRowCount()<<LsQueue->GetRowCount();
    if (LsNow->GetRowCount() >= qMin(SlotCeiling(),MaximumAdmissionSlots() + c_plus) || LsQueue->GetRowCount()<=0) is_need_rfresh_lists = false;

    if ((collecting && !manualWaiting) || band_schedule_draining || stop_schedule_draining) is_need_rfresh_lists=false;
    static int prevnowc = 0;//2.71
    bool is_need_rfresh_hiscalls = true;
    if (!is_need_rfresh_lists && prevnowc == LsNow->GetRowCount()) is_need_rfresh_hiscalls = false;
    bool f_fr_msg_sf = false;
    if (id_mshf==2 && s_msf_ftmsg) f_fr_msg_sf = true;//CbcqtypeSF->currentText()=="Free Msg" && !f_block_free_cq

    if (is_need_rfresh_lists)
    {
        QVector<int> order,removed;
        for (int i=0; i<LsQueue->GetRowCount(); ++i) order.append(i);
        if (manualWaiting||HasManualPriorities233()||HasPriorityFilters()||!priority_waiting.isEmpty()||!directed_waiting219.isEmpty())
            std::stable_sort(order.begin(),order.end(),[this](int a,int b) {
                return PriorityScore(LsQueue->model.item(a,0)->text()) >
                       PriorityScore(LsQueue->model.item(b,0)->text());
            });
        for (int i : order)
        {
            // Recheck after higher-priority calls were admitted in this pass,
            // before an ordinary queued caller can consume the last free slot.
            const QString queuedCall=LsQueue->model.item(i,0)->text();
            const bool manual=queuedCall==manual_priority_call;
            if(collecting && !manual)continue;
            if(c_plus==0 && !manual)AdmitRecentFinal73();
            if(!manual && priority_waiting.contains(queuedCall) && !priority_waiting.value(queuedCall).ready)continue;
            // Only an exact preferred call may use the single temporary extra slot.
            if (LsNow->GetRowCount() >= qMin(SlotCeiling(),AdmissionSlotLimit(LsQueue->model.item(i,0)->text()) + c_plus)) continue;
            if (f_fr_msg_sf)//2.76sf max 4slots if free msg
            {
                if (LsNow->GetRowCount() >= SlotCeiling()/* edition limit */) break;
            }

            QStringList ls; //"Call"<<"dB"<<"Rx dB"<<"Dist"<<"Grid"<<"Freq"<<"Time"<<"IDrpt"<<"TTry"<<"GinTxT";
            for (int j = 0; j < LsQueue->GetColumnCount(); ++j) ls << LsQueue->model.item(i,j)->text();

            if (id_mshf==2 && ls.at(7)=="1")//2.76sf
            {
                if (c_sf_rpt>=4) continue;
                if (c_plus==0) c_sf_rpt++;//2.76sf count in gen_msg
            }

            QDateTime utc_t = QDateTime::currentDateTimeUtc();
            if (ls.at(6).isEmpty())//no start time
            {
                QString d=utc_t.toString("yyyyMMdd");
                QString t=utc_t.toString("hh:mm");
                ls.replace(6,d+" "+t);
            }
            QString ttry = QString("%1").arg(utc_t.toTime_t());//moze +15s
            ls.replace(8,ttry);  //qDebug()<<"ls.replace(8,ttry);"<<ttry;

            LsNow->InsertItem_hv(ls);
            if(manual)manual_priority_call.clear();
            priority_waiting.remove(ls.value(0));
            removed.append(i);
            if (LsNow->GetRowCount() >= MaximumAdmissionSlots()) break;
        }
        std::sort(removed.begin(),removed.end(),std::greater<int>());
        for(int row:removed)LsQueue->RemoveRow(row);
        priority_dirty=true;PrunePriorityState();

        QStringList lout;//2.00 for hash
        for (int i = 0; i < LsNow->GetRowCount(); ++i) lout<<LsNow->model.item(i,0)->text();
        emit EmitMAMCalls(lout);
    }
    if (c_plus == 0) gen_msg();

    prevnowc = LsNow->GetRowCount(); //qDebug()<<"MA= "<<is_need_rfresh_lists<<is_need_rfresh_hiscalls;
    if (is_need_rfresh_hiscalls)//2.71
    {
        QStringList lhc;
        for (int i = 0; i < LsNow->GetRowCount(); ++i) lhc<<LsNow->model.item(i,0)->text();
        if (LsNow->GetRowCount()<=0) lhc.clear();
        emit EmitHisCalls(lhc);
    }
    if (g_hf_b && f_multi_answer_mod_std)//2.71
    {
        if (SBslots->valueS()>1 || LsNow->GetRowCount()>1) emit EmitMAFirstTX(true);
        else if (LsNow->GetRowCount()<2) emit EmitMAFirstTX(false);
    }
    if (id_mshf==2 && LsNow->GetRowCount() >= 5/*SBslots->valueS() <-5*/) CbcqtypeSF->setEnabled(false);//s2.76sf
    else if (!CbcqtypeSF->isEnabled()) CbcqtypeSF->setEnabled(true);
}
static QString _s00_;
void MultiAnswerModW::SetTextMark(bool b,bool m)
{
    s_txt_mark_b = b;
    s_txt_mark_m = m;
    _s00_ = tr("Filtered By")+": "+tr("Call");
    if (s_txt_mark_b) _s00_.append(", "+tr("Band"));// band
    if (s_txt_mark_m) _s00_.append(", "+tr("Mode"));// mode
    Cb_dupes->setToolTip(tr("Maximum QSOs per Call")+"\n"+_s00_);
}
void MultiAnswerModW::SetInfoDupeQso(bool f)
{
    info_dupe_qso = f;
}
bool MultiAnswerModW::DialogIsCallDupeInLog(QString hisCall_inmsg)
{
    bool res = false;
    bool is_dupe = false;

    emit IsCallDupeInLog(hisCall_inmsg,1,is_dupe);//2.66 (0 or 1)=1-QSO 2=2-QSO 3=3-QSO

    if (is_dupe)
    {
        emit EmitGBlockListExp(true);//2.06
        setFocus(Qt::MouseFocusReason);//?? <-crash in decodelist.cpp bool MyDelegate::eventFilter
        //b_gen_msg->setFocus();//?? <-crash in decodelist.cpp QWidget* bool MyDelegate::eventFilter
        this->setFocus();

        //QString criter = "  Criteria are: By Call"; //Mode "+ModeStr(s_mode)+", Band "+s_band
        /*QString criter = " "+tr("Filtered By")+": "+tr("Call");
        if (s_txt_mark_b) criter.append(", "+tr("Band"));// band
        if (s_txt_mark_m) criter.append(", "+tr("Mode"));// mode*/

        QString text = "<p align='center'>"+tr("QSO Before")+": "+tr("Call")+" "+hisCall_inmsg//+"<br>"
                       +" "+_s00_+"<br>"+tr("Do You Want To Continue QSO?")+"</p>";//ModeStr(s_mode),s_band

        QMessageBox question(QMessageBox::Warning,"FTFlow",text,QMessageBox::Yes|QMessageBox::Cancel,this);question.button(QMessageBox::Yes)->setText(ManualUi261::answer(true));question.button(QMessageBox::Cancel)->setText(ManualUi261::answer(false));question.setDefaultButton(QMessageBox::Cancel);int ret=question.exec();

        switch (ret)
        {
        case QMessageBox::Cancel:
            res = true;
            break;
        case QMessageBox::Yes:
            res = false;
            break;
        default:
            res = true;
            break;
        }
        emit EmitGBlockListExp(false);//2.06
    }
    if(res&&map_selection_pending)map_selection_cancelled=true;
    return res;
}
void MultiAnswerModW::SetCntestOnlySdtc(bool f)
{
    f_con_only_sdtc = f; //qDebug()<<"f_cntest_only_sdtc="<<f_cntest_only_sdtc;
}
QString MultiAnswerModW::TryFormatRPTtoRST(QString rpt)//2.59
{
    QString rst = rpt;
    if ((s_mode==0 || s_mode==11 || s_mode==13 || s_mode==18 || allq65) && (s_co_type==3 || s_co_type==5))//ft4  3=52-59 for Contest v2  5=//529-599
    {
        int n = rst.toInt();
        int nn=(n+36)/6;
        if (nn<2) nn=2;
        if (nn>9) nn=9;
        rst = "5"+QString("%1").arg(nn)+"9";
        if (s_co_type==3) rst = rst.mid(0,2);
    }
    return rst;
}
void MultiAnswerModW::SetCfm73(bool f)
{
    f_cfm73 = f; //qDebug()<<"SetCfm73"<<f;
}
void MultiAnswerModW::SetIsLastTxRptCq(bool f)//2.66
{
    is_LastTxRptCq = f;
    if (!is_LastTxRptCq) s_dist_points = -1;//2.66 reset
}
void MultiAnswerModW::SetUseASeqMaxDist(bool f)//2.66
{
    f_aseqmaxdist = f;
}
void MultiAnswerModW::SetMaManAdding(bool f)
{
    s_man_adding = f;
}
void MultiAnswerModW::DecListTextAll(QString tx_rpt,QString str,QString freq,bool f_double_click,
                                     QString &his_call_for_ap,QString &his_loc_for_dist,bool hunt_start,bool manualPriority,bool dupeConfirmed233)
{
    //QDateTime utc_t = QDateTime::currentDateTimeUtc();
    //s_log_data_start=utc_t.toString("yyyyMMdd");
    //s_log_time_start=utc_t.toString("hh:mm");
    QString hisCall_inmsg = "";
    QString hisLoc_inmsg  = "";
    QString myCall_inmsg  = "";
    QString rpt_inmsg  = "";
    QString cont_r_inmsg  = ""; //msk144 ft8 contest mode R fictive
    QString rr73_inmsg  = "";   ////1.54=RR73 msk144 ft8 rr73
    int row_queue = -1;// -1=ident find mam   -2=no find mam
    int row_now = -1;  // -1=ident find mam   -2=no find mam
    QString sn_inmsg = "";//v.2.0 fictive
    QString arrl_exch_imsg = "";//v.2.01 fictive

    //QString nowcall = "";//inportent only one slot needed     nowcall,//"" <- corr for eu VHF
    //if (f_multi_answer_mod_std && LsNow->GetRowCount()>0)//no problem bez tova-> && s_id_con==3
    //nowcall = LsNow->model.item(0,0)->text();//call
    //qDebug()<<"nowcall"<<f_multi_answer_mod_std<<s_id_con<<LsNow->GetRowCount()<<nowcall;

    DetectTextInMsg(str, hisCall_inmsg,hisLoc_inmsg,myCall_inmsg,rpt_inmsg,cont_r_inmsg,rr73_inmsg,
                    row_queue,row_now,sn_inmsg,arrl_exch_imsg);
    if(AutoCallBlocked285(hisCall_inmsg)){
        if(f_double_click){if(map_selection_pending)map_selection_cancelled=true;QMessageBox::information(this,AutoCallExclusions285::text("Auto Call exclusions","Αποκλεισμοί Auto Call"),AutoCallExclusions285::text("%1 is excluded from Auto Call.","Το %1 είναι αποκλεισμένο από το Auto Call.").arg(hisCall_inmsg));}
        return;
    }
    if(f_tx_rx && !f_double_click && !cancelled_now_during_tx.isEmpty() &&
       cancelled_now_during_tx.contains(FindBaseFullCallRemAllSlash(hisCall_inmsg)))return;
    // Admission is performed by the timestamp/parity-checked decode path.
    // A second delivery through normal sequencing must not reopen/log the QSO.
    if(!f_double_click&&HandleRecentFinal73(str))return;
    if(!f_double_click&&final73_rows.contains(hisCall_inmsg))return;
    his_call_for_ap = hisCall_inmsg;
    his_loc_for_dist = hisLoc_inmsg;
    if (!myCall_inmsg.isEmpty() && !hisCall_inmsg.isEmpty()) ResetCqPeriodWait();
    //for now and=&&   or=|| if msg=DE SP9HWY/QRP R-15

    if ((!myCall_inmsg.isEmpty() || f_multi_answer_mod_std) && !hisCall_inmsg.isEmpty())
    {
        bool fc1,fc2;
        uint8_t noQSO;
        isStandardCalls(list_macros.at(0),hisCall_inmsg,fc1,fc2,noQSO);
        if (f_multi_answer_mod_std && f_con_only_sdtc)
        {
            if (!fc1 || !fc2) return;
        }
        if (noQSO==100) return; //two_no_sdtc

        int id_0qe_1nw_2ne = 2;//0=Queue,1=Now,2=New //2.47 moved here
        if (row_queue>-1) id_0qe_1nw_2ne = 0;
        if (row_now  >-1) id_0qe_1nw_2ne = 1;
        if(stop_schedule_draining && row_now<0)return; // Finish Now only; never start Queue or a new caller.
        if(!myCall_inmsg.isEmpty()&&IsManualPriority233(hisCall_inmsg))manual_targets233[ManualKey233(hisCall_inmsg)].answered=true;
        if(!f_double_click&&myCall_inmsg.isEmpty()&&IsManualPriority233(hisCall_inmsg)&&(row_now>=0||row_queue>=0)&&!str.startsWith("CQ ")&&!str.startsWith("QRZ ")&&!str.startsWith("DE "))return;
        if(manualPriority && row_now>=0){
            MarkManualPriority233(hisCall_inmsg);
            emit EmitDoubleClick();
            return; // A historical click cannot reset the current QSO stage.
        }
        if (IsDraining() && id_0qe_1nw_2ne==2) return;
        if (s_man_adding && id_0qe_1nw_2ne==2 && !f_double_click && !hunt_start) return;//2.73
        if (IsAutoHuntActive() && id_0qe_1nw_2ne==2 && !hunt_start && !f_double_click) return;

        //if (cb_no_dupes->isChecked() && id_0qe_1nw_2ne == 2) //2.47 kp4hf problem
        if (!hunt_start && Cb_dupes->currentIndex()>0 && id_0qe_1nw_2ne == 2 && (!f_multi_answer_mod_std || !f_double_click))//2.66
        {
            bool is_dupe = false;
            emit IsCallDupeInLog(hisCall_inmsg,Cb_dupes->currentIndex(),is_dupe);
            if (is_dupe) return;
        }
        /*if (f_multi_answer_mod_std && info_dupe_qso && f_double_click)//2.66=stop
        {
            if (DialogIsCallDupeInLog(hisCall_inmsg)) return;
        }*/

        ////////// ORG only for MSK, FT8/4 and not for contests and MA ///////////////////
        if (f_double_click && s_co_id==0 && f_multi_answer_mod_std && SBslots->valueS()==1 && !allq65) //2.71
        {
            QStringList lstr = str.split(" ");
            if (lstr.count() > 2) //CQ 236 LZ2HV
            {
                QString s = lstr.at(1);
                if (s.count()<4 && lstr.at(0)=="CQ") //only kHz 236
                {
                    bool alldig = true;
                    for (int j = 0; j < s.count(); ++j)
                    {
                        if (s.at(j).isLetter())
                        {
                            alldig = false;
                            break;
                        }
                    }
                    if (alldig) emit EmitDoQRG(s,str);
                }
            }
        }
        ///////////////////////////// END ORG ////////////////////////////////////////////

        //qDebug()<<LsQueue->FindCallRow(hisCall_inmsg)<<LsNow->FindCallRow(hisCall_inmsg);
        QString id_rpt = "0";
        bool block_rpt_all = true;
        if (!myCall_inmsg.isEmpty())//<-- && f_double_click
        {
            if (rpt_inmsg.isEmpty() && hisLoc_inmsg.isEmpty() && cont_r_inmsg.isEmpty() && rr73_inmsg.isEmpty() && arrl_exch_imsg.isEmpty())
            {//msg=0 only calls exeption if have slashs
                id_rpt = "1"; //qDebug()<<"MAM msg=0 only calls===================";
                block_rpt_all = false;
            }
            else if (rpt_inmsg.isEmpty() && (!hisLoc_inmsg.isEmpty() || !arrl_exch_imsg.isEmpty()))//1.84 down my be for later
            {//msg=0 KN23
                if (!cont_r_inmsg.isEmpty())  //msk144 ft8 c mode
                    id_rpt = "3";
                else
                {
                    if (f_multi_answer_mod_std && (s_co_type==2 || s_co_type==4)) id_rpt = "2";//msk144 ft8
                    else id_rpt = "1";
                }
                block_rpt_all = false;
            }
            else if (!rpt_inmsg.isEmpty() && rpt_inmsg.at(0)!='R' && rpt_inmsg.at(rpt_inmsg.count()-1).isDigit() && rpt_inmsg!="73")
            {//msg=1 +00
                if (!cont_r_inmsg.isEmpty()) id_rpt = "3";
                else id_rpt = "2";
                rpt_inmsg = format_rpt_ma(rpt_inmsg);
                block_rpt_all = false;
            }
            else if (!rpt_inmsg.isEmpty() && rpt_inmsg.at(0)=='R' && rpt_inmsg.at(rpt_inmsg.count()-1).isDigit())
            {//msg=2 R+00
                id_rpt = "3";
                rpt_inmsg.remove("R");
                rpt_inmsg = format_rpt_ma(rpt_inmsg);

                //if(f_multi_answer_mod_std && s_id_con>0)
                block_rpt_all = false;// i ot tx2=1 i ot tx3=2 se gubi lokatora pri std taka 4e puskaj gi
                //else
                //block_rpt_all = true;
            }
            else if (!rpt_inmsg.isEmpty() && rpt_inmsg.at(0)=='R' && !rpt_inmsg.at(rpt_inmsg.count()-1).isDigit() &&
                     rpt_inmsg.at(rpt_inmsg.count()-1)=='R')
            {//msg=3 RRR
                id_rpt = "3";
                block_rpt_all = true;
            }
            else if ((!rpt_inmsg.isEmpty() && rpt_inmsg=="73") || rr73_inmsg=="RR73")//1.54=RR73
            {//msg=4 73 or RR73
                //if (f_multi_answer_mod_std) id_rpt = "4";//2.72 stop
                //else id_rpt = "3";//2.72 stop
                id_rpt = "4";//2.72
                block_rpt_all = true;
            }
        }
        else if (f_multi_answer_mod_std && myCall_inmsg.isEmpty() && (f_double_click || hunt_start))//2.23
        {//msg=9 click to someone else
            if (!hunt_start && s_start_qso_from_tx2 && s_co_type!=3) id_rpt = "1";//2.31
            else id_rpt = "0";
            bool validReport=false;
            const int initialReport=tx_rpt.toInt(&validReport);
            if (id_0qe_1nw_2ne==2 && hunt_start && IsAutoHuntActive() && auto_call_report_first &&
                FtTiming251::supported(s_mode) && s_co_type==0 && id_mshf==0 && fc1 && fc2 &&
                validReport && initialReport>=-50 && initialReport<=49) id_rpt="1";
            block_rpt_all = false;
            if (!rpt_inmsg.isEmpty() && rpt_inmsg.at(0)=='R' && rpt_inmsg.at(rpt_inmsg.count()-1).isDigit())
                rpt_inmsg.remove("R");
        }
        else return;

        if (id_mshf==2 && id_rpt=="2") return;//2.76sf no answer to, mycall call +02
        if (id_0qe_1nw_2ne == 2 && block_rpt_all) return; //MAM no posible newcand with rpt-> RRR RR73 73
        /*QString tr0 = "";
        if (id_0qe_1nw_2ne == 2 && block_rpt_all) 
        {
        	//if (FindCallBackupDB(hisCall_inmsg)==-1) return;
        	if (!f_double_click || !f_multi_answer_mod_std) return;
        	id_rpt = "3";
        	tr0 = gen_in_tx_time;
        	//if (f_tx_rx) tr0 = "1";
        }*/

        bool is_checked = false;//2.66
        int c_que_limit = SBqueueLimit->value(); //2.39 no Queue
        // Map requests must queue instead of using the legacy zero-Queue preemption.
        // The visible Queue Limit setting is never changed.
        if(map_selection_pending||manualPriority)c_que_limit=qMax(1,c_que_limit);
        if (c_que_limit == 0)//2.39 no Queue   id_0qe_1nw_2ne -> 0=Queue,1=Now,2=New
        {
            bool f_aseqmd = false;
            if (f_aseqmaxdist && LsQueue->GetRowCount()==0 && SBslots->valueS()==1 && id_0qe_1nw_2ne==2)//2.66  && !TQueuedCall->haveQueuedCall() ???
            {
                if (!myCall_inmsg.isEmpty() && !hisCall_inmsg.isEmpty() && is_LastTxRptCq)//&& !hisLoc_inmsg.isEmpty()
                {
                    //int ds = MultiAnswerMod->CalcDistance(hisLoc_inmsg.mid(0,4),false).toInt();//false=kilometers
                    //int po=ds/500;  //ARRL Inter. Contest rules points, bad for VHF
                    //if (ds>500*po) po++;
                    //po++;
                    int po = -1;
                    if (hisLoc_inmsg.isEmpty()) po = 0; //<mycall> hiscall no loc
                    else po = CalcDistance(hisLoc_inmsg,false).toInt();//good for VHF false=kilometers
                    if (po > s_dist_points)
                    {
                        /*QString s;
                        if (LsNow->GetRowCount()>0) s = LsNow->model.item(0,0)->text();
                         		qDebug()<<"Change="<<s<<s_dist_points<<"to"<<hisCall_inmsg<<po;*/
                        s_dist_points = po;
                        if (LsNow->GetRowCount()==1) f_aseqmd = true;
                    }
                }
            }
            if (!manualPriority && (f_double_click || f_aseqmd) && id_0qe_1nw_2ne!=1 && id_0qe_1nw_2ne!=0 && LsQueue->GetRowCount()==0
                    && SBslots->valueS()==1 && LsNow->GetRowCount()==1) //2.59 all on the fly
            {
                if (f_multi_answer_mod_std && info_dupe_qso && f_double_click) //2.66=?
                {
                    is_checked = true;
                    if (DialogIsCallDupeInLog(hisCall_inmsg)) return;
                }
                ClrNowUserDoubleClick();
            }
            if (LsNow->GetRowCount() < SBslots->valueS()) c_que_limit = 1;
            else if (LsNow->GetRowCount() < AdmissionSlotLimit(hisCall_inmsg)) c_que_limit = qMax(1,c_que_limit);
        }
        // During decoding, reserve room for the still-free slots as well as Queue.
        // This allows later preferred decodes in the same batch to compete fairly.
        if (CollectingPriorityCandidates())
            c_que_limit=SBqueueLimit->value()+qMax(0,AdmissionSlotLimit(hisCall_inmsg)-LsNow->GetRowCount());
        if(map_selection_pending||manualPriority)c_que_limit=qMax(1,c_que_limit);
        if (f_auto_on && IsPreferredCall(hisCall_inmsg)) c_que_limit=qMax(1,c_que_limit);
        c_que_limit+=LsQueue->GetRowCount()-ReadyQueueCount(); // Unready bookmarks do not consume live Queue capacity.
        // Reserve one waiting place for an explicit click without dropping an automatic caller.
        if(manualPriority && (manual_priority_call.isEmpty() || PriorityRow(manual_priority_call)<0))
            ++c_que_limit;
        if(manualPriority)c_que_limit=qMax(c_que_limit,LsQueue->GetRowCount()+1);
        int replacePriorityRow=-1;
        const bool direct219=f_auto_on&&f_multi_answer_mod_std&&(s_mode==11||s_mode==13||s_mode==18)&&s_co_type==0&&id_mshf==0&&!myCall_inmsg.isEmpty()&&!block_rpt_all;
        if(direct219&&id_0qe_1nw_2ne==2&&LsQueue->GetRowCount()>=c_que_limit){
            int waiting=0;for(int n=0;n<LsQueue->GetRowCount();++n)if(directed_waiting219.contains(LsQueue->model.item(n,0)->text()))++waiting;
            if(waiting<qMax(1,SelectedSlots()))c_que_limit=LsQueue->GetRowCount()+1;
        }
        if (id_0qe_1nw_2ne == 2 && LsQueue->GetRowCount() >= c_que_limit)
        {
            if(manualPriority)return;
            int replace=-1;
            int lowestScore=PriorityScore(hisCall_inmsg);
            if (c_que_limit>0 && lowestScore>0)
                for (int i=LsQueue->GetRowCount()-1; i>=0; --i)
                {
                    const int score=PriorityScore(LsQueue->model.item(i,0)->text());
                    if (score<lowestScore) { lowestScore=score; replace=i; }
                }
            if (replace<0) return;
            replacePriorityRow=replace;
        }

        if (!dupeConfirmed233 && !is_checked && f_multi_answer_mod_std && info_dupe_qso && f_double_click) //2.66=?
        {
            if (DialogIsCallDupeInLog(hisCall_inmsg)) return;
        }

        QString dist = "?";
        if (!hisLoc_inmsg.isEmpty()) dist = CalcDistance(hisLoc_inmsg,f_km_mi);

        if (rpt_inmsg=="73" || rpt_inmsg=="RRR" || rpt_inmsg=="RR73") rpt_inmsg = "";//no update HisRxRptForMe

        //if (id_rpt == "9" || id_rpt == "0" || id_rpt == "1")//2.22  1.80 no update MyTxRptForHim
        if (id_rpt == "0" || id_rpt == "1" || id_rpt == "2")//2.22  1.80 no update MyTxRptForHim
        {
            /*if (f_multi_answer_mod_std && (s_co_type==3 || s_co_type==5))
                tx_rpt = FormatRPTtoRST(tx_rpt);*/
            if (f_multi_answer_mod_std) tx_rpt = TryFormatRPTtoRST(tx_rpt); //2.59
            tx_rpt = format_rpt_ma(tx_rpt);
        }
        else tx_rpt = "";
        //qDebug()<<"2="<<hisCall_inmsg<<"tx_rpt="<<tx_rpt;

        //if (id_0qe_1nw_2ne == 1) tx_rpt = "";//exist no update

        if(!myCall_inmsg.isEmpty()){unanswered_outgoing.remove(hisCall_inmsg);if(f_auto_on&&f_multi_answer_mod_std&&id_0qe_1nw_2ne!=1)directed_waiting219.insert(hisCall_inmsg);}

        if (id_0qe_1nw_2ne == 1)     //first upd if Now 1=Now
        {
            QString prev_id_rpt = LsNow->model.item(row_now,7)->text();//qDebug()<<prev_id_rpt<<id_rpt;
            // r296: Once this active FT QSO has accepted a directed closing,
            // a delayed earlier-stage decode must not replace its final 73.
            // Explicit/manual choices, contests and other modes retain their
            // existing behavior. Repeated closing messages remain processable.
            if (!f_double_click && f_auto_on && f_multi_answer_mod_std &&
                FtTiming251::supported(s_mode) && s_co_id==0 &&
                prev_id_rpt=="4" && id_rpt!="4") return;

            if (hisCall_inmsg.contains("/")) LsNow->SetItem(row_now,0,hisCall_inmsg);//1.73 update if have slash during QSO
            if (!tx_rpt.isEmpty()) LsNow->SetItem(row_now,1,tx_rpt);//1.80 no update MyTxRptForHim
            if (!rpt_inmsg.isEmpty()) LsNow->SetItem(row_now,2,rpt_inmsg);
            if (dist!="?") LsNow->SetItem(row_now,3,dist);
            if (!hisLoc_inmsg.isEmpty()) LsNow->SetItem(row_now,4,hisLoc_inmsg);
            LsNow->SetItem(row_now,5,freq);
            LsNow->SetItem(row_now,7,id_rpt);
            QString ttry = QString("%1").arg(QDateTime::currentDateTimeUtc().toTime_t());
            LsNow->SetItem(row_now,8,ttry);//reset time
            if (!sn_inmsg.isEmpty()) LsNow->SetItem(row_now,10,sn_inmsg);
            if (!arrl_exch_imsg.isEmpty()) LsNow->SetItem(row_now,11,arrl_exch_imsg);

            //qDebug()<<"C_msg="<<current_msg<<current_msg.mid(current_msg.count()-4,4);
            //qDebug()<<"RX= "<<LsNow->model.item(row_now,0)->text()<<"prev_id_rpt"<<prev_id_rpt<<"id_rpt"<<id_rpt;
            if (f_multi_answer_mod_std && s_co_id==15 && prev_id_rpt == "0" && id_rpt == "3")
            {
                LsNow->SetItem(row_now,9,"0");//1=tx 0=rx
                SetTxMsgEnd();
            }
            else if (f_tx_rx && SBslots->valueS()==1 && (id_rpt == "4" || id_rpt == "3"))//2.66
            {//if (f_tx_rx && (s_mode==11 || s_mode==13 || s_mode==18 || allq65) && SBslots->valueS()==1 && (id_rpt == "4" || id_rpt == "3"))
                //if (f_tx_rx && f_auto_on && SBslots->valueS()==1 && s_mode==11 && (id_rpt == "4" || id_rpt == "3"))
                //LsNow->SetItem(row_now,7,"3");//2.72 stop
                LsNow->SetItem(row_now,9,"0");//1 tx 0 rx gen_in_tx_time
                if (!f_cfm73 && id_rpt == "4") SetTxMsgEnd();
                else gen_msg();
                //qDebug()<<"000SetTxMsgEnd()"<<gen_in_tx_time<<id_rpt;
            }
            //else if (!f_cfm73 && prev_id_rpt == "2" && id_rpt == "4")//old 2.70  no needed -> f_multi_answer_mod_std &&
            else if (!f_cfm73 && (prev_id_rpt == "2" || prev_id_rpt == "3") && id_rpt == "4")//2.70
            {
                //LsNow->SetItem(row_now,7,"3");//2.72 stop out id for SetTxMsgEnd();
                LsNow->SetItem(row_now,9,"0");//1 tx 0 rx
                SetTxMsgEnd();
                //qDebug()<<"111SetTxMsgEnd()"<<gen_in_tx_time;
            }
            //else if (f_cfm73 && prev_id_rpt == "2" && id_rpt == "4")//old 2.47
            else if (f_cfm73 && (prev_id_rpt == "2" || prev_id_rpt == "3") && id_rpt == "4")//2.48 no needed -> f_multi_answer_mod_std &&
            {
                //LsNow->SetItem(row_now,7,"3");//2.72 stop out id for SetTxMsgEnd();
                gen_msg();
                //qDebug()<<"222SetTxMsgEnd()"<<gen_in_tx_time<<prev_id_rpt<<id_rpt;
            }
            else gen_msg();
        }
        else if (id_0qe_1nw_2ne == 0)//second upd if Queue 0=Queue
        {
            QVector<QPair<int,QString>> fields;
            if(manualPriority)
                {manual_priority_call=hisCall_inmsg.contains("/")?hisCall_inmsg:LsQueue->model.item(row_queue,0)->text();MarkManualPriority233(manual_priority_call);}
            if (hisCall_inmsg.contains("/")) fields.append(qMakePair(0,hisCall_inmsg));
            if (!tx_rpt.isEmpty()) fields.append(qMakePair(1,tx_rpt));
            if (!rpt_inmsg.isEmpty()) fields.append(qMakePair(2,rpt_inmsg));
            if (dist!="?") fields.append(qMakePair(3,dist));
            if (!hisLoc_inmsg.isEmpty()) fields.append(qMakePair(4,hisLoc_inmsg));
            fields.append(qMakePair(5,freq));fields.append(qMakePair(7,id_rpt));
            if (!sn_inmsg.isEmpty()) fields.append(qMakePair(10,sn_inmsg));
            if (!arrl_exch_imsg.isEmpty()) fields.append(qMakePair(11,arrl_exch_imsg));
            LsQueue->SetRowItems(row_queue,fields);
            if(manualPriority && !f_tx_rx)RefreshLists(0);
            if (id_mshf==2 && c_sf_rpt>=4 && c_sf_r73<5 && id_rpt=="3" && !s_msf_ftmsg) gen_msg();//2.76sf 9-slots
        }
        else if (id_0qe_1nw_2ne == 2)//thirt upd  2=New
        {
            //"Call"<<"dB"<<"Rx dB"<<"Dist"<<"Grid"<<"Freq"<<"Time"<<"IDrpt"<<"Try"<<"GinTxT"<<s<<e;
            QStringList lss;
            if (!rpt_inmsg.isEmpty()) rpt_inmsg = format_rpt_ma(rpt_inmsg);
            //QString g_tx_t = "";
            //if (f_multi_answer_mod_std && s_co_id==15 && id_rpt=="2") g_tx_t = "0";
            lss<<hisCall_inmsg<<tx_rpt<<rpt_inmsg<<dist<<hisLoc_inmsg<<freq<<""<<id_rpt<<""<<""<<sn_inmsg<<arrl_exch_imsg;
            if (replacePriorityRow>=0) LsQueue->RemoveRow(replacePriorityRow);
            if (!auto_hunt_replies.isEmpty())
                auto_hunt_replies.remove(FindBaseFullCallRemAllSlash(hisCall_inmsg));
            if(myCall_inmsg.isEmpty()&&(hunt_start||f_double_click))unanswered_outgoing.insert(hisCall_inmsg);
            if(manualPriority){manual_priority_call=hisCall_inmsg;MarkManualPriority233(hisCall_inmsg);}
            LsQueue->InsertItem_hv(lss); //qDebug()<<"IN= "<<hisCall_inmsg<<"id_rpt="<<id_rpt<<"g_tx_t="<<g_tx_t;
            const bool defer_during_tx = f_tx_rx &&
                ((hunt_start && IsAutoHuntActive()) ||
                 (f_multi_answer_mod_std && FtTiming251::supported(s_mode)));
            if (!defer_during_tx) RefreshLists(0);
            // Both Auto CQ and Auto Call keep late callers queued during TX.
        }
        if(manualPriority&&HasAutoHuntCall(hisCall_inmsg)){MarkManualPriority233(hisCall_inmsg);TrimManualQueue233(hisCall_inmsg);}
        if (f_double_click)
        {
            s_last_bccall_tolog_excp = "_NONE_";//reset add to log if I want to make QSO again
            emit EmitDoubleClick();
        }
    }
}
//#define _TEST_MASF_
#if defined _TEST_MASF_
#include <unistd.h>//for usleep
#endif
void MultiAnswerModW::SetTextForAutoSeq(QStringList list_in)
{
#if !defined _TEST_MASF_
    if (!list_in.isEmpty() && (s_mode==11 || s_mode==13 || s_mode==18 || allq65) && list_in.count()>9)//2.73 Dist Country
    {
        QString text_msg = list_in.at(4);
        QString tx_rpt = list_in.at(1);
        QString freq = list_in.at(9);//2.73 Dist Country
        QString hcap;//fictive
        QString hloc;//fictive
        DecListTextAll(tx_rpt,text_msg,freq,false,hcap,hloc);//false f_double_click
    }
#else
    static int uuu = 0;
    QStringList l;
    QString mc  = list_macros.at(0);//"LZ2HV";
    QString pf0 = "AA";
    QString pf1 = "BB";
    QString sf  = "TT";
    QString loc = "JO66";
    QString rpt = "R+02";
    int crpt = 10;
    for (int i = 0; i < crpt; ++i)
    {
        int i0 = i;
        sf = "TT";
        if ((i % 2)==0) sf = "TT";
        if (i>9)
        {
            i0 = i - 10;
            sf = "VV";
        }
        if (uuu==0) l<<mc+" "+pf0+QString("%1").arg(i0)+sf+" "+loc;
        if (uuu==1)
        {
            if (i<crpt/2) l<<mc+" "+pf0+QString("%1").arg(i0)+sf+" "+rpt;
            else l<<mc+" "+pf0+QString("%1").arg(i0)+sf+" "+loc;
        }
        if (uuu==2)
        {
            if (i<crpt/2) l<<mc+" "+pf1+QString("%1").arg(i0)+sf+" "+loc;
            else l<<mc+" "+pf0+QString("%1").arg(i0)+sf+" "+rpt;
        }
        if (uuu==3)
        {
            if (i<crpt/2) l<<mc+" "+pf1+QString("%1").arg(i0)+sf+" "+rpt;
            else l<<mc+" "+pf1+QString("%1").arg(i0)+sf+" "+loc;
        }
        if (uuu==4)
        {
            if (i<crpt/2)
            {}
            else l<<mc+" "+pf1+QString("%1").arg(i0)+sf+" "+rpt;
        }
    }
    if (!list_in.isEmpty() && (s_mode==11 || s_mode==13 || s_mode==18 || allq65) && list_in.count()>9)//2.73 Dist Country
    {
        QString text_msg = list_in.at(4);
        QString tx_rpt = list_in.at(1);
        QString freq = list_in.at(9);//2.73 Dist Country
        QString hcap;//fictive
        QString hloc;//fictive
        for (int i = 0; i < l.count(); ++i)
        {
            text_msg = l.at(i);//qDebug()<<"RX="<<text_msg;
            DecListTextAll(tx_rpt,text_msg,freq,false,hcap,hloc);//false f_double_click
            usleep(10000);
        } //qDebug()<<"-------------------------------------------------------------------------";
    }
    if (uuu<4) uuu++;
    else uuu=0;
#endif
}

void MultiAnswerModW::KeepOnlyManualQueue234(const QString &call)
{
 QStringList remove;for(int i=0;i<LsQueue->GetRowCount();++i){const QString other=LsQueue->model.item(i,0)->text();if(FindBaseFullCallRemAllSlash(other)!=FindBaseFullCallRemAllSlash(call))remove<<other;}
 for(const QString &other:remove)DropPriorityCall(other);
}
bool MultiAnswerModW::ConfirmManualMessage233(const QString &message)
{
 QString call,loc,own,rpt,contest,rr73,sn,exchange;int queued=-1,active=-1;
 DetectTextInMsg(message,call,loc,own,rpt,contest,rr73,queued,active,sn,exchange);
 if(AutoCallBlocked285(call)){QMessageBox::information(this,AutoCallExclusions285::text("Auto Call exclusions","Αποκλεισμοί Auto Call"),AutoCallExclusions285::text("%1 is excluded from Auto Call.","Το %1 είναι αποκλεισμένο από το Auto Call.").arg(call));return false;}
 if(call.isEmpty()||IsDraining())return false;
 bool mine=false,his=false;uint8_t impossible=0;
 isStandardCalls(list_macros.value(0),call,mine,his,impossible);
 if(impossible==100||(f_con_only_sdtc&&(!mine||!his)))return false;
 // Ask before discarding an opposite-period Queue. A declined duplicate must
 // leave both the old Queue and the TX period intact. Recheck active state
 // afterwards in HvTxW because the question runs a nested event loop.
 return HasAutoHuntCall(call)||!DialogIsCallDupeInLog(call);
}

bool MultiAnswerModW::AddMapSelection(const QString &call,const QString &grid,const QString &snr,const QString &frequency,bool *cancelled,bool dupeConfirmed233,const QString &message234)
{
    if(cancelled)*cancelled=false;
    if(AutoCallBlocked285(call)){if(cancelled)*cancelled=true;QMessageBox::information(this,AutoCallExclusions285::text("Auto Call exclusions","Αποκλεισμοί Auto Call"),AutoCallExclusions285::text("%1 is excluded from Auto Call.","Το %1 είναι αποκλεισμένο από το Auto Call.").arg(call));return false;}
    if(HasAutoHuntCall(call)&&message234.isEmpty())return true;
    if(IsDraining())return false;
    const bool previous=map_selection_pending,previousCancelled=map_selection_cancelled;
    map_selection_pending=true;map_selection_cancelled=false;
    QString selected,locator;
    // This constructs a manual outgoing-call request, not a received/decoded CQ row.
    DecListTextAll(snr,message234.isEmpty()?("CQ "+call+(grid.isEmpty()?QString():" "+grid)):message234,frequency,true,selected,locator,false,true,dupeConfirmed233);
    if(HasAutoHuntCall(call))MarkManualPriority233(call);
    const bool declined=map_selection_cancelled;
    map_selection_pending=previous;map_selection_cancelled=previousCancelled;
    if(cancelled)*cancelled=declined;
    return !declined&&HasAutoHuntCall(call);
}
