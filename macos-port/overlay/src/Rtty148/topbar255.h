#pragma once
#include "controls210.h"
#include "layout257.h"
#include "compact166.h"
#include <QAbstractButton>
#include <QAbstractScrollArea>
#include <QGroupBox>
#include <QSlider>
#include <QSplitter>
#include <QVBoxLayout>
#include <algorithm>
#include <functional>
#include <QPointer>
#include <QScrollArea>
#include <QTimer>
#include <QEvent>
namespace TopBar255 {
class Flow:public QLayout {
 QList<QLayoutItem*>items;
 int arrange(QRect r,bool test)const{QLayoutItem*palette=nullptr;for(auto i:items)if(!i->isEmpty()&&!i->sizeHint().isEmpty()&&i->widget()&&i->widget()->property("paletteEnd255").toBool())palette=i;int paletteWidth=palette?palette->sizeHint().width():0;int primaryWidth=0,primaryCount=0;for(auto i:items)if(!i->isEmpty()&&!i->sizeHint().isEmpty()&&i!=palette&&primaryCount<2){if(primaryCount++)primaryWidth+=18;primaryWidth+=i->sizeHint().width();}const bool pin=palette&&r.width()>=paletteWidth+primaryWidth+18;int x=r.x(),y=r.y(),h=pin?palette->sizeHint().height():0;bool first=true;QList<QPair<QLayoutItem*,QSize>>row;auto flush=[&]{int at=r.x();for(auto cell:row){int place=at;if(!pin&&cell.first==palette)place=qMax(at,r.right()+1-cell.second.width());if(!test)cell.first->setGeometry(QRect(QPoint(place,y+(h-cell.second.height())/2),cell.second));at=place+cell.second.width()+18;}if(first&&pin&&!test)palette->setGeometry(QRect(QPoint(r.right()+1-paletteWidth,y+(h-palette->sizeHint().height())/2),palette->sizeHint()));row.clear();};for(auto i:items){if(i->isEmpty()||i->sizeHint().isEmpty()||(pin&&i==palette)){if(!test&&i!=palette)i->setGeometry(QRect());continue;}QSize size=i->sizeHint();int right=r.right()+1-(first&&pin?paletteWidth+18:0);if(x>r.x()&&x+size.width()>right){flush();first=false;x=r.x();y+=h+8;h=0;}row.append(qMakePair(i,size));x+=size.width()+18;h=qMax(h,size.height());}flush();return y-r.y()+h;}

public:
 explicit Flow(QWidget*w):QLayout(w){setContentsMargins(0,0,0,0);}~Flow(){while(auto i=takeAt(0))delete i;}void addItem(QLayoutItem*i)override{items<<i;}int count()const override{return items.size();}QLayoutItem*itemAt(int n)const override{return items.value(n);}QLayoutItem*takeAt(int n)override{return n>=0&&n<items.size()?items.takeAt(n):nullptr;}bool hasHeightForWidth()const override{
#ifdef Q_OS_MAC
 // ViewportFit sets the exact row height itself. Cocoa's parent box layout
 // must not reserve a second, cached height-for-width above the text panes.
 return false;
#else
 return true;
#endif
}int heightForWidth(int w)const override{return arrange(QRect(0,0,w,0),true);}QSize sizeHint()const override{return QSize(900,heightForWidth(900));}QSize minimumSize()const override{QSize s;for(auto i:items)if(!i->isEmpty())s=s.expandedTo(i->minimumSize());return s;}void setGeometry(const QRect&r)override{QLayout::setGeometry(r);arrange(r,false);}Qt::Orientations expandingDirections()const override{return {};}
};
class ViewportFit:public QObject {
 QPointer<QWidget>bar,host;QPointer<QScrollArea>area;QPointer<QVBoxLayout>column;QMargins margins;
 void sync(){if(!bar||!area)return;bar->setProperty("viewportWidth255",area->viewport()->width());bar->setProperty("fitCount255",bar->property("fitCount255").toInt()+1);int width=qMax(240,area->viewport()->width()-margins.left()-margins.right());int height=bar->layout()?bar->layout()->heightForWidth(width):bar->sizeHint().height();height=qMax(1,height);if(bar->minimumWidth()!=width||bar->maximumWidth()!=width||bar->minimumHeight()!=height||bar->maximumHeight()!=height){bar->setFixedSize(width,height);bar->updateGeometry();}
#ifdef Q_OS_MAC
 // Qt 5.15's Cocoa layout can retain the pre-reflow row height. Explicitly
 // invalidate the parent after setting the measured fixed size.
 if(column){column->invalidate();column->activate();}
#endif
 }
 bool eventFilter(QObject*,QEvent*e)override{if(e->type()==QEvent::Resize||e->type()==QEvent::Show||e->type()==QEvent::LayoutRequest)QTimer::singleShot(0,this,[this]{sync();});return false;}
public:ViewportFit(QWidget*b,QVBoxLayout*content):QObject(b),bar(b),column(content),margins(content->contentsMargins()){for(auto p=content->parentWidget();p;p=p->parentWidget())if(auto a=qobject_cast<QScrollArea*>(p)){area=a;break;}if(area){host=b->window();if(host)host->installEventFilter(this);bar->installEventFilter(this);area->viewport()->installEventFilter(this);content->setAlignment(b,Qt::AlignLeft);sync();QTimer::singleShot(0,this,[this]{sync();});QTimer::singleShot(50,this,[this]{sync();});QTimer::singleShot(150,this,[this]{sync();});}}
};
inline bool structural(QLayout*l){if(!l)return false;for(int n=0;n<l->count();++n){auto i=l->itemAt(n);if(i->layout()&&structural(i->layout()))return true;if(auto w=i->widget()){if(qobject_cast<QSplitter*>(w)||qobject_cast<QAbstractScrollArea*>(w)||qobject_cast<QGroupBox*>(w)||w->objectName()=="waterfallShell248"||w->objectName()=="botWaterfallHolder175")return true;if(!qobject_cast<QComboBox*>(w)&&!qobject_cast<QAbstractSpinBox*>(w)&&!qobject_cast<QAbstractButton*>(w)&&structural(w->layout()))return true;}}return false;}
inline QWidget*pair(QWidget*root,const QList<QWidget*>&widgets){auto group=new QWidget(root);group->setObjectName("topGroup255");auto row=new QHBoxLayout(group);row->setContentsMargins(0,0,0,0);row->setSpacing(5);bool visible=false;for(auto w:widgets){bool hidden=w->isHidden();row->addWidget(w);w->setVisible(!hidden);visible=visible||!hidden;}group->setSizePolicy(QSizePolicy::Fixed,QSizePolicy::Fixed);Q_UNUSED(visible);return group;}
inline void collect(QLayout*l,QWidget*root,QList<QWidget*>&out){QList<QWidget*>plain;auto flush=[&]{while(!plain.isEmpty()){QList<QWidget*>group;auto first=plain.takeFirst();group<<first;if((qobject_cast<QLabel*>(first)||first->objectName()=="manualTx193")&&!plain.isEmpty()&&!qobject_cast<QLabel*>(plain.first()))group<<plain.takeFirst();out<<pair(root,group);}};while(auto i=l->takeAt(0)){if(auto sub=i->layout()){flush();collect(sub,root,out);delete sub;continue;}if(auto w=i->widget()){if(w->objectName()=="commonControls210"||w->objectName()=="txSqlPair210"||dynamic_cast<Compact166::Flow*>(w->layout())){flush();collect(w->layout(),root,out);w->hide();}else if(w->layout()&&!qobject_cast<QAbstractSpinBox*>(w)&&!qobject_cast<QComboBox*>(w)&&!qobject_cast<QAbstractButton*>(w)){flush();out<<w;}else plain<<w;}delete i;}flush();}
inline bool contains(QWidget*w,QWidget*child){return w==child||(child&&w->isAncestorOf(child));}
inline int priority(QWidget*w,QWidget*band){if(w->objectName()=="modes254")return 0;if(w->objectName()=="audioOffsets257")return 2;if(contains(w,band))return 1;auto widgets=w->findChildren<QWidget*>();widgets.prepend(w);for(auto c:widgets){QString n=c->objectName();if(n=="pskSelector243"||n=="mfskSelector250")return 3;if(n=="wsprEnableTx237")return 5;if(n=="wsprLockTx238")return 6;if(n=="wsprStop237")return 7;if(n=="txLevelGroup210"||n=="squelchGroup210")return 10;if(n=="rttyCenter148"||n=="rttyRxCenter151"||n=="pskAfcOffset244"||n=="mfskRxCorrection254")return 40;if(auto check=qobject_cast<QAbstractButton*>(c))if(check->text()=="AFC"||check->text()=="DSP")return 12;if(auto combo=qobject_cast<QComboBox*>(c))if(combo->count()>1&&combo->itemText(0).endsWith('%'))return 8;}return 25;}
inline QWidget*install(QWidget*owner,QWidget*modes){
 auto common=owner->findChild<QWidget*>("commonControls210");auto band=owner->findChild<QComboBox*>("bandFrequency206");if(!band)band=owner->findChild<QComboBox*>("wsprBand237");QVBoxLayout*content=nullptr;
 for(auto layout:owner->findChildren<QVBoxLayout*>()){for(int n=0;n<layout->count();++n){auto i=layout->itemAt(n);if((common&&i->widget()==common)||(!common&&i->layout()&&band)){bool found=common!=nullptr;if(!found){std::function<bool(QLayout*)>has=[&](QLayout*l){for(int k=0;k<l->count();++k){auto item=l->itemAt(k);if(item->widget()==band||(item->layout()&&has(item->layout())))return true;}return false;};found=has(i->layout());}if(found){content=layout;break;}}}if(content)break;}
 if(!content)return nullptr;auto bar=new QWidget(content->parentWidget());bar->setObjectName("topBar255");auto flow=new Flow(bar);QList<QWidget*>atoms;
 while(content->count()){auto i=content->itemAt(0);if(i->widget()&&i->widget()!=common)break;if(i->layout()&&structural(i->layout()))break;i=content->takeAt(0);if(auto l=i->layout()){collect(l,bar,atoms);delete l;continue;}if(auto w=i->widget()){if(w==common){collect(w->layout(),bar,atoms);w->hide();}else atoms<<w;}delete i;}
 auto palette=owner->findChild<QComboBox*>("waterfallPalette249");QWidget*paletteGroup=nullptr;if(palette){for(auto l:owner->findChildren<QLayout*>()){bool found=false;for(int n=0;n<l->count();++n)if(l->itemAt(n)->widget()==palette)found=true;if(!found)continue;QList<QWidget*>parts;while(auto item=l->takeAt(0)){if(auto w=item->widget())parts<<w;delete item;}paletteGroup=pair(bar,parts);paletteGroup->setObjectName("paletteGroup255");paletteGroup->setProperty("paletteEnd255",true);if(auto parent=qobject_cast<QLayout*>(l->parent()))parent->removeItem(l);delete l;break;}}
 QList<QWidget*> offsets;for(auto a:atoms)if(contains(a,owner->findChild<QDoubleSpinBox*>("rttyCenter148"))||contains(a,owner->findChild<QDoubleSpinBox*>("rttyRxCenter151")))offsets<<a;
 if(!offsets.isEmpty()){for(auto a:offsets)atoms.removeAll(a);auto grouped=pair(bar,offsets);grouped->setObjectName("audioOffsets257");atoms.prepend(grouped);}Layout257::frequencyWidth(owner);
 if(auto botChoice=owner->findChild<QComboBox*>("botMode266"))atoms<<pair(bar,{botChoice});atoms.prepend(modes);std::stable_sort(atoms.begin(),atoms.end(),[band](QWidget*a,QWidget*b){return priority(a,band)<priority(b,band);});for(auto w:atoms){bool hidden=w->isHidden();if(w==modes)hidden=false;flow->addWidget(w);w->setVisible(!hidden);}if(paletteGroup)flow->addWidget(paletteGroup);content->insertWidget(0,bar);bar->show();bar->setSizePolicy(QSizePolicy::Expanding,QSizePolicy::Preferred);new ViewportFit(bar,content);return bar;
}
}
