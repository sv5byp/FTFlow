#include "../ftflow_paths.h"
#ifndef SV5BYP_OPERATING_LAYOUT_H
#define SV5BYP_OPERATING_LAYOUT_H
#include <QLayout>
#include <QWidget>
#include <QPushButton>
#include <QTabBar>
#include <QFrame>
#include <QPointer>
#include <QScopedValueRollback>
#include <QVector>
#include <QVariant>
#include <QLabel>
#include <QCoreApplication>
#include <algorithm>
#include <functional>
#include <QMouseEvent>
#include <QSettings>
#include <QDir>
#include <numeric>
#include <QCursor>
#include <QStringList>


class OperatingDivider228 final:public QFrame {
public:
    std::function<void()> begin;
    std::function<void(int,bool)> move;
    explicit OperatingDivider228(QWidget *parent):QFrame(parent) {
        setFrameShape(QFrame::VLine);setFrameShadow(QFrame::Sunken);setCursor(Qt::SplitHCursor);
        setMouseTracking(true);
    }
protected:
    void mousePressEvent(QMouseEvent *e) override {
        if(e->button()!=Qt::LeftButton){e->ignore();return;}
        down=true;origin=e->globalX();if(begin)begin();e->accept();
    }
    void mouseMoveEvent(QMouseEvent *e) override {
        if(down){if(move)move(e->globalX()-origin,false);e->accept();}else QFrame::mouseMoveEvent(e);
    }
    void mouseReleaseEvent(QMouseEvent *e) override {
        if(down&&e->button()==Qt::LeftButton){down=false;if(move)move(e->globalX()-origin,true);e->accept();}
        else QFrame::mouseReleaseEvent(e);
    }
private:bool down=false;int origin=0;
};

// Four independently resizable panes; original controls retain their internal layout.
class Sv5bypOperatingLayout : public QLayout
{
public:
    Sv5bypOperatingLayout(QWidget *parent,QWidget *station,QWidget *tx,QWidget *messages)
        : QLayout(parent),messagesSeparator(new QFrame(parent)),station(station),tx(tx),messages(messages)
    {
        setContentsMargins(1,1,1,1);setSpacing(6);
        station->setProperty("stationInfoBaseScale",80);
        addWidget(station);addWidget(tx);addWidget(messages);
        messagesSeparator->setObjectName("operatingSeparator2");
        messagesSeparator->setFrameShape(QFrame::VLine);
        messagesSeparator->setFrameShadow(QFrame::Sunken);
        messagesSeparator->hide();
        const QStringList help={
            QCoreApplication::translate("HvTxW","Drag this divider to change the widths of Station information and TX settings. The contents stay centered and the proportions are saved when you release the mouse."),
            QCoreApplication::translate("HvTxW","Drag this divider to change the widths of TX settings and Auto CQ / Auto Call / PTT. The contents stay centered and the proportions are saved when you release the mouse."),
            QCoreApplication::translate("HvTxW","Drag this divider to change the widths of Auto CQ / Auto Call / PTT and the RX/TX meters with Queue / Now, Settings, Filters and Alerts. Proportions are saved when you release the mouse.")};
        for(int i=0;i<3;++i){
            auto h=new OperatingDivider228(parent);dividers228.append(h);
            h->setObjectName(QString("operatingDivider228_%1").arg(i+1));h->setToolTip(help[i]);h->hide();
            h->begin=[this]{dragStart228=widths228;};
            h->move=[this,i](int delta,bool finished){moveDivider228(i,delta,finished);};
        }
        QSettings prefs(SettingsPath228(),QSettings::IniFormat);auto stored=prefs.value("panes/weights").toList();
        bool valid=stored.size()==4;
        for(const auto &value:stored){bool ok=false;int n=value.toInt(&ok);valid=valid&&ok&&n>0&&n<=1000000;}
        if(valid){for(const auto &value:stored)weights228.append(value.toInt());custom228=true;}
    }
    ~Sv5bypOperatingLayout(){for(auto h:dividers228)if(h){h->begin=nullptr;h->move=nullptr;}while(!items.isEmpty())delete items.takeLast();}
    static QString SettingsPath228(){return FtFlowPaths::dataRoot()+"/settings/ftflow_operating_layout228.ini";}
    void ResetWindows251(){custom228=false;weights228.clear();dragStart228.clear();RestoreControlSizes();invalidate();setGeometry(geometry());}
    QVector<int> PaneWidths228() const{return widths228;}
    QVector<int> Proportions228() const{return weights228;}
    QVector<QRect> PaneRects228() const{return panes228;}
    bool HasSavedProportions228() const{return custom228;}
    void SetAutomaticControls(QWidget *panel){automatic=panel;addWidget(panel);invalidate();}
    void SetToolbar(QWidget *panel){toolbar=panel;}
    void RestoreControlSizes()
    {
        applyScale(100);
        scaleStation(false);
        metrics.clear();
        normalWidth=0;
        normalMinimumWidth=0;
        lastWidth=0;
    }
    void addItem(QLayoutItem *item) override {items.append(item);}
    int count() const override {return items.size();}
    QLayoutItem *itemAt(int index) const override {return items.value(index,nullptr);}
    QLayoutItem *takeAt(int index) override {return index>=0&&index<items.size()?items.takeAt(index):nullptr;}
    Qt::Orientations expandingDirections() const override {return Qt::Horizontal;}
    QSize sizeHint() const override
    {
        const int w=natural(station).width()+natural(tx).width()+autoSize().width()+preferredRight(1920)+100;
        return QSize(w,operatingHeight225()+2);
    }
    QSize minimumSize() const override
    {
        const int preferred=normalMinimumWidth ? normalMinimumWidth : requiredWidth();
        const int height=operatingHeight225();
        Q_UNUSED(preferred);return QSize(qMax(850,requiredWidth())+2,height+2);
    }
    void setGeometry(const QRect &bounds) override
    {
        if(changingGeometry)return;
        QScopedValueRollback<bool> guard(changingGeometry,true);
        QLayout::setGeometry(bounds);const QRect r=bounds.adjusted(1,1,-1,-1);
        if(r.width()<=0||r.height()<=0)return;
        if(!automatic)
        {
            const int a=natural(station).width(),b=natural(tx).width();
            messagesSeparator->hide();for(auto h:dividers228)h->hide();
            station->setGeometry(r.x(),r.y(),a,r.height());
            tx->setGeometry(r.x()+a+6,r.y(),b,r.height());
            messages->setGeometry(r.x()+a+b+12,r.y(),qMax(0,r.width()-a-b-12),r.height());return;
        }
        fitControls(r.width());

        messagesSeparator->hide();
        const QVector<QWidget*> panels={station,tx,automatic,messages};
        minima228={minimumWidth(station)+8,minimumWidth(tx)+8,autoSize().width()+8,minimumWidth(messages)};
        const int available=qMax(0,r.width()-3*dividerWidth228);
        QVector<int> desired=weights228;
        if(!custom228){
            desired={natural(station).width()+16,natural(tx).width()+16,autoSize().width()+32,0};
            desired[3]=qMax(minima228[3],available-desired[0]-desired[1]-desired[2]);
        }
        widths228=allocate228(available,desired,minima228);panes228.clear();int x=r.x();
        for(int i=0;i<4;++i){
            QRect pane(x,r.y(),widths228[i],r.height());panes228.append(pane);
            if(i==3)panels[i]->setGeometry(pane);
            else {
                const QSize wanted=i==2?autoSize():natural(panels[i]);
                const int width=qMax(minimumWidth(panels[i]),qMin(wanted.width(),qMax(0,pane.width()-8)));
                const int height=i==0?pane.height():qMin(wanted.height(),pane.height());
                panels[i]->setGeometry(pane.x()+(pane.width()-width)/2,pane.y()+(pane.height()-height)/2,width,height);
                panels[i]->move(pane.x()+(pane.width()-panels[i]->width())/2,pane.y()+(pane.height()-panels[i]->height())/2);
            }
            x+=widths228[i];
            if(i<3){auto h=dividers228[i];h->setGeometry(x,r.y(),dividerWidth228,r.height());h->show();h->raise();x+=dividerWidth228;}
        }
    }

private:

    static constexpr int dividerWidth228=7;
    QVector<OperatingDivider228*> dividers228;
    QVector<int> widths228,weights228,minima228,dragStart228;
    QVector<QRect> panes228;
    bool custom228=false;
    static QVector<int> allocate228(int available,const QVector<int>&weights,const QVector<int>&minima){
        QVector<int> result(4,0);QVector<bool> fixed(4,false);int remaining=available;
        for(int pass=0;pass<4;++pass){
            qint64 total=0;for(int i=0;i<4;++i)if(!fixed[i])total+=qMax(1,weights.value(i,1));
            bool changed=false;const int passRemaining=remaining;
            for(int i=0;i<4;++i)if(!fixed[i]&&total>0&&qint64(passRemaining)*qMax(1,weights.value(i,1))/total<minima[i]){
                result[i]=minima[i];fixed[i]=true;remaining-=minima[i];changed=true;
            }
            if(!changed)break;
        }
        qint64 total=0;int last=-1;for(int i=0;i<4;++i)if(!fixed[i]){total+=qMax(1,weights.value(i,1));last=i;}
        int assigned=0;
        for(int i=0;i<4;++i)if(!fixed[i]){result[i]=i==last?remaining-assigned:int(qint64(remaining)*qMax(1,weights.value(i,1))/qMax(qint64(1),total));assigned+=result[i];}
        return result;
    }
    void moveDivider228(int index,int delta,bool finished){
        if(index<0||index>=3||dragStart228.size()!=4||minima228.size()!=4)return;
        int leftSlack=0,rightSlack=0;
        for(int i=0;i<4;++i){const int slack=qMax(0,dragStart228[i]-minima228[i]);if(i<=index)leftSlack+=slack;else rightSlack+=slack;}
        delta=qBound(-leftSlack,delta,rightSlack);
        if(delta!=0||custom228){
            weights228=dragStart228;int rest=qAbs(delta);
            if(delta>=0){weights228[index]+=rest;for(int i=index+1;i<4&&rest>0;++i){int take=qMin(rest,qMax(0,weights228[i]-minima228[i]));weights228[i]-=take;rest-=take;}}
            else {weights228[index+1]+=rest;for(int i=index;i>=0&&rest>0;--i){int take=qMin(rest,qMax(0,weights228[i]-minima228[i]));weights228[i]-=take;rest-=take;}}
            custom228=true;const QRect bounds=geometry();invalidate();setGeometry(bounds);
        }
        if(finished&&custom228){
            const int sum=std::accumulate(weights228.begin(),weights228.end(),0);QVariantList stored;
            for(int n:weights228)stored<<qMax(1,int(qint64(n)*1000000/qMax(1,sum)));
            QDir().mkpath(FtFlowPaths::dataRoot()+"/settings");
            QSettings prefs(SettingsPath228(),QSettings::IniFormat);prefs.setValue("panes/weights",stored);prefs.setValue("panes/version",1);prefs.sync();
            if(prefs.status()!=QSettings::NoError)dividers228[index]->setToolTip(QCoreApplication::translate("HvTxW","The widths changed, but could not be saved. Check that the settings folder is writable."));
            else {weights228.clear();for(const auto &value:stored)weights228.append(value.toInt());}
        }
    }

    QVector<QLayoutItem*> items;
    QFrame *messagesSeparator;
    QWidget *station,*tx,*messages,*automatic=nullptr;
    QPointer<QWidget> toolbar;
    struct Metrics
    {
        QPointer<QWidget> widget;
        QSize minimum,maximum;
        QFont font;
        bool explicitFont;
        bool scaleFont;
    };
    QVector<Metrics> metrics;
    int scale=100;
    int normalWidth=0;
    int normalMinimumWidth=0;
    int lastWidth=0;
    bool changingGeometry=false;


    struct StationMetric {
        QPointer<QWidget> widget; QSize minimum,maximum; QFont font; bool explicitFont;
    };
    struct StationLayoutMetric {
        QPointer<QLayout> layout; QMargins margins; int spacing;
    };
    QVector<StationMetric> stationMetrics;
    QVector<StationLayoutMetric> stationLayouts;
    bool stationScaled=false;
    int stationNaturalWidth=0;
    void rememberStation(QWidget *widget) {
        stationMetrics.append({widget,widget->minimumSize(),widget->maximumSize(),widget->font(),widget->testAttribute(Qt::WA_SetFont)});
        for(auto *child:widget->findChildren<QWidget *>(QString(),Qt::FindDirectChildrenOnly))if(!child->isWindow())rememberStation(child);
    }
    void rememberStationLayout(QLayout *layout) {
        if(!layout)return;
        stationLayouts.append({layout,layout->contentsMargins(),layout->spacing()});
        for(int i=0;i<layout->count();++i) {
            if(auto *nested=layout->itemAt(i)->layout())rememberStationLayout(nested);
            else if(auto *widget=layout->itemAt(i)->widget())rememberStationLayout(widget->layout());
        }
    }
    void scaleStation(bool shrink) {
        if(shrink==stationScaled)return;
        if(shrink){stationNaturalWidth=natural(station).width();rememberStation(station);rememberStationLayout(station->layout());}
        stationScaled=shrink;const int percent=shrink?80:100;
        for(const auto &entry:stationMetrics) {
            auto *widget=entry.widget.data();if(!widget)continue;
            QFont font=entry.font;
            if(shrink&&font.pointSizeF()>0)font.setPointSizeF(qMax(7.0,font.pointSizeF()*0.8));
            else if(shrink&&font.pixelSize()>0)font.setPixelSize(qMax(9,qRound(font.pixelSize()*0.8)));
            widget->setFont(!shrink&&!entry.explicitFont?QFont():font);
            widget->setMinimumSize(scaledSize(entry.minimum,percent));
            widget->setMaximumSize(scaledSize(entry.maximum,percent));
        }
        for(const auto &entry:stationLayouts)if(auto *layout=entry.layout.data()) {
            const auto m=entry.margins;
            layout->setContentsMargins(qRound(m.left()*percent/100.0),qRound(m.top()*percent/100.0),qRound(m.right()*percent/100.0),qRound(m.bottom()*percent/100.0));
            if(entry.spacing>=0)layout->setSpacing(qRound(entry.spacing*percent/100.0));
            layout->invalidate();
        }
        if(shrink)for(int i=stationMetrics.size()-1;i>=0;--i) {
            const auto &entry=stationMetrics[i];auto *widget=entry.widget.data();if(!widget)continue;
            const QSize hint=widget->minimumSizeHint();
            if(entry.minimum.width()==entry.maximum.width())widget->setFixedWidth(qMax(widget->width(),hint.width()));
            if(entry.minimum.height()==entry.maximum.height())widget->setFixedHeight(qMax(widget->height(),qMin(entry.minimum.height(),hint.height())));
        }
        else {stationMetrics.clear();stationLayouts.clear();}
    }

    void remember(QWidget *widget,bool root)
    {
        if(widget->objectName()=="alerts221Panel")return; // Preserve its deliberately compact fonts and readable log bounds.
        const bool explicitFont=widget->testAttribute(Qt::WA_SetFont);
        metrics.append({widget,widget->minimumSize(),widget->maximumSize(),
                        widget->font(),explicitFont,root || explicitFont});
        for(auto *child : widget->findChildren<QWidget *>(QString(),Qt::FindDirectChildrenOnly))
            if(!child->isWindow()) remember(child,false);
    }
    static QSize scaledSize(QSize size,int percent)
    {
        for(int i=0;i<2;++i)
        {
            int &dimension=i==0 ? size.rwidth() : size.rheight();
            if(dimension<QWIDGETSIZE_MAX) dimension=qRound(dimension*percent/100.0);
        }
        return size;
    }
    void applyScale(int percent)
    {
        if(percent==scale)return;
        scale=percent;
        for(const auto &entry : metrics)
        {
            auto *widget=entry.widget.data();
            if(!widget)continue;
            if(entry.scaleFont)
            {
                QFont font=entry.font;
                if(percent<100 && font.pointSizeF()>0)font.setPointSizeF(qMax(7.0,font.pointSizeF()*percent/100.0));
                else if(percent<100 && font.pixelSize()>0)font.setPixelSize(qMax(9,qRound(font.pixelSize()*percent/100.0)));
                widget->setFont(percent==100 && !entry.explicitFont ? QFont() : font);
            }
            widget->setMinimumSize(scaledSize(entry.minimum,percent));
            widget->setMaximumSize(scaledSize(entry.maximum,percent));
            if(widget->layout())widget->layout()->invalidate();
        }
        if(percent==100)return;
        // Respect native text, indicator and editor sizes after reducing the font.
        for(int i=metrics.size()-1;i>=0;--i)
        {
            const auto &entry=metrics[i];
            auto *widget=entry.widget.data();
            if(!widget)continue;
            const QSize hint=widget->minimumSizeHint();
            if(entry.minimum.width()==entry.maximum.width())
                widget->setFixedWidth(qMax(widget->width(),hint.width()));
            if(entry.minimum.height()==entry.maximum.height())
                // Native button hints include padding larger than the original
                // deliberately compact fixed height. A smaller font must not
                // enlarge that control beyond its accepted unscaled height.
                widget->setFixedHeight(qMax(widget->height(),qMin(entry.minimum.height(),hint.height())));
        }
        // Different native text hints must not give the three quick buttons
        // different dimensions when the operating panel is compressed.
        auto *cq=automatic->findChild<QPushButton*>("sv5bypAutoCqButton");
        auto *call=automatic->findChild<QPushButton*>("sv5bypAutoCallButton");
        auto *mode=automatic->findChild<QPushButton*>("sv5bypAutoModeButton");
        if(cq&&call&&mode){
            const QSize common(qMax(mode->width(),qMax(cq->width(),call->width())),
                               qMax(mode->height(),qMax(cq->height(),call->height())));
            cq->setFixedSize(common);call->setFixedSize(common);mode->setFixedSize(common);
        }
    }
    void fitControls(int width)
    {
        scaleStation(true);
        if(width==lastWidth && scale<100)return;
        lastWidth=width;
        if(scale==100)
        {
            // Keep the accepted reduction of every OTHER panel unchanged.
            // Only the station card receives the additional twenty percent.
            normalWidth=qMax(stationNaturalWidth,natural(station).width())+natural(tx).width()+autoSize().width()+preferredRight(1200)+24;
            normalMinimumWidth=requiredWidth();
        }
        int target=qBound(65,(width*100/normalWidth)/5*5,100);
        if(target==100 && scale==100)return;
        if(metrics.isEmpty())
        {
            for(auto *panel : {station,tx,automatic,messages}) remember(panel,true);
            if(toolbar)remember(toolbar,true);
        }
        applyScale(target);
        if(scale==100)metrics.clear();
    }
    static int minimumWidth(QWidget *widget)
    {return widget->minimumSizeHint().expandedTo(widget->minimumSize()).width();}
    int requiredWidth() const
    {return minimumWidth(station)+minimumWidth(tx)+autoSize().width()+minimumWidth(messages)+45;}
    static QSize natural(QWidget *widget)
    {return widget->sizeHint().expandedTo(widget->minimumSizeHint()).expandedTo(widget->minimumSize()).boundedTo(widget->maximumSize());}
    QSize autoSize() const
    {
        if(!automatic)return QSize(0,0);
        QSize result=natural(automatic);
        // A two-line status must not make the compact operating row taller.
        // Reserve a stable single-line width for its existing translated states.
        if(auto *label=automatic->findChild<QLabel *>("sv5bypTxPeriodCountdown")) {
            const auto translate=[](const char *text){return QCoreApplication::translate("HvTxW",text);};
            int textWidth=0;
            for(const QString &text : {translate("TX switch: PTT OFF"),translate("TX switch: QSO / Queue"),translate("TX switch: band change"),translate("TX switch: mode change"),translate("TX switch: waiting RX"),translate("TX switch: waiting CQ"),translate("TX switch: RX pause %1 s").arg(15),translate("%1 in %2").arg("TX SECOND","120 min")})
                textWidth=qMax(textWidth,label->fontMetrics().horizontalAdvance(text));
            if(auto *row=label->parentWidget())if(auto *layout=row->layout()) {
                int rowWidth=textWidth+4;
                for(int i=0;i<layout->count();++i)if(auto *child=layout->itemAt(i)->widget())if(child!=label)rowWidth+=natural(child).width();
                rowWidth+=qMax(0,layout->spacing())*qMax(0,layout->count()-1);
                result.setWidth(qMax(result.width(),rowWidth));
            }
        }
        if(automatic->hasHeightForWidth()) {
            const int height=automatic->heightForWidth(result.width());
            if(height>=0)result.setHeight(qMax(automatic->minimumHeight(),height));
        }
        return result;
    }
    bool alertsActive225() const {auto panel=messages->findChild<QWidget *>("alerts221Panel");return panel&&!panel->isHidden()&&panel->isVisibleTo(messages); }
    int operatingHeight225() const {int h=qMax(natural(station).height(),qMax(natural(tx).height(),autoSize().height()));if(alertsActive225()){auto panel=messages->findChild<QWidget *>("alerts221Panel");auto tabs=messages->findChild<QTabBar *>();const int frame=tabs?tabs->sizeHint().height()+14:40;h=qMax(h,qMax(panel->minimumHeight(),panel->minimumSizeHint().height())+frame);}return h;}
    int preferredRight(int width) const
    {
        int result=qMax(440,width*3/10);
        QTabBar *tabs=messages->findChild<QTabBar*>();
        if(tabs&&tabs->isVisible())result=qMax(result,tabs->sizeHint().width()+55);
        return qMax(result,messages->minimumSizeHint().expandedTo(messages->minimumSize()).width());
    }
};
#endif
