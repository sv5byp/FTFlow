#include "../ftflow_paths.h"
#include "alerts_repeat241.h"
#ifndef FTFLOW_ALERTS221_PANEL_H
#define FTFLOW_ALERTS221_PANEL_H
#include "alerts221_core.h"
#include "alerts221_audio.h"
#include "alerts_help222.h"
#include <QWidget>
#include <QCheckBox>
#include <QComboBox>
#include <QLineEdit>
#include <QPlainTextEdit>
#include <QPushButton>
#include <QLabel>
#include <QGridLayout>
#include <QVBoxLayout>
#include <QHBoxLayout>
#include <QGroupBox>
#include <QScrollArea>
#include <QSettings>
#include <QScrollBar>
#include <QPointer>
#include <QToolTip>
#include <QCursor>
#include <QHelpEvent>
#include <QCoreApplication>
#include <QMenu>
#include <QTextBlock>
#include <QMouseEvent>
#include <QElapsedTimer>
#include <QVariantMap>
namespace Alerts221 {
class AlertBlock233:public QTextBlockUserData {public:QVariantMap selection;explicit AlertBlock233(QVariantMap data):selection(data){}};
class AlertLog233:public QPlainTextEdit {public:std::function<void(QVariantMap)> selected;explicit AlertLog233(QWidget*p):QPlainTextEdit(p){}protected:void mouseDoubleClickEvent(QMouseEvent*event)override{
 const auto c=cursorForPosition(event->pos());auto data=dynamic_cast<AlertBlock233*>(c.block().userData());QVariantMap choice;if(event->button()==Qt::LeftButton&&data&&c.positionInBlock()>=0&&c.positionInBlock()<=data->selection.value("call").toString().size())choice=data->selection;QPlainTextEdit::mouseDoubleClickEvent(event);if(!choice.isEmpty()){QTextCursor whole(c.block());whole.movePosition(QTextCursor::StartOfBlock);whole.movePosition(QTextCursor::Right,QTextCursor::KeepAnchor,choice.value("call").toString().size());setTextCursor(whole);if(selected)selected(choice);}
}};
class Panel:public QWidget {
 QElapsedTimer selectionClock233;
 std::function<qint64()> notificationClock235;
 AlertsRepeat241::Gate repeat241;
 qint64 notificationTime235()const{return notificationClock235?notificationClock235():selectionClock233.elapsed();}
 QString nativePath232;QFileInfo lastNative232;
 QString settingsPath,adifPath,radioOutput,lastStamp,lastBand,lastMode;QFileInfo lastFile;Loader*loader=nullptr;bool loading=false;QHash<QString,qint64> seen;QSet<QString> voiced;QTimer poll;bool restoring=true;
 bool selected[2][6]{};
 void help(QWidget*w,QString text){w->setToolTip(text);}
 void setStatus224(const QString&text){status->setText(text);status->setVisible(!text.isEmpty());}
 void save(){if(restoring)return;QSettings s(settingsPath,QSettings::IniFormat);for(int b=0;b<2;++b)for(int k=0;k<6;++k)s.setValue(QString("alerts/%1/%2").arg(b).arg(k),checks[b][k]->isChecked());s.setValue("alerts/custom",custom->text());s.setValue("alerts/voice",voice->currentData());s.setValue("alerts/device",device->currentData());s.setValue("alerts/sound",sound->isChecked());s.setValue("alerts/only_cq73",onlyCq73->isChecked());s.sync();if(rulesChanged)rulesChanged();}
 void route(){audio.setRoute(device->currentData().toString(),radioOutput);const bool okay=Audio::routeAllowed(device->currentData().toString(),Audio::resolveRadio(radioOutput));test->setEnabled(sound->isChecked()&&okay);if(sound->isChecked()&&!okay)setStatus224(tr("Choose PC speakers different from the radio output"));if(!sound->isChecked())audio.stop();if(!sound->isChecked()||okay)setStatus224(QString());}
 void append(QString text,QVariantMap selection=QVariantMap()){const bool bottom=log->verticalScrollBar()->value()>=log->verticalScrollBar()->maximum()-2;QTextCursor c(log->document());c.movePosition(QTextCursor::End);if(!log->document()->isEmpty())c.insertBlock();c.insertText(text);if(!selection.isEmpty())c.block().setUserData(new AlertBlock233(selection));if(bottom)log->verticalScrollBar()->setValue(log->verticalScrollBar()->maximum());}
 void dispatch(Station s,QString stamp,QVariantMap selection=QVariantMap()){
  if(s.call.isEmpty()||s.band.isEmpty()||s.mode.isEmpty())return;for(int b=0;b<2;++b)for(int k=0;k<6;++k)selected[b][k]=checks[b][k]->isChecked();const auto events=evaluate(loading?Index():index,s,selected,true,custom->text());if(events.isEmpty())return;
  const qint64 now=notificationTime235();
  const QString stationKey=s.call.trimmed().toUpper()+"|"+s.band+"|"+s.mode;
  QString periodStamp=stamp.trimmed();periodStamp.remove(':');const qint64 periodMs=s.mode=="FT2"?3750:s.mode=="FT4"?7500:15000;
  const QString periodKey=periodStamp.isEmpty()?QString::number(now/periodMs):QDateTime::currentDateTimeUtc().date().toString(Qt::ISODate)+"|"+periodStamp;
  repeat241.observe(stationKey,periodKey,now);repeat241.observe(stationKey,periodKey,now);if(!repeat241.allows(stationKey,periodKey,now))return;
  for(auto i=seen.begin();i!=seen.end();)if(now>=i.value()&&now-i.value()>120000)i=seen.erase(i);else ++i;
  if(lastStamp!=stamp||lastBand!=s.band||lastMode!=s.mode){voiced.clear();lastStamp=stamp;lastBand=s.band;lastMode=s.mode;}
  QStringList reasons;
  for(auto e:events){const QString id=s.call+"|"+s.band+"|"+s.mode+"|"+stamp+"|"+eventFile(e);if(seen.contains(id))continue;seen.insert(id,now);reasons<<reason(e);const QString soundKey=s.call+"|"+s.band+"|"+s.mode+"|"+stamp+"|"+eventFile(e);if(sound->isChecked()&&!voiced.contains(soundKey)&&Audio::routeAllowed(device->currentData().toString(),Audio::resolveRadio(radioOutput))){voiced.insert(soundKey);audio.enqueue(":/alerts221/"+voice->currentData().toString()+"/"+eventFile(e));}}
  for(auto i=seen.begin();i!=seen.end();)if(now-i.value()>120000)i=seen.erase(i);else ++i;if(seen.size()>4096)seen.clear();if(!reasons.isEmpty()){repeat241.commit(stationKey,periodKey,now);append(s.call+" | "+reasons.join(", ")+" | "+s.country+" | "+s.band+" "+s.mode+" | "+QDateTime::currentDateTimeUtc().toString("yyyy-MM-dd hh:mm:ss")+" UTC",selection);}
 }
 void refresh(){
  if(loading||adifPath.isEmpty())return;QFileInfo next(adifPath),native(nativePath232);next.exists();next.size();next.lastModified();native.exists();native.size();native.lastModified();auto same=[](const QFileInfo&a,const QFileInfo&b){return a.exists()==b.exists()&&a.size()==b.size()&&a.lastModified()==b.lastModified();};
  if(index.ready&&same(next,lastFile)&&same(native,lastNative232))return;index.ready=false;loading=true;loader=new Loader(adifPath,nativePath232);const auto metadata=next,nativeMetadata=native;Loader*job=loader;
  connect(job,&QThread::finished,this,[this,job,metadata,nativeMetadata,same]{if(loader!=job){job->deleteLater();return;}loader=nullptr;loading=false;if(job->path!=adifPath||job->nativePath!=nativePath232){job->deleteLater();refresh();return;}QFileInfo current(adifPath),nativeCurrent(nativePath232);if(!same(current,metadata)||!same(nativeCurrent,nativeMetadata)){index.ready=false;job->deleteLater();refresh();return;}index=job->result;lastFile=metadata;lastNative232=nativeMetadata;job->deleteLater();setStatus224(index.ready?QString():tr("Alerts history unavailable: %1").arg(index.error));});loader->start();
 }

public:
 std::function<void()> rulesChanged;
 std::function<void(QVariantMap)> stationSelected233;
 bool hasRules()const{for(int b=0;b<2;++b)for(int k=0;k<6;++k)if(checks[b][k]&&checks[b][k]->isChecked())return true;for(const auto&part:custom->text().split(','))if(!part.trimmed().isEmpty())return true;return false;}
 Index index;Audio audio;QCheckBox*checks[2][6]{};QLineEdit*custom=nullptr;QPlainTextEdit*log=nullptr;QComboBox*voice=nullptr;QComboBox*device=nullptr;QCheckBox*sound=nullptr,*onlyCq73=nullptr;QLabel*status=nullptr;QPushButton*test=nullptr;
 explicit Panel(QWidget*parent=nullptr,QString path=QString(),std::function<qint64()> clock235={}):QWidget(parent),notificationClock235(clock235),settingsPath(path.isEmpty()?FtFlowPaths::dataRoot()+"/settings/ftflow_alerts221.ini":path),audio(this){
  setObjectName("alerts221Panel");QFont compactFont=font();if(compactFont.pointSizeF()>0)compactFont.setPointSizeF(qMax(7.5,compactFont.pointSizeF()-1.0));else if(compactFont.pixelSize()>0)compactFont.setPixelSize(qMax(10,compactFont.pixelSize()-1));setFont(compactFont);setMinimumSize(400,200);auto grid=new QGridLayout(this);grid->setContentsMargins(4,3,4,3);grid->setHorizontalSpacing(6);grid->setVerticalSpacing(2);static const QStringList names={"Call","DXCC","Continent","Grid","CQ zone","ITU zone"};
  for(int b=0;b<2;++b){auto group=new QGroupBox(b?tr("New on band"):tr("New"),this);group->setMinimumWidth(qMax(group->fontMetrics().horizontalAdvance(tr("New on band"))+12,group->fontMetrics().horizontalAdvance("Continent")+23));auto rows=new QVBoxLayout(group);rows->setContentsMargins(3,3,3,2);rows->setSpacing(0);rows->setSizeConstraint(QLayout::SetMinimumSize);for(int k=0;k<6;++k){auto c=new QCheckBox(names[k],group);checks[b][k]=c;QFont labelFont=font();if(labelFont.pointSizeF()>0)labelFont.setPointSizeF(qMax(7.5,labelFont.pointSizeF()-0.5));c->setFont(labelFont);c->setObjectName(QString("alerts221_%1_%2").arg(b).arg(k));rows->addWidget(c);help(c,(b?tr("New on this band: "):tr("New across all bands: "))+QStringList{tr("a callsign without a previous logged QSO."),tr("a DXCC country or territory not yet worked."),tr("a continent not yet worked."),tr("a four-character locator square, such as KM46, not yet worked."),tr("a CQ contest zone (1-40) not yet worked."),tr("an ITU geographical zone (1-90) not yet worked.")}.value(k)+tr(" Comparison uses the full program log together with ADIF history, in the current mode only. A country worked in another mode may still be new here. Unavailable or reloading history suppresses New alerts. A QSO with unknown band prevents an unproven New-on-band alert for that item. Any selected alert may trigger."));connect(c,&QCheckBox::toggled,this,[this]{save();});}grid->addWidget(group,0,b,3,1);}
  custom=new QLineEdit(this);custom->setObjectName("alerts221Custom");custom->setPlaceholderText(tr("Custom alerts: SV5BYP, JA, /P"));help(custom,tr("Comma-separated calls, prefixes or suffixes. A match anywhere in the callsign triggers a custom alert."));grid->addWidget(custom,0,2);connect(custom,&QLineEdit::textChanged,this,[this]{save();});
  selectionClock233.start();auto selectable233=new AlertLog233(this);log=selectable233;selectable233->selected=[this](QVariantMap data){data["ageMs"]=qMax<qint64>(0,selectionClock233.elapsed()-data.take("receivedElapsed233").toLongLong());if(stationSelected233)stationSelected233(data);};log->setObjectName("alerts221Log");log->setReadOnly(true);log->setMaximumBlockCount(500);log->setMinimumSize(240,115);help(log,AlertsRepeat241::help257(qApp->property("ftflowUiLanguage251").toInt())+"\n"+tr("Qualifying receptions 1, 3 and 5 in distinct RX periods announce each callsign, band and mode. After the third announcement, further announcements are limited to once every ten minutes. Blocked receptions do not postpone the interval. Both text and voice follow this rule. Clear, preference and voice changes do not reset this session history. A different band or mode is independent. Each entry starts with the station callsign, followed by the alert reason, country, band, mode and UTC time. In Normal, double-click the callsign to select a normal QSO without switching to Auto CQ or Auto Call; the normal double-click PTT preference applies. In automatic modes, double-click the callsign to select it with manual priority and at least five actual calling attempts (or a higher configured limit). The required TX period is selected while idle; active QSOs are protected. An accepted explicit double-click arms PTT ON even if it was OFF; the current valid start window is used when possible, otherwise the next correct period. Copy text with the right mouse button; Clear empties only this panel."));grid->addWidget(log,1,2,2,1);
  auto row=new QHBoxLayout;auto clear=new QPushButton(tr("Clear"),this);clear->setObjectName("alerts223Clear");clear->setMaximumWidth(70);help(clear,tr("Clear only the Alerts log; your QSO logbook is retained."));connect(clear,&QPushButton::clicked,log,&QPlainTextEdit::clear);onlyCq73=new QCheckBox(tr("Only CQ/73"),this);onlyCq73->setObjectName("alerts222OnlyCq73");help(onlyCq73,tr("Checked: announce only stations sending CQ, 73 or RR73. Unchecked: apply your selected alert criteria to every received station. Comparisons always use the current mode."));row->addWidget(onlyCq73);row->addStretch();row->addWidget(clear);grid->addLayout(row,4,0,1,3);
  auto audioRow=new QHBoxLayout;audioRow->setContentsMargins(0,0,0,0);audioRow->setSpacing(5);sound=new QCheckBox(tr("Voice"),this);help(sound,tr("Play recorded announcements through the selected PC output. No radio PTT or CAT is used."));voice=new QComboBox(this);voice->setObjectName("alerts221Voice");voice->setMinimumContentsLength(8);voice->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);voice->addItem("Dimitris","male");voice->addItem("Dikaia","female");help(voice,tr("Dimitris is the male voice; Dikaia is the female voice. Your selection is saved for the next start."));device=new QComboBox(this);device->setObjectName("alerts221Output");device->setSizeAdjustPolicy(QComboBox::AdjustToMinimumContentsLengthWithIcon);device->setMinimumContentsLength(12);device->addItem(tr("Select PC speakers..."),QString());for(const auto&name:Audio::devices())device->addItem(name,name);help(device,tr("Select your computer speakers or headphones. Radio audio outputs are blocked; there is no automatic fallback."));test=new QPushButton(tr("Test"),this);test->setMaximumWidth(65);help(test,tr("Play one announcement through the selected PC speakers, without PTT."));audioRow->addWidget(sound);audioRow->addWidget(voice);audioRow->addWidget(device,1);audioRow->addWidget(test);grid->addLayout(audioRow,3,0,1,3);status=new QLabel(this);status->setWordWrap(true);status->hide();grid->addWidget(status,5,0,1,3);grid->setColumnStretch(2,1);grid->setRowStretch(1,1);
  QSettings s(settingsPath,QSettings::IniFormat);for(int b=0;b<2;++b)for(int k=0;k<6;++k)checks[b][k]->setChecked(s.value(QString("alerts/%1/%2").arg(b).arg(k),false).toBool());custom->setText(s.value("alerts/custom").toString());voice->setCurrentIndex(qMax(0,voice->findData(s.value("alerts/voice","male"))));const auto wanted=s.value("alerts/device").toString();int id=device->findData(wanted);if(id<0&&!wanted.isEmpty()){device->addItem(tr("Unavailable: ")+wanted,wanted);id=device->count()-1;}device->setCurrentIndex(qMax(0,id));sound->setChecked(s.value("alerts/sound",false).toBool());onlyCq73->setChecked(s.value("alerts/only_cq73",true).toBool());restoring=false;
  connect(sound,&QCheckBox::toggled,this,[this]{route();save();});connect(voice,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this]{audio.stop();save();});connect(device,QOverload<int>::of(&QComboBox::currentIndexChanged),this,[this]{route();save();});connect(onlyCq73,&QCheckBox::toggled,this,[this]{save();});connect(test,&QPushButton::clicked,this,[this]{route();if(test->isEnabled())audio.enqueue(":/alerts221/"+voice->currentData().toString()+"/DXcall.wav");});audio.report=[this](QString text){setStatus224(text);};poll.setInterval(2000);connect(&poll,&QTimer::timeout,this,[this]{refresh();});poll.start();help(status,tr("Shown only when an Alerts history or audio-output error needs attention. Voice output must be separate from the radio soundcard."));for(auto g:findChildren<QGroupBox*>())help(g,g->title()==tr("New")?tr("Notify about something not yet worked across all bands in your ADIF log."):tr("Notify about something not yet worked on the currently selected band."));new AlertsHelp222(this);route();
 }
 ~Panel(){rulesChanged=nullptr;save();poll.stop();audio.stop();if(loader){disconnect(loader,nullptr,this,nullptr);loader->requestInterruption();loader->wait();delete loader;}}
 void setRadioOutput(QString name){radioOutput=name;route();}
 void setNativeLogPath232(QString path){if(path==nativePath232)return;nativePath232=path;index.ready=false;refresh();}
 void setAdifPath(QString path){if(path==adifPath)return;adifPath=path;index.ready=false;refresh();}
 void receive(QString call,QString grid,const QStringList&row,QString band,QString mode){
  if(!QStringList{"FT8","FT4","FT2"}.contains(mode)||row.size()<10)return;const auto words=row[4].toUpper().replace(';',' ').split(QRegularExpression("\\s+"),QString::SkipEmptyParts);bool cq=words.contains("CQ");bool final=words.contains("73")||words.contains("RR73");if(onlyCq73->isChecked()&&!cq&&!final)return;refresh();Station s=station(call,grid,band,mode);QVariantMap choice{{"call",s.call},{"grid",grid},{"band",band},{"mode",mode=="FT8"?11:mode=="FT4"?13:18},{"stamp",row[0]},{"snr",row[1]},{"frequency",row[9]},{"receivedElapsed233",selectionClock233.elapsed()}};dispatch(s,row[0],choice);
 }
 bool isLoading()const{return loading;}
};
}
#endif
