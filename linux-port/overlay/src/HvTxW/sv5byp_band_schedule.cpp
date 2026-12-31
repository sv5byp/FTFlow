#include "../ftflow_paths.h"
#include "sv5byp_band_schedule.h"
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QLineEdit>
#include <QCheckBox>
#include <QComboBox>
#include <QLabel>
#include <QScrollArea>
#include <QSettings>
#include <QCoreApplication>
#include <QSignalBlocker>
#include <QPushButton>
#include <QDialog>
#include <QTimer>
#include <QRegularExpression>
#include <QGridLayout>
#include <QFontMetrics>
#include <QStyle>
#include <QEvent>
#include <QTimeEdit>
#include <QHelpEvent>
#include <QToolTip>
#include <QTimeZone>
#define _BANDS_H_
#include "../config_band_all.h"
#undef _BANDS_H_
static QString schedulePath()
{ return FtFlowPaths::dataRoot()+"/settings/sv5byp_filters.ini"; }
Sv5bypBandSchedule::Sv5bypBandSchedule(QWidget *parent):QWidget(parent)
{
    setObjectName("multiAnswerFilter3");
    setMinimumSize(0,0);
    QVBoxLayout *layout=new QVBoxLayout(this);
    layout->setContentsMargins(4,2,4,2); layout->setSpacing(2);
    layout->setSizeConstraint(QLayout::SetNoConstraint);
    QHBoxLayout *top=new QHBoxLayout;
    zone=new QComboBox(this); zone->setObjectName("bandScheduleTimeZone");
    zone->addItem(tr("Local time"),false);zone->addItem("UTC",true);
    QSettings settings(schedulePath(),QSettings::IniFormat);
    zone->setCurrentIndex(settings.value("band_schedule/utc",false).toBool()?1:0);
    stop_enabled=new QCheckBox(tr("Stop at"),this);stop_enabled->setObjectName("bandScheduleStopEnabled");
    stop_time=new QTimeEdit(this);stop_time->setObjectName("bandScheduleStopTime");stop_time->setDisplayFormat("HH:mm");
    const QTime savedStop=QTime::fromString(settings.value("band_schedule/stop_time","00:00").toString(),"HH:mm");
    stop_time->setTime(savedStop.isValid()?savedStop:QTime(0,0));
    stop_enabled->setChecked(savedStop.isValid()&&settings.value("band_schedule/stop_enabled",false).toBool());
    stop_due_utc=QDateTime::fromString(settings.value("band_schedule/stop_due_utc").toString(),Qt::ISODateWithMs).toUTC();
    if(stop_enabled->isChecked()){
        const int state=settings.value("band_schedule/stop_state",0).toInt();
        stop_requested=state==1||state==2;stop_completed=state==2;
    }else stop_due_utc=QDateTime();
    start_enabled242=new QCheckBox(tr("Start up at"),this);start_enabled242->setObjectName("bandScheduleStartEnabled242");
    start_time242=new QTimeEdit(this);start_time242->setObjectName("bandScheduleStartTime242");start_time242->setDisplayFormat("HH:mm");
    const QTime savedStart=QTime::fromString(settings.value("band_schedule/start_time242","00:00").toString(),"HH:mm");
    start_time242->setTime(savedStart.isValid()?savedStart:QTime(0,0));
    start_enabled242->setChecked(savedStart.isValid()&&settings.value("band_schedule/start_enabled242",false).toBool());
    start_due242=QDateTime::fromString(settings.value("band_schedule/start_due242").toString(),Qt::ISODateWithMs).toUTC();
    const QString startHelp=tr("Start the selected automatic operation at the next chosen Local time or UTC. FTFlow must remain open. This arms PTT; normal transmission guards still apply. The tick clears after one start. No Windows startup task is installed.");
    start_enabled242->setToolTip(startHelp);start_time242->setToolTip(startHelp);
    for(QWidget *control:{static_cast<QWidget*>(start_enabled242),static_cast<QWidget*>(start_time242)})control->installEventFilter(this);
    top->addWidget(start_enabled242);top->addWidget(start_time242);top->addSpacing(8);
    const QString stopHelp=tr("Enable a stop time. At that time, start no new QSOs, finish the QSOs already in Now, then turn PTT off. Queue contacts are not started. Stop at unticks automatically when finished; PTT can then be enabled manually.");
    stop_enabled->setToolTip("<qt>"+stopHelp+"</qt>");
    stop_time->setToolTip("<qt>"+tr("Enter HH:mm using the selected Local time or UTC. The next occurrence is armed and saved.")+"<br/><br/>"+stopHelp+"</qt>");
    zone->setToolTip("<qt>"+tr("Choose Local time or UTC for both the band schedule and the stop time.")+"</qt>");
    for(QWidget *control:{static_cast<QWidget*>(stop_enabled),static_cast<QWidget*>(stop_time),static_cast<QWidget*>(zone)})control->installEventFilter(this);
    if(auto editor=stop_time->findChild<QLineEdit*>())editor->installEventFilter(this);
    top->addWidget(stop_enabled);top->addWidget(stop_time);
    top->addSpacing(fontMetrics().horizontalAdvance(QStringLiteral("0000")));
    start_enabled242->setSizePolicy(QSizePolicy::Maximum,QSizePolicy::Fixed);stop_enabled->setSizePolicy(QSizePolicy::Maximum,QSizePolicy::Fixed);
    zone->setSizeAdjustPolicy(QComboBox::AdjustToContents);zone->setSizePolicy(QSizePolicy::Maximum,QSizePolicy::Fixed);
    top->addWidget(zone);top->addStretch();layout->addLayout(top);
    scroll=new QScrollArea(this);scroll->setWidgetResizable(true);
    scroll->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
    scroll->setMinimumSize(0,0);scroll->setSizePolicy(QSizePolicy::Ignored,QSizePolicy::Ignored);
    QWidget *content=new QWidget(scroll);body=new QGridLayout(content);
    body->setContentsMargins(1,1,1,1);body->setHorizontalSpacing(2);body->setVerticalSpacing(3);
    for(int i=0;i<COUNT_BANDS;++i)
    {
        Row row;row.widget=new QWidget(content);QHBoxLayout *line=new QHBoxLayout(row.widget);
        line->setContentsMargins(0,0,0,0);line->setSpacing(2);
        row.name=new QLabel(lst_bands[i],row.widget);row.name->setFixedWidth(70);
        row.time=new QLineEdit(row.widget);row.time->setObjectName("bandScheduleTime"+QString::number(i));
        row.time->setInputMask("99:99;_");row.time->setFixedWidth(70);
        row.time->installEventFilter(this);
        row.time->setText(settings.value(QString("band_schedule/%1/time").arg(i)).toString());
        row.enabled=new QCheckBox(row.widget);row.enabled->setObjectName("bandScheduleEnabled"+QString::number(i));
        row.enabled->setFixedWidth(18);
        line->addWidget(row.name);line->addWidget(row.time);line->addWidget(row.enabled);
        row.widget->setSizePolicy(QSizePolicy::Maximum,QSizePolicy::Fixed);
        rows.append(row);QTime time;
        row.enabled->setChecked(ValidTime(i,time)&&settings.value(QString("band_schedule/%1/enabled").arg(i),false).toBool());
        if(row.enabled->isChecked())rows[i].accepted_time=time.toString("HH:mm");
        row.widget->hide();
        connect(row.enabled,&QCheckBox::toggled,this,[this,i](bool){CheckRow(i);});
        connect(row.time,&QLineEdit::editingFinished,this,[this,i](){CheckRow(i);});
        connect(row.time,&QLineEdit::textChanged,this,[this,i](){
            QTime edited;
            // An enabled row must use the complete time currently displayed,
            // even while its editor still has focus. Incomplete edits remain
            // inactive until completed; errors are shown on focus loss.
            if(rows[i].enabled->isChecked()&&ValidTime(i,edited))CheckRow(i);
            else emit EnabledStateChanged();
        });
    }
    scroll->setWidget(content);scroll->viewport()->installEventFilter(this);layout->addWidget(scroll,1);
    status=new QLabel(tr("Choose bands in Band Switcher Buttons"),this);
    status->setObjectName("bandScheduleStatus");status->setWordWrap(true);layout->addWidget(status);
    connect(zone,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this](int){
        QSettings settings(schedulePath(),QSettings::IniFormat);
        settings.setValue("band_schedule/utc",zone->currentData().toBool());
        last_tick=QDateTime();CancelPending();
        if(stop_enabled->isChecked())RearmStop(QDateTime::currentDateTimeUtc());
        if(start_enabled242->isChecked())RearmStart242(QDateTime::currentDateTimeUtc());
    });
    connect(stop_enabled,&QCheckBox::toggled,this,[this](bool){RearmStop(QDateTime::currentDateTimeUtc());});
    connect(stop_time,&QTimeEdit::timeChanged,this,[this](const QTime &){RearmStop(QDateTime::currentDateTimeUtc());});
    if(stop_enabled->isChecked()&&!stop_due_utc.isValid())RearmStop(QDateTime::currentDateTimeUtc());
    connect(start_enabled242,&QCheckBox::toggled,this,[this](bool){RearmStart242(QDateTime::currentDateTimeUtc());});
    connect(start_time242,&QTimeEdit::timeChanged,this,[this](const QTime &){RearmStart242(QDateTime::currentDateTimeUtc());});
    if(start_enabled242->isChecked()&&!start_due242.isValid())RearmStart242(QDateTime::currentDateTimeUtc());
    SetFilterFont(font());
}
void Sv5bypBandSchedule::SetFilterFont(const QFont &font)
{
    stop_enabled->setFont(font);stop_time->setFont(font);
    // Use the same explicit font as the other filter controls. Let dimensions
    // grow with a deliberate user font change, rather than enlarging the hours.
    const QFontMetrics metrics(font);
    zone->setFont(font);start_enabled242->setFont(font);start_time242->setFont(font);
    start_time242->setFixedWidth(qMax(56,metrics.horizontalAdvance("00:00")+26));
    stop_time->setFixedWidth(qMax(56,metrics.horizontalAdvance("00:00")+26));
    int nameWidth=70;
    for(int i=0;i<rows.size();++i)
    {
#if QT_VERSION >= QT_VERSION_CHECK(5,11,0)
        nameWidth=qMax(nameWidth,metrics.horizontalAdvance(lst_bands[i]));
#else
        nameWidth=qMax(nameWidth,metrics.width(lst_bands[i]));
#endif
    }
#if QT_VERSION >= QT_VERSION_CHECK(5,11,0)
    const int timeWidth=qMax(70,metrics.horizontalAdvance("HH:mm")+14);
#else
    const int timeWidth=qMax(70,metrics.width("HH:mm")+14);
#endif
    int checkWidth=18;
    for(Row &row:rows)
    {
        row.name->setFont(font);row.time->setFont(font);row.enabled->setFont(font);
        checkWidth=qMax(checkWidth,row.enabled->sizeHint().width());
    }
    for(Row &row:rows)
    {
        row.name->setFixedWidth(nameWidth);row.time->setFixedWidth(timeWidth);
        row.enabled->setFixedWidth(checkWidth);
    }
    unit_width=nameWidth+timeWidth+checkWidth+4;
    ReflowGrid(true);
}
bool Sv5bypBandSchedule::eventFilter(QObject *watched,QEvent *event)
{
    if(event->type()==QEvent::ToolTip){
        auto control=qobject_cast<QWidget*>(watched);
        QString text=control?control->toolTip():QString();
        if(text.isEmpty()&&control&&stop_time->isAncestorOf(control))text=stop_time->toolTip();
        if(!text.isEmpty()){QToolTip::showText(static_cast<QHelpEvent*>(event)->globalPos(),text,control);event->accept();return true;}
    }
    if(event->type()==QEvent::Resize&&scroll&&watched==scroll->viewport())ReflowGrid();
    if(event->type()==QEvent::FocusOut)
        for(int i=0;i<rows.size();++i)if(watched==rows[i].time)
        {
            // A masked QLineEdit omits editingFinished for incomplete input.
            // Always validate focus loss, including clearing an enabled time.
            CheckRow(i);break;
        }
    return QWidget::eventFilter(watched,event);
}
void Sv5bypBandSchedule::ReflowGrid(bool force)
{
    if(reflowing)return;
    // The viewport already excludes the actual scrollbar and frame. Reserving
    // its style extent again loses usable pixels with the custom MSHV style.
    // More columns reduce row count (and scrollbar need), so resize-driven
    // updates settle naturally without reserving the scrollbar twice.
    const QMargins margins=body->contentsMargins();
    const int width=qMax(1,scroll->viewport()->width()-margins.left()-margins.right());
    const int columns=qBound(1,(width+body->horizontalSpacing())/(unit_width+body->horizontalSpacing()),3);
    if(!force&&columns==grid_columns)return;
    reflowing=true;
    while(body->count())delete body->takeAt(0);
    for(int row=0;row<=rows.size();++row)body->setRowStretch(row,0);
    for(int column=0;column<3;++column)body->setColumnStretch(column,column<columns?1:0);
    grid_columns=columns;
    int position=0;
    for(int i=0;i<rows.size();++i)
    {
        const bool selected=available.contains(i);
        rows[i].widget->setVisible(selected);
        if(selected)
        {
            body->addWidget(rows[i].widget,position/columns,position%columns,Qt::AlignLeft|Qt::AlignTop);
            ++position;
        }
    }
    body->setRowStretch((position+columns-1)/columns,1);
    reflowing=false;
}
bool Sv5bypBandSchedule::ValidTime(int band,QTime &time) const
{
    if(band<0||band>=rows.size())return false;
    if(!rows[band].time->hasAcceptableInput())return false;
    const QString text=rows[band].time->text().trimmed();
    static const QRegularExpression format("^(?:[01][0-9]|2[0-3]):[0-5][0-9]$");
    if(!format.match(text).hasMatch())return false;
    time=QTime::fromString(text,"HH:mm");return time.isValid();
}
bool Sv5bypBandSchedule::ScheduledTime(int band,QTime &time) const
{
    if(band<0||band>=rows.size()||!rows[band].enabled->isChecked())return false;
    if(!ValidTime(band,time))return false;
    return time.toString("HH:mm")==rows[band].accepted_time;
}
static bool timesTooClose(const QTime &a,const QTime &b)
{
    const int difference=qAbs(a.secsTo(b));
    return qMin(difference,24*60*60-difference)<10*60;
}
QList<int> Sv5bypBandSchedule::CloseTimeBands(int band,const QTime &time) const
{
    QList<int> conflicts;
    for(int other=0;other<rows.size();++other)
    {
        QTime candidate;
        if(other!=band&&available.contains(other)&&ScheduledTime(other,candidate)&&timesTooClose(time,candidate))conflicts.append(other);
    }
    return conflicts;
}
QString Sv5bypBandSchedule::ConflictText(int band,const QTime &time,const QList<int> &conflicts) const
{
    QString text=QString::fromUtf8("Οι αλλαγές μπάντας πρέπει να απέχουν τουλάχιστον 10 λεπτά.\n\nΔεν ενεργοποιήθηκε:\n")+
        lst_bands[band]+" - "+time.toString("HH:mm")+QString::fromUtf8("\n\nΚοντινές ενεργές αλλαγές:");
    for(int other:conflicts)text+="\n"+lst_bands[other]+" - "+rows[other].accepted_time;
    return text;
}
void Sv5bypBandSchedule::ValidateAvailableTimes(const QSet<int> &previous)
{
    QList<int> order,kept;QStringList rejected;
    // Preserve bands that were already selected; newly selected bands are last.
    for(bool existing:{true,false})for(int i=0;i<rows.size();++i)
        if(available.contains(i)&&previous.contains(i)==existing)order.append(i);
    for(int i:order)
    {
        QTime time;if(!ScheduledTime(i,time))continue;
        QList<int> conflicts;
        for(int other:kept){QTime otherTime;if(ScheduledTime(other,otherTime)&&timesTooClose(time,otherTime))conflicts.append(other);}
        if(conflicts.isEmpty()){kept.append(i);continue;}
        rejected.append(ConflictText(i,time,conflicts));
        {QSignalBlocker blocker(rows[i].enabled);rows[i].enabled->setChecked(false);}
        rows[i].accepted_time.clear();SaveRow(i);
    }
    if(!rejected.isEmpty())ShowError(rejected.join("\n\n"));
}
void Sv5bypBandSchedule::SaveRow(int band)
{
    QSettings settings(schedulePath(),QSettings::IniFormat);
    QString text=rows[band].time->text().trimmed();
    if(QString(text).remove(':').trimmed().isEmpty())text.clear();
    settings.setValue(QString("band_schedule/%1/time").arg(band),text);
    settings.setValue(QString("band_schedule/%1/enabled").arg(band),rows[band].enabled->isChecked());
}
void Sv5bypBandSchedule::CheckRow(int band)
{
    QTime time;
    QString error;
    if(rows[band].enabled->isChecked())
    {
        if(!ValidTime(band,time))error=tr("Enter a valid time (HH:mm) before enabling this band.");
        else
        {
            const QList<int> conflicts=CloseTimeBands(band,time);
            if(!conflicts.isEmpty())error=ConflictText(band,time,conflicts);
        }
        if(!error.isEmpty())
        {
            QSignalBlocker blocker(rows[band].enabled);rows[band].enabled->setChecked(false);
            rows[band].accepted_time.clear();ShowError(error);
        }
        else rows[band].accepted_time=time.toString("HH:mm");
    }
    else rows[band].accepted_time.clear();
    SaveRow(band);
    emit EnabledStateChanged();
    if(pending==band&&(!rows[band].enabled->isChecked()||pending_time!=rows[band].accepted_time))CancelPending();
}
void Sv5bypBandSchedule::ShowError(const QString &text)
{
    QDialog *dialog=new QDialog(this,Qt::Tool|Qt::FramelessWindowHint);
    dialog->setObjectName("bandScheduleError");dialog->setAttribute(Qt::WA_DeleteOnClose);
    QVBoxLayout *layout=new QVBoxLayout(dialog);QHBoxLayout *top=new QHBoxLayout;
    QPushButton *close=new QPushButton(QString::fromUtf8("\xC3\x97"),dialog);
    close->setObjectName("bandScheduleErrorClose");close->setFixedSize(25,23);
    top->addWidget(new QLabel(tr("Schedule"),dialog));top->addStretch();top->addWidget(close);layout->addLayout(top);
    QLabel *label=new QLabel(text,dialog);label->setWordWrap(true);label->setFixedWidth(265);
    if(label->heightForWidth(265)>240)
    {
        QScrollArea *details=new QScrollArea(dialog);details->setObjectName("bandScheduleErrorDetails");
        details->setWidgetResizable(true);details->setHorizontalScrollBarPolicy(Qt::ScrollBarAlwaysOff);
        details->setFixedSize(285,240);details->setWidget(label);layout->addWidget(details);
    }
    else layout->addWidget(label);
    connect(close,&QPushButton::clicked,dialog,&QDialog::close);
    QTimer::singleShot(5000,dialog,&QDialog::close);dialog->adjustSize();
    dialog->move(mapToGlobal(rect().center())-QPoint(dialog->width()/2,dialog->height()/2));dialog->show();
}
void Sv5bypBandSchedule::SetAvailableBands(const QList<int> &bands)
{
    QSet<int> selected;for(int i:bands)if(i>=0&&i<rows.size())selected.insert(i);
    if(selected==available)return;const QSet<int> previous=available;available=selected;
    ValidateAvailableTimes(previous);
    ReflowGrid(true);
    if(!available.contains(pending))CancelPending();
    SetStatus(available.isEmpty()?tr("Choose bands in Band Switcher Buttons"):tr("Daily band changes after active QSOs"));
    emit EnabledStateChanged();
}
bool Sv5bypBandSchedule::HasEnabledSchedule() const
{
    if(stop_enabled->isChecked()||start_enabled242->isChecked())return true;
    for(int i:available)
    {
        QTime time;
        if(ScheduledTime(i,time)&&CloseTimeBands(i,time).isEmpty())return true;
    }
    return false;
}
void Sv5bypBandSchedule::CancelPending(){pending=-1;pending_time.clear();SetStatus(tr("Daily band changes after active QSOs"));}
void Sv5bypBandSchedule::CompletePending(){CancelPending();}
void Sv5bypBandSchedule::SetStatus(const QString &text){
    status->setText(stop_requested ? (stop_completed?tr("Stopped - PTT OFF"):tr("Finishing active QSOs before PTT OFF")) : text);
}
void Sv5bypBandSchedule::SaveStop()
{
    QSettings settings(schedulePath(),QSettings::IniFormat);
    settings.setValue("band_schedule/stop_enabled",stop_enabled->isChecked());
    settings.setValue("band_schedule/stop_time",stop_time->time().toString("HH:mm"));
    settings.setValue("band_schedule/stop_due_utc",stop_due_utc.toUTC().toString(Qt::ISODateWithMs));
    settings.setValue("band_schedule/stop_state",stop_completed?2:stop_requested?1:0);
}
void Sv5bypBandSchedule::RearmStop(const QDateTime &utc)
{
    stop_requested=false;stop_completed=false;stop_due_utc=QDateTime();
    if(stop_enabled->isChecked()&&utc.isValid()){
        const QDateTime now=zone->currentData().toBool()?utc.toUTC():utc.toLocalTime();
        // Persist an absolute deadline, so sleep, midnight and clock rollback
        // cannot silently re-arm a stop that has already been reached.
        stop_due_utc=NextStopDeadline(now,stop_time->time());
    }
    SaveStop();SetStatus(tr("Daily band changes after active QSOs"));emit EnabledStateChanged();
}
QDateTime Sv5bypBandSchedule::NextStopDeadline(const QDateTime &now,const QTime &time)
{
    if(!now.isValid()||!time.isValid())return QDateTime();
    const QDateTime minute=now.addMSecs(-now.time().second()*1000-now.time().msec());
    const QTimeZone tz=now.timeSpec()==Qt::UTC?QTimeZone::utc():now.timeSpec()==Qt::TimeZone?now.timeZone():QTimeZone::systemTimeZone();
    const auto at=[&](const QDate &date,const QTime &t){return now.timeSpec()==Qt::TimeZone?QDateTime(date,t,tz):QDateTime(date,t,now.timeSpec());};
    for(int day=0;day<3;++day){
        const QDate date=now.date().addDays(day);QDateTime due=at(date,time);
        // A spring clock jump must not defer an overnight stop by a full day.
        for(int step=1;!due.isValid()&&step<=180;++step){const QTime later=time.addSecs(step*60);if(later<time)break;due=at(date,later);}
        if(!due.isValid())continue;
        // At a repeated autumn hour choose the earliest still-future occurrence.
        const int offsetChange=tz.offsetFromUtc(due.addDays(1))-tz.offsetFromUtc(due.addDays(-1));
        QDateTime best;
        for(int side:{-1,0,1}){
            const QDateTime candidate=due.addSecs(side*offsetChange);
            if(candidate.date()==due.date()&&candidate.time()==due.time()&&candidate>=minute&&(!best.isValid()||candidate<best))best=candidate;
        }
        if(best.isValid())return best.toUTC();
    }
    return QDateTime();
}
bool Sv5bypBandSchedule::PollStop(const QDateTime &utc)
{
    if(!stop_enabled->isChecked()||!utc.isValid())return false;
    if(!stop_due_utc.isValid())RearmStop(utc);
    if(!stop_requested&&stop_due_utc.isValid()&&utc.toUTC()>=stop_due_utc){
        stop_requested=true;SaveStop();CancelPending();emit EnabledStateChanged();
    }
    return stop_requested;
}
void Sv5bypBandSchedule::CompleteStop()
{
    if(!stop_requested||stop_completed)return;
    stop_requested=false;stop_completed=true;stop_due_utc=QDateTime();
    {QSignalBlocker blocker(stop_enabled);stop_enabled->setChecked(false);}
    SaveStop();status->setText(tr("Stopped - PTT OFF"));emit EnabledStateChanged();
}
int Sv5bypBandSchedule::Poll(const QDateTime &utc)
{
    const QDateTime now=zone->currentData().toBool()?utc.toUTC():utc.toLocalTime();
    if(!now.isValid())return pending;
    if(fired_date!=now.date()){fired.clear();fired_date=now.date();}
    if(pending>=0){QTime time;if(!available.contains(pending)||!ScheduledTime(pending,time)||time.toString("HH:mm")!=pending_time)CancelPending();}
    QDateTime newest;
    for(int i:available)
    {
        QTime time;if(!ScheduledTime(i,time)||!CloseTimeBands(i,time).isEmpty())continue;
        QDateTime due(now.date(),time,now.timeSpec());
        const QString key=now.date().toString("yyyyMMdd")+"/"+QString::number(i)+"/"+time.toString("HH:mm")+"/"+QString::number(zone->currentIndex());
        const bool crossed=last_tick.isValid()&&last_tick.secsTo(now)>0&&last_tick.secsTo(now)<=120&&due>last_tick&&due<=now;
        const bool currentMinute=(!last_tick.isValid()||last_tick.secsTo(now)>120)&&time.hour()==now.time().hour()&&time.minute()==now.time().minute();
        if((crossed||currentMinute)&&!fired.contains(key))
        {fired.insert(key);if(!newest.isValid()||due>newest){newest=due;pending=i;pending_time=time.toString("HH:mm");}}
    }
    last_tick=now;return pending;
}

void Sv5bypBandSchedule::SaveStart242(){
    QSettings settings(schedulePath(),QSettings::IniFormat);
    settings.setValue("band_schedule/start_enabled242",start_enabled242->isChecked());
    settings.setValue("band_schedule/start_time242",start_time242->time().toString("HH:mm"));
    settings.setValue("band_schedule/start_due242",start_due242.toUTC().toString(Qt::ISODateWithMs));
}
void Sv5bypBandSchedule::RearmStart242(const QDateTime &utc){
    start_due242=QDateTime();
    if(start_enabled242->isChecked()&&utc.isValid())start_due242=NextStopDeadline(zone->currentData().toBool()?utc.toUTC():utc.toLocalTime(),start_time242->time());
    SaveStart242();emit EnabledStateChanged();
}
bool Sv5bypBandSchedule::PollStart242(const QDateTime &utc){
    if(!start_enabled242->isChecked()||!utc.isValid()||!start_due242.isValid()||utc.toUTC()<start_due242)return false;
    // Never replay an old start after restarting the application or waking hours later.
    const bool timely=start_due242.secsTo(utc.toUTC())<60;
    {QSignalBlocker blocker(start_enabled242);start_enabled242->setChecked(false);}
    start_due242=QDateTime();SaveStart242();emit EnabledStateChanged();return timely;
}
